#!/usr/bin/env python3
"""Convert raw PCM audio files into C headers for this project."""

from __future__ import annotations

import argparse
import audioop
import sys
from pathlib import Path
import re
import array

TARGET_RATE_HZ = 16000
TARGET_CHANNELS = 1
TARGET_SAMPLE_WIDTH_BYTES = 2

VALUES_PER_LINE = 8
FIELD_WIDTH = 6


def _sanitize_base_name(name: str) -> str:
    cleaned = re.sub(r"[^0-9A-Za-z]+", "_", name).strip("_").lower()
    return cleaned or "audio"


def _convert_raw_to_target(
    raw_bytes: bytes,
    in_rate_hz: int,
    in_channels: int,
    in_width_bytes: int,
) -> bytes:
    if in_channels not in (1, 2):
        raise ValueError("Only mono or stereo input is supported for raw files.")
    if in_width_bytes not in (1, 2, 3, 4):
        raise ValueError("Input sample width must be 1, 2, 3, or 4 bytes.")

    frame_size = in_width_bytes * in_channels
    if len(raw_bytes) % frame_size != 0:
        raise ValueError("Raw file length is not aligned to whole frames.")

    data = raw_bytes
    if in_width_bytes != TARGET_SAMPLE_WIDTH_BYTES:
        data = audioop.lin2lin(data, in_width_bytes, TARGET_SAMPLE_WIDTH_BYTES)
        in_width_bytes = TARGET_SAMPLE_WIDTH_BYTES

    if in_channels == 2:
        data = audioop.tomono(data, in_width_bytes, 0.5, 0.5)
        in_channels = 1

    if in_rate_hz != TARGET_RATE_HZ:
        data, _ = audioop.ratecv(
            data,
            in_width_bytes,
            in_channels,
            in_rate_hz,
            TARGET_RATE_HZ,
            None,
        )

    return data


def _bytes_to_int16_list(pcm_bytes: bytes) -> list[int]:
    if len(pcm_bytes) % 2 != 0:
        raise ValueError("PCM data length is not aligned to 16-bit samples.")

    samples = array.array("h")
    samples.frombytes(pcm_bytes)
    if sys.byteorder != "little":
        samples.byteswap()
    return samples.tolist()


def _format_samples(samples: list[int]) -> str:
    lines = []
    for i in range(0, len(samples), VALUES_PER_LINE):
        chunk = samples[i : i + VALUES_PER_LINE]
        line = "        " + ", ".join(f"{value:{FIELD_WIDTH}d}" for value in chunk) + ","
        lines.append(line)
    return "\n".join(lines)


def _render_header(
    header_file: str,
    header_guard: str,
    macro_name: str,
    array_name: str,
    sample_count: int,
    source_label: str,
    header_only: bool,
    array_body: str,
) -> str:
    if header_only:
        array_decl = (
            f"static const int16_t {array_name}[{macro_name}] "
            f"__attribute__((aligned(32))) = {{\n{array_body}\n}};"
        )
    else:
        array_decl = f"extern const int16_t {array_name}[{macro_name}];"

    return (
        "/**\n"
        f"  * @file    {header_file}\n"
        "  * @brief   Raw PCM audio data (16-bit signed, 16 kHz, mono)\n"
        f"  *          Auto-generated from {source_label}\n"
        "  */\n"
        f"#ifndef {header_guard}\n"
        f"#define {header_guard}\n\n"
        "#include <stdint.h>\n\n"
        f"#define {macro_name}  {sample_count}U\n\n"
        f"{array_decl}\n\n"
        f"#endif /* {header_guard} */\n"
    )


