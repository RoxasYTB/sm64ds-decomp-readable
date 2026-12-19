#include "Ov007Transition.h"
#include "dsmt/input_lock.h"
#include "dsmt/menu.h"
#include "dsmt/picker.h"
#include "dsmt/screen_fade.h"

void PickerExit_Enter(void) {
    InputLock_Set(0);
    RequestScreenFade(SCREEN_FADE_FROM_BLACK, SCREEN_FADE_MODEL, Menu_ReturnToTitle);
}
