#include "base_types.h"
#include "boot/fatal_halt.h"

extern "C" int *gSavedRegisterValues;

extern "C" void GameExceptionHandler(u32 context, void *arg) {
    gSavedRegisterValues = (int *)context;
    FatalSpin::SpinOnCrashScreen();
}
