//cpp

extern "C" void InputLock_Set(int i);
extern "C" void RequestScreenFade(int kind, int flags, void (*onEnd)(void));
extern "C" void Menu_ReturnToTitle(void);

/* Enter handler of screen 4 (leaving the picker): locks input and fades
 * out to MenuFlow_ReturnToTitle. */
void PickerExit_Enter(void) {
    InputLock_Set(0);
    RequestScreenFade(2, 1, Menu_ReturnToTitle);
}
