#ifndef OV007_SETTINGS_H
#define OV007_SETTINGS_H

#include "base_types.h"

#define SETTINGS_ROW_SOUND     0
#define SETTINGS_ROW_BACKLIGHT 1
#define SETTINGS_ROW_THIRD     2
#define SETTINGS_ROW_OK        3

#define MENU_NUM_FILES   3
#define MENU_NUM_COURSES 15

typedef struct MenuBootArgs {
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

    void* messages;
#ifdef __cplusplus
    void draw_sound_and_backlight_text();
#endif
} MenuBootArgs;

typedef char Ov007BootArgsMessagesMustBeAt0x9c[(int)&((MenuBootArgs*)0)->messages == 0x9c ? 1 : -1];

typedef char Ov007BootArgsSizeMustBe0xa0[sizeof(MenuBootArgs) == 0xa0 ? 1 : -1];

typedef struct MenuSettings {
    MenuBootArgs* boot_args;

    s16 star_counts[MENU_NUM_FILES];
    char pad_0a[0x2d];

    u8 files_failed;
    u8 minigames_failed;

    u8 dialog_kind;
    u8 language;
    char pad_3b;
} MenuSettings;

typedef char Ov007SettingsSizeMustBe0x3c[sizeof(MenuSettings) == 0x3c ? 1 : -1];

struct MenuMenuHooks {
    int alloc;
    int free;
    int query;
    int file_load;
    int file_release;
    int (*callback)(int id);
#ifdef __cplusplus
    int start_menu(MenuBootArgs* boot_args);
#endif
};

#endif
