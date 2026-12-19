#ifndef DSMT_INPUT_LOCK_H
#define DSMT_INPUT_LOCK_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void input_lock_clear(int index);
void input_lock_set(int index);

#ifdef __cplusplus
}
#endif

int input_lock_is_set(int index);

#endif
