//cpp

#include "types.h"
#include "FatalSpin.h"

extern "C" int *gSavedRegisterValues;
/* The exception handler main installs (OS_SetUserExceptionHandler), so it
   has the OSExceptionHandler shape; OS_Terminate calls it too, as (0, NULL). Keep
   the context in gSavedRegisterValues, then stop for good in the fatal-error spin
   (SpinOnCrashScreen). arg is unused. */
extern "C" void GameExceptionHandler(u32 context, void *arg) {
    gSavedRegisterValues = (int *)context;
    FatalSpin::SpinOnCrashScreen();
}
