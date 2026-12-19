#include "nitro/spi/spi_power.h"
#include "engine/display/display_control.h"

void turn_backlight_on(void) {
    if (PM_SetBackLight(PM_LCD_ALL, PM_BACKLIGHT_ON) == PM_SUCCESS) {
        g_backlight_enabled = 1;
    }
}
