#include "types.h"
#include "FatalSpin.h"

extern "C" int *gSavedRegisterValues;

extern "C" void GameExceptionHandler(u32 context, void *arg) {
    gSavedRegisterValues = (int *)context;
    FatalSpin::SpinOnCrashScreen();
}
