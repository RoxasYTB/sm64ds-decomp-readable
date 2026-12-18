#ifndef OV007_SETTINGS_H
#define OV007_SETTINGS_H

#include "types.h"

/* Reconstructed names and layout, not an original class identity. */

/* StartMenu's second argument: dScDSMT_c's byte-packed
 * download-play table (gDsmtBootArgs). dScDSMT_c fills it before the menu
 * starts (DSMT_UpdateBootArgs, one save slot at a time) and reads bootFlags
 * back when it ends. */
typedef struct Ov007BootArgs {
    /* 0x00: bit 0 picks the first figure, bits 1-2 and 3-4 the two stroke
     * stages (StartMenu); Menu_Shutdown's on the way out */
    int bootFlags;
    /* 0x04: dScDSMT_c::InitResources stores 1 here (when gSoftResetPending is
     * set), CleanupResources 2 */
    int status;
    /* 0x08: the sound-mode option, 0..2; DSMT_UpdateBootArgs maps
     * GetSoundMode 0/1/2 to 1/2/0, Settings_StepSoundMode steps it and
     * DrawSoundAndBacklightText shows its message */
    u8 soundModeItem;
    /* 0x09: the backlight setting (gBacklightEnabled); picks which of menu
     * items 0xc and 0xd is live */
    u8 backlightOn;
    char pad_0a;
    u8 fileUsed[3]; /* 0x0b: per save file, flags1 bit 0 */
    /* 0x0e: per save file, the highest unlocked character (of 0..2) + 1, 0
     * when none is; DSMT_UpdateBootArgs's name */
    u8 highestUnlockedPlusOne[3];
    /* 0x11: per save file and course, the displayed star count less star 0 */
    u8 otherStars[3][15];
    u8 coinRecords[3][15]; /* 0x3e: per save file and course */
    u8 firstStar[3][15];   /* 0x6b: per save file and course, star 0 collected */
    u8 level1dStars[3];    /* 0x98: the displayed star count of level 0x1d */
    char pad_9b;
    /* 0x9c: dScDSMT_c::InitResources copies gMessageBankBase here, the
     * message file Message.cpp reads */
    void *messages;
#ifdef __cplusplus
    void DrawSoundAndBacklightText();
#endif
} Ov007BootArgs;

typedef char
    Ov007BootArgs_messages_must_be_at_0x9c[(int)&((Ov007BootArgs *)0)->messages == 0x9c ? 1 : -1];
/* It lives at gDsmtBootArgs (gDsmtBootArgsFileUsed, gDsmtBootArgsHighestUnlockedPlusOne and gDsmtBootArgsLevel1dStars are its
 * fileUsed, highestUnlockedPlusOne and level1dStars). The next symbol past
 * it is 0xac bytes in, but nothing in ov007 reads past messages. */
typedef char Ov007BootArgs_size_must_be_0xa0[sizeof(Ov007BootArgs) == 0xa0 ? 1 : -1];

/* The 0x3c-byte record Work_CreateSystems allocates (Ov007Work's
 * settings). */
typedef struct Ov007Settings {
    Ov007BootArgs *bootArgs; /* 0x00: StartMenu's second argument */
    /* 0x04: per save file, its star total, -1 for an unused file
     * (FileSelect_CountStars) */
    s16 starCounts[3];
    char pad_0a[0x2d];
    /* 0x37 / 0x38: 1 when the owner's dispatcher (DSMT_MenuCallback)
     * failed to read the save files (command 0x14) / the minigame data
     * (0x15), as Title_Enter stores them */
    u8 filesFailed;
    u8 minigamesFailed;
    /* 0x39: MessageWindow_Open's kind, the window menu state 9 opens before
     * the choice goes through (Title_UpdateDialog); 0 = none */
    u8 dialogKind;
    u8 language; /* 0x3a: Work_CreateSystems seeds it from the owner-info language */
    char pad_3b;
} Ov007Settings;

typedef char Ov007Settings_size_must_be_0x3c[sizeof(Ov007Settings) == 0x3c ? 1 : -1];

/* StartMenu's first argument: the hooks dScDSMT_c hands the menu
 * (sDsmtMenuHooks). */
struct Ov007MenuHooks {
    int alloc;               /* 0x00: installed by MenuMem_SetAllocHook */
    int free;                /* 0x04: MenuMem_SetFreeHook */
    int query;               /* 0x08: MenuMem_SetMaxAllocSizeHook */
    int fileLoad;            /* 0x0c: FileCache_Init */
    int fileRelease;         /* 0x10: FileCache_Init */
    int (*callback)(int id); /* 0x14: becomes the work block's callback */
#ifdef __cplusplus
    int StartMenu(Ov007BootArgs *bootArgs);
#endif
};

#endif
