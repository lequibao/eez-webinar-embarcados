#!/usr/bin/env python3
"""Convert raw PCM audio files into C headers for this project."""

from __future__ import annotations

import argparse
import sys
from pathlib import Path
import re

TARGET_RATE_HZ = 16000
TARGET_CHANNELS = 1
TARGET_SAMPLE_WIDTH_BYTES = 2

COMPRESSION_NONE = 0
COMPRESSION_PCM8 = 1
COMPRESSION_IMA_ADPCM = 2

VALUES_PER_LINE = 8
FIELD_WIDTH = 6
BYTE_FIELD_WIDTH = 4


def _sanitize_base_name(name: str) -> str:
    cleaned = re.sub(r"[^0-9A-Za-z]+", "_", name).strip("_").lower()
    return cleaned or "audio"


def _decode_raw_to_mono_samples(
    raw_bytes: bytes,
    in_channels: int,
    in_width_bytes: int,
    in_unsigned: bool,
) -> list[int]:
    if in_channels not in (1, 2):
        raise ValueError("Only mono or stereo input is supported for raw files.")
    if in_width_bytes not in (1, 2, 3, 4):
        raise ValueError("Input sample width must be 1, 2, 3, or 4 bytes.")
    if in_unsigned and in_width_bytes != 1:
        raise ValueError("Unsigned mode is only supported for 8-bit input.")

    frame_size = in_width_bytes * in_channels
    if len(raw_bytes) % frame_size != 0:
        raise ValueError("Raw file length is not aligned to whole frames.")

    samples: list[int] = []
    frame_count = len(raw_bytes) // frame_size
    for frame_index in range(frame_count):
        base = frame_index * frame_size
        if in_channels == 1:
            sample = _read_sample(raw_bytes, base, in_width_bytes, in_unsigned)
        else:
            left = _read_sample(raw_bytes, base, in_width_bytes, in_unsigned)
            right = _read_sample(raw_bytes, base + in_width_bytes, in_width_bytes, in_unsigned)
            sample = int(round((left + right) / 2.0))
        samples.append(sample)

    return samples


def _read_sample(
    raw_bytes: bytes,
    offset: int,
    width_bytes: int,
    in_unsigned: bool,
) -> int:
    chunk = raw_bytes[offset : offset + width_bytes]
    if width_bytes == 1 and in_unsigned:
        return chunk[0] - 128
    return int.from_bytes(chunk, "little", signed=True)


def _scale_to_int16(samples: list[int], in_width_bytes: int) -> list[int]:
    if in_width_bytes == 2:
        return samples
    if in_width_bytes == 1:
        return [_clip_int16(sample * 256) for sample in samples]
    if in_width_bytes == 3:
        return [_clip_int16(sample >> 8) for sample in samples]
    return [_clip_int16(sample >> 16) for sample in samples]


def _clip_int16(value: int) -> int:
    if value > 32767:
        return 32767
    if value < -32768:
        return -32768
    return value


def _resample_linear(samples: list[int], in_rate_hz: int, out_rate_hz: int) -> list[int]:
    if in_rate_hz == out_rate_hz or not samples:
        return samples

    ratio = in_rate_hz / out_rate_hz
    out_length = int(round(len(samples) * out_rate_hz / in_rate_hz))
    if out_length <= 0:
        return []

    resampled: list[int] = []
    last_index = len(samples) - 1
    for out_index in range(out_length):
        position = out_index * ratio
        index = int(position)
        frac = position - index
        if index >= last_index:
            value = samples[last_index]
        else:
            start = samples[index]
            end = samples[index + 1]
            value = int(round(start + (end - start) * frac))
        resampled.append(_clip_int16(value))

    return resampled


def _trim_silence(samples: list[int], threshold: int) -> list[int]:
    if threshold <= 0 or not samples:
        return samples

    start = 0
    end = len(samples)
    while start < end and abs(samples[start]) <= threshold:
        start += 1
    while end > start and abs(samples[end - 1]) <= threshold:
        end -= 1
    return samples[start:end]


def _convert_raw_to_target(
    raw_bytes: bytes,
    in_rate_hz: int,
    in_channels: int,
    in_width_bytes: int,
    in_unsigned: bool,
) -> list[int]:
    decoded = _decode_raw_to_mono_samples(
        raw_bytes,
        in_channels,
        in_width_bytes,
        in_unsigned,
    )
    scaled = _scale_to_int16(decoded, in_width_bytes)
    return _resample_linear(scaled, in_rate_hz, TARGET_RATE_HZ)


