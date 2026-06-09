/**
  ******************************************************************************
  * @file    led_driver.c
  * @brief   Hardware-agnostic LED control engine — single-channel + RGB.
  *          See led_driver.h for the design contract.
  ******************************************************************************
  *
  * Lazy-start convention
  * ---------------------
  * Setters never receive a timestamp. They stage the requested mode and set
  * `mode_start_ms = 0` (or `transition_start_ms = 0` for a TRANSITION). The
  * first led_update() after a setter detects the zero sentinel and stamps
  * the start time to "now". Subsequent ticks compute elapsed time normally.
  *
  ******************************************************************************
  */
#include "led_driver.h"
#include <stddef.h>     /* NULL */

/* No <string.h> per project convention — manual zero-init only. */

/* ===========================================================================
 *                              Helpers
 * =========================================================================*/

static void led__zero_state(LedState* s)
{
    uint8_t* p = (uint8_t*)s;
    for (uint32_t i = 0U; i < sizeof(*s); ++i) p[i] = 0U;
}

static void rgb__zero_state(RgbLedState* s)
{
    uint8_t* p = (uint8_t*)s;
    for (uint32_t i = 0U; i < sizeof(*s); ++i) p[i] = 0U;
}

static uint8_t led__clamp_pct(uint8_t pct)
{
    return (pct > 100U) ? 100U : pct;
}

static uint8_t led__effective_brightness(const LedConfig* cfg, uint8_t pct)
{
    uint8_t v = led__clamp_pct(pct);
    if (cfg->max_brightness_pct != 0U && v > cfg->max_brightness_pct) {
        v = cfg->max_brightness_pct;
    }
    return v;
}

static uint8_t led__lerp(uint8_t from, uint8_t to,
                         uint32_t elapsed_ms, uint32_t duration_ms)
{
    if (duration_ms == 0U || elapsed_ms >= duration_ms) return to;
    int32_t a = (int32_t)from;
    int32_t b = (int32_t)to;
    int32_t v = a + (b - a) * (int32_t)elapsed_ms / (int32_t)duration_ms;
    if (v < 0) v = 0;
    if (v > 100) v = 100;
    return (uint8_t)v;
}

static LedStatus led__check_config(const LedConfig* cfg)
{
    if (cfg == NULL) return LED_ERR_NULL_PTR;
    if (cfg->output_type != LED_OUTPUT_DIGITAL &&
        cfg->output_type != LED_OUTPUT_PWM) {
        return LED_ERR_INVALID_CONFIG;
    }
    if (cfg->active_polarity > 1U) return LED_ERR_INVALID_CONFIG;
    if (cfg->max_brightness_pct > 100U) return LED_ERR_INVALID_CONFIG;
    return LED_OK;
}

static void led__lazy_start(LedState* s, uint32_t now_ms)
{
    if (s->mode == LED_MODE_TRANSITION) {
        if (s->transition_start_ms == 0U) {
            s->transition_start_ms = now_ms;
            s->mode_start_ms       = now_ms;
        }
    } else if (s->mode_start_ms == 0U &&
               (s->mode == LED_MODE_BLINK   ||
                s->mode == LED_MODE_PULSE   ||
                s->mode == LED_MODE_ONESHOT ||
                s->mode == LED_MODE_PATTERN)) {
        s->mode_start_ms = now_ms;
    }
}

static void led__enter_pending(LedState* s, uint32_t now_ms)
{
    s->mode                   = s->pending_mode;
    s->params                 = s->pending_params;
    s->mode_start_ms          = now_ms;
    s->transition_duration_ms = 0U;
}

/* ===========================================================================
 *                          Single-channel compute
 * =========================================================================*/

static uint8_t led__compute_on(const LedConfig* cfg, uint8_t brightness)
{
    if (cfg->output_type == LED_OUTPUT_DIGITAL) {
        return (brightness != 0U) ? 100U : 0U;
    }
    return led__effective_brightness(cfg, brightness);
}

