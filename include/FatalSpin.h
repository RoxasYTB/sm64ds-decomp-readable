#ifndef FATALSPIN_H
#define FATALSPIN_H

/* Fatal-error spin. No object: the callers
   (OS exception handler, watchdog) invoke it with nothing in r0. */
struct FatalSpin {
    static void SpinOnCrashScreen();
};

#endif
