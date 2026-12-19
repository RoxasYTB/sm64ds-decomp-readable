#ifndef DSMT_INPUT_LOCK_H
#define DSMT_INPUT_LOCK_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void InputLock_Clear(int index);
void InputLock_Set(int index);

#ifdef __cplusplus
}
#endif

int InputLock_IsSet(int index);

#endif
