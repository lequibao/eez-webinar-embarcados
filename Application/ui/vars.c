#include "vars.h"

/* ---- backing storage ----------------------------------------------- */
static char display_temperature[4]       = { 0 };  /* up to "XXX" / "X.X" */
static char display_temperature_read[4]  = { 0 };
static char display_temperature_setpoint[4] = { 0 };
static char display_volume[7]            = { 0 };  /* fixed "XXXX.X"    */
static char display_data[100]            = { 0 };  /* numeric keypad    */

static char settings_title[32]           = { 0 };
static char settings_panel1[32]          = { 0 };
static char settings_panel2[32]          = { 0 };
static char settings_panel3[32]          = { 0 };
static char settings_panel4[32]          = { 0 };
static char settings_panel5[32]          = { 0 };
static char settings_panel6[32]          = { 0 };
static char settings_panel7[32]          = { 0 };
static char settings_panel8[32]          = { 0 };

static int32_t display_pwm[8]           = { 0 };
static bool    display_status_running   = false;

/* ---- shared helpers ------------------------------------------------ */

/* Bounded copy: terminates dst, never reads past a null in src.
 * Replaces strncpy so we don't pull in <string.h>. */
static void var_str_copy(char *dst, const char *src, uint32_t cap)
{
    if (cap == 0) return;
    uint32_t i = 0;
    if (src != 0) {
        for (; i < cap - 1 && src[i] != 0; i++) dst[i] = src[i];
    }
    for (; i < cap; i++) dst[i] = 0;
}

/* Render `value` as "[-]N..N[.D...]" into out. `decimals` selects the
 * implicit decimal point (0 = pure integer, 2 = "X.YZ"). Truncates if
 * cap is too tight; always null-terminates. */
void var_int_to_str(int32_t value, uint8_t decimals, char *out, uint32_t cap)
{
    if (cap == 0) return;

    char digits[12];
    uint8_t n = 0;
    uint32_t u = (value < 0) ? (uint32_t)(-value) : (uint32_t)value;

    do {
        digits[n++] = (char)('0' + (u % 10u));
        u /= 10u;
    } while (u != 0);

    /* Pad so we always have at least decimals+1 digits — keeps the
     * decimal point landing in the right column for tiny values. */
    while (n <= decimals) digits[n++] = '0';

    uint32_t j = 0;
    if (value < 0 && j + 1 < cap) out[j++] = '-';
    for (uint8_t i = n; i > 0 && j + 1 < cap; i--) {
        if (decimals != 0 && i == decimals && j + 1 < cap) out[j++] = '.';
        if (j + 1 < cap) out[j++] = digits[i - 1];
    }
    out[j] = 0;
}

/* Inverse of var_int_to_str: parse "[+/-]N..N[.D...]" and return
 * value * 10^decimals. Decimal point and excess fractional digits are
 * tolerated; missing fractional digits are zero-padded. */
int32_t var_str_to_int(const char *s, uint8_t decimals)
{
    if (s == 0) return 0;

    int32_t sign = 1;
    int32_t whole = 0;
    int32_t frac  = 0;
    uint8_t frac_digits = 0;

    if (*s == '-') { sign = -1; s++; }
    else if (*s == '+') { s++; }

    while (*s >= '0' && *s <= '9') {
        whole = whole * 10 + (*s - '0');
        s++;
    }
    if (*s == '.') {
        s++;
        while (*s >= '0' && *s <= '9') {
            if (frac_digits < decimals) {
                frac = frac * 10 + (*s - '0');
                frac_digits++;
            }
            s++;
        }
    }
    while (frac_digits < decimals) { frac *= 10; frac_digits++; }

    int32_t scale = 1;
    for (uint8_t i = 0; i < decimals; i++) scale *= 10;

    return sign * (whole * scale + frac);
}

/* ---- per-variable accessors --------------------------------------- */

const char *get_var_display_temperature() { return display_temperature; }
void set_var_display_temperature(const char *v) { var_str_copy(display_temperature, v, sizeof display_temperature); }

const char *get_var_display_temperature_read() { return display_temperature_read; }
void set_var_display_temperature_read(const char *v) { var_str_copy(display_temperature_read, v, sizeof display_temperature_read); }

const char *get_var_display_temperature_setpoint() { return display_temperature_setpoint; }
void set_var_display_temperature_setpoint(const char *v) { var_str_copy(display_temperature_setpoint, v, sizeof display_temperature_setpoint); }

const char *get_var_display_volume() { return display_volume; }
void set_var_display_volume(const char *v) { var_str_copy(display_volume, v, sizeof display_volume); }

const char *get_var_display_data() { return display_data; }
void set_var_display_data(const char *v) { var_str_copy(display_data, v, sizeof display_data); }

bool get_var_display_status_running() { return display_status_running; }
void set_var_display_status_running(bool v) { display_status_running = v; }

const char *get_var_settings_title() { return settings_title; }
void set_var_settings_title(const char *v) { var_str_copy(settings_title, v, sizeof settings_title); }
const char *get_var_lb_settings_title() { return get_var_settings_title(); }
void set_var_lb_settings_title(const char *v) { set_var_settings_title(v); }

