#include "menu/core/menu_input_lock.h"
int sInputLocks[10];

int InputLock_IsSet(int index) {
    return sInputLocks[index];
}

void InputLock_Set(int index) {
    sInputLocks[index] = 1;
}

void InputLock_Clear(int index) {
    sInputLocks[index] = 0;
}
