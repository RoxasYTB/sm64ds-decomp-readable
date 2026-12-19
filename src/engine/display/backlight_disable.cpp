#include "nitro/spi/spi_power.h"
#include "engine/display/display_control.h"

void turn_backlight_off(void) {
    if (PM_SetBackLight(PM_LCD_ALL, PM_BACKLIGHT_OFF) == PM_SUCCESS) {
        g_backlight_enabled = 0;
    }
}