static uint8_t led__compute_blink(LedState* s, const LedConfig* cfg, uint32_t now_ms)
{
    uint32_t on_ms  = s->params.blink.on_ms;
    uint32_t off_ms = s->params.blink.off_ms;
    uint32_t period = on_ms + off_ms;
    if (period == 0U) { s->mode = LED_MODE_OFF; return 0U; }
    uint32_t elapsed = now_ms - s->mode_start_ms;
    if (s->repeat_count >= 0) {
        uint32_t completed = elapsed / period;
        uint32_t allowed   = (uint32_t)(s->repeat_count + 1);
        if (completed >= allowed) { s->mode = LED_MODE_OFF; return 0U; }
    }
    uint32_t phase  = elapsed % period;
    uint8_t  bright = (cfg->output_type == LED_OUTPUT_DIGITAL)
                        ? 100U
                        : led__effective_brightness(cfg, s->brightness_pct);
    return (phase < on_ms) ? bright : 0U;
}

static uint8_t led__compute_pulse(LedState* s, const LedConfig* cfg, uint32_t now_ms)
{
    uint32_t rise_ms = s->params.pulse.rise_ms;
    uint32_t hold_ms = s->params.pulse.hold_ms;
    uint32_t fall_ms = s->params.pulse.fall_ms;
    uint32_t period  = rise_ms + hold_ms + fall_ms;
    if (period == 0U) { s->mode = LED_MODE_OFF; return 0U; }
    uint32_t elapsed = now_ms - s->mode_start_ms;
    if (s->repeat_count >= 0) {
        uint32_t completed = elapsed / period;
        uint32_t allowed   = (uint32_t)(s->repeat_count + 1);
        if (completed >= allowed) { s->mode = LED_MODE_OFF; return 0U; }
    }
    uint32_t phase = elapsed % period;
    uint8_t  peak  = led__effective_brightness(cfg, s->brightness_pct);
    if (phase < rise_ms) return led__lerp(0U, peak, phase, rise_ms);
    phase -= rise_ms;
    if (phase < hold_ms) return peak;
    phase -= hold_ms;
    return led__lerp(peak, 0U, phase, fall_ms);
}

static uint8_t led__compute_oneshot(LedState* s, const LedConfig* cfg, uint32_t now_ms)
{
    uint32_t elapsed = now_ms - s->mode_start_ms;
    if (elapsed >= s->params.oneshot.duration_ms) { s->mode = LED_MODE_OFF; return 0U; }
    if (cfg->output_type == LED_OUTPUT_DIGITAL) return 100U;
    return led__effective_brightness(cfg, s->brightness_pct);
}

static uint8_t led__compute_pattern(LedState* s, const LedConfig* cfg, uint32_t now_ms)
{
    if (s->params.pattern.steps == NULL || s->params.pattern.step_count == 0U) {
        s->mode = LED_MODE_OFF; return 0U;
    }
    uint32_t total = 0U;
    for (uint8_t i = 0U; i < s->params.pattern.step_count; ++i) {
        total += s->params.pattern.steps[i].duration_ms;
    }
    if (total == 0U) { s->mode = LED_MODE_OFF; return 0U; }
    uint32_t elapsed = now_ms - s->mode_start_ms;
    if (s->repeat_count >= 0) {
        uint32_t completed = elapsed / total;
        uint32_t allowed   = (uint32_t)(s->repeat_count + 1);
        if (completed >= allowed) { s->mode = LED_MODE_OFF; return 0U; }
    }
    uint32_t into = elapsed % total;
    uint32_t cum  = 0U;
    uint8_t  lvl  = 0U;
    for (uint8_t i = 0U; i < s->params.pattern.step_count; ++i) {
        uint32_t step_dur = s->params.pattern.steps[i].duration_ms;
        if (into < cum + step_dur) {
            lvl = s->params.pattern.steps[i].level_pct;
            s->params.pattern.step_index = i;
            break;
        }
        cum += step_dur;
    }
    if (cfg->output_type == LED_OUTPUT_DIGITAL) return (lvl != 0U) ? 100U : 0U;
    return led__effective_brightness(cfg, lvl);
}

/* ===========================================================================
 *                          Public single-channel API
 * =========================================================================*/

LedStatus led_reset(LedState* state)
{
    if (state == NULL) return LED_ERR_NULL_PTR;
    led__zero_state(state);
    return LED_OK;
}

