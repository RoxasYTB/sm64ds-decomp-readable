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
    int boot_flags;

    int status;

    u8 sound_mode_item;

    u8 backlight_on;
    char pad_0a;
    u8 file_used[MENU_NUM_FILES];

    u8 highest_unlocked_plus_one[MENU_NUM_FILES];
    u8 other_stars[MENU_NUM_FILES][MENU_NUM_COURSES];
    u8 coin_records[MENU_NUM_FILES][MENU_NUM_COURSES];
    u8 first_star[MENU_NUM_FILES][MENU_NUM_COURSES];
    u8 level1_d_stars[MENU_NUM_FILES];
    char pad_9b;

    void *messages;
#ifdef __cplusplus
    void draw_sound_and_backlight_text();
#endif
} Ov007BootArgs;

typedef char
    Ov007BootArgsMessagesMustBeAt0x9c[(int)&((Ov007BootArgs *)0)->messages == 0x9c ? 1 : -1];

typedef char Ov007BootArgsSizeMustBe0xa0[sizeof(Ov007BootArgs) == 0xa0 ? 1 : -1];

typedef struct Ov007Settings {
    Ov007BootArgs *boot_args;

    s16 star_counts[MENU_NUM_FILES];
    char pad_0a[0x2d];

    u8 files_failed;
    u8 minigames_failed;

    u8 dialog_kind;
    u8 language;
    char pad_3b;
} Ov007Settings;

typedef char Ov007SettingsSizeMustBe0x3c[sizeof(Ov007Settings) == 0x3c ? 1 : -1];

struct Ov007MenuHooks {
    int alloc;
    int free;
    int query;
    int file_load;
    int file_release;
    int (*callback)(int id);
#ifdef __cplusplus
    int start_menu(Ov007BootArgs *boot_args);
#endif
};

#endif
