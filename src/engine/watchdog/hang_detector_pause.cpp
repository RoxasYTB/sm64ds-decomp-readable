#include "engine/watchdog/hang_detector.h"

u8 watchdog_suspend(HangAlarm* w)
{
    return watchdog_set_suspended(w, 1);
}
