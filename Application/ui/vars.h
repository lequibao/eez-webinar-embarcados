#ifndef EEZ_LVGL_UI_VARS_H
#define EEZ_LVGL_UI_VARS_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// enum declarations

typedef enum {
    minsecs_q = 1
} minsecs;

// Flow global variables

enum FlowGlobalVariables {
    FLOW_GLOBAL_VARIABLE_SETHOUR = 0,
    FLOW_GLOBAL_VARIABLE_SETMINUTE = 1,
    FLOW_GLOBAL_VARIABLE_SETSECOND = 2
};

// Native global variables

extern const char *get_var_display_volume();
extern void set_var_display_volume(const char *value);
extern const char *get_var_display_temperature_setpoint();
extern void set_var_display_temperature_setpoint(const char *value);
extern const char *get_var_display_temperature();
extern void set_var_display_temperature(const char *value);
extern bool get_var_display_status_running();
extern void set_var_display_status_running(bool value);
extern int32_t get_var_settings_menulevel();
extern void set_var_settings_menulevel(int32_t value);
extern int32_t get_var_sethour();
extern void set_var_sethour(int32_t value);
extern int32_t get_var_setminute();
extern void set_var_setminute(int32_t value);
extern int32_t get_var_setsecond();
extern void set_var_setsecond(int32_t value);

extern const char *get_var_display_data();
extern void set_var_display_data(const char *value);

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_VARS_H*/