def _clip_int8(value: int) -> int:
    if value > 127:
        return 127
    if value < -128:
        return -128
    return value


def _pcm16_to_pcm8(samples: list[int]) -> list[int]:
    return [_clip_int8(int(round(sample / 256.0))) for sample in samples]


IMA_STEP_TABLE = [
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17,
    19, 21, 23, 25, 28, 31, 34, 37, 41, 45,
    50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
    130, 143, 157, 173, 190, 209, 230, 253, 279, 307,
    337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
    876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066,
    2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
    5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899,
    15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767,
]

IMA_INDEX_TABLE = [-1, -1, -1, -1, 2, 4, 6, 8] * 2


def _ima_adpcm_encode(samples: list[int]) -> tuple[bytes, int, int]:
    if not samples:
        return b"", 0, 0
    if len(samples) == 1:
        return b"", samples[0], 0

    predictor = samples[0]
    index = 0
    output = bytearray()
    high_nibble = False
    current_byte = 0

    for sample in samples[1:]:
        code, predictor, index = _ima_adpcm_encode_sample(sample, predictor, index)
        if not high_nibble:
            current_byte = code & 0x0F
            high_nibble = True
        else:
            current_byte |= (code << 4) & 0xF0
            output.append(current_byte)
            high_nibble = False

    if high_nibble:
        output.append(current_byte)

    return bytes(output), samples[0], 0


def _ima_adpcm_encode_sample(sample: int, predictor: int, index: int) -> tuple[int, int, int]:
    step = IMA_STEP_TABLE[index]
    diff = sample - predictor
    sign = 0
    if diff < 0:
        sign = 8
        diff = -diff

    delta = 0
    temp = step
    if diff >= temp:
        delta |= 4
        diff -= temp
    temp >>= 1
    if diff >= temp:
        delta |= 2
        diff -= temp
    temp >>= 1
    if diff >= temp:
        delta |= 1

    diffq = step >> 3
    if delta & 4:
        diffq += step
    if delta & 2:
        diffq += step >> 1
    if delta & 1:
        diffq += step >> 2

    if sign:
        predictor -= diffq
    else:
        predictor += diffq

    predictor = _clip_int16(predictor)

    index += IMA_INDEX_TABLE[delta | sign]
    if index < 0:
        index = 0
    elif index > 88:
        index = 88

    return (delta | sign), predictor, index


def _format_values(values: list[int], field_width: int) -> str:
    lines = []
    for i in range(0, len(values), VALUES_PER_LINE):
        chunk = values[i : i + VALUES_PER_LINE]
        line = "        " + ", ".join(f"{value:{field_width}d}" for value in chunk) + ","
        lines.append(line)
    return "\n".join(lines)


def _render_header(
    header_file: str,
    header_guard: str,
    macro_name: str,
    array_name: str,
    array_type: str,
    array_len_macro: str,
    sample_count: int,
    source_label: str,
    split_source: bool,
    array_body: str,
    extra_defines: list[str],
) -> str:
    if split_source:
        array_decl = f"extern const {array_type} {array_name}[{array_len_macro}];"
    else:
        array_decl = (
            f"static const {array_type} {array_name}[{array_len_macro}] "
            f"__attribute__((aligned(32))) = {{\n{array_body}\n}};"
        )

    defines_block = "\n".join(extra_defines)
    if defines_block:
        defines_block = f"{defines_block}\n\n"

    return (
        "/**\n"
        f"  * @file    {header_file}\n"
        "  * @brief   Audio data (see AUDIO_*_ENCODING for format)\n"
        f"  *          Auto-generated from {source_label}\n"
        "  */\n"
        f"#ifndef {header_guard}\n"
        f"#define {header_guard}\n\n"
        "#include <stdint.h>\n\n"
        f"#define {macro_name}  {sample_count}U\n\n"
        f"{defines_block}"
        f"{array_decl}\n\n"
        f"#endif /* {header_guard} */\n"
    )


def _render_source(
    source_file: str,
    header_file: str,
    macro_name: str,
    array_name: str,
    array_type: str,
    array_len_macro: str,
    array_body: str,
    source_label: str,
) -> str:
    return (
        "/**\n"
        f"  * @file    {source_file}\n"
        "  * @brief   Audio data (see AUDIO_*_ENCODING for format)\n"
        f"  *          Auto-generated from {source_label}\n"
        "  */\n"
        f"#include \"{header_file}\"\n\n"
        f"const {array_type} {array_name}[{array_len_macro}] __attribute__((aligned(32))) = {{\n"
        f"{array_body}\n"
        "};\n"
    )


