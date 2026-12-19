#ifndef SYSTEM_BOOT_H
#define SYSTEM_BOOT_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern char s_startup_newlines[];

void put_startup_newlines(void);

#ifdef __cplusplus
}
#endif

#endif
