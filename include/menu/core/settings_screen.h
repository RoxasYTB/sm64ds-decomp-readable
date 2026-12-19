#ifndef OV007_SETTINGS_H
#define OV007_SETTINGS_H

#include "base_types.h"

#define SETTINGS_ROW_SOUND     0
#define SETTINGS_ROW_BACKLIGHT 1
#define SETTINGS_ROW_THIRD     2
#define SETTINGS_ROW_OK        3

#define MENU_NUM_FILES   3
#define MENU_NUM_COURSES 15

typedef struct Ov007BootArgs {
    int bootFlags;

    int status;

    u8 soundModeItem;

    u8 backlightOn;
    char pad_0a;
    u8 fileUsed[MENU_NUM_FILES];

    u8 highestUnlockedPlusOne[MENU_NUM_FILES];
    u8 otherStars[MENU_NUM_FILES][MENU_NUM_COURSES];
    u8 coinRecords[MENU_NUM_FILES][MENU_NUM_COURSES];
    u8 firstStar[MENU_NUM_FILES][MENU_NUM_COURSES];
    u8 level1dStars[MENU_NUM_FILES];
    char pad_9b;

    void *messages;
#ifdef __cplusplus
    void DrawSoundAndBacklightText();
#endif
} Ov007BootArgs;

typedef char
    Ov007BootArgs_messages_must_be_at_0x9c[(int)&((Ov007BootArgs *)0)->messages == 0x9c ? 1 : -1];

typedef char Ov007BootArgs_size_must_be_0xa0[sizeof(Ov007BootArgs) == 0xa0 ? 1 : -1];

typedef struct Ov007Settings {
    Ov007BootArgs *bootArgs;

    s16 starCounts[MENU_NUM_FILES];
    char pad_0a[0x2d];

    u8 filesFailed;
    u8 minigamesFailed;

    u8 dialogKind;
    u8 language;
    char pad_3b;
} Ov007Settings;

typedef char Ov007Settings_size_must_be_0x3c[sizeof(Ov007Settings) == 0x3c ? 1 : -1];

struct Ov007MenuHooks {
    int alloc;
    int free;
    int query;
    int fileLoad;
    int fileRelease;
    int (*callback)(int id);
#ifdef __cplusplus
    int StartMenu(Ov007BootArgs *bootArgs);
#endif
};

#endif