LedStatus led_update(LedState* state, const LedConfig* config, uint32_t timestamp_ms)
{
    if (state == NULL || config == NULL) return LED_ERR_NULL_PTR;
    LedStatus cs = led__check_config(config);
    if (cs != LED_OK) return cs;

    led__lazy_start(state, timestamp_ms);

    if (state->mode == LED_MODE_TRANSITION) {
        uint32_t elapsed = timestamp_ms - state->transition_start_ms;
        if (elapsed >= state->transition_duration_ms) {
            led__enter_pending(state,
                state->transition_start_ms + state->transition_duration_ms);
            /* fall through to dispatch the new mode at the same timestamp */
        } else {
            uint8_t out = led__lerp(state->transition_start_level,
                                    state->transition_target_level,
                                    elapsed,
                                    state->transition_duration_ms);
            state->output_level = (config->output_type == LED_OUTPUT_DIGITAL)
                                    ? ((out != 0U) ? 100U : 0U)
                                    : out;
            return LED_OK;
        }
    }

    uint8_t out;
    switch (state->mode) {
        case LED_MODE_OFF:     out = 0U; break;
        case LED_MODE_ON:      out = led__compute_on(config, state->brightness_pct); break;
        case LED_MODE_BLINK:   out = led__compute_blink(state, config, timestamp_ms); break;
        case LED_MODE_PULSE:   out = led__compute_pulse(state, config, timestamp_ms); break;
        case LED_MODE_ONESHOT: out = led__compute_oneshot(state, config, timestamp_ms); break;
        case LED_MODE_PATTERN: out = led__compute_pattern(state, config, timestamp_ms); break;
        default:               state->mode = LED_MODE_OFF; out = 0U; break;
    }
    if (state->mode == LED_MODE_OFF) out = 0U;

    state->output_level = (config->output_type == LED_OUTPUT_DIGITAL)
                            ? ((out != 0U) ? 100U : 0U)
                            : out;
    return LED_OK;
}

/* ----- setters ------------------------------------------------------------ */

LedStatus led_set_on(LedState* state, uint8_t brightness_pct, uint32_t transition_ms)
{
    if (state == NULL) return LED_ERR_NULL_PTR;
    state->brightness_pct = led__clamp_pct(brightness_pct);
    state->pending_mode   = LED_MODE_ON;
    if (transition_ms == 0U) {
        state->mode                   = LED_MODE_ON;
        state->mode_start_ms          = 0U;
        state->transition_duration_ms = 0U;
    } else {
        state->mode                    = LED_MODE_TRANSITION;
        state->transition_start_level  = state->output_level;
        state->transition_target_level = state->brightness_pct;
        state->transition_duration_ms  = transition_ms;
        state->transition_start_ms     = 0U;
    }
    return LED_OK;
}

LedStatus led_set_off(LedState* state, uint32_t transition_ms)
{
    if (state == NULL) return LED_ERR_NULL_PTR;
    state->pending_mode = LED_MODE_OFF;
    if (transition_ms == 0U) {
        state->mode                   = LED_MODE_OFF;
        state->mode_start_ms          = 0U;
        state->transition_duration_ms = 0U;
    } else {
        state->mode                    = LED_MODE_TRANSITION;
        state->transition_start_level  = state->output_level;
        state->transition_target_level = 0U;
        state->transition_duration_ms  = transition_ms;
        state->transition_start_ms     = 0U;
    }
    return LED_OK;
}

LedStatus led_set_brightness(LedState* state, uint8_t brightness_pct, uint32_t transition_ms)
{
    if (state == NULL) return LED_ERR_NULL_PTR;
    state->brightness_pct = led__clamp_pct(brightness_pct);
    if (state->mode == LED_MODE_ON && transition_ms != 0U) {
        state->pending_mode            = LED_MODE_ON;
        state->mode                    = LED_MODE_TRANSITION;
        state->transition_start_level  = state->output_level;
        state->transition_target_level = state->brightness_pct;
        state->transition_duration_ms  = transition_ms;
        state->transition_start_ms     = 0U;
    }
    return LED_OK;
}

LedStatus led_set_blink(LedState* state, uint8_t brightness_pct,
                        uint32_t on_ms, uint32_t off_ms,
                        int32_t repeat_count, uint32_t transition_ms)
{
    if (state == NULL) return LED_ERR_NULL_PTR;
    if (on_ms == 0U && off_ms == 0U) return LED_ERR_INVALID_PARAM;
    state->brightness_pct = led__clamp_pct(brightness_pct);
    state->repeat_count   = repeat_count;
    state->pending_mode                  = LED_MODE_BLINK;
    state->pending_params.blink.on_ms    = on_ms;
    state->pending_params.blink.off_ms   = off_ms;
    if (transition_ms == 0U) {
        state->mode                   = LED_MODE_BLINK;
        state->params                 = state->pending_params;
        state->mode_start_ms          = 0U;
        state->transition_duration_ms = 0U;
    } else {
        state->mode                    = LED_MODE_TRANSITION;
        state->transition_start_level  = state->output_level;
        state->transition_target_level = state->brightness_pct;
        state->transition_duration_ms  = transition_ms;
        state->transition_start_ms     = 0U;
    }
    return LED_OK;
}

