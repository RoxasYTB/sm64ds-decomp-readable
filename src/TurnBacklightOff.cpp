#include "nitro/spi/pm.h"
#include "system/display.h"

void TurnBacklightOff(void) {
    if (PM_SetBackLight(PM_LCD_ALL, PM_BACKLIGHT_OFF) == PM_SUCCESS) {
        gBacklightEnabled = 0;
    }
}