const char *get_var_settings_panel1() { return settings_panel1; }
void set_var_settings_panel1(const char *v) { var_str_copy(settings_panel1, v, sizeof settings_panel1); }
const char *get_var_lb_settings_panel1() { return get_var_settings_panel1(); }
void set_var_lb_settings_panel1(const char *v) { set_var_settings_panel1(v); }

const char *get_var_settings_panel2() { return settings_panel2; }
void set_var_settings_panel2(const char *v) { var_str_copy(settings_panel2, v, sizeof settings_panel2); }
const char *get_var_lb_settings_panel2() { return get_var_settings_panel2(); }
void set_var_lb_settings_panel2(const char *v) { set_var_settings_panel2(v); }

const char *get_var_settings_panel3() { return settings_panel3; }
void set_var_settings_panel3(const char *v) { var_str_copy(settings_panel3, v, sizeof settings_panel3); }
const char *get_var_lb_settings_panel3() { return get_var_settings_panel3(); }
void set_var_lb_settings_panel3(const char *v) { set_var_settings_panel3(v); }

const char *get_var_settings_panel4() { return settings_panel4; }
void set_var_settings_panel4(const char *v) { var_str_copy(settings_panel4, v, sizeof settings_panel4); }
const char *get_var_lb_settings_panel4() { return get_var_settings_panel4(); }
void set_var_lb_settings_panel4(const char *v) { set_var_settings_panel4(v); }

const char *get_var_settings_panel5() { return settings_panel5; }
void set_var_settings_panel5(const char *v) { var_str_copy(settings_panel5, v, sizeof settings_panel5); }
const char *get_var_lb_settings_panel5() { return get_var_settings_panel5(); }
void set_var_lb_settings_panel5(const char *v) { set_var_settings_panel5(v); }

const char *get_var_settings_panel6() { return settings_panel6; }
void set_var_settings_panel6(const char *v) { var_str_copy(settings_panel6, v, sizeof settings_panel6); }
const char *get_var_lb_settings_panel6() { return get_var_settings_panel6(); }
void set_var_lb_settings_panel6(const char *v) { set_var_settings_panel6(v); }

const char *get_var_settings_panel7() { return settings_panel7; }
void set_var_settings_panel7(const char *v) { var_str_copy(settings_panel7, v, sizeof settings_panel7); }
const char *get_var_lb_settings_panel7() { return get_var_settings_panel7(); }
void set_var_lb_settings_panel7(const char *v) { set_var_settings_panel7(v); }

const char *get_var_settings_panel8() { return settings_panel8; }
void set_var_settings_panel8(const char *v) { var_str_copy(settings_panel8, v, sizeof settings_panel8); }
const char *get_var_lb_settings_panel8() { return get_var_settings_panel8(); }
void set_var_lb_settings_panel8(const char *v) { set_var_settings_panel8(v); }

int32_t get_var_display_pwm1() { return display_pwm[0]; }
void set_var_display_pwm1(int32_t v) { display_pwm[0] = v; }
int32_t get_var_display_pwm2() { return display_pwm[1]; }
void set_var_display_pwm2(int32_t v) { display_pwm[1] = v; }
int32_t get_var_display_pwm3() { return display_pwm[2]; }
void set_var_display_pwm3(int32_t v) { display_pwm[2] = v; }

bool display_valve1, display_valve2, display_valve3;

bool get_var_display_valve1() {
    return display_valve1;
}

void set_var_display_valve1(bool value) {
    display_valve1 = value;
}

bool get_var_display_valve2() {
    return display_valve2;
}

void set_var_display_valve2(bool value) {
    display_valve2 = value;
}

bool get_var_display_valve3() {
    return display_valve3;
}

void set_var_display_valve3(bool value) {
    display_valve3 = value;
}

int32_t display_pwmfrequency;

int32_t get_var_display_pwmfrequency() {
    return display_pwmfrequency;
}

void set_var_display_pwmfrequency(int32_t value) {
    display_pwmfrequency = value;
}

int32_t settings_menulevel;

int32_t get_var_settings_menulevel() {
    return settings_menulevel;
}

void set_var_settings_menulevel(int32_t value) {
    settings_menulevel = value;
}

/* ============================================================
 * Date/time flow variables
 *
 * Declared in vars.h (the regenerated header) but not auto-emitted
 * into vars.c. The datetime user widget (screens.c) reads/writes them
 * through the EEZ flow tick — backing storage lives here so the symbols
 * resolve at link time.
 * ============================================================ */

static int32_t sethour;
static int32_t setminute;
static int32_t setsecond;

int32_t get_var_sethour(void)            { return sethour; }
void    set_var_sethour(int32_t value)   { sethour = value; }

int32_t get_var_setminute(void)          { return setminute; }
void    set_var_setminute(int32_t value) { setminute = value; }

int32_t get_var_setsecond(void)          { return setsecond; }
void    set_var_setsecond(int32_t value) { setsecond = value; }
