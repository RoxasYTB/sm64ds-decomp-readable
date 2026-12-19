#ifndef NITRO_OS_PRINTF_H
#define NITRO_OS_PRINTF_H

#ifdef __cplusplus
extern "C" {
#endif

extern void (*OS_PutString)(const char *);

int OS_SPrintf(char *, const char *, ...);

#ifdef __cplusplus
}
#endif

#endif