LedStatus led_set_pulse(LedState* state, uint8_t brightness_pct,
                        uint32_t rise_ms, uint32_t hold_ms, uint32_t fall_ms,
                        int32_t repeat_count, uint32_t transition_ms)
{
    if (state == NULL) return LED_ERR_NULL_PTR;
    if ((rise_ms + hold_ms + fall_ms) == 0U) return LED_ERR_INVALID_PARAM;
    state->brightness_pct = led__clamp_pct(brightness_pct);
    state->repeat_count   = repeat_count;
    state->pending_mode                   = LED_MODE_PULSE;
    state->pending_params.pulse.rise_ms   = rise_ms;
    state->pending_params.pulse.hold_ms   = hold_ms;
    state->pending_params.pulse.fall_ms   = fall_ms;
    if (transition_ms == 0U) {
        state->mode                   = LED_MODE_PULSE;
        state->params                 = state->pending_params;
        state->mode_start_ms          = 0U;
        state->transition_duration_ms = 0U;
    } else {
        state->mode                    = LED_MODE_TRANSITION;
        state->transition_start_level  = state->output_level;
        state->transition_target_level = 0U;     /* pulse rises from 0 */
        state->transition_duration_ms  = transition_ms;
        state->transition_start_ms     = 0U;
    }
    return LED_OK;
}

LedStatus led_set_oneshot(LedState* state, uint8_t brightness_pct,
                          uint32_t duration_ms, uint32_t transition_ms)
{
    if (state == NULL) return LED_ERR_NULL_PTR;
    if (duration_ms == 0U) return LED_ERR_INVALID_PARAM;
    state->brightness_pct = led__clamp_pct(brightness_pct);
    state->repeat_count   = 0;
    state->pending_mode                       = LED_MODE_ONESHOT;
    state->pending_params.oneshot.duration_ms = duration_ms;
    if (transition_ms == 0U) {
        state->mode                   = LED_MODE_ONESHOT;
        state->params                 = state->pending_params;
        state->mode_start_ms          = 0U;
        state->transition_duration_ms = 0U;
    } else {
        state->mode                    = LED_MODE_TRANSITION;
        state->transition_start_level  = state->output_level;
        state->transition_target_level = state->brightness_pct;
        state->transition_duration_ms  = transition_ms;
        state->transition_start_ms     = 0U;
    }
    return LED_OK;
}

/* ===========================================================================
 *                              RGB engine
 * =========================================================================*/

static uint8_t rgb__component_to_pct(uint8_t comp)
{
    /* Round-half-up: (comp * 100 + 127) / 255 */
    return (uint8_t)(((uint32_t)comp * 100U + 127U) / 255U);
}

static void rgb__apply_solid_to_channels(RgbLedState* s, RgbColor color, uint32_t transition_ms)
{
    (void)led_set_on(&s->ch[LED_CH_R], rgb__component_to_pct(color.r), transition_ms);
    (void)led_set_on(&s->ch[LED_CH_G], rgb__component_to_pct(color.g), transition_ms);
    (void)led_set_on(&s->ch[LED_CH_B], rgb__component_to_pct(color.b), transition_ms);
}

LedStatus rgb_led_reset(RgbLedState* state)
{
    if (state == NULL) return LED_ERR_NULL_PTR;
    rgb__zero_state(state);
    return LED_OK;
}

LedStatus rgb_led_set_color(RgbLedState* state, RgbColor color, uint32_t transition_ms)
{
    if (state == NULL) return LED_ERR_NULL_PTR;
    state->rgb_mode      = RGB_MODE_SOLID;
    state->target_color  = color;
    state->transition_ms = transition_ms;
    state->mode_start_ms = 0U;
    rgb__apply_solid_to_channels(state, color, transition_ms);
    return LED_OK;
}

LedStatus rgb_led_set_color_hex(RgbLedState* state, uint32_t hex_color, uint32_t transition_ms)
{
    return rgb_led_set_color(state, RGB_FROM_HEX(hex_color), transition_ms);
}

