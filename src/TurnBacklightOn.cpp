#include "nitro/spi/pm.h"
#include "system/display.h"

void TurnBacklightOn(void) {
    if (PM_SetBackLight(PM_LCD_ALL, PM_BACKLIGHT_ON) == PM_SUCCESS) {
        gBacklightEnabled = 1;
    }
}