def _prompt_compression() -> int:
    if not sys.stdin.isatty():
        return COMPRESSION_NONE

    print("Compression mode:")
    print("  0 = none (16-bit PCM)")
    print("  1 = 8-bit PCM")
    print("  2 = IMA ADPCM (4-bit)")

    while True:
        value = input("Select compression [0/1/2] (default 0): ").strip()
        if value == "":
            return COMPRESSION_NONE
        if value in ("0", "1", "2"):
            return int(value)
        print("Invalid selection. Choose 0, 1, or 2.")


def _default_out_dir(script_dir: Path) -> Path:
    candidate = script_dir.parent.parent / "Application" / "ui"
    if candidate.is_dir():
        return candidate
    return script_dir


def _resolve_output_dirs(out_dir: Path) -> tuple[Path, Path]:
    if out_dir.name.lower() == "audio":
        return out_dir.parent, out_dir
    return out_dir, out_dir / "audio"


def _render_ui_audio_header(asset_names: list[str]) -> str:
    extern_lines = "\n".join(
        f"extern const UiAudioAsset ui_audio_{asset_name};" for asset_name in asset_names
    )
    if extern_lines:
        extern_lines = f"{extern_lines}\n\n"

    return (
        "/**\n"
        "  * @file    ui_audio.h\n"
        "  * @brief   Auto-generated UI audio asset declarations\n"
        "  */\n"
        "#ifndef APPLICATION_UI_AUDIO_UI_AUDIO_H\n"
        "#define APPLICATION_UI_AUDIO_UI_AUDIO_H\n\n"
        "#include <stdint.h>\n\n"
        "typedef struct {\n"
        "    const int16_t *samples;\n"
        "    uint32_t sample_count;\n"
        "} UiAudioAsset;\n\n"
        f"{extern_lines}"
        "#endif /* APPLICATION_UI_AUDIO_UI_AUDIO_H */\n"
    )


def _render_ui_audio_source(asset_names: list[str]) -> str:
    include_lines = "\n".join(f'#include "audio_{asset_name}.h"' for asset_name in asset_names)
    if include_lines:
        include_lines = f"{include_lines}\n\n"

    asset_blocks = "\n".join(
        (
            f"const UiAudioAsset ui_audio_{asset_name} = {{\n"
            f"    .samples = audio_{asset_name},\n"
            f"    .sample_count = AUDIO_{asset_name.upper()}_NUM_SAMPLES,\n"
            "};\n"
        )
        for asset_name in asset_names
    )

    return (
        "/**\n"
        "  * @file    ui_audio.c\n"
        "  * @brief   Auto-generated UI audio asset definitions\n"
        "  */\n"
        '#include "ui_audio.h"\n\n'
        f"{include_lines}"
        f"{asset_blocks}"
    )


