#ifndef SYSTEM_DISPLAY_H
#define SYSTEM_DISPLAY_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern u8 g_backlight_enabled;

void display_power_on_stub(void);
void turn_backlight_on(void);
void turn_backlight_off(void);

#ifdef __cplusplus
}
#endif

#endif
