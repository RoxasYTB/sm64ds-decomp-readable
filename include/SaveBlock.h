/* The save block's record types: FileSaveData (one save file, the type the
 * ROM's mangled SaveData signatures name, `EP12FileSaveData`),
 * MinigameSaveData and SaveBlock (the live block they make up).
 * Offsets/widths are observed, not guessed.
 *
 * They live apart from SaveData.h so a TU can read the block without taking
 * the SaveData class: that class's named parameter declarations consume
 * compiler numbers, so including SaveData.h in a TU that did not already
 * include it renumbers that TU's `@NNN` locals. */
#ifndef SAVEBLOCK_H
#define SAVEBLOCK_H

#define FILE_SAVE_DATA_SIZE     0x44  /* sizeof(FileSaveData) */
#define MINIGAME_SAVE_DATA_SIZE 0x2e4 /* sizeof(MinigameSaveData) */
#define SAVE_SLOT_MINIGAMES     3     /* the cart slot after the three files */
#define NUM_SAVE_FILES          3
#define FILE_FLAGS1_SAVED       0x01  /* flags1 bit 0: SaveFile has written the file */
#define SAVE_NUM_MAIN_COURSES   0xf
#define SAVE_MAGIC_FILE         0x30303038 /* "8000" */
#define SAVE_MAGIC_MINIGAMES    0x30303035 /* "5000" */
#define SAVE_CHAR_YOSHI         3     /* mCharacter: a new file starts as Yoshi, who has no cap */
#define FILE_FLAGS2_YOSHI       0x08  /* flags2 bit 3: Yoshi unlocked from the start */
#define FILE_FLAGS2_GLOWING_RABBIT_0 0x100000 /* bits 20..27, one per glowing rabbit */
#define NUM_GLOWING_RABBITS     8
#define NUM_MINIGAME_RABBITS    28
#define SAVE_NUM_COURSES        0x1e  /* stars[] */
#define SAVE_STAR_BITS          8     /* per course byte */
#include "types.h"

/* fwd */
struct MinigameSaveData;

/* One save file: 0x44 bytes, the unit ReadFileData/SaveFile/EraseSaveFile
   move to and from cart slots 0..2. The live copy is the first 0x44 bytes of
   the save block, and the file-select scene (d_s_dsmt.cpp)
   keeps three of them while copying files. */
struct FileSaveData {
    /* 0x000 -- "8000" as four ASCII bytes, written by SetDefaultValues
       (0x30303038 little-endian). The file-format magic. */
    u32 magic8000;
    /* 0x004 -- per-character cap state. Bit 24+n is set when character n has
       lost their cap; PlayerLoseCap sets it, HasPlayerLostCap tests it. */
    u32 flags1;
    /* 0x008 -- character unlocks in the low bits (bit 0 Mario, 1 Luigi,
       2 Wario ...), FILE_FLAGS2_INTRO_DONE at bit 7 (enum FileSaveFlags2
       below), and the eight glowing rabbits at bits 20..27.
       WIDTH CORRECTED: this was declared `u8 unk_008`, but every access is
       32 bits wide -- IsCharacterUnlocked tests the whole word,
       SetCharacterIntro read-modify-writes it, and NumGlowingRabbitsFound
       loads it as an int. The u8 was the marker the generator emitted, not
       the width. */
    s32 flags2;
    /* 0x00c -- one bit per minigame rabbit caught, bit (rabbit << 2) | b.
       daMip_c tests it with IsRabbitCaught(mRabbitId, player->param1), where
       b < 0 asks for all four; CollectMinigameKey sets it and unlocks the minigame
       bit of the same index in MinigameSaveData. ReadFileData ANDs it with
       that unlock word when a file is loaded. */
    u32 minigameRabbits;
    /* 0x010 -- one bit per course whose cannon is open (OpenCannon). */
    u32 cannonFlags;
    /* 0x014 -- star bits, one byte per course (gCourseStarBits in the live
       block). */
    u8 stars[30];
    /* 0x032 -- coin records, one byte per main course (gCourseCoinRecords). */
    u8 coinRecords[15];
    u8 mCharacter; /* 0x041 -- current character */
    /* 0x042 -- the active player's controller mode: SetDefaultValues clears
       it, and InitControllerMode/SetControllerMode (d_s_stage_methods.cpp)
       keep it in step with the per-controller record. */
    u8 controllerMode;
};
typedef char FileSaveData_size_must_be_0x44[sizeof(FileSaveData) == 0x44 ? 1 : -1];

