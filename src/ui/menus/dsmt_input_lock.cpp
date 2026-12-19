int sInputLocks[10];

int InputLock_IsSet(int index) {
    return sInputLocks[index];
}

extern "C" void InputLock_Set(int index) {
    sInputLocks[index] = 1;
}

extern "C" void InputLock_Clear(int index) {
    sInputLocks[index] = 0;
}