def _render_source(
    source_file: str,
    header_file: str,
    macro_name: str,
    array_name: str,
    array_body: str,
    source_label: str,
) -> str:
    return (
        "/**\n"
        f"  * @file    {source_file}\n"
        "  * @brief   Raw PCM audio data (16-bit signed, 16 kHz, mono)\n"
        f"  *          Auto-generated from {source_label}\n"
        "  */\n"
        f"#include \"{header_file}\"\n\n"
        f"const int16_t {array_name}[{macro_name}] __attribute__((aligned(32))) = {{\n"
        f"{array_body}\n"
        "};\n"
    )


def _default_out_dir(script_dir: Path) -> Path:
    candidate = script_dir.parent / "Services"
    if candidate.is_dir():
        return candidate
    return script_dir


def main() -> int:
    script_dir = Path(__file__).resolve().parent

    parser = argparse.ArgumentParser(
        description=(
            "Convert .raw PCM files to C header/source files using the"
            " project's audio format (16-bit signed, 16 kHz, mono)."
        )
    )
    parser.add_argument(
        "--audio-dir",
        type=Path,
        default=script_dir / "audio",
        help="Folder containing .raw files (default: ./audio next to this script)",
    )
    parser.add_argument(
        "--out-dir",
        type=Path,
        default=_default_out_dir(script_dir),
        help="Output folder for generated files (default: Services/ if found)",
    )
    parser.add_argument(
        "--header-only",
        action="store_true",
        help="Emit header-only arrays instead of .c/.h pairs",
    )
    parser.add_argument(
        "--in-rate",
        type=int,
        default=TARGET_RATE_HZ,
        help="Input sample rate for raw files (default: 16000)",
    )
    parser.add_argument(
        "--in-channels",
        type=int,
        default=TARGET_CHANNELS,
        help="Input channel count for raw files (default: 1)",
    )
    parser.add_argument(
        "--in-width",
        type=int,
        default=TARGET_SAMPLE_WIDTH_BYTES,
        help="Input sample width in bytes for raw files (default: 2)",
    )

    args = parser.parse_args()

    audio_dir: Path = args.audio_dir
    out_dir: Path = args.out_dir

    if not audio_dir.is_dir():
        print(f"Audio folder not found: {audio_dir}", file=sys.stderr)
        return 2

    raw_files = sorted(audio_dir.glob("*.raw"))
    if not raw_files:
        print(f"No .raw files found in {audio_dir}")
        return 0

    out_dir.mkdir(parents=True, exist_ok=True)

    for raw_file in raw_files:
        base_name = _sanitize_base_name(raw_file.stem)
        macro_name = f"AUDIO_{base_name.upper()}_NUM_SAMPLES"
        array_name = f"audio_{base_name}"

        raw_bytes = raw_file.read_bytes()
        try:
            pcm_bytes = _convert_raw_to_target(
                raw_bytes,
                args.in_rate,
                args.in_channels,
                args.in_width,
            )
        except ValueError as exc:
            print(f"Skipping {raw_file.name}: {exc}", file=sys.stderr)
            continue

        samples = _bytes_to_int16_list(pcm_bytes)
        array_body = _format_samples(samples)

        header_guard = f"AUDIO_{base_name.upper()}_DATA_H"
        source_label = f"audio/{raw_file.name}"

        header_name = f"audio_{base_name}_data.h"
        header_path = out_dir / header_name

        header_text = _render_header(
            header_file=header_name,
            header_guard=header_guard,
            macro_name=macro_name,
            array_name=array_name,
            sample_count=len(samples),
            source_label=source_label,
            header_only=args.header_only,
            array_body=array_body,
        )
        header_path.write_text(header_text, encoding="utf-8", newline="\n")

        if not args.header_only:
            source_name = f"audio_{base_name}_data.c"
            source_path = out_dir / source_name
            source_text = _render_source(
                source_file=source_name,
                header_file=header_name,
                macro_name=macro_name,
                array_name=array_name,
                array_body=array_body,
                source_label=source_label,
            )
            source_path.write_text(source_text, encoding="utf-8", newline="\n")
            print(f"Generated {header_path} and {source_path}")
        else:
            print(f"Generated {header_path}")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