/* Named bits of FileSaveData::flags2. */
enum FileSaveFlags2 {
    /* The opening camera sweep has played for this file. The only writer is
       the intro Lakitu: daC_Jugem_c::StateIntroMain sets it when the sweep
       hands the camera back, and the Lakitu's variant 1 enters the intro
       while it is clear. Outside VS mode, normal play waits on it: dMeter_c
       and dMap_c draw the in-course HUD only once it is set, dScStage_c
       refuses pause and clears camera touch input before it, the message
       box ignores the advance button before it, and LevelObjects'
       IntroAllowed() tests it clear. At runtime, clearing it in a course
       hides the whole HUD and turns the bottom map to a north-up zoomed
       view with a star marker. */
    FILE_FLAGS2_INTRO_DONE = 0x80
};

/* The other flags2 bits daPly_c::StartEvent sets: the power-up and first-cap
   explanations are shown once per file. */
#define FILE_FLAGS2_WING_CAP_EVENT_DONE   0x400
#define FILE_FLAGS2_BALLOON_EVENT_DONE    0x800
#define FILE_FLAGS2_VANISH_EVENT_DONE     0x1000
#define FILE_FLAGS2_METAL_EVENT_DONE      0x2000
#define FILE_FLAGS2_FIRE_EVENT_DONE       0x4000
#define FILE_FLAGS2_FIRST_CAP_EVENT_DONE  0x10000000

/* More flags2 bits, named by their one writer. */
#define FILE_FLAGS2_CASTLE_1F_INTRO_DONE      0x200     /* daPly_c, first entry into the castle 1F */
#define FILE_FLAGS2_RED_COIN_BOMB_TALK_DONE   0x8000    /* daRedBombhei_c's first red-coin talk */
#define FILE_FLAGS2_KEY_DOOR_5_MESSAGE_SHOWN  0x10000   /* daDoor_c, the door of key 5 */
#define FILE_FLAGS2_LAKITU_TALK_DONE          0x20000   /* daC_Jugem_c::StateTalkInit; wakes daMip_c */
#define FILE_FLAGS2_BASEMENT_WATER_DRAINED    0x80000   /* daObjC0_Switch_c, the basement switch pillar */

/* FileSaveData::flags1 bits, named by their writer. */
#define FILE_FLAGS1_RABBIT_7_KEY_TAKEN        0x40         /* daObj_Mip_Key_c: the castle key of rabbit 7 */
#define FILE_FLAGS1_PLAYROOM_TOAD_TALK_DONE   0x40000000   /* daKinopio_c; daMip_c's rabbits wait for it */
#define FILE_FLAGS1_QUESTION_SWITCH_PRESSED   0x80000000   /* daObjHatenaSwitch_c; daObjC1Hikari_c reads it */

#ifdef __cplusplus
/* The minigame block: 0x2e4 bytes at block + 0x44, saved to cart slot 3. */
struct MinigameSaveData {
    u32 magic5000; /* 0x00 (block 0x44) -- "5000", written by SetDefaultValuesMg */
    /* 0x04 (block 0x48) -- unlocked minigames, one bit each in bits 0..0x1b
       (UnlockMinigame). Bit 31 is not a minigame: dScMiniGm_c's init
       (d_s_mini_gm.cpp) sets it once it has written the default records. */
    u32 unlocked;
    u32 seenLo; /* 0x08 (block 0x4c) -- menu "seen" bits for minigames 0..0x1b */
    u8 seenHi;  /* 0x0c (block 0x50) -- the same for minigames 0x1c.. */
    u8 pad_00d[0x2e4 - 0xd];
};
typedef char MinigameSaveData_size_must_be_0x2e4[sizeof(MinigameSaveData) == 0x2e4 ? 1 : -1];

/* The live save block: the current file, the minigame block and
   the active-file byte; ClearSaveBlock clears all 0x32c bytes. */
struct SaveBlock {
    FileSaveData file;   /* 0x000 */
    MinigameSaveData mg; /* 0x044 */
    u8 activeFile;       /* 0x328 */
};

/* The one save block. Every reader reaches its fields as members. */
extern SaveBlock gSaveBlock;

#endif

#endif
