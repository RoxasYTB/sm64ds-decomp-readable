#ifndef NITRO_OS_OWNERINFO_H
#define NITRO_OS_OWNERINFO_H

/* The language the owner picked in the DS firmware settings, as
 * GetOwnerLanguage returns it. The game ships the five European ones: its
 * per-language files carry the suffixes _E, _F, _G, _I and _S. */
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

#endif