def main() -> int:
    script_dir = Path(__file__).resolve().parent

    parser = argparse.ArgumentParser(
        description=(
            "Convert .raw PCM files to C audio asset headers using the"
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
        help=(
            "Project UI output root (default: Application/ui if found). "
            "Generated audio files are written to its audio subfolder unless "
            "the path already ends with audio."
        ),
    )
    parser.add_argument(
        "--split-source",
        action="store_true",
        help="Emit legacy split .h/.c pairs instead of header-only assets",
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
    parser.add_argument(
        "--compression",
        type=int,
        choices=(COMPRESSION_NONE, COMPRESSION_PCM8, COMPRESSION_IMA_ADPCM),
        default=None,
        help="Compression mode: 0=none, 1=8-bit PCM, 2=IMA ADPCM (prompt if omitted)",
    )
    parser.add_argument(
        "--in-unsigned",
        action="store_true",
        help="Treat 8-bit input samples as unsigned (0-255)",
    )
    parser.add_argument(
        "--trim-silence",
        type=int,
        default=0,
        help="Trim leading/trailing samples at or below this absolute value",
    )
    parser.add_argument(
        "--max-seconds",
        type=float,
        default=0.0,
        help="Limit output duration in seconds (0 disables)",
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

    _, audio_out_dir = _resolve_output_dirs(out_dir)
    audio_out_dir.mkdir(parents=True, exist_ok=True)

    compression = args.compression
    if compression is None:
        compression = _prompt_compression()

    if compression != COMPRESSION_NONE:
        print(
            "Skipping ui_audio generation because the project UiAudioAsset pattern "
            "expects 16-bit PCM samples.",
            file=sys.stderr,
        )

    asset_names: list[str] = []

    for raw_file in raw_files:
        base_name = _sanitize_base_name(raw_file.stem)
        macro_name = f"AUDIO_{base_name.upper()}_NUM_SAMPLES"
        array_name = f"audio_{base_name}"
        encoding_macro = f"AUDIO_{base_name.upper()}_ENCODING"
        data_bytes_macro = f"AUDIO_{base_name.upper()}_DATA_BYTES"
        adpcm_pred_macro = f"AUDIO_{base_name.upper()}_ADPCM_INIT_PRED"
        adpcm_index_macro = f"AUDIO_{base_name.upper()}_ADPCM_INIT_INDEX"

        raw_bytes = raw_file.read_bytes()
        try:
            samples = _convert_raw_to_target(
                raw_bytes,
                args.in_rate,
                args.in_channels,
                args.in_width,
                args.in_unsigned,
            )
        except ValueError as exc:
            print(f"Skipping {raw_file.name}: {exc}", file=sys.stderr)
            continue

        samples = _trim_silence(samples, args.trim_silence)
        if args.max_seconds > 0:
            max_samples = int(round(args.max_seconds * TARGET_RATE_HZ))
            samples = samples[:max_samples]

        extra_defines = [f"#define {encoding_macro}  {compression}U"]

        if compression == COMPRESSION_PCM8:
            encoded_values = _pcm16_to_pcm8(samples)
            array_type = "int8_t"
            array_len_macro = macro_name
            extra_defines.append(f"#define {data_bytes_macro}  {len(encoded_values)}U")
            array_body = _format_values(encoded_values, BYTE_FIELD_WIDTH)
        elif compression == COMPRESSION_IMA_ADPCM:
            encoded_bytes, adpcm_pred, adpcm_index = _ima_adpcm_encode(samples)
            encoded_values = list(encoded_bytes)
            array_type = "uint8_t"
            array_len_macro = data_bytes_macro
            extra_defines.append(f"#define {data_bytes_macro}  {len(encoded_values)}U")
            extra_defines.append(f"#define {adpcm_pred_macro}  {adpcm_pred}")
            extra_defines.append(f"#define {adpcm_index_macro}  {adpcm_index}U")
            array_body = _format_values(encoded_values, BYTE_FIELD_WIDTH)
        else:
            encoded_values = samples
            array_type = "int16_t"
            array_len_macro = macro_name
            extra_defines.append(f"#define {data_bytes_macro}  {len(encoded_values) * 2}U")
            array_body = _format_values(encoded_values, FIELD_WIDTH)

        header_guard = f"AUDIO_{base_name.upper()}_H"
        source_label = f"audio/{raw_file.name}"

        header_name = f"audio_{base_name}.h"
        header_path = audio_out_dir / header_name

        header_text = _render_header(
            header_file=header_name,
            header_guard=header_guard,
            macro_name=macro_name,
            array_name=array_name,
            array_type=array_type,
            array_len_macro=array_len_macro,
            sample_count=len(samples),
            source_label=source_label,
            split_source=args.split_source,
            array_body=array_body,
            extra_defines=extra_defines,
        )
        header_path.write_text(header_text, encoding="utf-8", newline="\n")

        if args.split_source:
            source_name = f"audio_{base_name}.c"
            source_path = audio_out_dir / source_name
            source_text = _render_source(
                source_file=source_name,
                header_file=header_name,
                macro_name=macro_name,
                array_name=array_name,
                array_type=array_type,
                array_len_macro=array_len_macro,
                array_body=array_body,
                source_label=source_label,
            )
            source_path.write_text(source_text, encoding="utf-8", newline="\n")
            print(f"Generated {header_path} and {source_path}")
        else:
            print(f"Generated {header_path}")

        asset_names.append(base_name)

    if compression == COMPRESSION_NONE:
        ui_audio_h_path = audio_out_dir / "ui_audio.h"
        ui_audio_c_path = audio_out_dir / "ui_audio.c"
        ui_audio_h_path.write_text(
            _render_ui_audio_header(asset_names),
            encoding="utf-8",
            newline="\n",
        )
        ui_audio_c_path.write_text(
            _render_ui_audio_source(asset_names),
            encoding="utf-8",
            newline="\n",
        )
        print(f"Generated {ui_audio_h_path} and {ui_audio_c_path}")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
