//cpp

#include "Ov007Transition.h"

extern "C" void InputLock_Set(int i);
extern "C" void RequestScreenFade(int kind, int flags, void (*onEnd)(void));
extern "C" void Menu_ReturnToTitle(void);

/* Enter handler of screen 4 (leaving the picker): locks input and fades
 * out to Menu_ReturnToTitle. */
void PickerExit_Enter(void) {
    InputLock_Set(0);
    RequestScreenFade(SCREEN_FADE_FROM_BLACK, SCREEN_FADE_MODEL, Menu_ReturnToTitle);
}
