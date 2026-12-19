#ifndef NITRO_OS_OWNERINFO_H
#define NITRO_OS_OWNERINFO_H

typedef enum OSLanguage {
    OS_LANGUAGE_JAPANESE = 0,
    OS_LANGUAGE_ENGLISH = 1,
    OS_LANGUAGE_FRENCH = 2,
    OS_LANGUAGE_GERMAN = 3,
    OS_LANGUAGE_ITALIAN = 4,
    OS_LANGUAGE_SPANISH = 5,
    OS_LANGUAGE_CHINESE = 6,
    OS_LANGUAGE_HANGUL = 7,
    OS_LANGUAGE_CODE_MAX
} OSLanguage;

#ifdef __cplusplus
extern "C" {
#endif

void OS_GetOwnerInfo(unsigned char *dst);

#ifdef __cplusplus
}
#endif

#endif
