#ifndef SAVEBLOCK_H
#define SAVEBLOCK_H

#define FILE_SAVE_DATA_SIZE     0x44
#define MINIGAME_SAVE_DATA_SIZE 0x2e4
#define SAVE_SLOT_MINIGAMES     3
#define NUM_SAVE_FILES          3
#define FILE_FLAGS1_SAVED       0x01
#define SAVE_NUM_MAIN_COURSES   0xf
#define SAVE_MAGIC_FILE         0x30303038
#define SAVE_MAGIC_MINIGAMES    0x30303035
#define SAVE_CHAR_YOSHI         3
#define FILE_FLAGS2_YOSHI       0x08
#define FILE_FLAGS2_GLOWING_RABBIT_0 0x100000
#define NUM_GLOWING_RABBITS     8
#define NUM_MINIGAME_RABBITS    28
#define SAVE_NUM_COURSES        0x1e
#define SAVE_STAR_BITS          8
#include "base_types.h"

struct MinigameSaveRecord;

struct SaveFileData {
    u32 magic8000;

    u32 flags1;

    s32 flags2;

    u32 minigame_rabbits;
    u32 cannon_flags;

    u8 stars[30];
    u8 coin_records[15];
    u8 m_character;

    u8 controller_mode;
};
typedef char FileSaveDataSizeMustBe0x44[sizeof(SaveFileData) == 0x44 ? 1 : -1];

enum SaveFileFlagsHigh {
    FILE_FLAGS2_INTRO_DONE = 0x80
};

#define FILE_FLAGS2_WING_CAP_EVENT_DONE   0x400
#define FILE_FLAGS2_BALLOON_EVENT_DONE    0x800
#define FILE_FLAGS2_VANISH_EVENT_DONE     0x1000
#define FILE_FLAGS2_METAL_EVENT_DONE      0x2000
#define FILE_FLAGS2_FIRE_EVENT_DONE       0x4000
#define FILE_FLAGS2_FIRST_CAP_EVENT_DONE  0x10000000

#define FILE_FLAGS2_CASTLE_1F_INTRO_DONE      0x200
#define FILE_FLAGS2_RED_COIN_BOMB_TALK_DONE   0x8000
#define FILE_FLAGS2_KEY_DOOR_5_MESSAGE_SHOWN  0x10000
#define FILE_FLAGS2_LAKITU_TALK_DONE          0x20000
#define FILE_FLAGS2_BASEMENT_WATER_DRAINED    0x80000

#define FILE_FLAGS1_RABBIT_7_KEY_TAKEN        0x40
#define FILE_FLAGS1_PLAYROOM_TOAD_TALK_DONE   0x40000000
#define FILE_FLAGS1_QUESTION_SWITCH_PRESSED   0x80000000

#ifdef __cplusplus
struct MinigameSaveRecord {
    u32 magic5000;

    u32 unlocked;
    u32 seen_lo;
    u8 seen_hi;
    u8 pad_00d[0x2e4 - 0xd];
};
typedef char MinigameSaveDataSizeMustBe0x2e4[sizeof(MinigameSaveRecord) == 0x2e4 ? 1 : -1];

struct SaveSection {
    SaveFileData file;
    MinigameSaveRecord mg;
    u8 active_file;
};

extern SaveSection g_save_block;

#endif

#endif