LedStatus rgb_led_set_crossfade(RgbLedState* state,
                                RgbColor color_a, RgbColor color_b,
                                uint32_t duration_ms, int32_t repeat_count,
                                uint32_t transition_ms)
{
    if (state == NULL) return LED_ERR_NULL_PTR;
    if (duration_ms == 0U) return LED_ERR_INVALID_PARAM;
    state->rgb_mode          = RGB_MODE_CROSSFADE;
    state->start_color       = color_a;
    state->end_color         = color_b;
    state->target_color      = color_a;
    state->crossfade_dir     = 0U;
    state->repeat_count      = repeat_count;
    state->param_duration_ms = duration_ms;
    state->transition_ms     = transition_ms;
    state->mode_start_ms     = 0U;
    /* Pre-roll: park each channel at start colour (instant or via transition).
       During the crossfade itself rgb_led_update overwrites output_level. */
    (void)led_set_on(&state->ch[LED_CH_R], rgb__component_to_pct(color_a.r), transition_ms);
    (void)led_set_on(&state->ch[LED_CH_G], rgb__component_to_pct(color_a.g), transition_ms);
    (void)led_set_on(&state->ch[LED_CH_B], rgb__component_to_pct(color_a.b), transition_ms);
    return LED_OK;
}

LedStatus rgb_led_update(RgbLedState* state,
                         const RgbLedConfig* config,
                         uint32_t timestamp_ms)
{
    if (state == NULL || config == NULL) return LED_ERR_NULL_PTR;

    if (state->rgb_mode != RGB_MODE_CROSSFADE) {
        for (uint8_t i = 0U; i < LED_CH_COUNT; ++i) {
            (void)led_update(&state->ch[i], &config->ch[i], timestamp_ms);
        }
        return LED_OK;
    }

    /* CROSSFADE: defer to per-channel pre-roll until each channel finishes
       its TRANSITION phase, then drive linear interp directly. */
    uint8_t pre_roll = 0U;
    for (uint8_t i = 0U; i < LED_CH_COUNT; ++i) {
        (void)led_update(&state->ch[i], &config->ch[i], timestamp_ms);
        if (state->ch[i].mode == LED_MODE_TRANSITION) pre_roll = 1U;
    }
    if (pre_roll) return LED_OK;

    if (state->mode_start_ms == 0U) state->mode_start_ms = timestamp_ms;
    uint32_t dur     = state->param_duration_ms;
    uint32_t elapsed = timestamp_ms - state->mode_start_ms;

    if (elapsed >= dur) {
        if (state->repeat_count > 0) state->repeat_count -= 1;
        if (state->repeat_count == 0) {
            RgbColor settle = (state->crossfade_dir == 0U) ? state->end_color : state->start_color;
            state->rgb_mode     = RGB_MODE_SOLID;
            state->target_color = settle;
            rgb__apply_solid_to_channels(state, settle, 0U);
            for (uint8_t i = 0U; i < LED_CH_COUNT; ++i) {
                (void)led_update(&state->ch[i], &config->ch[i], timestamp_ms);
            }
            return LED_OK;
        }
        state->crossfade_dir ^= 1U;
        state->mode_start_ms = timestamp_ms;
        elapsed = 0U;
    }

    RgbColor a = (state->crossfade_dir == 0U) ? state->start_color : state->end_color;
    RgbColor b = (state->crossfade_dir == 0U) ? state->end_color   : state->start_color;
    int32_t ar = (int32_t)a.r, ag = (int32_t)a.g, ab = (int32_t)a.b;
    int32_t br = (int32_t)b.r, bg = (int32_t)b.g, bb = (int32_t)b.b;
    int32_t cr = ar + (br - ar) * (int32_t)elapsed / (int32_t)dur;
    int32_t cg = ag + (bg - ag) * (int32_t)elapsed / (int32_t)dur;
    int32_t cb = ab + (bb - ab) * (int32_t)elapsed / (int32_t)dur;
    if (cr < 0) cr = 0; if (cr > 255) cr = 255;
    if (cg < 0) cg = 0; if (cg > 255) cg = 255;
    if (cb < 0) cb = 0; if (cb > 255) cb = 255;
    state->ch[LED_CH_R].output_level = rgb__component_to_pct((uint8_t)cr);
    state->ch[LED_CH_G].output_level = rgb__component_to_pct((uint8_t)cg);
    state->ch[LED_CH_B].output_level = rgb__component_to_pct((uint8_t)cb);
    return LED_OK;
}
