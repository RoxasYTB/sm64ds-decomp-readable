#ifndef MSL_STRING_H
#define MSL_STRING_H

#ifdef __cplusplus
extern "C" {
#endif

void *memcpy(void *, const void *, unsigned int);
void *memset(void *, int, unsigned int);
void *memchr(const void *, int, unsigned int);
int memcmp(const void *, const void *, unsigned int);

char *strcpy(char *, const char *);
unsigned int strlen(const char *);
char *strncpy(char *, const char *, unsigned int);
int strcmp(const char *, const char *);
char *strchr(const char *, int);

#ifdef __cplusplus
}
#endif

#endif
