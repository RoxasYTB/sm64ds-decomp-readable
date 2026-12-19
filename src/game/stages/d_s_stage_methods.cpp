//cpp
/* dScStage_c -- the playable level scene, arm9.
 *
 * In ROM order: the destructor pair; the VE_
 * (VS exit), LC_ (level clear) and PS_ (pause screen) groups; the stage's
 * free-function layer (level loading and the player/minigame start paths,
 * the per-level tables and their setters, minimap areas, the Event bit
 * accessors, star/cannon queries, the wipe-fader helpers); the class's
 * rendering, resource and input members (graph callbacks, RenderModel*,
 * LoadModel/LoadFog/LoadSkybox, Render, Behavior, CheckInput,
 * CleanupResources, InitResources, LoadGraphics2D); the level-overlay loaders;
 * and the factory dScStage_c_classInit last, the way every scene TU ends.
 * UpdateMessage sits with the message code and is not part of
 * this range. The free functions are C++ linkage; symbols.txt records
 * the Itanium names.
 *
 * _ZTS10dScStage_c. _ZTI10dScStage_c, base word
 * _ZTI8dScene_c. _ZTV10dScStage_c. The out-of-line destructor is
 * the key function. Under `#pragma defer_codegen off` it emits D1,
 * D0, then a base-object D2 the cartridge does
 * not carry; the factory's inlined `new` adds dScene_c's and dBase_c's D2,
 * which the cartridge does not carry either (manifest compiler_only_output).
 */

// leftovers:
// - RenderNumber keeps a local extern spelled over the member's mask-emitting
//   parameter conversions. InitResources calls LoadGraphics2D with the comparison
//   itself as the bool, which is what the ROM passes.
// - LoadTextureTransformers spells `new` as an explicit operator new call
//   plus a null-guarded constructor call, a form from before the allocator
//   was named _Znwm, when a new-expression could not link; the fader array passes dFdWipe_c's constructor and destructor by address.
// - CheckCameraInput keeps `#pragma opt_strength_reduction off`; PS_Update keeps
//   `#pragma opt_common_subs off` (switched back on after it), the
//   stale-tmpv levers in PS_Update's case 0xa and the `aa` staging in its
//   case-1 star scroll. The data_ov001_ and data_ov002_ handles keep
//   linker names.
/* Runtime asset handles resolved through the overlay 0 file table. */
enum dScStage_c_AssetId { ASSET_D_2D_UPR_COURSE_CLEAR_MESSAGE_NCL_BIN = 0x025a };

#include "KuppaScript.h"
#include "GameMode.h"
#include "ProfileId.h"
#include "nitro/os/ownerInfo.h"
#include "Sublevel.h"
#include "types.h"
#include "nitro/gx/gx_bgcnt.h"
#include "private/controller_input.h"
#include "LinkSettings.h"
#include "dFdBrightness_c.h"
#include "dFdColor_c.h"
#include "dScStage_c.h"
#include "LVL_Overlay.h"
#include "Timer.h"
#include "decl_common.h"
#include "Sound.h"
#include "PlayerInput.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "daPly_c.h"
#include "nitro/gx/g2.h"
#include "nitro/hw/registers.h"
#include "nitro/hw/mmap_global.h"
#include "dScene_c.h"
#include "Event.h"
#include "dExtSimpleModel_c.h"
#include "dCamera_c.h"
#include "dPa_c.h"
#include "Fog.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "dFdWipe_c.h"
#include "SaveData.h"
#include "nitro/gx/g3x.h"
#include "dExtAnmTexSRT_c.h"
#include "dExtFrameCtrl_c.h"
#include "dExtShadowModel_c.h"
#include "dCc_c.h"
#include "OAM.h"
#include "Message.h"
#include "Memory.h"
#include "Heap.h"
#include "nitro/gx/gx.h"
#include "nitro/gx/gx_load.h"
#include "GX.h"
#include "cstd.h"
#include "daMugenBGM_c.h"
#include "Matrix2x2.h"
#include "math/CalcLib.h"
#include "dGraph_c.h"
#include "dClipper.h"
#include "LevelRng.h"
#include "nitro/fx/fx_cp.h"
#include "msl/string.h"
#include "nitro/mi/memory.h"
#include "sound_data.h"
#include "meter_ids.h"
#include "nitro/pad/pad_keys.h"
#include "Link.h"
#include "ArchiveIds.h"

/* The sound groups of the VS courses (gCurrentStarId 2). */
#define STAGE_SOUND_GROUP_VS_MAIN      0x2B
#define STAGE_SOUND_GROUP_VS_CROSS     0x2C
#define STAGE_SOUND_GROUP_VS_ISLAND    0x2D
#define STAGE_SOUND_GROUP_PEACH_SLIDER 0x2E

/* sPauseState / sNextPauseState: the page of the pause screen PS_Update runs.
 * Each page has an _INIT state that draws it and goes on to its input state. */
#define PAUSE_STATE_CASTLE_INIT    0x00 /* the castle page: a course's stars, with arrows */
#define PAUSE_STATE_CASTLE         0x01 /* continue, controls, options, quit */
#define PAUSE_STATE_COURSE_INIT    0x02 /* the page inside a course */
#define PAUSE_STATE_COURSE         0x03 /* continue, controls, options, exit course */
#define PAUSE_STATE_VS_INIT        0x04 /* the VS page */
#define PAUSE_STATE_VS             0x05 /* continue, exit course, quit */
#define PAUSE_STATE_VS_QUIT        0x06 /* fades back to the main menu */
#define PAUSE_STATE_CONTROLS_INIT  0x07 /* the controller-mode page (opened by SELECT too) */
#define PAUSE_STATE_CONTROLS       0x08
#define PAUSE_STATE_OPTIONS_INIT   0x09 /* the sound and backlight page */
#define PAUSE_STATE_OPTIONS        0x0a
#define PAUSE_STATE_NO_MENU        0x0b /* the player cannot pause: only unpausing */
#define PAUSE_STATE_QUIT_INIT      0x0c /* quit: continue, save and quit, quit without saving */
#define PAUSE_STATE_QUIT           0x0d
#define PAUSE_STATE_SAVE_INIT      0x0e /* "saving..." */
#define PAUSE_STATE_SAVING         0x0f /* saves, then unpauses or fades to the main menu */
#define PAUSE_STATE_DONT_SAVE_INIT 0x10 /* "quit without saving?" */
#define PAUSE_STATE_DONT_SAVE      0x11 /* quit / back */
#define PAUSE_STATE_DONT_SAVE_DONE 0x12 /* fades to the main menu or unpauses */
#define PAUSE_STATE_EXIT_COURSE    0x13 /* back to the castle (or the VS course select) */

/* gGamePaused. */
#define GAME_PAUSE_NONE    0
#define GAME_PAUSE_OPEN    1
#define GAME_PAUSE_CLOSING 2 /* Behavior calls PS_Cleanup once sMenuWaitTimer runs out */

/* gLevelClearStep: the level clear screen LC_Update runs. */
#define LC_STEP_INIT        0 /* the text and the three buttons */
#define LC_STEP_COUNT_COINS 1 /* counts the course's coins up, a life every 50 */
#define LC_STEP_MENU_INIT   2 /* shows the buttons */
#define LC_STEP_MENU        3 /* save and continue, save and quit, continue without saving */
#define LC_STEP_SAVE_INIT   4 /* "saving..." */
#define LC_STEP_SAVING      5
#define LC_STEP_CLOSE       6 /* back to play, or the fade to the main menu */
/* LC_Update's waits: after the last coin, then before the buttons. */
#define LC_COINS_DONE_WAIT_FRAMES 30
#define LC_MENU_WAIT_FRAMES       60

/* sVsExitScreenStep: the VS exit screen VE_Update runs. */
#define VS_EXIT_STEP_MENU 0 /* retry / quit */
#define VS_EXIT_STEP_FADE 1 /* starts the fade to the entry or the main menu */
#define VS_EXIT_STEP_DONE 2

/* The buttons of each menu, as sSelectedMenuButton numbers them (top to bottom;
   the OK/Back row comes after the last one). */
#define LC_BUTTON_SAVE_CONTINUE     0
#define LC_BUTTON_SAVE_QUIT         1
#define LC_BUTTON_NO_SAVE           2 /* continue without saving */
#define PAUSE_BUTTON_CONTINUE       0
#define PAUSE_BUTTON_CONTROLS       1
#define PAUSE_BUTTON_OPTIONS        2
#define PAUSE_BUTTON_QUIT           3 /* the castle page */
#define PAUSE_BUTTON_EXIT_COURSE    3 /* the course page */
#define VS_PAUSE_BUTTON_CONTINUE    0
#define VS_PAUSE_BUTTON_EXIT_COURSE 1
#define VS_PAUSE_BUTTON_QUIT        2
#define QUIT_BUTTON_CONTINUE        0
#define QUIT_BUTTON_SAVE            1 /* save and quit */
#define QUIT_BUTTON_DONT_SAVE       2
#define DONT_SAVE_BUTTON_QUIT       0
#define DONT_SAVE_BUTTON_BACK       1
#define CONTROLS_ROW_OK_BACK        3 /* rows 0-2 are the CONTROLLER_MODE_* */
#define OPTIONS_ROW_SOUND           0
#define OPTIONS_ROW_BACKLIGHT       1
#define OPTIONS_ROW_OK_BACK         2

/* The menu buttons are painted on BG1 by rewriting the palette bits (12-15) of
   their screen entries and keeping the tile number. */
#define CONTROLS_PLTT_SHIFT         0x4000 /* the controller-mode page's rows use palettes 5 and 6 */
#define OPTIONS_PLTT_ROW_NORMAL     0x3000
#define OPTIONS_PLTT_ROW_HIGHLIGHT  0x4000
#define OPTIONS_PLTT_BOX_NORMAL     0x5000 /* the sound box and the backlight buttons */
#define OPTIONS_PLTT_BOX_HIGHLIGHT  0x6000
#define OPTIONS_SOUND_BOX_TILE_OFFSET 0xae

/* The pause screen's castle page shows one main course at a time; past the
   fifteen comes the page with the castle's star total. */
#define PAUSE_PAGE_TOTAL            0xf
#define PAUSE_NUM_PAGES             0x10
#define NUM_STARS_PER_COURSE        7
#define COINS_PER_LIFE              50
#define CIRCLE_WIPE_FRAMES          30
#define ZOOM_BUTTON_ACTIVE_FRAMES   16
#define MUSIC_QUIT_FADE_FRAMES      10 /* StopLoadedMusic_Layer1: the fade to the main menu */

/* PS_Init and the pause's close ignore the pause buttons this long. */
#define PAUSE_INPUT_LOCKOUT_FRAMES 0xf

/* gCameraPressState[player]: what the player's touch is holding. */
#define CAMERA_TOUCH_NONE   0
#define CAMERA_TOUCH_ARROWS 1 /* a touch-screen camera button (L or R) */
#define CAMERA_TOUCH_ZOOM   2 /* the zoom button */

/* The menu buttons on the touch screen: full-width rows MENU_BUTTON_PITCH
 * pixels apart, each from its page's top row; BG_TILE_OFFSET is the first tile
 * of the 32-tile screen-map row under pixel row y. */
#define MENU_BUTTON_X        8
#define MENU_BUTTON_WIDTH    240
#define MENU_BUTTON_HEIGHT   32
#define MENU_BUTTON_PITCH    40
#define MENU_TOP_CASTLE_PAGE 32 /* four buttons: castle pause page, controller modes */
#define MENU_TOP_COURSE_PAGE 24 /* four buttons: course pause page */
#define MENU_TOP_3_BUTTONS   40 /* level clear, VS pause, quit */
#define MENU_ROW_Y(top, n)     ((top) + (n) * MENU_BUTTON_PITCH)
#define BG_TILE_OFFSET(y)      ((y) / 8 * 32)
#define MENU_ROW_TILES(top, n) BG_TILE_OFFSET(MENU_ROW_Y(top, n))
#define VS_EXIT_RETRY_Y      56
#define VS_EXIT_QUIT_Y       104
#define MENU_OK_BACK_Y       152 /* the OK/Back row, the don't-save buttons */
#define MENU_BACK_BUTTON_X   216
#define DONT_SAVE_QUIT_X     0x28
#define DONT_SAVE_BACK_X     0x88
#define DONT_SAVE_BUTTON_WIDTH 0x50

/* Screen geometry, in pixels: the DS screens are 256x192. */
#define STAGE_SCREEN_CENTER_X 128
#define SCREEN_MAX_X          255
#define SCREEN_MAX_Y          191

/* The two touch-screen bouncing arrows (or three, with the touch camera). */
#define BOUNCING_ARROW_Y_UP         0xae
#define BOUNCING_ARROW_Y_DOWN       0xb0
#define BOUNCING_ARROW_TOGGLE_SLOW  0x10 /* gGlobalTimer bit that flips the arrow height at one frame per step */
#define BOUNCING_ARROW_TOGGLE_FAST  8    /* the same when gFrameStep is not 1 */
#define BOUNCING_ARROW_X_LEFT       64
#define BOUNCING_ARROW_X_RIGHT      192
#define BOUNCING_ARROW_X_EDGE_LEFT  12
#define BOUNCING_ARROW_X_EDGE_RIGHT 244


/* The level clear screen's text and message palette. */
#define LC_PALETTE_CYCLE_FRAMES            12 /* three palettes of the message file, four frames each */
#define LC_PALETTE_STEP_SHIFT              2
#define LC_MESSAGE_PLTT_OFFSET             0x1c0 /* OBJ palette byte offset the message colours go to */
#define LC_MESSAGE_PLTT_SIZE               0x10
#define LC_CONGRATULATIONS_Y               56
#define LC_HIGH_SCORE_BELOW_CONGRATS_Y     112
#define LC_HIGH_SCORE_Y                    128
#define LC_COIN_COUNTER_Y                  128
#define LC_COIN_COUNTER_Y_BELOW_CONGRATS   112
#define LC_NEW_RECORD_SHIFT_Y              16 /* the coin counter moves down under the high score text */
#define LC_COIN_ICON_X                     104
#define LC_COIN_TIMES_X                    120
#define LC_COIN_TIMES_DY                   8
#define LC_COIN_NUMBER_X                   128
#define LC_NUM_BUTTONS                     3
#define VS_EXIT_NUM_BUTTONS                2
#define PAUSE_NUM_BUTTONS                  4
#define VS_PAUSE_NUM_BUTTONS               3
#define CONTROLS_NUM_MODE_ROWS             3
#define QUIT_NUM_BUTTONS                   3
#define OPTIONS_NUM_ROWS                   2

/* The page arrows of the castle page (sPressedPauseArrow while one is held)... */
#define PAUSE_ARROW_PREV_PAGE        1
#define PAUSE_ARROW_NEXT_PAGE        2
/* ...and of the sound arrows on the options page, which number them the other way. */
#define OPTIONS_ARROW_RIGHT          1
#define OPTIONS_ARROW_LEFT           2
#define PAUSE_ARROW_PRESS_FRAMES     3
#define PAUSE_PAGE_UNDERFLOW         0xFF /* the u8 page counter stepped back from 0 */
#define PAUSE_ARROW_ZONE_WIDTH       56   /* the page arrows' touch zones: top corners of the screen */
#define PAUSE_ARROW_ZONE_HEIGHT      32
#define PAUSE_ARROW_RIGHT_ZONE_X     200
#define PAUSE_ARROW_LEFT_X           20
#define PAUSE_ARROW_LEFT_X_PRESSED   18
#define PAUSE_ARROW_RIGHT_X          236
#define PAUSE_ARROW_RIGHT_X_PRESSED  238
#define PAUSE_ARROW_Y                96
#define PAUSE_ARROW_SUB_Y            16
#define STAR_ROW_X                   80
#define STAR_ROW_Y                   96
#define STAR_ROW_STEP                16
#define RENDER_NUMBER_MAX_DIGITS     3
#define RENDER_NUMBER_DIGIT_WIDTH    9

/* The controller-mode page (BG2CNT's screen base is the mode row's map, from 13) and
 * its touch rows: three rows MENU_BUTTON_PITCH apart. */
#define CONTROLS_BG2_MAP_BASE        0xd
#define CONTROLS_BG2CNT_KEEP_MASK    0x43
#define CONTROLS_BG2CNT_CHAR_BASE    0x10
#define CONTROLS_ROW_Y(n)            (30 + (n) * MENU_BUTTON_PITCH)
#define CONTROLS_ROW_BUTTON_Y(n)     (32 + (n) * MENU_BUTTON_PITCH)
#define CONTROLS_ROW_HIT_HEIGHT      36
#define CONTROLS_LAST_BUTTON(mode)   ((mode) + 1) /* sLastSmallButton: 0 is none */
/* The OK button's x and width on the controller-mode and options pages, by language. */
#define CONTROLS_OK_X                0x4c
#define CONTROLS_OK_WIDTH            0x54
#define CONTROLS_OK_X_ES             0x44
#define CONTROLS_OK_WIDTH_ES         0x64
#define CONTROLS_OK_X_DE             0x3c
#define CONTROLS_OK_WIDTH_DE         0x74
#define OPTIONS_OK_X                 0x50
#define OPTIONS_OK_WIDTH             0x50
#define OPTIONS_OK_X_ES              0x40
#define OPTIONS_OK_WIDTH_ES          0x70
#define OPTIONS_OK_X_DE              0x48
#define OPTIONS_OK_WIDTH_DE          0x60
/* sLastSmallButton on the options page. */
#define OPTIONS_LAST_SOUND_LEFT      1
#define OPTIONS_LAST_SOUND_RIGHT     2
#define OPTIONS_LAST_BACKLIGHT_ON    3
#define OPTIONS_LAST_BACKLIGHT_OFF   4
#define OPTIONS_LAST_BACKLIGHT_FLIP  5
#define OPTIONS_SOUND_BOX_FLASH_FRAMES 8

/* VS banners. */
#define VS_NEW_STAR_BLINK_PERIOD     60
#define VS_NEW_STAR_BLINK_OFF_FRAMES 10
#define VS_BANNER_Y                  48 /* "new star appeared" and "get the star" */
#define VS_COUNTDOWN_Y               80 /* the red numbers and "go" */

/* Tables and counts. */
#define NUM_LEVEL_RETURN_ENTRIES       8
#define NUM_DEATH_TABLE_LEVEL_PARTS    3
#define DEATH_TABLE_WORDS              16
#define DEATH_TABLE_BIT_MASK           0x1f /* 32 actor ids per word */
#define MAX_SPIKE_BOMBS                8
#define NUM_MAP_CAP_ICONS              9
#define MAX_STAR_MARKERS               12
#define NUM_STAGE_COMMON_MODEL_FILES   12
#define NUM_STAGE_WIPES                7
#define NUM_ACTOR_BANK_OVERLAYS        7
#define NUM_VS_STAR_SPAWN_ORDERS       6
#define NUM_PAD_BUTTON_BITS            16
#define STAGE_SOUND_ENTRIES_PER_LEVEL  3 /* sStageSoundGroups, sStageSoundBanks, sStageMusicIds: one entry per star group */
#define STAGE_SOUND_BANK_DEFAULT       0x36
#define STAR_ID_VS_SOUND_GROUP         2 /* VS stage sound groups apply to this star id */
#define STAGE_BG0_PRIORITY             2
#define STAGE_BG2_PRIORITY             2
#define STAGE_START_FRAME_STEP         2
#define BG_SCREEN_MAP_SIZE             0x800 /* one 256x256 text screen map, in bytes */
#define BG_SCREEN_MAP_OFFSET(n)        ((n) * BG_SCREEN_MAP_SIZE) /* the n-th map of a screen-map file */
#define BG_SCREEN_ROW_BYTES            0x40  /* one row of 32 tile entries */
#define BG1_MAP_SELECT                 BG_SCREEN_MAP_OFFSET(1) /* maps of the pause screens' BG1 file area */
#define BG1_MAP_SAVE                   BG_SCREEN_MAP_OFFSET(2)
#define BG1_MAP_PLAY_MODE              BG_SCREEN_MAP_OFFSET(3)
#define BG1_MAP_OPTION                 BG_SCREEN_MAP_OFFSET(4)
#define BG1_MAP_GAMEOVER_NO_SAVE       BG_SCREEN_MAP_OFFSET(5)
#define BG2_MAP_TOUCH_AREA_MODEC       BG_SCREEN_MAP_OFFSET(2)
#define BG2_MAP_PAGE_OR_TOUCH_TO_SELECT BG_SCREEN_MAP_OFFSET(3)
#define BG2_MAP_TOUCH_TO_SELECT_CASTLE BG_SCREEN_MAP_OFFSET(5)
#define BG_SCR_ROW_1                   BG_SCR_WIDTH_TILES /* offsets, in entries, of the rows below a button's top row */
#define BG_SCR_ROW_2                   (BG_SCR_WIDTH_TILES * 2)
#define BG_SCR_ROW_3                   (BG_SCR_WIDTH_TILES * 3)
#define MENU_BACKGROUND_DIM            7 /* brightness taken off the screens behind a menu */
#define PAUSE_LABEL_Y                  96
#define NUM_OK_BACK_BUTTONS            2
#define SAVE_MENU_NUM_BUTTONS          2
#define SAVE_MENU_BUTTON_TILES         10
#define OPTIONS_SOUND_BOX_TILES        15
#define OPTIONS_ROW_TILES              10
#define OPTIONS_NUM_BACKLIGHT_BUTTONS  2
#define OPTIONS_BACKLIGHT_BUTTON_TILES 7
#define OPTIONS_BACKLIGHT_BUTTON_WIDTH 0x38
#define OPTIONS_BACKLIGHT_FLIP_WIDTH   0x48
#define RAINBOW_MARIO_RETURN_ENTRANCE  0xa
#define CASTLE_FALLBACK_ENTRANCE       0xd
#define STAGE_SOUND_GROUP_BOB_STARS_1_4 4
#define STAGE_SOUND_GROUP_BOB_STAR_2    5
#define CLEAR_SCREEN_FILL_TILE         0x10d0
#define PLAYER_TRG_SEQS_DEFAULT        2
#define PLAYER_TRG_SEQS_VS             5
#define PLAYER_SEQS_VS                 3
#define STAR_CAMERA_SETTINGS_ALL_DEFAULT 0x44444444 /* nibble 4 for every setting */
#define STAR_CAMERA_SETTING_BITS       4
#define STAR_CAMERA_SETTING_MASK       0xf
#define WATER_HEIGHT_NONE              0x80000000 /* below any level */
#define GX_ALL_DISPLAY_LAYERS          0x1f
#define SAVE_FLAG2_CASTLE_MUSIC        0x200 /* gSaveBlock.file.flags2 bit tested before the 1F music starts */
#define TERESA_HOUSE_MAIN_ENTRANCE     4
#define PLAYROOM_REC_ROOM_ENTRANCE     4
#define CANNON_WIPE_START_INTERP       0xc00
#define MINIMAP_ID_UNSET_RAW           0xf /* the loader's "none", read as -1 */
#define LEVEL_INFO_SKYBOX_WORD         6
#define LEVEL_INFO_SKYBOX_SHIFT        4
#define LEVEL_INFO_SKYBOX_MASK         0x1f
#define SKYBOX_POLYGON_ID              2

/* BMD material flags. */
#define BMD_MATERIAL_POLYGON_ID_MASK    0x1f0000
#define BMD_MATERIAL_FLAG_HIDDEN        0x80000000
#define BMD_MATERIAL_ALPHA_FOG_MASK     0x3f000000
#define BMD_MATERIAL_ALPHA_FOG_DEFAULT  0x13000000

/* Fog ramps (G3X_SetFogTable takes 32 densities). */
#define FOG_NUM_DENSITIES                32
#define FOG_DENSITY_MAX                  0x7f
#define FOG_COLOR_ALPHA                  31
#define FOG_DEFAULT_SHIFT                6
#define FOG_DEFAULT_UNDERWATER_DENSITY   0x28
#define FOG_NORMAL_DENSITY_STEP          4
#define FOG_UNDERWATER_DENSITY_STEP      2

/* Touch-screen controls. */
#define TOUCH_DELAY_FRAMES           5
#define TOUCH_STICK_RADIUS           0x24 /* the stick's travel, in pixels */
#define TOUCH_STICK_RADIUS_DUAL_HAND 0x30
#define TOUCH_STICK_DEAD_ZONE        4

/* VS message ids (Message::OpenMessageVS, DisplayVsExitText). */
#define MSG_VS_CONNECTION_ERROR 0x13
#define MSG_VS_EXIT             0x1f

/* "Saving..." stays up this long; the file is written on the first frame and
 * "saved" shows at the half. */
#define SAVE_STATUS_FRAMES 120

#define VS_COUNTDOWN_START         3  /* 3, 2, 1, go */
#define VS_COUNTDOWN_STEP_FRAMES   40
#define VS_NEW_STAR_BANNER_FRAMES  180

#define NUM_PLAYERS_MAX    4
#define START_NUM_LIVES    4
#define PLAYER_HEALTH_FULL 0x880 /* eight wedges */
#define MAX_NUM_LIVES      0x64
#define MAX_NUM_RED_COINS  0x63
#define MAX_NUM_COINS      255

/* The archive files this unit loads, named after their ROM file names. An id
 * is the archive (ar0 0x8000, en1 0x8400, c2d 0x9800, ar1 0x9c00, then one archive per
 * language from 0xa000: English, French, German, Italian, Spanish) plus the
 * file index inside it. */
enum StageFileId {
    FILE_D_2D_FRAMEWORK_GAMEOVER_NSC_BIN = 0x9801,
    FILE_D_2D_FRAMEWORK_NO_SAVE_NSC_BIN = 0x9802,
    FILE_D_2D_FRAMEWORK_SAVE_NSC_BIN = 0x9803,
    FILE_D_2D_FRAMEWORK_SELECT_NSC_BIN = 0x9804,
    FILE_D_2D_TOUCH_AREA_MODEAB_NSC_BIN = 0x9805,
    FILE_D_2D_TOUCH_AREA_MODEC_NSC_BIN = 0x9806,
    FILE_D_2D_TOUCH_SELECT_4BIT_NCL_BIN = 0x9807,
    FILE_D_2D_UPR_PLAY_MODEA_SELECT_NSC_BIN = 0x9808,
    FILE_D_2D_UPR_PLAY_MODEB_SELECT_NSC_BIN = 0x9809,
    FILE_D_2D_UPR_PLAY_MODEC_SELECT_NSC_BIN = 0x980a,
    FILE_D_2D_UPR_PLAY_MODE_SELECT_NCL_BIN = 0x980b,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_E_NSC_BIN = 0xa001,
    FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_E_NSC_BIN = 0xa009,
    FILE_D_2D_FRAMEWORK_OPTION_E_NSC_BIN = 0xa00b,
    FILE_D_2D_TOUCH_SELECT_4BIT_E_NCG_BIN = 0xa00d,
    FILE_D_2D_UPR_PLAY_MODE_SELECT_E_NCG_BIN = 0xa00f,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_F_NSC_BIN = 0xa401,
    FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_F_NSC_BIN = 0xa409,
    FILE_D_2D_FRAMEWORK_OPTION_F_NSC_BIN = 0xa40b,
    FILE_D_2D_TOUCH_SELECT_4BIT_F_NCG_BIN = 0xa40d,
    FILE_D_2D_UPR_PLAY_MODE_SELECT_F_NCG_BIN = 0xa40f,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_G_NSC_BIN = 0xa801,
    FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_G_NSC_BIN = 0xa809,
    FILE_D_2D_FRAMEWORK_OPTION_G_NSC_BIN = 0xa80b,
    FILE_D_2D_TOUCH_SELECT_4BIT_G_NCG_BIN = 0xa80d,
    FILE_D_2D_UPR_PLAY_MODE_SELECT_G_NCG_BIN = 0xa80f,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_I_NSC_BIN = 0xac01,
    FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_I_NSC_BIN = 0xac09,
    FILE_D_2D_FRAMEWORK_OPTION_I_NSC_BIN = 0xac0b,
    FILE_D_2D_TOUCH_SELECT_4BIT_I_NCG_BIN = 0xac0d,
    FILE_D_2D_UPR_PLAY_MODE_SELECT_I_NCG_BIN = 0xac0f,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_S_NSC_BIN = 0xb001,
    FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_S_NSC_BIN = 0xb009,
    FILE_D_2D_FRAMEWORK_OPTION_S_NSC_BIN = 0xb00b,
    FILE_D_2D_TOUCH_SELECT_4BIT_S_NCG_BIN = 0xb00d,
    FILE_D_2D_UPR_PLAY_MODE_SELECT_S_NCG_BIN = 0xb00f,
};

struct OamAttr;

/* Definition order is the static-init order. The callback's implicit
   constructor stores the base vptr, then this vtable, and leaves the matrix
   and affine words zero. dClipper's virtual destructor is what makes mwcc
   register it; the callback has none. */
dScStage_c::graphCallback_c sStageGraphCallback;
dClipper gClipper;

extern "C" int IsButtonInputValid(void);
extern "C" int SublevelToLevel(int lv);
extern "C" int GetOwnerLanguage(void);
extern "C" void GiveLives(int n);
extern "C" void Deallocate(void *ptr);
int CanLocalPlayerPause(void);
void SetControllerMode(unsigned char m);
int IsStarCollected(int lv, int star);
extern "C" {
void SetBg2Offset(int x, int y);
void SetBg3Offset(int x, int y);
void SetBg1Offset(int x, int y);
void SetSubBg0Offset(int x, int y);
void SetSubBg1Offset(int x, int y);
void *LoadFile(int handle);
unsigned int LoadCompressedFileAt(int id, void *dst);
int GetSoundMode(void);
void SetSoundMode(int m);
void TurnBacklightOn(void);
void TurnBacklightOff(void);

extern int gFrameStep;
extern u8 gBacklightEnabled;
extern u8 gOptionsHiddenSetting;
extern s16 gPlayerHealth[];
/* The actor update mask for the next frame. While it is non-zero, only actors
   whose mFlags share a bit with it run their behaviour (dActor_c::
   BeforeBehavior tests gActorUpdateMask, which Behavior copies from this word
   at the top of every frame; writers that need it at once copy it themselves).
   Cutscenes set their own bit, and pausing is refused while any bit is set.
   ACTOR_UPDATE_MASK_STAGE_ENDING (dActor_c.h) is set with the fade out of
   every exit: VE_Init, LC_Update's exit choice, and the pause screen's exit
   and save-and-quit paths. */
extern unsigned int gNextActorUpdateMask;
extern unsigned int gActorUpdateMask;
extern const u8 sDecimalDivisors[];
/* Kept (#821 r79): the bound read through an inline ButtonTileCount(idx), the loop as a while
   on it, and *(sOkBackButtonTileWidths + idx) are all 0x148 against 0x154. */
extern volatile int sOkBackButtonTileWidths[];
extern u16 sOkBackButtonTileOffsets[];
extern u16 sOptionsMenuButtonTileOffsets[];
extern u16 sBacklightButtonTileOffsets[];
extern s16 sCourseNameMessageIds[];
extern u8 gMsgBoxOpen;
/* The main engine's enabled layers, the same byte for DISPCNT bits 8..12:
   CommitDisplayState commits it every VBlank. BG0 is the 3D scene, BG3 the message
   text and OBJ the top-screen sprites. */
extern u8 gMainScreenLayers;
/* The sub engine's enabled layers, DISPCNT_SUB bits 8..12 shifted down to bit
   0 (DISPLAY_LAYER_*, nitro/hw/registers.h); every writer copies it in with
   `<< 8`. On the stage, BG3 is the map picture and OBJ every bottom-screen
   sprite. */
extern u8 gSubScreenLayers;
extern Timer gRaceTimer;
extern int gSessionState;
extern int gGlobalTimer;
extern u8 gVsExitingCourse;
extern u8 gMeterCounterSlideState;
extern u8 gZoomButtonActiveTimer;
extern OamAttr *gControllerModeTextsEs[];
extern OamAttr *gControllerModeTextsIt[];
extern OamAttr *gControllerModeTextsDe[];
extern OamAttr *gControllerModeTextsFr[];
}

/* The level-state globals the stage's free functions below read and write: the
   level/entrance/star selection, the per-player lives, coins and stars, the
   area, minimap and overlay tables. Byte flags sit in the stage's .bss block
   together with the pause-screen state above. */
/* One array member, not four words: C++ scalarizes a struct copy of four
   named fields, and the ROM's copy is a single ldm/stm block move. */
struct MinimapDesc {
    u32 w[4];
};
/* SetNextLevel's return table: level, return level, entrance. */
struct LevelReturnEntry {
    s8 level;
    s8 returnLevel;
    u8 entrance;
};
struct OvTbl {
    unsigned int t[7];
};
/* The object at gSceneFader; only its slot-5 and slot-7 queries are called
   from this file. */
/* The level record sLevelInfo points at, as far as this file and dMap_c
   read it: the per-area table at +0x10 and its count at +0x14. Each area
   entry carries its texture animation and the minimap GetMinimapID falls
   back to when no minimap-change record applies. */
struct LevelTexAnim {
    int x;
    BTA_File *bta;
    s8 minimapId; /* 0x08 */
    char pad[3];
};
struct LevelInfo {
    char pad[8];
    u16 modelFile; /* 0x08 -- LoadModel passes it to LoadAndSetFile */
    char pad_0a[2];
    /* GetMinimapTilesFile; dMap_c decompresses it into the minimap BG3 characters. */
    u16 minimapTilesFile; /* 0x0c */
    /* GetMinimapPaletteFile; dMap_c loads it as the minimap BG extended palette. */
    u16 minimapPaletteFile; /* 0x0e */
    LevelTexAnim *entries;  /* 0x10 */
    unsigned char count;    /* 0x14 */
    /* Bit 0: StartWithFarCamera. */
    u8 cameraFlags; /* 0x15 */
    /* GetLevelMinimapScale; dMap_c stores it as mScale. */
    s16 minimapScale; /* 0x16 */
};

extern "C" {
extern int OVERLAY_60_ID;
extern int OVERLAY_98_ID;
extern int OVERLAY_102_ID;
extern const char VS_STAR_SPAWN_ORDERS[][0xC];
extern const u8 sCharacterExitWipes[];
extern u16 sWipeFileIds[7];
extern u16 sCastle2fWipeFileIds[7];
extern u16 sVsWipeFileIds[7];
extern u16 sSkyboxFileIds[];
extern struct LevelReturnEntry sLevelReturnTable[];
extern s16 sDPadAngles[];
extern SharedFilePtr *const sStageCommonModelFiles[NUM_STAGE_COMMON_MODEL_FILES];
extern const unsigned char sStageSoundGroups[];
extern u8 sStageSoundBanks[];
extern s8 sStageMusicIds[];
extern const OvTbl sActorBankOverlayIds[];
extern const int sLevelOverlayIds[];
extern const unsigned char sLevelActorBanks[][7];
extern u8 gMatchPlayerCount;
/* Where the stage goes next. Each destination is a sublevel, an entrance
   and a star; the crash screen prints the current three as "StageNo",
   "PlayerID" (the entrance) and "LayerNo" (the star), and gCurrentAreaId as
   "RoomNo". LoadLevel and SetNextLevel fill the gNext* set; InitResources
   moves it into the current set and resets gNextSublevel to -1, so a
   non-negative gNextSublevel means a level change is pending. LoadLevel with
   a return entrance records the sublevel being left as gReturnSublevel, and
   SetNextLevel (the exit path) sends the player back there. The checkpoint
   set keeps a destination reached from level 6, 7 or 0xb while a return is
   set; a later LoadLevel with a return entrance into the same level
   resumes at it. */
/* The cartridge gives each of these a four-byte slot; the byte-sized ones
   keep s8/u8 because that is the width every reader loads. */
s8 gNextSublevel = -1;
u8 gStarSelectPickedCharacter = 0xff;
s8 gCheckpointSublevel = -1;
s8 gReturnSublevel = -1;
s8 gCurrentAreaId = -1;
s8 gLastCourseSublevel = SUBLEVEL_BOMBHEI_MAP;
u8 gPlayerCharacters[4] = {0, 1, 2, 3};
int gLevelMaxY = 0x7fffffff;
int sLoadedLevelOverlay = -1;
unsigned int gStarCameraSettings = STAR_CAMERA_SETTINGS_ALL_DEFAULT;
int gLevelMinY = (int)0x80000000;
extern u16 *gButtonMapsByControlMode[];
extern LevelInfo *gLevelInfoTable[];
extern s32 gStageResourcesReady;
/* The scene's graph callback: the scene registers its own object here and
   clears it on the way out. The frame calls its four slots: GraphCallback0 at
   the frame start (BeginFrame), GraphCallback1 before the frame wait
   (RunGraphCallback1), GraphCallback2 and GraphCallback3 in the VBlank IRQ
   (CommitDisplayState, RunGraphCallback3). dGraph_c::callback_c is the ROM-proven base
   of every scene's nested graphCallback_c (include/dGraph_c.h). */
extern dGraph_c::callback_c *gGraphCallback;
/* The stage's .bss: the pause, VS-exit and
   level-clear screens' state, the level and player globals the free
   functions keep, and the per-level tables. mwcc sorts a TU's objects by
   size, so the run ascends from bytes to the death table. The graph callback
   and dClipper (defined above) and the compiler's destructor-registration
   node for dClipper sit between the tables. */
/* The pause page to show next: PS_Update moves it into sPauseState at the
   top of each frame. */
static u8 sNextPauseState;
u8 gNextStarId;
/* Set once RenderVsModeNewStar has played sound 0x2c in the current blink
   of the "new star" banner; cleared in each off phase and when the banner is
   armed, so the sound repeats once per blink. */
static u8 sVsNewStarSoundPlayed;
u8 gNumViewObjs;
static u8 sSelectedHiddenSetting;
u8 gReturnEntranceId;
u8 gGameOverScreenActive;
/* How many stars of gVsStarSpawnOrder have been collected: InitResources
   zeroes it, daStar_c bumps it when a star that waited for its marker is
   collected, and daStar_c and daKrb_c compare their star id against
   gVsStarSpawnOrder[gNumVsStarsCollected]. */
u8 gNumVsStarsCollected;
u8 gLevelClearScreenActive;
/* Counts down from 3 frames after a pause arrow is touched; PS_Update clears
   sPressedPauseArrow when it reaches 0. */
static u8 sPauseArrowPressTimer;
static u8 sNumEntranceObjs;
/* Set when the pause was opened with SELECT rather than START. */
static u8 sPausedWithSelect;
/* How many players this stage runs with: InitResources copies it from
   gMatchPlayerCount (1 at boot; dScEntry_c::EnterMatchLoading can set 4), and
   the player loops run to it. */
u8 gNumPlayers;
u8 gCurrentStarId;
u8 gLastCollectedStarId;
u8 gCollectedStarId;
static u8 sMenuWaitTimer;
static u8 sPauseUnusedFlag;
/* The sound mode shown on the options page (0..2): seeded from GetSoundMode
   when the page opens, stepped by the arrows (each step applied with
   SetSoundMode) and applied again on OK. */
static u8 sSelectedSoundMode;
/* The pause arrow drawn pressed in, 0 for none. On the course page 1 is the
   left arrow and 2 the right (PS_Render moves that arrow two pixels out); the
   sound-options page sets 2 for its left arrow and 1 for its right. */
static u8 sPressedPauseArrow;
/* Another options-page countdown: PS_Update repaints the page when it
   reaches 0, like sSoundBoxFlashTimer and sBacklightFlashTimer. Nothing in the
   ROM sets it non-zero (its only other access is PS_Init's clear). */
static u8 sOptionsRepaintTimer;
/* Set when the OK/Back row was the button pressed: when sMenuHighlightDelay
   runs out PS_Update repaints that row instead of the big buttons. Pressing a
   big button or opening a page clears it. */
static u8 sOkBackRowPressed;
/* Frames until the selected big button's highlight is redrawn. Touching or
   confirming the button that is already selected sets it to 4 frames, and
   UpdateMenuButtons, PS_UpdateOkAndBackButtons and PS_UpdateSaveMenu draw the
   highlight palette only once it is 0, so the press blinks. Each update loop
   repaints the buttons when it reaches 0. */
static u8 sMenuHighlightDelay;
/* The pause page shown, the switch PS_Update runs. */
static u8 sPauseState;
static u8 sCheckpointEntranceId;
/* This console's player: InitResources stores GetLocalPlayerId(), the local
   player number, so the HUD, the pause screen and the camera index the
   per-player arrays (gPlayers, gPlayerHealth, gNumStageStars) by it. */
u8 gLocalPlayerId;
u8 gCarriedYoshiEggParams;
static u8 sNumFogObjs;
static u8 sNumMinimapScaleObjs;
static u8 sLevelClearCoinCount;
u8 gCurrentEntranceId;
static u8 sNextEntranceId;
static u8 sReturnState;
static u8 sCheckpointStarId;
u8 gInCannonView;
static u8 sLevelOverlaysPreloaded;
static u8 sBuzzerSoundJustPlayed;
static u8 sStopMusicDuringFade;
/* Non-zero while a talk or event is pointing the player at the Touch Screen:
   dMeter_c::Render then calls RenderBouncingArrows, which draws the three
   down-arrows along the foot of the top screen. Every writer that sets it
   also plays sound 0x24 -- the intro Lakitu partway through message 0x182,
   the 0x74a sign, the red Bob-omb buddy, a cap icon flashing on the map, the
   end of a teleport -- and clears it once that is over. InitResources clears
   it on stage load. */
u8 gShowTouchScreenArrows;
u8 gShowRedCoinMarkers;
u8 gCameraZoomUnusedFlag;
static u8 sVsExitScreenStep;
/* Non-zero from VE_Init (the VS time-up exit screen: exit text, both screens
   dimmed) until the next InitResources; sVsExitScreenStep above is that
   screen's step (0 waiting for a choice, 1 chosen, 2 scene fade started).
   Every "is play suspended" test ORs it with gGamePaused (pause) and
   gLevelClearScreenActive, so while it is set the HUD, camera, actor behaviour and
   button input all stand still. */
u8 gVsExitScreenActive;
/* StartMinigameMenu's argument: ExitMinigameMenu loads the rec room when it
   is set and fades to the main menu otherwise. */
static u8 sReturnToRecRoom;
/* Which of the two buttons along the foot of the controls and options pages
   is selected while sSelectedMenuButton is on that row: 0 the left (OK) and 1
   the right (Back). PS_UpdateOkAndBackButtons highlights button i when this is
   i; choosing 1 returns to the previous pause page. It is a selection, not a
   "pressed" flag. */
static u8 sBackButtonSelected;
/* Set when opening the pause stopped a running gRaceTimer; PS_Cleanup
   restarts the timer and clears it. */
static u8 sPausedDuringTimer;
/* The small touch button (arrow or mode box, 1..5) last pressed on the
   controls and options pages: pressing it again needs a new pen-down edge, so
   a held pen does not repeat. */
static u8 sLastSmallButton;
static u8 sLevelClearPaletteTimer;
u8 gNewStarCollected;
static u8 sLevelClearNewRecord;
/* How many big buttons the current menu has (2 to 4); UpdateMenuButtons
   repaints that many from sMenuButtonTileOffsets. On the controls page a
   sSelectedMenuButton equal to it means the bottom OK/Back row. */
static u8 sNumMenuButtons;
/* The save screen's countdown, shared by the pause and level-clear save
   menus: set to 120, the file is saved at 120 and the "saved" text shown at
   60; the menu moves on at 0. */
static u8 sSaveMenuTimer;
u8 gVsCountdownNumber;
u8 gLevelEntryBand;
/* Non-zero while the pause screen is up. dActor_c::BeforeBehavior, the
   camera, the meter and the map stand still while it is set. */
u8 gGamePaused;
/* The course the pause screen shows stars and the coin record for, stepped by
   the course arrows. 0xf is the castle: the total star count, with no
   star/coin line. */
static u8 sPauseDisplayedCourse;
/* Set to 4 frames when a backlight button is touched without changing the
   backlight, or when the toggle flips it. PS_UpdateOptionsMenu draws the
   selected backlight button with the highlight palette (0x6000) only while it
   is 0, so the press blinks; PS_Update repaints the page when it reaches 0. */
static u8 sBacklightFlashTimer;
static u8 sNumTeleportDestObjs;
u8 gLevelClearStep;
/* 0 in the adventure (StartFile), 1 in VS (PrepareVsMode), 2 while the
   ending's fall-in-front-of-the-castle cutscene runs: KuppaScript sets it when
   it resumes sCutsceneEndingMarioFall and clears it when that script ends. */
u8 gGameMode;
/* The controller mode chosen on the controls page (0..2), seeded from the
   player's record, saved through SetControllerMode, and the index of the
   callout-text sprite PS_Render draws. */
static u8 sSelectedControllerMode;
/* The selected big button of the pause, VS-exit and course-clear menus (the
   cursor row on the controls page). The menus read it when the selection is
   confirmed. */
static u8 sSelectedMenuButton;
/* Set to 8 when an arrow steps the sound mode. While it is non-zero
   PS_UpdateOptionsMenu draws the SOUND box with palette 0x5000 instead of the
   highlight 0x6000, and PS_Update repaints the page when it reaches 0. */
static u8 sSoundBoxFlashTimer;
u8 gNumMinimapTileObjs;
/* The backlight button drawn selected on the options page: 0 the left (on)
   and 1 the right (off). Seeded from gBacklightEnabled ^ 1 when the page opens;
   touching a button sets it, and the toggle flips it. The buttons show it only
   when PS_UpdateOptionsMenu repaints the page. */
static u8 sSelectedBacklightButton;
/* Set when no course 0..14 has a star yet: the pause screen then shows only
   the castle total (sPauseDisplayedCourse 0xf) and neither draws nor reads
   the course arrows. */
static u8 sCourseArrowsHidden;
/* The lives count: SetPlayerGlobals starts it at 4, GiveLives clamps it to
   0..100, KillPlayer and HitDeathPlane go to game over at 0, and
   dMeter_c::RenderLifeCount draws it. */
s8 gNumLives;
s8 gCurrentSublevel;
u8 gPrevReturnState;
/* Frames the pause screen ignores input for: PS_Init and PS_Cleanup set it
   to 0xf and Behavior counts it down; the pages return while it is
   non-zero, and the pause cannot be opened again until it is 0. */
static u16 sPauseInputLockout;
/* Frames left on the current VS start-countdown number (40 each); gVsCountdownNumber
   is the number. When the number reaches 0 it is rearmed once more, and
   RenderVsModeCountdown draws the closing banner while it runs. */
static u16 sVsCountdownTimer;
/* Frames left on the VS "new star appeared" banner: ShowVsNewStarBanner sets 180,
   RenderVsModeNewStar counts it down and blinks the banner. */
static u16 sVsNewStarTimer;
s8 gNumRedCoins[4];
/* gNumRedCoins + 1 and gNumStageStars + 1: NumRedCoins and NumVsStarsObtained
   load each sum's second element through its own literal. */
extern s8 gNumRedCoinsOfPlayer1;
/* Stars collected in this stage, one count per player: the silver stars of a
   course (shown as that many star icons on the HUD; the next silver star's
   sound is 0x19 + it) and each player's stars in a VS match. */
s8 gNumStageStars[4];
extern s8 gNumStageStarsOfPlayer1;
static StageArea *sStageAreas;
/* The stage's camera: LoadEntranceObjects spawns it (profile 0x14c) once the
   players are placed, and CleanupResources clears it. */
dCamera_c *gCamera;
struct FogObjEntry {
    u8 enabled;
    u8 red;
    u8 green;
    u8 blue;
    u16 nearv;
    u16 farv;
};

static char *sFogObjs;
/* The level model's components, kept by LoadModel and cleared by
   CleanupResources; CopyTexPalFromLevelModel reads it. */
static int sLevelModelData;
static dFdWipe_c *sWipes;
static LVL_Overlay::StandardEntry *sEntranceObjs;
s32 gWaterHeight;
static void *sTeleportDestObjs;
u16 *gMinimapTileObjs;
void *gUnusedType13Objs;
/* The castle rabbit with the star key: daMip_c rabbit 7 registers itself
   while save flags1 bit 0x40 is clear, and dMap_c blinks its icon on the
   map under the same test. */
dActor_c *gCastleKeyRabbit;
static LevelInfo *sLevelInfo;
/* The row of VS_STAR_SPAWN_ORDERS the stars appear in: InitResources picks
   row Link_GetFrameCounter() % 6. */
u8 *gVsStarSpawnOrder;
static short *sMinimapScaleObjs;
static s32 sEventFlags;
/* Per player: 1 while the pen is held on a camera button. CheckCameraInput
   sets it; player touch control and dMap_c ignore the pen while it is set. */
u8 gCameraPressState[4];
static void *sViewObjs;
short gNumCoins[4];
/* Each big button's offset, in screen entries, into the sub engine's BG1
   map; the menu that opens sets them with sNumMenuButtons. */
static u16 sMenuButtonTileOffsets[4];
/* Per player: the camera-button mask (0x100 or 0x200) the pen held last
   frame, so CheckCameraInput reports a press only when it changes. */
static u16 sCameraTouchMasks[4];
/* Per cap slot (gMapCapIconOwners, nine of them): the character whose cap it is,
   0 Mario, 1 Luigi, 2 Wario. ClaimMapCapIconSlot stores its caller's byte when it
   claims the slot, and dMap_c::Render picks the map icon by it. */
u8 gMapCapIconCharacters[9];
/* Per STAR_MARKERS slot: the marker type SetStarMarker stores. dMap_c::Render
   draws types 0..3 from OAM::MM_STAR_MARKERS (type 3 does not blink); type 4
   draws no star marker, only a red-coin icon while gShowRedCoinMarkers is
   set. */
u8 gStarMarkerTypes[12];
/* The live players, one per gNumPlayers slot; LevelObjects fills it. */
daPly_c *gPlayers[4];
/* The level's spike bombs (daKirai_c), registered by AddSpikeBomb and
   removed by ClearSpikeBomb; dMap_c draws an icon for each. */
dActor_c *gSpikeBombs[8];
/* The cap slots: the actor whose cap each of the nine holds, 0 when free.
   ClaimMapCapIconSlot claims one, dCapIcon_c::Unlink frees it. */
int gMapCapIconOwners[9];
/* The map's star markers, twelve slots: SetStarMarker stores the actor and
   gStarMarkerTypes its type; InitResources clears them. */
dActor_c *STAR_MARKERS[12];
/* The per-player input records. CheckInput fills them from the pad and the
   touch screen each frame and ResetInput clears them; the player, camera,
   meter and map read them. */
ControllerInput gControllerInputs[4];
/* The actor death table: a 16-word bit row per level part, indexed by an
   actor's deathTableID. InitResources clears it only when the course
   changes, so it survives a reload of the same course. */
static u32 sActorDeathTable[3][16];
extern dFdBrightness_c *gSceneFader;
extern dFdColor_c gSceneColorFader;
extern int gRunningKuppaScript;

/* gGameMode is 0 in the adventure (StartFile stores it), 1 in VS
   (PrepareVsMode) and 2 in the castle-fall cutscene. These int-returning
   predicates are what make the ROM materialize 0/1 before testing it. */
static inline int IsVsMode() {
    return gGameMode == GAME_MODE_VS;
}

static inline int IsGameMode(int mode) {
    return gGameMode == mode;
}

/* gGameMode 2 is the cutscene of Mario falling into the castle. */
static inline int IsCastleFallCutsceneRunning() {
    return gGameMode == GAME_MODE_CASTLE_FALL;
}

static inline int IsKuppaScriptRunning() {
    return gRunningKuppaScript != 0;
}

static inline int IsLevelEntryDone(daPly_c *player) {
    return player->mLevelEntryDone != 0;
}

/* The stylus is down this frame and was not last frame. */
static inline int IsTouchJustBegun(int slot) {
    return gTouchInfo[slot].held != 0 && gTouchInfo[slot].edge != 0;
}

extern u8 gVsMsgState;
extern PadData gPadData[];
extern u16 gPadDataPressed[];
extern u16 gVsTimerTickTimer;
}

/* The free functions this file defines, declared ahead of their first use
   (the ones decl_common.h and the block above already declare are not
   repeated). */
struct ObjTeleport;
int IsActorOnCurrentMinimap(int x);
void UpdateMinimap(MinimapDesc *desc, u32 a, u32 b, u32 c, u32 d);
void StartEntranceFaderWipe(int index);
void StartExitCharacterWipe(void);
void CloseCircleWipe(void);
void StartCannonViewWipe(void);
void EnterBigBoosHaunt(void);
void HitDeathPlane(int returnState);
void ExitLevel(void);
void SetNextLevel(int returnState);
void SetNextStar(void);
void DeathTable_SetBit(s32 id);
u32 DeathTable_GetBit(s32 id);
void GiveVsStars(int idx, int delta);
void ClearSpikeBomb(int idx);
void SetStarMarker(int i, dActor_c *actor, int markerType);
void CollectStarInCurLevel(s32 starID);
s32 IsStarCollectedInCurLevel(s32 starID);
signed char NumRedCoins(void);
int GiveRedCoins(int i, int amt);
short NumCoins(void);
void GiveCoins(int idx, int amount);
void InitControllerMode(int idx, u8 val);
int ClaimMapCapIconSlot(int owner, unsigned char character);
int GetLevelMinimapScale(void);
int GetMinimapPaletteFile(void);
int GetMinimapTilesFile(void);
void HideArea(int idx);
void ShowArea(int idx);
unsigned char IsAreaShowing(int idx);
void LoadLevel(int levelID, u32 entranceID, int starID, u32 loadMode, s8 returnEntranceId);
void StartMinigameMenu(u8 returnToRecRoom);
void PrepareVsMode(void);
int StartWithFarCamera(void);
unsigned char GetStarCameraSetting(int idx);
int GetMinimapScale(int idx);
void SetMinimapScaleObjs(short *table, int count);
int GetMinimapID(dActor_c *actor, int arg);
void SetMinimapTileObjs(u16 *table, int count);
void SetFogObjs(char *table, int count);
struct ObjTeleport *GetTeleportDestObj(int i);
void SetTeleportDestObjs(void *table, int count);
void SetViewObjs(void *table, int count);
void SetTouchScreenDelay(void);
void ResetInput(void);
int IsLevelTinyHugeIslandOutside(int sublevel);
int IsLevelInsideCastle(int sublevel);
int GetSoundGroupID(int group, int sub);
void PreloadLevelOverlays(int levelID);
s8 GetLevelPart(s32 level);
void OpenCannonInLevel(s8 levelID);
int IsCannonOpenInLevel(s8 levelID);
void CollectStarInLevel(s8 levelID, s32 starID);
int IsStarCollectedInLevel(s8 levelID, s32 starID);
void SpawnHundredCoinStar(char *a);
void UnloadLevelOverlays(int levelID);
void LoadLevelOverlays(int level);
void LoadOrUnloadObjectOverlays(void (*fn)(int), int levelID);

// Outside extern "C" so the namespace mangles to _ZN8Particle9RenderAllEv.
namespace Particle {
void RenderAll();
}

// The Sound entry points InitResources and CleanupResources call that no
// header declares yet.
namespace Sound {
void ResetPlayerVoiceGroup();
void LoadGroupAndSetBank(int group, int bank);
void SetMusic(u32 player, u32 music);
}


#pragma defer_codegen off

/* Destroy through dScStage_c's own three fields -- dBgW_Kc at 0x91c, dExtSimpleModel_c at
 * 0x86c, dPa_c at 0x50 -- in reverse declaration order, then
 * dScene_c (now inline-defined in dScene_c.h, so its vptr store and dBase_c's
 * inline in turn), then fBase_c's subobject destructor, called rather than
 * inlined because fBase_c's is not. The deleting variant destroys the same
 * chain and then hands the object back through dScene_c's inline operator
 * delete -- declared there rather than on dBase_c, because mwcc only inlines
 * it when found on the class itself or its IMMEDIATE base, which for
 * dScStage_c is dScene_c. One definition emits both. */
dScStage_c::~dScStage_c() {}

/* Per frame of the VS exit screen: the button highlight and wait timers, then its steps. */
void dScStage_c::VE_Update() {
    u8 t = sMenuHighlightDelay;
    u8 t2;
    u8 s;
    if (t != 0) {
        sMenuHighlightDelay = t - gFrameStep;
        if (sMenuHighlightDelay == 0) {
            dScStage_c::UpdateMenuButtons(0);
        }
    }
    t2 = sMenuWaitTimer;
    if (t2 != 0) {
        sMenuWaitTimer = t2 - gFrameStep;
        return;
    }
    s = sVsExitScreenStep;
    switch (s) {
    case VS_EXIT_STEP_MENU: {
        int ok = 0;
        u8 idx2;
        u8 a;
        if (gTouchInfo[gActivePlayerSlot].held) {
            if (gTouchInfo[gActivePlayerSlot].edge)
                ok = 1;
        }
        if (ok == 0) {
            if (IsButtonInputValid() == 0)
                return;
        }
        idx2 = gActivePlayerSlot;
        a = gTouchInfo[idx2].x;
        if (((u8)(a - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[idx2].y - VS_EXIT_RETRY_Y) < MENU_BUTTON_HEIGHT) ||
            IsButtonInputValid() != 0) {
            if (sSelectedMenuButton == 0) {
                sMenuHighlightDelay = gFrameStep << 2;
            }
            sSelectedMenuButton = 0;
            sMenuWaitTimer = gFrameStep << 3;
            dScStage_c::UpdateMenuButtons(0);
            sVsExitScreenStep = VS_EXIT_STEP_FADE;
            gVsExitingCourse = 1;
            Sound_PlayBank2_2D(NCS_SE_SYS_GAMEOVER_RETRY);
            if ((u8)(gTouchInfo[gActivePlayerSlot].x - 40) < 176) // unused: both paths return; x 40..215
                return;
            return;
        } else {
            u8 idx3 = gActivePlayerSlot;
            if ((u8)(gTouchInfo[idx3].x - MENU_BUTTON_X) >= MENU_BUTTON_WIDTH)
                return;
            if ((u8)(gTouchInfo[idx3].y - VS_EXIT_QUIT_Y) >= MENU_BUTTON_HEIGHT)
                return;
            if (sSelectedMenuButton == 1) {
                sMenuHighlightDelay = gFrameStep << 2;
            }
            sSelectedMenuButton = 1;
            dScStage_c::UpdateMenuButtons(0);
            sMenuWaitTimer = gFrameStep << 3;
            sVsExitScreenStep = VS_EXIT_STEP_FADE;
            gVsExitingCourse = 1;
            Sound_PlayBank2_2D(NCS_SE_SYS_GAMEOVER_QUIT);
            if ((u8)(gTouchInfo[gActivePlayerSlot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                return;
            return;
        }
    }
    case VS_EXIT_STEP_FADE: {
        if (sSelectedMenuButton == 0) {
            dScene_c::StartSceneFade(PROFILE_ENTRY, ENTRY_START_FROM_COURSE, FADE_COLOR_BLACK);
        } else {
            dScene_c::StartSceneFade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
        }
        sVsExitScreenStep = VS_EXIT_STEP_DONE;
        gMainScreenLayers &= ~DISPLAY_LAYER_BG2;
        gSubScreenLayers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1);
        G2_BlendNone();
        G2S_BlendNone();
        break;
    }
    }
}
/* Opens the VS exit screen: its text, two buttons and the backgrounds it draws on. */
void dScStage_c::VE_Init() {
    unsigned int a;
    unsigned int b;

    a = gMainScreenLayers ^ DISPLAY_LAYER_OBJ;
    b = gSubScreenLayers ^ DISPLAY_LAYER_OBJ;
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8800,
                      GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8000,
                         GX_BG_CHARBASE_0x10000);
    Message::DisplayVsExitText(MSG_VS_EXIT);
    sMenuButtonTileOffsets[0] = BG_TILE_OFFSET(VS_EXIT_RETRY_Y);
    sMenuButtonTileOffsets[1] = BG_TILE_OFFSET(VS_EXIT_QUIT_Y);
    sNumMenuButtons = VS_EXIT_NUM_BUTTONS;
    sSelectedMenuButton = 0;
    dScStage_c::UpdateMenuButtons(true);
    SetBg2Offset(0, 0);
    SetSubBg0Offset(0, 0);
    SetSubBg1Offset(0, 0);
    gMainScreenLayers |= DISPLAY_LAYER_BG2;
    gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1;
    gNextActorUpdateMask |= ACTOR_UPDATE_MASK_STAGE_ENDING;
    gActorUpdateMask = gNextActorUpdateMask;
    gVsExitScreenActive = 1;
    sVsExitScreenStep = VS_EXIT_STEP_MENU;
    G2_SetBlendBrightness(a | BLEND_PLANE_BACKDROP, -MENU_BACKGROUND_DIM);
    G2S_SetBlendBrightness(b | BLEND_PLANE_BACKDROP, -MENU_BACKGROUND_DIM);
}
/* Draws the bouncing arrows on the bottom screen: three while paused menus allow
 * it or in the touch-arrow mode, otherwise the two at the screen edges. */
void dScStage_c::RenderBouncingArrows() {
    int arrowY;
    unsigned char paused;
    if (gFrameStep == 1) {
        arrowY = (gGlobalTimer & BOUNCING_ARROW_TOGGLE_SLOW) ? BOUNCING_ARROW_Y_UP : BOUNCING_ARROW_Y_DOWN;
    } else {
        arrowY = (gGlobalTimer & BOUNCING_ARROW_TOGGLE_FAST) ? BOUNCING_ARROW_Y_UP : BOUNCING_ARROW_Y_DOWN;
    }
    paused = gGamePaused;
    if ((paused == 0 && gShowTouchScreenArrows != 0 && !IsVsMode()) ||
        (paused != 0 && (unsigned char)(sPauseState + (u8)-PAUSE_STATE_OPTIONS_INIT) <= (unsigned)(PAUSE_STATE_NO_MENU - PAUSE_STATE_OPTIONS_INIT))) {
        OAM::Render(0, OAM::BOUNCING_ARROW, BOUNCING_ARROW_X_LEFT, arrowY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        OAM::Render(0, OAM::BOUNCING_ARROW, STAGE_SCREEN_CENTER_X, arrowY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        OAM::Render(0, OAM::BOUNCING_ARROW, BOUNCING_ARROW_X_RIGHT, arrowY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
    } else {
        OAM::Render(0, OAM::BOUNCING_ARROW, BOUNCING_ARROW_X_EDGE_LEFT, arrowY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        OAM::Render(0, OAM::BOUNCING_ARROW, BOUNCING_ARROW_X_EDGE_RIGHT, arrowY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
    }
}
/* Draws the level clear screen: the cycling message palette and the course clear text. */
void dScStage_c::LC_Render() {
    sLevelClearPaletteTimer = sLevelClearPaletteTimer + gFrameStep;
    if (sLevelClearPaletteTimer >= LC_PALETTE_CYCLE_FRAMES)
        sLevelClearPaletteTimer = 0;

    if (gLevelClearScreenActive == 0)
        return;

    {
        void *p = LoadFile(ASSET_D_2D_UPR_COURSE_CLEAR_MESSAGE_NCL_BIN);
        GX_LoadOBJPltt(((char *)p + (((unsigned int)sLevelClearPaletteTimer >> LC_PALETTE_STEP_SHIFT) << 5)), LC_MESSAGE_PLTT_OFFSET,
                       LC_MESSAGE_PLTT_SIZE);
        Deallocate(p);
    }

    if (SublevelToLevel(gLastCourseSublevel) >= COURSE_KOOPA1 &&
        SublevelToLevel(gLastCourseSublevel) < COURSE_PEACH_SLIDER) {
        if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH)
            OAM::Render(0, &OAM::LC_CONGRATULATIONS_ES, STAGE_SCREEN_CENTER_X, LC_CONGRATULATIONS_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN)
            OAM::Render(0, &OAM::LC_CONGRATULATIONS_IT, STAGE_SCREEN_CENTER_X, LC_CONGRATULATIONS_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN)
            OAM::Render(0, &OAM::LC_CONGRATULATIONS_DE, STAGE_SCREEN_CENTER_X, LC_CONGRATULATIONS_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH)
            OAM::Render(0, &OAM::LC_CONGRATULATIONS_FR, STAGE_SCREEN_CENTER_X, LC_CONGRATULATIONS_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        else
            OAM::Render(0, &OAM::LC_CONGRATULATIONS, STAGE_SCREEN_CENTER_X, LC_CONGRATULATIONS_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
    }

    if (sLevelClearNewRecord != 0) {
        if (gLevelClearScreenActive != 0 && SublevelToLevel(gLastCourseSublevel) >= COURSE_KOOPA1) {
            if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH)
                OAM::Render(0, &OAM::LC_HIGH_SCORE_ES, STAGE_SCREEN_CENTER_X, LC_HIGH_SCORE_BELOW_CONGRATS_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN)
                OAM::Render(0, &OAM::LC_HIGH_SCORE_IT, STAGE_SCREEN_CENTER_X, LC_HIGH_SCORE_BELOW_CONGRATS_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN)
                OAM::Render(0, &OAM::LC_HIGH_SCORE_DE, STAGE_SCREEN_CENTER_X, LC_HIGH_SCORE_BELOW_CONGRATS_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH)
                OAM::Render(0, &OAM::LC_HIGH_SCORE_FR, STAGE_SCREEN_CENTER_X, LC_HIGH_SCORE_BELOW_CONGRATS_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            else
                OAM::Render(0, &OAM::LC_HIGH_SCORE, STAGE_SCREEN_CENTER_X, LC_HIGH_SCORE_BELOW_CONGRATS_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else {
            if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH)
                OAM::Render(0, &OAM::LC_HIGH_SCORE_ES, STAGE_SCREEN_CENTER_X, LC_HIGH_SCORE_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN)
                OAM::Render(0, &OAM::LC_HIGH_SCORE_IT, STAGE_SCREEN_CENTER_X, LC_HIGH_SCORE_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN)
                OAM::Render(0, &OAM::LC_HIGH_SCORE_DE, STAGE_SCREEN_CENTER_X, LC_HIGH_SCORE_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH)
                OAM::Render(0, &OAM::LC_HIGH_SCORE_FR, STAGE_SCREEN_CENTER_X, LC_HIGH_SCORE_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            else
                OAM::Render(0, &OAM::LC_HIGH_SCORE, STAGE_SCREEN_CENTER_X, LC_HIGH_SCORE_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        }
    }

    if (gLevelClearStep == LC_STEP_MENU)
        RenderBouncingArrows();
}
/* Per frame of the level clear screen: the button timers, then its steps. */
void dScStage_c::LC_Update() {
    if (sMenuHighlightDelay != 0) {
        sMenuHighlightDelay = sMenuHighlightDelay - gFrameStep;
        if (sMenuHighlightDelay == 0)
            dScStage_c::UpdateMenuButtons(0);
    }
    if (sMenuWaitTimer != 0) {
        sMenuWaitTimer = sMenuWaitTimer - gFrameStep;
        return;
    }

    switch (gLevelClearStep) {
    case LC_STEP_INIT:
        G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6800,
                          GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
        Message::DisplayLevelClearText(MSG_LEVEL_CLEAR, SublevelToLevel(gLastCourseSublevel));
        sMenuButtonTileOffsets[0] = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, 0);
        sMenuButtonTileOffsets[1] = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, 1);
        sMenuButtonTileOffsets[LC_BUTTON_NO_SAVE] = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, LC_BUTTON_NO_SAVE);
        sNumMenuButtons = LC_NUM_BUTTONS;
        sLevelClearNewRecord = 0;
        sSelectedMenuButton = 0;
        dScStage_c::UpdateMenuButtons(1);
        SetBg3Offset(0, 0);
        gMainScreenLayers |= DISPLAY_LAYER_BG3;
        sLevelClearCoinCount = 0;
        gLevelClearStep = LC_STEP_COUNT_COINS;
        sStopMusicDuringFade = 0;
        if (gNumCoins[0] != 0)
            return;
        if (gNewStarCollected != 0) {
            Sound::PlaySub(NCS_BGM_HISCORE, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
            sStopMusicDuringFade = 1;
        }
        sMenuWaitTimer = LC_COINS_DONE_WAIT_FRAMES;
        return;
    case LC_STEP_COUNT_COINS: {
        int level = SublevelToLevel(gLastCourseSublevel);
        if (gNumCoins[0] > sLevelClearCoinCount) {
            sLevelClearCoinCount += 1;
            if (sLevelClearCoinCount % COINS_PER_LIFE == 0) {
                GiveLives(1);
                Sound::PlayBank3_2D(NCS_SE_SCT_1UP);
            }
            if (gNumCoins[0] == sLevelClearCoinCount) {
                if (gNewStarCollected != 0) {
                    Sound::PlaySub(NCS_BGM_HISCORE, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
                    sStopMusicDuringFade = 1;
                }
                sMenuWaitTimer = LC_COINS_DONE_WAIT_FRAMES;
                if (level < COURSE_KOOPA1) {
                    u8 coins = sLevelClearCoinCount;
                    if (SaveData::GetCoinRecord(level) >= coins)
                        return;
                    SaveData::SetCoinRecordIfHigher(level, coins);
                    sLevelClearNewRecord = 1;
                    Sound_PlayBank2_2D(NCS_SE_SYS_HIGH_SCORE);
                    return;
                }
                if (level < COURSE_KOOPA1)
                    return;
                if (level >= COURSE_PEACH_SLIDER)
                    return;
                Sound_PlayBank2_2D(NCS_SE_SYS_HIGH_SCORE);
                Sound::PlaySub(NCS_BGM_HISCORE, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
                sStopMusicDuringFade = 1;
                return;
            }
            Sound_PlayBank2_2D(NCS_SE_SYS_COUNTUP);
            return;
        }
        if (sLevelClearCoinCount == 0 && level >= COURSE_KOOPA1 && level < COURSE_PEACH_SLIDER) {
            Sound::PlaySub(NCS_BGM_HISCORE, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
            sStopMusicDuringFade = 1;
        }
        sMenuWaitTimer = LC_MENU_WAIT_FRAMES;
        gNumCoins[0] = 0;
        gLevelClearStep = LC_STEP_MENU_INIT;
        return;
    }
    case LC_STEP_MENU_INIT: {
        int t6;
        int t5;
        if (SublevelToLevel(gCurrentSublevel) == COURSE_CASTLE) {
            G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16,
                                 GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x10000);
        } else {
            G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16,
                                 GX_BG_SCRBASE_0x8000, GX_BG_CHARBASE_0x10000);
        }
        gNumCoins[0] = 0;
        t6 = gMainScreenLayers ^ (DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ);
        t5 = gSubScreenLayers ^ DISPLAY_LAYER_OBJ;
        SetBg2Offset(0, 0);
        SetSubBg0Offset(0, 0);
        SetSubBg1Offset(0, 0);
        gMainScreenLayers |= DISPLAY_LAYER_BG2;
        gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1;
        G2_SetBlendBrightness(t6 | BLEND_PLANE_BACKDROP, -MENU_BACKGROUND_DIM);
        G2S_SetBlendBrightness(t5 | BLEND_PLANE_BACKDROP, -MENU_BACKGROUND_DIM);
        gLevelClearStep = LC_STEP_MENU;
        return;
    }
    case LC_STEP_MENU: {
        {
            int touched = 0;
            u8 slot = gActivePlayerSlot;
            if (gTouchInfo[slot].held != 0) {
                if (gTouchInfo[slot].edge != 0)
                    touched = 1;
            }
            if (!touched) {
                if (IsButtonInputValid() == 0)
                    return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, 0)) < MENU_BUTTON_HEIGHT) ||
                (sSelectedMenuButton == LC_BUTTON_SAVE_CONTINUE && IsButtonInputValid() != 0)) {
                if (sSelectedMenuButton == LC_BUTTON_SAVE_CONTINUE)
                    sMenuHighlightDelay = gFrameStep << 2;
                sSelectedMenuButton = LC_BUTTON_SAVE_CONTINUE;
                dScStage_c::UpdateMenuButtons(0);
                sMenuWaitTimer = gFrameStep << 3;
                Sound_PlayBank2_2D(NCS_SE_SYS_CLEAR_SAVE);
                gLevelClearStep = LC_STEP_SAVE_INIT;
                if ((u8)(gTouchInfo[gActivePlayerSlot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                    return;
                return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, 1)) < MENU_BUTTON_HEIGHT) ||
                (sSelectedMenuButton == LC_BUTTON_SAVE_QUIT && IsButtonInputValid() != 0)) {
                if (sSelectedMenuButton == LC_BUTTON_SAVE_QUIT)
                    sMenuHighlightDelay = gFrameStep << 2;
                sSelectedMenuButton = LC_BUTTON_SAVE_QUIT;
                dScStage_c::UpdateMenuButtons(0);
                sMenuWaitTimer = gFrameStep << 3;
                Sound_PlayBank2_2D(NCS_SE_SYS_CLEAR_SAVE_QUIT);
                gLevelClearStep = LC_STEP_SAVE_INIT;
                if ((u8)(gTouchInfo[gActivePlayerSlot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                    return;
                return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (!((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, LC_BUTTON_NO_SAVE)) < MENU_BUTTON_HEIGHT) &&
                (sSelectedMenuButton != LC_BUTTON_NO_SAVE || IsButtonInputValid() == 0))
                return;
            if (sSelectedMenuButton == LC_BUTTON_NO_SAVE)
                sMenuHighlightDelay = gFrameStep << 2;
            sSelectedMenuButton = LC_BUTTON_NO_SAVE;
            dScStage_c::UpdateMenuButtons(0);
            sMenuWaitTimer = gFrameStep << 3;
            Sound_PlayBank2_2D(NCS_SE_SYS_CLEAR_NOSAVE);
            gLevelClearStep = LC_STEP_CLOSE;
            if ((u8)(gTouchInfo[gActivePlayerSlot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                return;
            return;
        }
    }
    case LC_STEP_SAVE_INIT:
        G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7000,
                          GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
        gLevelClearStep = LC_STEP_SAVING;
        gMainScreenLayers &= ~DISPLAY_LAYER_BG2;
        Message::DisplaySaveStatusText(MSG_SAVING);
        sSaveMenuTimer = SAVE_STATUS_FRAMES;
        return;
    case LC_STEP_SAVING:
        if (sSaveMenuTimer == 0)
            return;
        if (sSaveMenuTimer == SAVE_STATUS_FRAMES) {
            SaveData::SaveCurrentFile();
        } else if (sSaveMenuTimer == SAVE_STATUS_FRAMES / 2) {
            Message::DisplaySaveStatusText(MSG_SAVED);
        }
        sSaveMenuTimer = sSaveMenuTimer - gFrameStep;
        if (sSaveMenuTimer == 0)
            gLevelClearStep = LC_STEP_CLOSE;
        return;
    case LC_STEP_CLOSE:
        if (sStopMusicDuringFade != 0) {
            Sound::PlaySub(NCS_BGM_HISCORE, SOUND_VOLUME_MAX, 0, FX32_CONST(21.4), 0);
            sStopMusicDuringFade = 0;
        }
        gMainScreenLayers &= ~(DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3);
        gSubScreenLayers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1);
        G2_BlendNone();
        if (sSelectedMenuButton != LC_BUTTON_SAVE_QUIT) {
            gMeterCounterSlideState = COUNTER_SLIDE_OUT;
        } else {
            dScene_c::StartSceneFade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
            gMeterCounterSlideState = COUNTER_SLIDE_IDLE;
            Sound::StopLoadedMusic_Layer1(MUSIC_QUIT_FADE_FRAMES);
            {
                int t = gNextActorUpdateMask | ACTOR_UPDATE_MASK_STAGE_ENDING;
                gNextActorUpdateMask = t;
                gActorUpdateMask = t;
            }
        }
        sSelectedMenuButton = 0;
        gLevelClearStep = LC_STEP_INIT;
        sLevelClearNewRecord = 0;
        gLevelClearScreenActive = 0;
        return;
    default:
        return;
    }
}
/* Kept, measured (#821, 2026-11-16): without opt_strength_reduction off this
 * is 0x450 against the ROM's 0x460, with the loop's gTouchInfo[i] and
 * sCameraTouchMasks[i] reads reduced to walking pointers. Reading the mode
 * through cam->mode at either site alone leaves 0x450; at both 0x440, where
 * the ROM forms gControllerInputs[i] with mla. Looping to the cached player
 * count 0x450. */
#pragma opt_strength_reduction off
/* Turns camera taps on the touch screen into camera button presses, per player,
 * when no menu or screen is open. */
void dScStage_c::CheckCameraInput() {
    ControllerInput *cam = gControllerInputs;
    if ((u8)(gVsExitScreenActive | (gGamePaused | gLevelClearScreenActive)) == 0 && gMsgBoxOpen == 0) {
        int i = 0;
        int n1 = gNumPlayers;
        if (n1 > 0) {
            u8 *st = gCameraPressState;
            do {
                cam->pressed = 0;
                cam->held = 0;
                if (gTouchInfo[i].held != 0) {
                    if (gCamera->mFlags & CAMERA_FLAG_USER_TURN) {
                        // cam->mode here builds 32 bytes shorter; the indexed read is the ROM shape.
                        u8 state = gControllerInputs[i].mode;
                        if ((state == CONTROLLER_MODE_STANDARD && ((gTouchInfo[i].x <= 88 && gTouchInfo[i].y >= 138) || // standard layout: left (x <= 88) or right (x >= 167) camera strip at the bottom, y >= 138
                                            (gTouchInfo[i].x >= 167 && gTouchInfo[i].y >= 138))) || // the right camera strip, y >= 138
                            (state == CONTROLLER_MODE_DUAL_HAND && gTouchInfo[i].x >= 167 && gTouchInfo[i].y >= 154)) { // dual-hand layout: the right camera strip starts lower, y >= 154
                            if (IsTouchJustBegun(i) || *st == CAMERA_TOUCH_ARROWS) {
                                u16 mask;
                                if ((state == CONTROLLER_MODE_STANDARD && gTouchInfo[i].x < 43) || // standard layout: the left camera button is x < 43
                                    (gTouchInfo[i].x >= 167 && gTouchInfo[i].x < 209)) // the right strip's left button is x 167..208
                                    mask = PAD_BUTTON_L;
                                else if ((state == CONTROLLER_MODE_STANDARD && gTouchInfo[i].x >= 48 && // standard layout: the right camera button is x 48..88
                                          gTouchInfo[i].x <= 88) || // upper end (x <= 88) of that right button
                                         gTouchInfo[i].x >= 214) // the right strip's right button is x >= 214
                                    mask = PAD_BUTTON_R;
                                else {
                                    mask = sCameraTouchMasks[i];
                                    if (mask == 0)
                                        mask = PAD_BUTTON_L;
                                }
                                if (IsTouchJustBegun(i))
                                    cam->pressed |= mask;
                                else
                                    cam->pressed |= mask & (mask ^ sCameraTouchMasks[i]);
                                sCameraTouchMasks[i] = mask;
                                cam->held |= mask;
                                *st = CAMERA_TOUCH_ARROWS;
                            }
                        } else if (*st == CAMERA_TOUCH_ARROWS) {
                            *st = CAMERA_TOUCH_NONE;
                            sCameraTouchMasks[i] = 0;
                        }
                    }
                } else {
                    if (*st == CAMERA_TOUCH_ARROWS)
                        *st = CAMERA_TOUCH_NONE;
                    sCameraTouchMasks[i] = 0;
                }
                {
                    u8 state2 = gControllerInputs[i].mode;
                    if (state2 != CONTROLLER_MODE_STANDARD) {
                        if (IsTouchJustBegun(i) &&
                            ((state2 == CONTROLLER_MODE_TOUCH && gTouchInfo[i].x >= 215 && gTouchInfo[i].y >= 141) || // touch layout: the zoom button press zone is x >= 215, y >= 141
                             (state2 == CONTROLLER_MODE_DUAL_HAND && gTouchInfo[i].x >= 215 && gTouchInfo[i].y >= 115 && // dual-hand layout: the zoom press zone is x >= 215, y 115..150
                              gTouchInfo[i].y < 151))) { // upper end (y < 151) of the dual-hand zoom zone
                            gZoomButtonActiveTimer = ZOOM_BUTTON_ACTIVE_FRAMES;
                            cam->pressed |= PLAYER_INPUT_CAMERA_VIEW;
                            *st = CAMERA_TOUCH_ZOOM;
                            cam->touching = 0;
                        } else if (*st == CAMERA_TOUCH_ZOOM) {
                            if ((state2 == CONTROLLER_MODE_TOUCH && gTouchInfo[i].x >= 213 && gTouchInfo[i].y >= 141) || // keeps the zoom touch while held: the zone is 2 px wider on the left (x >= 213), y >= 141
                                (state2 == CONTROLLER_MODE_DUAL_HAND && gTouchInfo[i].x >= 213 && gTouchInfo[i].y >= 115 && // dual-hand layout: x >= 213, y 115..150
                                 gTouchInfo[i].y < 151)) { // upper end (y < 151) of the held zone
                                cam->touching = 0;
                            } else {
                                *st = CAMERA_TOUCH_NONE;
                            }
                        }
                    }
                }
                i++;
                cam++;
                st++;
            } while (i < gNumPlayers);
        }
    } else {
        int i = 0;
        u8 *st;
        int n = gNumPlayers;
        if (n > 0) {
            st = gCameraPressState;
            do {
                cam->pressed = 0;
                cam->held = 0;
                *st = CAMERA_TOUCH_NONE;
                i++;
                cam++;
                st++;
            } while (i < n);
        }
    }
}
#pragma opt_strength_reduction on
/* Draws num with up to three 9-pixel-wide digits, without leading zeros. */
void dScStage_c::RenderNumber(unsigned char num, int x, int y, bool b, int p5) {
    int leading = 0;
    Matrix2x2 *mtx = 0;
    int i;

    for (i = 0; i < RENDER_NUMBER_MAX_DIGITS; i++) {
        int digit = num / sDecimalDivisors[i];
        if (digit != 0 || leading != 0 || i == RENDER_NUMBER_MAX_DIGITS - 1) {
            if (b == 0) {
                OAM::Render(true, OAM::NUMBERS[digit], x, y, p5, -1, mtx);
            } else {
                OAM::Render(false, OAM::NUMBERS[digit], x, y, p5, -1, 0);
            }
            leading = 1;
            x += RENDER_NUMBER_DIGIT_WIDTH;
        }
        num = num % sDecimalDivisors[i];
    }
}
/* Draws the pause screen: the arrows, the VS pause banner or the course's star list. */
void dScStage_c::PS_Render() {
    if (CanLocalPlayerPause() != 0 && gPlayerHealth[gLocalPlayerId] != 0 && sPauseState != PAUSE_STATE_NO_MENU &&
        sPauseState != PAUSE_STATE_SAVE_INIT && sPauseState != PAUSE_STATE_SAVING && (sPauseState < (unsigned)PAUSE_STATE_CONTROLS_INIT || sPauseState > (unsigned)PAUSE_STATE_CONTROLS)) {
        dScStage_c::RenderBouncingArrows();
    }

    if (IsVsMode() && gSessionState == SESSION_NONE) {
        OAM::Render(0, &OAM::VS_PAUSE, STAGE_SCREEN_CENTER_X, PAUSE_LABEL_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
    } else if (sPauseState == PAUSE_STATE_CASTLE || (SublevelToLevel(gCurrentSublevel) == COURSE_CASTLE &&
                                    (sPauseState < (unsigned)PAUSE_STATE_CONTROLS_INIT || sPauseState > (unsigned)PAUSE_STATE_CONTROLS))) {
        int star;
        unsigned char x;
        unsigned char starCount;
        int shown;
        int missing;
        shown = 0;
        missing = 0;
        starCount = CountStarsCollectedInLevelToDisplay(sPauseDisplayedCourse);
        if (IsStarCollected(sPauseDisplayedCourse, 0) != 0) {
            starCount -= 1;
        }
        if (sPauseState == PAUSE_STATE_CASTLE && sCourseArrowsHidden == 0) {
            if (sPressedPauseArrow == PAUSE_ARROW_PREV_PAGE) {
                OAM::Render(0, &OAM::ARROW_POINTING_LEFT, PAUSE_ARROW_LEFT_X_PRESSED, PAUSE_ARROW_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
                OAM::RenderSub(&OAM::ARROW_POINTING_LEFT, PAUSE_ARROW_LEFT_X_PRESSED, PAUSE_ARROW_SUB_Y);
            } else {
                OAM::Render(0, &OAM::ARROW_POINTING_LEFT, PAUSE_ARROW_LEFT_X, PAUSE_ARROW_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
                OAM::RenderSub(&OAM::ARROW_POINTING_LEFT, PAUSE_ARROW_LEFT_X, PAUSE_ARROW_SUB_Y);
            }
            if (sPressedPauseArrow == PAUSE_ARROW_NEXT_PAGE) {
                OAM::Render(0, &OAM::ARROW_POINTING_RIGHT, PAUSE_ARROW_RIGHT_X_PRESSED, PAUSE_ARROW_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
                OAM::RenderSub(&OAM::ARROW_POINTING_RIGHT, PAUSE_ARROW_RIGHT_X_PRESSED, PAUSE_ARROW_SUB_Y);
            } else {
                OAM::Render(0, &OAM::ARROW_POINTING_RIGHT, PAUSE_ARROW_RIGHT_X, PAUSE_ARROW_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
                OAM::RenderSub(&OAM::ARROW_POINTING_RIGHT, PAUSE_ARROW_RIGHT_X, PAUSE_ARROW_SUB_Y);
            }
        }
        if (sPauseDisplayedCourse != PAUSE_PAGE_TOTAL) {
            x = STAR_ROW_X;
            star = 1;
            if (starCount != 0) {
                do {
                    if (IsStarCollected(sPauseDisplayedCourse, star) != 0) {
                        OAM::Render(false, &OAM::MM_SMALL_STAR, x, STAR_ROW_Y, -1, -1, 0); // y of the stars row on the course page
                        shown = (shown + 1) & 0xff; // the ROM keeps the count in a byte
                    } else {
                        OAM::Render(false, &OAM::SMALL_STAR_EMPTY, x, STAR_ROW_Y, -1, -1, 0); // y of the stars row on the course page
                        missing = 1;
                    }
                    x += STAR_ROW_STEP;
                    star += 1;
                } while (shown != starCount);
            }
            if (missing == 0 && starCount != NUM_STARS_PER_COURSE) {
                OAM::Render(false, &OAM::SMALL_STAR_EMPTY, x, STAR_ROW_Y, -1, -1, 0); // y of the stars row on the course page
            }
            unsigned char coinRecord = SaveData::GetCoinRecord(sPauseDisplayedCourse);
            OAM::Render(false, &OAM::COIN, 112, 112, -1, -1, 0); // course page, bottom screen: coin icon at (112, 112)
            OAM::Render(false, &OAM::TIMES, 128, 120, -1, -1, 0); // the 'x' sign at (128, 120)
            RenderNumber(coinRecord, 136, 112, 1, 8); // the coin record at (136, 112)
            if (IsStarCollected(sPauseDisplayedCourse, 0) != 0) {
                OAM::Render(false, &OAM::MM_SMALL_STAR, 176, 120, -1, -1, 0); // the star with index 0, when collected, at (176, 120)
            }
        } else {
            OAM::Render(false, &OAM::MM_SMALL_STAR, 112, 96, -1, -1, 0); // castle page: star icon at (112, 96)
            OAM::Render(false, &OAM::TIMES, 128, 96, -1, -1, 0); // the 'x' sign at (128, 96)
            RenderNumber(CountStarsCollectedInLevelToDisplay(COURSE_CASTLE), 136, 88, 1, 8); // total stars at (136, 88)
        }
    } else if (gMainScreenLayers & DISPLAY_LAYER_BG3) {
        if (sPauseDisplayedCourse < PAUSE_PAGE_TOTAL) {
            unsigned char r4v = CountStarsCollectedInLevelToDisplay(sPauseDisplayedCourse);
            OAM::Render(false, &OAM::MM_SMALL_STAR, 88, 140, -1, -1, 0); // sub-page of a course: star icon at (88, 140)
            OAM::Render(false, &OAM::TIMES, 104, 140, -1, -1, 0); // the 'x' sign at (104, 140)
            RenderNumber(r4v, 112, 132, 1, 1); // star count at (112, 132)
            unsigned char r4v2 = SaveData::GetCoinRecord(sPauseDisplayedCourse);
            OAM::Render(false, &OAM::COIN, 136, 132, -1, -1, 0); // coin icon at (136, 132)
            OAM::Render(false, &OAM::TIMES, 152, 140, -1, -1, 0); // the 'x' sign at (152, 140)
            RenderNumber(r4v2, 160, 132, 1, 1); // coin record at (160, 132)
        }
        if (sPauseState == PAUSE_STATE_NO_MENU) {
            OAM::RenderSub(&OAM::PAUSE, STAGE_SCREEN_CENTER_X, 96); // the PAUSE label, screen centre
        }
    }

    unsigned char f248b = sPauseState;
    if ((unsigned char)(f248b + (u8)-PAUSE_STATE_CONTROLS_INIT) <= PAUSE_STATE_CONTROLS - PAUSE_STATE_CONTROLS_INIT) {
        if (sSelectedMenuButton == CONTROLS_ROW_OK_BACK) {
            if (sBackButtonSelected == 0) {
                if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
                    OAM::Render(true, &OAM::TINY_STAR, 70, ((sSelectedMenuButton * 5) + 6) * 8, -1, // cursor star: x 70 in Spanish; y = (button * 5 + 6) tile rows of 8 px
                                -1, 0);
                } else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
                    OAM::Render(true, &OAM::TINY_STAR, 78, ((sSelectedMenuButton * 5) + 6) * 8, -1, // x 78 in German
                                -1, 0);
                } else {
                    OAM::Render(true, &OAM::TINY_STAR, 86, ((sSelectedMenuButton * 5) + 6) * 8, -1, // x 86 in the other languages
                                -1, 0);
                }
            } else {
                OAM::Render(true, &OAM::TINY_STAR, 206, ((sSelectedMenuButton * 5) + 6) * 8, -1, -1, // x 206: the Back button
                            0);
            }
        } else {
            OAM::Render(true, &OAM::TINY_STAR, 38, ((sSelectedMenuButton * 5) + 6) * 8, -1, -1, 0); // x 38: a mode row
        }
        if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
            OAM::Render(0, gControllerModeTextsEs[sSelectedControllerMode], STAGE_SCREEN_CENTER_X, PAUSE_LABEL_Y, -1, -1, FX32_ONE,
                        FX32_ONE, 0, -1);
            return;
        }
        if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN) {
            OAM::Render(0, gControllerModeTextsIt[sSelectedControllerMode], STAGE_SCREEN_CENTER_X, PAUSE_LABEL_Y, -1, -1, FX32_ONE,
                        FX32_ONE, 0, -1);
            return;
        }
        if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
            OAM::Render(0, gControllerModeTextsDe[sSelectedControllerMode], STAGE_SCREEN_CENTER_X, PAUSE_LABEL_Y, -1, -1, FX32_ONE,
                        FX32_ONE, 0, -1);
            return;
        }
        if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH) {
            OAM::Render(0, gControllerModeTextsFr[sSelectedControllerMode], STAGE_SCREEN_CENTER_X, PAUSE_LABEL_Y, -1, -1, FX32_ONE,
                        FX32_ONE, 0, -1);
            return;
        }
        OAM::Render(0, OAM::CONTROLLER_MODE_TEXTS[sSelectedControllerMode], STAGE_SCREEN_CENTER_X, PAUSE_LABEL_Y, -1, -1, FX32_ONE,
                    FX32_ONE, 0, -1);
        return;
    }

    if (f248b != PAUSE_STATE_OPTIONS) {
        return;
    }

    if (sSelectedMenuButton == OPTIONS_ROW_OK_BACK) {
        if (sBackButtonSelected == 0) {
            if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
                OAM::Render(true, &OAM::TINY_STAR, 70, 168, -1, -1, 0); // cursor star next to OK, x 70 in Spanish, y 168
            } else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
                OAM::Render(true, &OAM::TINY_STAR, 78, 168, -1, -1, 0); // x 78 in German
            } else {
                OAM::Render(true, &OAM::TINY_STAR, 86, 168, -1, -1, 0); // x 86 in the other languages
            }
        } else {
            OAM::Render(true, &OAM::TINY_STAR, 206, 168, -1, -1, 0); // x 206: the Back button
        }
    } else {
        OAM::Render(true, &OAM::TINY_STAR, 14, ((sSelectedMenuButton * 6) + 7) * 8, -1, -1, 0); // options rows: y = (button * 6 + 7) tile rows of 8 px, x 14
    }

    if (sPressedPauseArrow == OPTIONS_ARROW_LEFT) {
        OAM::Render(true, &OAM::SMALL_ARROW_POINTING_LEFT, 98, 56, -1, -1, 0); // left sound arrow, nudged 2 px while pressed
    } else {
        OAM::Render(true, &OAM::SMALL_ARROW_POINTING_LEFT, 100, 56, -1, -1, 0); // left sound arrow at rest
    }

    if (sPressedPauseArrow == OPTIONS_ARROW_RIGHT) {
        OAM::Render(true, &OAM::SMALL_ARROW_POINTING_RIGHT, 246, 56, -1, -1, 0); // right sound arrow, nudged 2 px while pressed
        return;
    }
    OAM::Render(true, &OAM::SMALL_ARROW_POINTING_RIGHT, 244, 56, -1, -1, 0); // right sound arrow at rest
}
/* Lever (notes 6au): TWO coupled changes that only work together.
 *   1. the array object is declared `extern volatile int sOkBackButtonTileWidths[];`
 *   2. there is NO named pointer local -- the array is indexed INLINE in the loop bound.
 * A named pointer local puts the base in mwcc's address-constant class, which is colored
 * after every normal web and lands it in r7; that alone was the whole 9-word miss, and it
 * dominates even if the pointer is itself volatile. A plain inline access rematerializes
 * the base in normal birth order but into a scratch register and caches the bound, which
 * drops the tail reload and comes out three words SHORT. The volatile forces the bound to
 * be re-read every iteration (the ROM reloads at +0xc0 and +0x114), which keeps the base
 * live across the inner loop so it must take a callee-saved register -- but via the
 * normal-birth path, not the address-constant class. Result ptr r5 / 0x1000 r6 / idx r7,
 * exactly the ROM. Do NOT reintroduce a named pointer and do NOT drop the volatile;
 * either one alone regresses. Link-verified: VERIFIED, 0 diffs, 0 blind.
 */
void dScStage_c::PS_UpdateOkAndBackButtons(bool b) {
    int sl;
    int i;
    int base;
    int normalPalette;
    int idx;
    int highlightPalette;
    int j;

    if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH || GetOwnerLanguage() == OS_LANGUAGE_GERMAN)
        base = NUM_OK_BACK_BUTTONS; /* the second set of tile offsets */
    else
        base = 0;

    for (i = 0; i < NUM_OK_BACK_BUTTONS; i++) {
        highlightPalette = MENU_PLTT_HIGHLIGHT;
        normalPalette = MENU_PLTT_NORMAL;

        if (b) {
            sl = normalPalette;
        } else {
            int v;
            if (sNumMenuButtons == sSelectedMenuButton && sBackButtonSelected == i &&
                sMenuHighlightDelay == 0)
                v = highlightPalette;
            else
                v = normalPalette;
            sl = (u16)v;
        }

        idx = i + base;
        u16 *scr = (u16 *)G2S_GetBG1ScrPtr() + sOkBackButtonTileOffsets[idx];
        for (j = 0; j < sOkBackButtonTileWidths[idx]; j++) {
            scr[0] = (scr[0] & BG_SCR_TILE_MASK) | sl;
            scr[BG_SCR_ROW_1] = (scr[BG_SCR_ROW_1] & BG_SCR_TILE_MASK) | sl;
            scr[BG_SCR_ROW_2] = (scr[BG_SCR_ROW_2] & BG_SCR_TILE_MASK) | sl;
            scr[BG_SCR_ROW_3] = (scr[BG_SCR_ROW_3] & BG_SCR_TILE_MASK) | sl;
            scr++;
        }
    }
}
/* Highlights the selected button of the two-button save menu (all plain when b). */
void dScStage_c::PS_UpdateSaveMenu(bool b) {
    u16 v;
    int i;
    for (i = 0; i < SAVE_MENU_NUM_BUTTONS; i++) {
        int j;
        u16 *p;
        if (b != 0) {
            v = MENU_PLTT_NORMAL;
        } else {
            unsigned int t;
            if (sSelectedMenuButton == i && sMenuHighlightDelay == 0)
                t = MENU_PLTT_HIGHLIGHT;
            else
                t = MENU_PLTT_NORMAL;
            v = t;
        }
        p = (u16 *)G2S_GetBG1ScrPtr() + sSaveMenuButtonTileOffsets[i];
        for (j = 0; j < SAVE_MENU_BUTTON_TILES; j++) {
            p[0] = (p[0] & BG_SCR_TILE_MASK) | v;
            p[BG_SCR_ROW_1] = (p[BG_SCR_ROW_1] & BG_SCR_TILE_MASK) | v;
            p[BG_SCR_ROW_2] = (p[BG_SCR_ROW_2] & BG_SCR_TILE_MASK) | v;
            p[BG_SCR_ROW_3] = (p[BG_SCR_ROW_3] & BG_SCR_TILE_MASK) | v;
            p++;
        }
    }
}
/* Repaints the options menu: the flashing sound box, then the selected rows. */
void dScStage_c::PS_UpdateOptionsMenu() {
    int i;
    int j;
    int counter;
    u16 sel;
    u16 *scr;
    u16 v;

    sel = (sSoundBoxFlashTimer != 0) ? OPTIONS_PLTT_BOX_NORMAL : OPTIONS_PLTT_BOX_HIGHLIGHT;
    scr = (u16 *)G2S_GetBG1ScrPtr() + OPTIONS_SOUND_BOX_TILE_OFFSET;
    for (j = 0; j < OPTIONS_SOUND_BOX_TILES; j++) {
        scr[0] = (scr[0] & BG_SCR_TILE_MASK) | sel;
        scr[BG_SCR_ROW_1] = (scr[BG_SCR_ROW_1] & BG_SCR_TILE_MASK) | sel;
        scr[BG_SCR_ROW_2] = (scr[BG_SCR_ROW_2] & BG_SCR_TILE_MASK) | sel;
        scr[BG_SCR_ROW_3] = (scr[BG_SCR_ROW_3] & BG_SCR_TILE_MASK) | sel;
        scr++;
    }

    for (j = 0; j < OPTIONS_NUM_ROWS; j++) {
        scr = (u16 *)G2S_GetBG1ScrPtr() + sOptionsMenuButtonTileOffsets[j];
        v = (sSelectedMenuButton == j) ? OPTIONS_PLTT_ROW_HIGHLIGHT : OPTIONS_PLTT_ROW_NORMAL;
        counter = 0;
        for (; counter < OPTIONS_ROW_TILES; counter++) {
            scr[0] = (scr[0] & BG_SCR_TILE_MASK) | v;
            scr[BG_SCR_ROW_1] = (scr[BG_SCR_ROW_1] & BG_SCR_TILE_MASK) | v;
            scr++;
        }
    }

    for (i = 0; i < OPTIONS_NUM_BACKLIGHT_BUTTONS; i++) {
        scr = (u16 *)G2S_GetBG1ScrPtr() + sBacklightButtonTileOffsets[i];
        v = (sSelectedBacklightButton == i && sBacklightFlashTimer == 0) ? OPTIONS_PLTT_BOX_HIGHLIGHT : OPTIONS_PLTT_BOX_NORMAL;
        counter = 0;
        for (; counter < OPTIONS_BACKLIGHT_BUTTON_TILES; counter++) {
            scr[0] = (scr[0] & BG_SCR_TILE_MASK) | v;
            scr[BG_SCR_ROW_1] = (scr[BG_SCR_ROW_1] & BG_SCR_TILE_MASK) | v;
            scr[BG_SCR_ROW_2] = (scr[BG_SCR_ROW_2] & BG_SCR_TILE_MASK) | v;
            scr[BG_SCR_ROW_3] = (scr[BG_SCR_ROW_3] & BG_SCR_TILE_MASK) | v;
            scr++;
        }
    }
}
/* Highlights the selected one of the sNumMenuButtons menu buttons (all plain when b). */
void dScStage_c::UpdateMenuButtons(bool b) {
    int i;
    for (i = 0; i < sNumMenuButtons; i++) {
        unsigned int v;
        int j;
        u16 *p;
        p = (u16 *)G2S_GetBG1ScrPtr() + sMenuButtonTileOffsets[i];
        if (b == 0) {
            if (sSelectedMenuButton == i && sMenuHighlightDelay == 0) {
                v = MENU_PLTT_HIGHLIGHT;
            } else {
                v = MENU_PLTT_NORMAL;
            }
            /* Kept (#821 r82): without this no-op narrowing, or with v
               retyped u16, UpdateMenuButtons is 0x140 of 0x148. */
            v = (u16)v;
        } else {
            v = MENU_PLTT_NORMAL;
        }
        if (gGamePaused != GAME_PAUSE_NONE) {
            u8 t = (sPauseState + (u8)-PAUSE_STATE_CONTROLS_INIT);
            if (t <= PAUSE_STATE_CONTROLS - PAUSE_STATE_CONTROLS_INIT) {
                v = (u16)(v + CONTROLS_PLTT_SHIFT);
            }
        }
        for (j = 0; j < BG_SCR_WIDTH_TILES; j++) {
            p[0] = (p[0] & BG_SCR_TILE_MASK) | v;
            p[BG_SCR_ROW_1] = (p[BG_SCR_ROW_1] & BG_SCR_TILE_MASK) | v;
            p[BG_SCR_ROW_2] = (p[BG_SCR_ROW_2] & BG_SCR_TILE_MASK) | v;
            p[BG_SCR_ROW_3] = (p[BG_SCR_ROW_3] & BG_SCR_TILE_MASK) | v;
            p++;
        }
    }
}
/* Static, like the rest of the PS_ group: restarts the timer, unpauses or
 * stops the music and clears the blend registers, all through globals. */
void dScStage_c::PS_Cleanup() {
    if (sPausedDuringTimer) {
        gRaceTimer.StartTimer();
        sPausedDuringTimer = 0;
    }
    gMainScreenLayers &= ~(DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3);
    gSubScreenLayers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1);
    if (sStopMusicDuringFade == 0)
        Sound::UnpauseMusic();
    else
        Sound::StopLoadedMusic_Layer1(MUSIC_FADE_FRAMES);
    sPauseInputLockout = PAUSE_INPUT_LOCKOUT_FRAMES;
    G2_BlendNone();
    G2S_BlendNone();
    sStopMusicDuringFade = 0;
    gGamePaused = GAME_PAUSE_NONE;
}
// Pen-down edge on a held touch.
static inline int IsTouchPressed(u8 held, u8 slot) {
    return held != 0 && gTouchInfo[slot].edge != 0;
}
/* Pause-screen update. */
/* Kept, measured (#821, 2026-11-16): without opt_common_subs off the body is
 * 0x30a8 against 0x30ac, 33 hunks and 2907 of 3115 words aligned. */
/* Kept (#821 r79): the back-button test as IsTouchPressed(a0, slot) or as a0 != 0 && edge != 0
   brings PS_Update to its 0x30ac but 916 words off, against 765 for the nested ifs without the
   pragma. */
#pragma opt_common_subs off
/* Per frame of the pause screen: the arrow, sound-box and highlight timers, then its states. */
void dScStage_c::PS_Update() {
    u8 found;
    u8 changed;
    s32 pressed;

    if (sPauseArrowPressTimer != 0) {
        sPauseArrowPressTimer = sPauseArrowPressTimer - gFrameStep;
        if (sPauseArrowPressTimer == 0)
            sPressedPauseArrow = 0;
    }
    if (sSoundBoxFlashTimer != 0) {
        sSoundBoxFlashTimer = sSoundBoxFlashTimer - gFrameStep;
        if (sSoundBoxFlashTimer == 0)
            dScStage_c::PS_UpdateOptionsMenu();
    }
    if (sMenuHighlightDelay != 0) {
        sMenuHighlightDelay = sMenuHighlightDelay - gFrameStep;
        if (sMenuHighlightDelay == 0) {
            u8 st = sPauseState;
            if (st == PAUSE_STATE_CONTROLS || st == PAUSE_STATE_OPTIONS) {
                if (sOkBackRowPressed != 0) {
                    sOkBackRowPressed = 0;
                    dScStage_c::PS_UpdateOkAndBackButtons(0);
                } else if (st == PAUSE_STATE_CONTROLS) {
                    dScStage_c::UpdateMenuButtons(0);
                }
            } else if ((u8)(st + (u8)-PAUSE_STATE_DONT_SAVE) <= PAUSE_STATE_DONT_SAVE_DONE - PAUSE_STATE_DONT_SAVE) {
                dScStage_c::PS_UpdateSaveMenu(0);
            } else {
                dScStage_c::UpdateMenuButtons(0);
            }
        }
    }
    if (sBacklightFlashTimer != 0) {
        sBacklightFlashTimer = sBacklightFlashTimer - gFrameStep;
        if (sBacklightFlashTimer == 0)
            dScStage_c::PS_UpdateOptionsMenu();
    }
    if (sOptionsRepaintTimer != 0) {
        sOptionsRepaintTimer = sOptionsRepaintTimer - gFrameStep;
        if (sOptionsRepaintTimer == 0)
            dScStage_c::PS_UpdateOptionsMenu();
    }
    if (sMenuWaitTimer != 0) {
        sMenuWaitTimer = sMenuWaitTimer - gFrameStep;
        return;
    }

    {
        u8 nxt = sNextPauseState;
        u8 cur = sPauseState;
        if (cur != nxt)
            sPauseState = nxt;
    }

    switch (sPauseState) {
    case PAUSE_STATE_CASTLE_INIT: {
        u8 i;
        G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6000,
                          GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
        G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                         GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
        G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8000,
                             GX_BG_CHARBASE_0x10000);
        i = 0;
        do {
            if (CountStarsCollectedInLevelToDisplay(i) != 0)
                break;
            i = (i + 1);
        } while (i < PAUSE_PAGE_TOTAL);
        if (i == PAUSE_PAGE_TOTAL) {
            sPauseDisplayedCourse = i;
            sCourseArrowsHidden = 1;
        } else {
            if (SublevelToLevel(gLastCourseSublevel) >= COURSE_KOOPA1) {
                sPauseDisplayedCourse = COURSE_KOOPA1;
            } else {
                sPauseDisplayedCourse = SublevelToLevel(gLastCourseSublevel);
            }
            sCourseArrowsHidden = 0;
        }
        Message::Display(sCourseNameMessageIds[sPauseDisplayedCourse]);
        sMenuButtonTileOffsets[0] = MENU_ROW_TILES(MENU_TOP_CASTLE_PAGE, 0);
        sMenuButtonTileOffsets[1] = MENU_ROW_TILES(MENU_TOP_CASTLE_PAGE, 1);
        sMenuButtonTileOffsets[PAUSE_BUTTON_OPTIONS] = MENU_ROW_TILES(MENU_TOP_CASTLE_PAGE, PAUSE_BUTTON_OPTIONS);
        sMenuButtonTileOffsets[PAUSE_BUTTON_QUIT] = MENU_ROW_TILES(MENU_TOP_CASTLE_PAGE, PAUSE_BUTTON_QUIT);
        sNumMenuButtons = PAUSE_NUM_BUTTONS;
        sSelectedMenuButton = 0;
        dScStage_c::UpdateMenuButtons(1);
        sOkBackRowPressed = 0;
        dScStage_c::PS_UpdateOkAndBackButtons(1);
        SetBg1Offset(0, 0);
        SetBg2Offset(0, 0);
        SetBg3Offset(0, 0);
        SetSubBg0Offset(0, 0);
        SetSubBg1Offset(0, 0);
        gMainScreenLayers |= DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;
        gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1;
        sNextPauseState = PAUSE_STATE_CASTLE;
        return;
    }
    case PAUSE_STATE_CASTLE: {
        if (sPauseInputLockout != 0)
            return;
        {
            int touched = 0;
            u8 slot = gActivePlayerSlot;
            if (gTouchInfo[slot].held != 0) {
                if (gTouchInfo[slot].edge != 0)
                    touched = 1;
            }
            if (!touched) {
                if (IsButtonInputValid() == 0)
                    return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_CASTLE_PAGE, 0)) < MENU_BUTTON_HEIGHT) ||
                (sSelectedMenuButton == PAUSE_BUTTON_CONTINUE && IsButtonInputValid() != 0)) {
                if (sSelectedMenuButton == PAUSE_BUTTON_CONTINUE)
                    sMenuHighlightDelay = gFrameStep << 2;
                sSelectedMenuButton = PAUSE_BUTTON_CONTINUE;
                sMenuWaitTimer = gFrameStep << 3;
                dScStage_c::UpdateMenuButtons(0);
                gGamePaused = GAME_PAUSE_CLOSING;
                Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_OFF);
                if ((u8)(gTouchInfo[gActivePlayerSlot].x - 40) < 176) // unused: both paths return; x 40..215
                    return;
                return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_CASTLE_PAGE, 1)) < MENU_BUTTON_HEIGHT) ||
                (sSelectedMenuButton == PAUSE_BUTTON_CONTROLS && IsButtonInputValid() != 0)) {
                if (sSelectedMenuButton == PAUSE_BUTTON_CONTROLS)
                    sMenuHighlightDelay = gFrameStep << 2;
                sSelectedMenuButton = PAUSE_BUTTON_CONTROLS;
                dScStage_c::UpdateMenuButtons(0);
                sMenuWaitTimer = gFrameStep << 3;
                sNextPauseState = PAUSE_STATE_CONTROLS_INIT;
                Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_KEY);
                if ((u8)(gTouchInfo[gActivePlayerSlot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                    return;
                return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_CASTLE_PAGE, PAUSE_BUTTON_OPTIONS)) < MENU_BUTTON_HEIGHT) ||
                (sSelectedMenuButton == PAUSE_BUTTON_OPTIONS && IsButtonInputValid() != 0)) {
                if (sSelectedMenuButton == PAUSE_BUTTON_OPTIONS)
                    sMenuHighlightDelay = gFrameStep << 2;
                sSelectedMenuButton = PAUSE_BUTTON_OPTIONS;
                dScStage_c::UpdateMenuButtons(0);
                sMenuWaitTimer = gFrameStep << 3;
                sNextPauseState = PAUSE_STATE_OPTIONS_INIT;
                Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_OPTION);
                if ((u8)(gTouchInfo[gActivePlayerSlot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                    return;
                return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_CASTLE_PAGE, PAUSE_BUTTON_QUIT)) < MENU_BUTTON_HEIGHT) ||
                (sSelectedMenuButton == PAUSE_BUTTON_QUIT && IsButtonInputValid() != 0)) {
                if (sSelectedMenuButton == PAUSE_BUTTON_QUIT)
                    sMenuHighlightDelay = gFrameStep << 2;
                sSelectedMenuButton = PAUSE_BUTTON_QUIT;
                sMenuWaitTimer = gFrameStep << 3;
                dScStage_c::UpdateMenuButtons(0);
                sNextPauseState = PAUSE_STATE_QUIT_INIT;
                Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_QUIT);
                if ((u8)(gTouchInfo[gActivePlayerSlot].x - 40) < 176) // unused: both paths return; x 40..215
                    return;
                return;
            }
        }
        if (sCourseArrowsHidden != 0)
            return;
        {
            found = 0;
            changed = 0;
            do {
                u8 sl2;
                u8 a;
                u8 vx;
                pressed = 0;
                sl2 = gActivePlayerSlot;
                {
                    u8 aa = gTouchInfo[sl2].held;
                    a = aa;
                }
                if ((a != 0) && (gTouchInfo[sl2].edge != 0)) {
                    pressed = 1;
                }
                if ((pressed != 0) && ((vx = gTouchInfo[sl2].x) < PAUSE_ARROW_ZONE_WIDTH) &&
                    (gTouchInfo[sl2].y < PAUSE_ARROW_ZONE_HEIGHT)) {
                    sPauseDisplayedCourse = (sPauseDisplayedCourse - 1);
                    changed = 1;
                    if (sPauseDisplayedCourse == PAUSE_PAGE_UNDERFLOW)
                        sPauseDisplayedCourse = PAUSE_PAGE_TOTAL;
                    /* Kept (#821 r84): sPauseArrowPressTimer stored directly -> 8 bytes shorter.
                       Kept (#821 r93): the ROM keeps a dead `cmp #0x38` on vx here; the same
                       test as a ?: or if/else around two identical stores folds it (8 short). */
                    {
                        u8 *p0 = &sPauseArrowPressTimer;
                        u8 *p1 = &sPauseArrowPressTimer;
                        u8 *p = ((vx & 0xff) < PAUSE_ARROW_ZONE_WIDTH) ? p0 : p1; // vx as a byte, as the ROM compares it
                        sPressedPauseArrow = PAUSE_ARROW_PREV_PAGE;
                        *p = (gFrameStep * PAUSE_ARROW_PRESS_FRAMES);
                    }
                } else {
                    if (IsTouchPressed(a, sl2)) {
                        if (((u8)(gTouchInfo[sl2].x - PAUSE_ARROW_RIGHT_ZONE_X) < PAUSE_ARROW_ZONE_WIDTH) && (gTouchInfo[sl2].y < PAUSE_ARROW_ZONE_HEIGHT)) {
                            sPauseDisplayedCourse = (sPauseDisplayedCourse + 1);
                            sPressedPauseArrow = PAUSE_ARROW_NEXT_PAGE;
                            changed = 1;
                            if (sPauseDisplayedCourse == PAUSE_NUM_PAGES) {
                                sPauseDisplayedCourse = 0;
                            }
                            sPauseArrowPressTimer = (gFrameStep * PAUSE_ARROW_PRESS_FRAMES);
                        }
                    }
                }
                if ((sPauseDisplayedCourse == PAUSE_PAGE_TOTAL) ||
                    (CountStarsCollectedInLevelToDisplay(sPauseDisplayedCourse) != 0)) {
                    found = 1;
                    if (sPressedPauseArrow == PAUSE_ARROW_PREV_PAGE) {
                        Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_CURSOR_L);
                    } else if (sPressedPauseArrow == PAUSE_ARROW_NEXT_PAGE) {
                        Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_CURSOR_R);
                    }
                }
            } while (found == 0);
        }
        if (changed == 0)
            return;
        Message::DisplayText(sCourseNameMessageIds[sPauseDisplayedCourse]);
        return;
    }
    case PAUSE_STATE_COURSE_INIT: {
        G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6000,
                          GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
        G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8000,
                             GX_BG_CHARBASE_0x10000);
        sNextPauseState = PAUSE_STATE_COURSE;
        sPauseDisplayedCourse = SublevelToLevel(gCurrentSublevel);
        Message::DisplayPauseText(MSG_PAUSE_COURSE, sPauseDisplayedCourse);
        sMenuButtonTileOffsets[0] = MENU_ROW_TILES(MENU_TOP_COURSE_PAGE, 0);
        sMenuButtonTileOffsets[1] = MENU_ROW_TILES(MENU_TOP_COURSE_PAGE, 1);
        sMenuButtonTileOffsets[PAUSE_BUTTON_OPTIONS] = MENU_ROW_TILES(MENU_TOP_COURSE_PAGE, PAUSE_BUTTON_OPTIONS);
        sMenuButtonTileOffsets[PAUSE_BUTTON_EXIT_COURSE] = MENU_ROW_TILES(MENU_TOP_COURSE_PAGE, PAUSE_BUTTON_EXIT_COURSE);
        sNumMenuButtons = PAUSE_NUM_BUTTONS;
        sSelectedMenuButton = 0;
        dScStage_c::UpdateMenuButtons(1);
        SetBg3Offset(0, 0);
        gMainScreenLayers |= DISPLAY_LAYER_BG3;
        if (CanLocalPlayerPause() != 0 && gPlayerHealth[gLocalPlayerId] != 0) {
            SetBg2Offset(0, 0);
            SetSubBg0Offset(0, 0);
            SetSubBg1Offset(0, 0);
            gMainScreenLayers |= DISPLAY_LAYER_BG2;
            gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1;
            return;
        }
        sNextPauseState = PAUSE_STATE_NO_MENU;
        return;
    }
    case PAUSE_STATE_COURSE: {
        if (sPauseInputLockout != 0)
            return;
        {
            int touched = 0;
            u8 slot = gActivePlayerSlot;
            if (gTouchInfo[slot].held != 0) {
                if (gTouchInfo[slot].edge != 0)
                    touched = 1;
            }
            if (!touched) {
                if (IsButtonInputValid() == 0)
                    return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_COURSE_PAGE, 0)) < MENU_BUTTON_HEIGHT) ||
                (sSelectedMenuButton == PAUSE_BUTTON_CONTINUE && IsButtonInputValid() != 0)) {
                if (sSelectedMenuButton == PAUSE_BUTTON_CONTINUE)
                    sMenuHighlightDelay = gFrameStep << 2;
                sSelectedMenuButton = PAUSE_BUTTON_CONTINUE;
                dScStage_c::UpdateMenuButtons(0);
                sMenuWaitTimer = gFrameStep << 3;
                gGamePaused = GAME_PAUSE_CLOSING;
                Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_OFF);
                if ((u8)(gTouchInfo[gActivePlayerSlot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                    return;
                return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_COURSE_PAGE, 1)) < MENU_BUTTON_HEIGHT) ||
                (sSelectedMenuButton == PAUSE_BUTTON_CONTROLS && IsButtonInputValid() != 0)) {
                if (sSelectedMenuButton == PAUSE_BUTTON_CONTROLS)
                    sMenuHighlightDelay = gFrameStep << 2;
                sSelectedMenuButton = PAUSE_BUTTON_CONTROLS;
                dScStage_c::UpdateMenuButtons(0);
                sMenuWaitTimer = gFrameStep << 3;
                sNextPauseState = PAUSE_STATE_CONTROLS_INIT;
                Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_KEY);
                if ((u8)(gTouchInfo[gActivePlayerSlot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                    return;
                return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_COURSE_PAGE, PAUSE_BUTTON_OPTIONS)) < MENU_BUTTON_HEIGHT) ||
                (sSelectedMenuButton == PAUSE_BUTTON_OPTIONS && IsButtonInputValid() != 0)) {
                if (sSelectedMenuButton == PAUSE_BUTTON_OPTIONS)
                    sMenuHighlightDelay = gFrameStep << 2;
                sSelectedMenuButton = PAUSE_BUTTON_OPTIONS;
                dScStage_c::UpdateMenuButtons(0);
                sMenuWaitTimer = gFrameStep << 3;
                sNextPauseState = PAUSE_STATE_OPTIONS_INIT;
                Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_OPTION);
                if ((u8)(gTouchInfo[gActivePlayerSlot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                    return;
                return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (!((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_COURSE_PAGE, PAUSE_BUTTON_EXIT_COURSE)) < MENU_BUTTON_HEIGHT) &&
                (sSelectedMenuButton != PAUSE_BUTTON_EXIT_COURSE || IsButtonInputValid() == 0))
                return;
            if (sSelectedMenuButton == PAUSE_BUTTON_EXIT_COURSE)
                sMenuHighlightDelay = gFrameStep << 2;
            sSelectedMenuButton = PAUSE_BUTTON_EXIT_COURSE;
            dScStage_c::UpdateMenuButtons(0);
            sMenuWaitTimer = gFrameStep << 3;
            sNextPauseState = PAUSE_STATE_EXIT_COURSE;
            Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_EXIT_COURSE);
            return;
        }
    }
    case PAUSE_STATE_VS_INIT: {
        G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6800,
                          GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
        G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8000,
                             GX_BG_CHARBASE_0x10000);
        sNextPauseState = PAUSE_STATE_VS;
        Message::DisplayPauseTextVS(0);
        sMenuButtonTileOffsets[0] = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, 0);
        sMenuButtonTileOffsets[1] = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, 1);
        sMenuButtonTileOffsets[VS_PAUSE_BUTTON_QUIT] = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, VS_PAUSE_BUTTON_QUIT);
        sNumMenuButtons = VS_PAUSE_NUM_BUTTONS;
        sSelectedMenuButton = 0;
        dScStage_c::UpdateMenuButtons(1);
        if (CanLocalPlayerPause() == 0) {
            sNextPauseState = PAUSE_STATE_NO_MENU;
            return;
        }
        SetBg2Offset(0, 0);
        SetBg3Offset(0, 0);
        gMainScreenLayers |= DISPLAY_LAYER_BG2;
        gMainScreenLayers &= ~DISPLAY_LAYER_BG3;
        SetSubBg0Offset(0, 0);
        SetSubBg1Offset(0, 0);
        gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1;
        return;
    }
    case PAUSE_STATE_VS: {
        if (sPauseInputLockout != 0)
            return;
        {
            int touched = 0;
            u8 slot = gActivePlayerSlot;
            if (gTouchInfo[slot].held != 0) {
                if (gTouchInfo[slot].edge != 0)
                    touched = 1;
            }
            if (!touched) {
                if (IsButtonInputValid() == 0)
                    return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, 0)) < MENU_BUTTON_HEIGHT) ||
                (sSelectedMenuButton == VS_PAUSE_BUTTON_CONTINUE && IsButtonInputValid() != 0)) {
                if (sSelectedMenuButton == VS_PAUSE_BUTTON_CONTINUE)
                    sMenuHighlightDelay = gFrameStep << 2;
                sSelectedMenuButton = VS_PAUSE_BUTTON_CONTINUE;
                dScStage_c::UpdateMenuButtons(0);
                sMenuWaitTimer = gFrameStep << 3;
                gGamePaused = GAME_PAUSE_CLOSING;
                Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_OFF);
                if ((u8)(gTouchInfo[gActivePlayerSlot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                    return;
                return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, 1)) < MENU_BUTTON_HEIGHT) ||
                (sSelectedMenuButton == VS_PAUSE_BUTTON_EXIT_COURSE && IsButtonInputValid() != 0)) {
                if (sSelectedMenuButton == VS_PAUSE_BUTTON_EXIT_COURSE)
                    sMenuHighlightDelay = gFrameStep << 2;
                sSelectedMenuButton = VS_PAUSE_BUTTON_EXIT_COURSE;
                dScStage_c::UpdateMenuButtons(0);
                sMenuWaitTimer = gFrameStep << 3;
                sNextPauseState = PAUSE_STATE_EXIT_COURSE;
                gVsExitingCourse = 1;
                Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_EXIT_COURSE);
                return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (!((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, VS_PAUSE_BUTTON_QUIT)) < MENU_BUTTON_HEIGHT) &&
                (sSelectedMenuButton != VS_PAUSE_BUTTON_QUIT || IsButtonInputValid() == 0))
                return;
            if (sSelectedMenuButton == VS_PAUSE_BUTTON_QUIT)
                sMenuHighlightDelay = gFrameStep << 2;
            sSelectedMenuButton = VS_PAUSE_BUTTON_QUIT;
            dScStage_c::UpdateMenuButtons(0);
            sMenuWaitTimer = gFrameStep << 3;
            sNextPauseState = PAUSE_STATE_VS_QUIT;
            gVsExitingCourse = 1;
            Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_QUIT);
            return;
        }
    }
    case PAUSE_STATE_VS_QUIT: {
        dScene_c::StartSceneFade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
        gNextActorUpdateMask |= ACTOR_UPDATE_MASK_STAGE_ENDING;
        gActorUpdateMask = gNextActorUpdateMask;
        sStopMusicDuringFade = 1;
        dScStage_c::PS_Cleanup();
        return;
    }
    case PAUSE_STATE_CONTROLS_INIT: {
        G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7800,
                          GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
        if (sPausedWithSelect != 0) {
            if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
                LoadCompressedFileAt(FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_S_NSC_BIN,
                                     G2S_GetBG1ScrPtr());
            } else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN) {
                LoadCompressedFileAt(FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_I_NSC_BIN,
                                     G2S_GetBG1ScrPtr());
            } else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
                LoadCompressedFileAt(FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_G_NSC_BIN,
                                     G2S_GetBG1ScrPtr());
            } else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH) {
                LoadCompressedFileAt(FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_F_NSC_BIN,
                                     G2S_GetBG1ScrPtr());
            } else {
                LoadCompressedFileAt(FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_E_NSC_BIN,
                                     G2S_GetBG1ScrPtr());
            }
        } else {
            if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
                LoadCompressedFileAt(FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_S_NSC_BIN,
                                     G2S_GetBG1ScrPtr());
            } else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN) {
                LoadCompressedFileAt(FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_I_NSC_BIN,
                                     G2S_GetBG1ScrPtr());
            } else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
                LoadCompressedFileAt(FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_G_NSC_BIN,
                                     G2S_GetBG1ScrPtr());
            } else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH) {
                LoadCompressedFileAt(FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_F_NSC_BIN,
                                     G2S_GetBG1ScrPtr());
            } else {
                LoadCompressedFileAt(FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_E_NSC_BIN,
                                     G2S_GetBG1ScrPtr());
            }
        }
        sMenuButtonTileOffsets[0] = MENU_ROW_TILES(MENU_TOP_CASTLE_PAGE, 0);
        sMenuButtonTileOffsets[1] = MENU_ROW_TILES(MENU_TOP_CASTLE_PAGE, 1);
        sMenuButtonTileOffsets[CONTROLLER_MODE_DUAL_HAND] = MENU_ROW_TILES(MENU_TOP_CASTLE_PAGE, CONTROLLER_MODE_DUAL_HAND);
        sNumMenuButtons = CONTROLS_NUM_MODE_ROWS;
        sNextPauseState = PAUSE_STATE_CONTROLS;
        {
            u8 cur = gControllerInputs[gActivePlayerSlot].mode;
            sSelectedControllerMode = cur;
            sSelectedMenuButton = cur;
        }
        dScStage_c::UpdateMenuButtons(0);
        Message::DisplayControllerModeText(MSG_CONTROLLER_MODE);
        REG_BG2CNT = (((sSelectedControllerMode + CONTROLS_BG2_MAP_BASE) << 8) | (REG_BG2CNT & CONTROLS_BG2CNT_KEEP_MASK)) | CONTROLS_BG2CNT_CHAR_BASE;
        SetSubBg0Offset(0, 0);
        SetSubBg1Offset(0, 0);
        G2S_SetBG0Offset(0, 0);
        G2S_SetBG1Offset(0, 0);
        sBackButtonSelected = 0;
        sOkBackRowPressed = 0;
        dScStage_c::PS_UpdateOkAndBackButtons(1);
        SetBg2Offset(0, 0);
        gMainScreenLayers &= ~DISPLAY_LAYER_BG1;
        gMainScreenLayers |= DISPLAY_LAYER_BG2;
        gMainScreenLayers &= ~DISPLAY_LAYER_BG3;
        gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1;
        return;
    }
    case PAUSE_STATE_CONTROLS: {
        u8 slot;
        u8 ty;
        u8 tx;
        u8 relx;
        u8 firstw;
        if (sPauseInputLockout != 0)
            return;
        if (gTouchInfo[gActivePlayerSlot].held == 0) {
            if (IsButtonInputValid() == 0)
                return;
        }
        if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
            slot = gActivePlayerSlot;
            firstw = CONTROLS_OK_WIDTH_ES;
            tx = gTouchInfo[slot].x;
            relx = (tx - CONTROLS_OK_X_ES);
        } else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
            slot = gActivePlayerSlot;
            firstw = CONTROLS_OK_WIDTH_DE;
            tx = gTouchInfo[slot].x;
            relx = (tx - CONTROLS_OK_X_DE);
        } else {
            slot = gActivePlayerSlot;
            firstw = CONTROLS_OK_WIDTH;
            tx = gTouchInfo[slot].x;
            relx = (tx - CONTROLS_OK_X);
        }
        ty = gTouchInfo[slot].y;
        if ((u8)(ty - CONTROLS_ROW_Y(0)) < CONTROLS_ROW_HIT_HEIGHT) {
            if ((u8)(ty - CONTROLS_ROW_BUTTON_Y(0)) >= MENU_BUTTON_HEIGHT)
                return;
            if (sLastSmallButton == CONTROLS_LAST_BUTTON(CONTROLLER_MODE_STANDARD)) {
                int t = 0;
                if (gTouchInfo[slot].held != 0) {
                    if (gTouchInfo[slot].edge != 0)
                        t = 1;
                }
                if (t == 0)
                    return;
            }
            sLastSmallButton = CONTROLS_LAST_BUTTON(CONTROLLER_MODE_STANDARD);
            G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16,
                                 GX_BG_SCRBASE_0x6800, GX_BG_CHARBASE_0x10000);
            sMenuHighlightDelay = gFrameStep << 2;
            {
                u8 a = gTouchInfo[slot].held;
                if (a == 0 || (IsTouchPressed(a, slot) && sSelectedControllerMode == CONTROLLER_MODE_STANDARD)) {
                    sSelectedControllerMode = CONTROLLER_MODE_STANDARD;
                    SetControllerMode(CONTROLLER_MODE_STANDARD);
                    sMenuWaitTimer = gFrameStep << 3;
                    Sound_PlayBank2_2D(NCS_SE_MGH_KEY_DECIDE);
                    gGamePaused = GAME_PAUSE_CLOSING;
                } else {
                    sSelectedControllerMode = CONTROLLER_MODE_STANDARD;
                    sOkBackRowPressed = 0;
                    dScStage_c::PS_UpdateOkAndBackButtons(0);
                    Sound_PlayBank2_2D(NCS_SE_SYS_KEY_SELECT);
                }
                sSelectedMenuButton = CONTROLLER_MODE_STANDARD;
                dScStage_c::UpdateMenuButtons(0);
                return;
            }
        } else if ((u8)(ty - CONTROLS_ROW_Y(CONTROLLER_MODE_TOUCH)) < CONTROLS_ROW_HIT_HEIGHT) {
            if ((u8)(ty - CONTROLS_ROW_BUTTON_Y(CONTROLLER_MODE_TOUCH)) >= MENU_BUTTON_HEIGHT)
                return;
            if (sLastSmallButton == CONTROLS_LAST_BUTTON(CONTROLLER_MODE_TOUCH)) {
                int t = 0;
                if (gTouchInfo[slot].held != 0) {
                    if (gTouchInfo[slot].edge != 0)
                        t = 1;
                }
                if (t == 0)
                    return;
            }
            sLastSmallButton = CONTROLS_LAST_BUTTON(CONTROLLER_MODE_TOUCH);
            G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16,
                                 GX_BG_SCRBASE_0x7000, GX_BG_CHARBASE_0x10000);
            sMenuHighlightDelay = gFrameStep << 2;
            {
                u8 a = gTouchInfo[slot].held;
                if (a == 0 || (IsTouchPressed(a, slot) && sSelectedControllerMode == CONTROLLER_MODE_TOUCH)) {
                    sSelectedControllerMode = CONTROLLER_MODE_TOUCH;
                    SetControllerMode(CONTROLLER_MODE_TOUCH);
                    sMenuWaitTimer = gFrameStep << 3;
                    Sound_PlayBank2_2D(NCS_SE_MGH_KEY_DECIDE);
                    gGamePaused = GAME_PAUSE_CLOSING;
                } else {
                    sSelectedControllerMode = CONTROLLER_MODE_TOUCH;
                    sOkBackRowPressed = 0;
                    dScStage_c::PS_UpdateOkAndBackButtons(0);
                    Sound_PlayBank2_2D(NCS_SE_SYS_KEY_SELECT);
                }
                sSelectedMenuButton = CONTROLLER_MODE_TOUCH;
                dScStage_c::UpdateMenuButtons(0);
                return;
            }
        } else if ((u8)(ty - CONTROLS_ROW_Y(CONTROLLER_MODE_DUAL_HAND)) < CONTROLS_ROW_HIT_HEIGHT) {
            if ((u8)(ty - CONTROLS_ROW_BUTTON_Y(CONTROLLER_MODE_DUAL_HAND)) >= MENU_BUTTON_HEIGHT)
                return;
            if (sLastSmallButton == CONTROLS_LAST_BUTTON(CONTROLLER_MODE_DUAL_HAND)) {
                int t = 0;
                if (gTouchInfo[slot].held != 0) {
                    if (gTouchInfo[slot].edge != 0)
                        t = 1;
                }
                if (t == 0)
                    return;
            }
            sLastSmallButton = CONTROLS_LAST_BUTTON(CONTROLLER_MODE_DUAL_HAND);
            G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16,
                                 GX_BG_SCRBASE_0x7800, GX_BG_CHARBASE_0x10000);
            sMenuHighlightDelay = gFrameStep << 2;
            {
                u8 a = gTouchInfo[slot].held;
                if (a == 0 || (IsTouchPressed(a, slot) && sSelectedControllerMode == CONTROLLER_MODE_DUAL_HAND)) {
                    sSelectedControllerMode = CONTROLLER_MODE_DUAL_HAND;
                    SetControllerMode(CONTROLLER_MODE_DUAL_HAND);
                    sMenuWaitTimer = gFrameStep << 3;
                    Sound_PlayBank2_2D(NCS_SE_MGH_KEY_DECIDE);
                    gGamePaused = GAME_PAUSE_CLOSING;
                } else {
                    sSelectedControllerMode = CONTROLLER_MODE_DUAL_HAND;
                    sOkBackRowPressed = 0;
                    dScStage_c::PS_UpdateOkAndBackButtons(0);
                    Sound_PlayBank2_2D(NCS_SE_SYS_KEY_SELECT);
                }
                sSelectedMenuButton = CONTROLLER_MODE_DUAL_HAND;
                dScStage_c::UpdateMenuButtons(0);
                return;
            }
        } else {
            int t = 0;
            u8 touchHeld = gTouchInfo[slot].held;
            if (touchHeld != 0) {
                if (gTouchInfo[slot].edge != 0)
                    t = 1;
            }
            if ((t != 0 && relx < firstw && (u8)(ty - MENU_OK_BACK_Y) < MENU_BUTTON_HEIGHT) ||
                (sPausedWithSelect == 0 && IsTouchPressed(touchHeld, slot) &&
                 (u8)(tx - MENU_BACK_BUTTON_X) < MENU_BUTTON_HEIGHT && (u8)(ty - MENU_OK_BACK_Y) < MENU_BUTTON_HEIGHT) ||
                IsButtonInputValid() != 0) {
                if (relx < firstw && (u8)(gTouchInfo[gActivePlayerSlot].y - MENU_OK_BACK_Y) < MENU_BUTTON_HEIGHT &&
                    IsButtonInputValid() != 0) {
                    sBackButtonSelected = 0;
                } else {
                    u8 slot2 = gActivePlayerSlot;
                    if ((u8)(gTouchInfo[slot2].x - MENU_BACK_BUTTON_X) < MENU_BUTTON_HEIGHT &&
                        (u8)(gTouchInfo[slot2].y - MENU_OK_BACK_Y) < MENU_BUTTON_HEIGHT) {
                        sBackButtonSelected = 1;
                    }
                }
                sSelectedMenuButton = CONTROLS_ROW_OK_BACK;
                SetControllerMode(sSelectedControllerMode);
                sOkBackRowPressed = 1;
                sMenuHighlightDelay = gFrameStep << 2;
                dScStage_c::PS_UpdateOkAndBackButtons(0);
                sMenuWaitTimer = gFrameStep << 3;
                if (sBackButtonSelected == 0) {
                    gGamePaused = GAME_PAUSE_CLOSING;
                    Sound_PlayBank2_2D(NCS_SE_MGH_KEY_DECIDE);
                    return;
                }
                Sound_PlayBank2_2D(NCS_SE_SYS_KEY_BACK);
                if (SublevelToLevel(gCurrentSublevel) == COURSE_CASTLE) {
                    sNextPauseState = PAUSE_STATE_CASTLE_INIT;
                } else {
                    sNextPauseState = PAUSE_STATE_COURSE_INIT;
                }
                return;
            }
            sLastSmallButton = 0;
            return;
        }
    }
    case PAUSE_STATE_OPTIONS_INIT: {
        G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8000,
                          GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
        sNextPauseState = PAUSE_STATE_OPTIONS;
        sSelectedSoundMode = GetSoundMode();
        sSelectedBacklightButton = gBacklightEnabled ^ 1;
        sSelectedHiddenSetting = gOptionsHiddenSetting;
        sPressedPauseArrow = 0;
        Message::DisplayOptionsMenuText(sSelectedSoundMode + MSG_SOUND_MODES);
        sNumMenuButtons = OPTIONS_NUM_ROWS;
        sSelectedMenuButton = 0;
        dScStage_c::PS_UpdateOptionsMenu();
        sBackButtonSelected = 0;
        sOkBackRowPressed = 0;
        dScStage_c::PS_UpdateOkAndBackButtons(1);
        if (SublevelToLevel(gCurrentSublevel) == COURSE_CASTLE) {
            gMainScreenLayers &= ~DISPLAY_LAYER_BG1;
        } else {
            gMainScreenLayers &= ~DISPLAY_LAYER_BG2;
        }
        SetSubBg0Offset(0, 0);
        SetSubBg1Offset(0, 0);
        return;
    }
    case PAUSE_STATE_OPTIONS: {
        u8 slot;
        u8 ty;
        u8 tx;
        u8 relx;
        u8 firstw;
        if (gTouchInfo[gActivePlayerSlot].held == 0) {
            if (IsButtonInputValid() == 0)
                return;
        }
        if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
            slot = gActivePlayerSlot;
            firstw = OPTIONS_OK_WIDTH_ES;
            tx = gTouchInfo[slot].x;
            relx = (tx - OPTIONS_OK_X_ES);
        } else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
            slot = gActivePlayerSlot;
            firstw = OPTIONS_OK_WIDTH_DE;
            tx = gTouchInfo[slot].x;
            relx = (tx - OPTIONS_OK_X_DE);
        } else {
            slot = gActivePlayerSlot;
            firstw = OPTIONS_OK_WIDTH;
            tx = gTouchInfo[slot].x;
            relx = (tx - OPTIONS_OK_X);
        }
        if ((u8)(tx - 0x5a) < 0x14) { // sound left arrow column: x 90..109
            ty = gTouchInfo[slot].y;
            if ((u8)(ty - 46) < 20) { // left arrow row: y 46..65
                if ((u8)(tx - 0x5c) >= 0x10) // inner box: x 92..107
                    return;
                if ((u8)(ty - 0x30) >= 0x10) // inner box: y 48..63
                    return;
                if (sLastSmallButton == OPTIONS_LAST_SOUND_LEFT) {
                    int t = 0;
                    if (gTouchInfo[slot].held != 0) {
                        if (gTouchInfo[slot].edge != 0)
                            t = 1;
                    }
                    if (t == 0)
                        return;
                }
                sLastSmallButton = OPTIONS_LAST_SOUND_LEFT;
                sSelectedSoundMode = sSelectedSoundMode - 1;
                if (sSelectedSoundMode == (u8)-1)
                    sSelectedSoundMode = NUM_SOUND_MODES - 1;
                sPressedPauseArrow = OPTIONS_ARROW_LEFT;
                sPauseArrowPressTimer = gFrameStep * PAUSE_ARROW_PRESS_FRAMES;
                sSelectedMenuButton = OPTIONS_ROW_SOUND;
                Message::DisplayOptionsMenuText(sSelectedSoundMode + MSG_SOUND_MODES);
                sSoundBoxFlashTimer = OPTIONS_SOUND_BOX_FLASH_FRAMES;
                dScStage_c::PS_UpdateOptionsMenu();
                SetSoundMode(sSelectedSoundMode);
                Sound_PlayBank2_2D(NCS_SE_SYS_OPTION_SOUNDMODE);
                if ((u8)(gTouchInfo[gActivePlayerSlot].x - 92) < 16) // unused: both paths return; same x range as the inner box
                    return;
                return;
            }
        }
        {
            u8 ty2;
            int t6;
            int tmpv;
            if (((u8)(tx - 234) < 20 && (u8)((ty2 = gTouchInfo[slot].y) - 46) < 20) || // right arrow: x 234..253, y 46..65
                ((u8)(tmpv = tx - 110) < 124 && (u8)((ty2 = gTouchInfo[slot].y) - 38) < 36) || // sound box: x 110..233, y 38..73
                ((u8)(t6 = tx - 6) < 60 && (u8)((ty2 = gTouchInfo[slot].y) - 38) < 36)) { // left label: x 6..65, y 38..73
                if (!((u8)(tx - 0xec) < 0x10 && (u8)(ty2 - 0x30) < 0x10) && // pressable right arrow: x 236..251, y 48..63
                    !((u8)(tx - 0x70) < 0x78 && (u8)(ty2 - 40) < 32) && // pressable box: x 112..231, y 40..71
                    ((u8)(tx - 8) >= 0x38 || (u8)(ty2 - 0x28) >= 0x20)) // pressable left label: x 8..63, y 40..71
                    return;
                if (sLastSmallButton == OPTIONS_LAST_SOUND_RIGHT) {
                    int t = 0;
                    if (gTouchInfo[slot].held != 0) {
                        if (gTouchInfo[slot].edge != 0)
                            t = 1;
                    }
                    if (t == 0)
                        return;
                }
                sLastSmallButton = OPTIONS_LAST_SOUND_RIGHT;
                sSelectedSoundMode = sSelectedSoundMode + 1;
                if (sSelectedSoundMode == NUM_SOUND_MODES)
                    sSelectedSoundMode = 0;
                sPressedPauseArrow = OPTIONS_ARROW_RIGHT;
                sPauseArrowPressTimer = gFrameStep * PAUSE_ARROW_PRESS_FRAMES;
                sSelectedMenuButton = OPTIONS_ROW_SOUND;
                SetSoundMode(sSelectedSoundMode);
                Sound_PlayBank2_2D(NCS_SE_SYS_OPTION_SOUNDMODE);
                sSoundBoxFlashTimer = OPTIONS_SOUND_BOX_FLASH_FRAMES;
                dScStage_c::PS_UpdateOptionsMenu();
                Message::DisplayOptionsMenuText(sSelectedSoundMode + MSG_SOUND_MODES);
                {
                    u8 s3 = gActivePlayerSlot;
                    u8 x3 = gTouchInfo[s3].x;
                    if ((u8)(x3 - 0xec) < 0x10) { // x 236..251
                        if ((u8)(gTouchInfo[s3].y - 40) < 16) // y 40..55
                            return;
                    }
                    if ((u8)(x3 - 0x70) < 0x78) { // x 112..231
                        if ((u8)(gTouchInfo[s3].y - 32) < 32) // y 32..63
                            return;
                    }
                    if ((u8)(x3 - 8) < 0x38) // x 8..63
                        return;
                    return;
                }
            }
            if ((u8)tmpv < 0x3c) { // backlight-on box, tx - 110 < 60: x 110..169
                u8 ty2b = gTouchInfo[slot].y;
                if ((u8)(ty2b - 0x56) < 0x24) { // y 86..121
                    tmpv = tx - 0x70; // button x 112..167
                    if ((u8)tmpv >= OPTIONS_BACKLIGHT_BUTTON_WIDTH)
                        return;
                    tmpv = ty2b - 0x58; // button y 88..119
                    if ((u8)tmpv >= MENU_BUTTON_HEIGHT)
                        return;
                    if (sLastSmallButton == OPTIONS_LAST_BACKLIGHT_ON) {
                        int t = 0;
                        if (gTouchInfo[slot].held != 0) {
                            if (gTouchInfo[slot].edge != 0)
                                t = 1;
                        }
                        if (t == 0)
                            return;
                    }
                    sLastSmallButton = OPTIONS_LAST_BACKLIGHT_ON;
                    if (sSelectedBacklightButton != 0) {
                        Sound_PlayBank2_2D(NCS_SE_SYS_OPTION_BACKLIGHT);
                        TurnBacklightOn();
                    } else {
                        sBacklightFlashTimer = gFrameStep << 2;
                        Sound_PlayBank2_2D(NCS_SE_SYS_OPTION_BL_NOCHG);
                    }
                    sSelectedBacklightButton = 0;
                    sSelectedMenuButton = OPTIONS_ROW_BACKLIGHT;
                    dScStage_c::PS_UpdateOptionsMenu();
                    if ((u8)(gTouchInfo[gActivePlayerSlot].x - 112) < 56) // unused: x 112..167
                        return;
                    return;
                }
            }
            if ((u8)(tx - 0xae) < 0x3c) { // backlight-off box: x 174..233
                u8 ty3 = gTouchInfo[slot].y;
                if ((u8)(ty3 - 0x56) < 0x24) { // y 86..121
                    tmpv = tx - 0xb0; // button x 176..231
                    if ((u8)tmpv >= OPTIONS_BACKLIGHT_BUTTON_WIDTH)
                        return;
                    tmpv = ty3 - 0x58; // button y 88..119
                    if ((u8)tmpv >= MENU_BUTTON_HEIGHT)
                        return;
                    if (sLastSmallButton == OPTIONS_LAST_BACKLIGHT_OFF) {
                        int t = 0;
                        if (gTouchInfo[slot].held != 0) {
                            if (gTouchInfo[slot].edge != 0)
                                t = 1;
                        }
                        if (t == 0)
                            return;
                    }
                    sLastSmallButton = OPTIONS_LAST_BACKLIGHT_OFF;
                    if (sSelectedBacklightButton == 0) {
                        Sound_PlayBank2_2D(NCS_SE_SYS_OPTION_BACKLIGHT);
                        TurnBacklightOff();
                    } else {
                        sBacklightFlashTimer = gFrameStep << 2;
                        Sound_PlayBank2_2D(NCS_SE_SYS_OPTION_BL_NOCHG);
                    }
                    sSelectedBacklightButton = 1;
                    sSelectedMenuButton = OPTIONS_ROW_BACKLIGHT;
                    dScStage_c::PS_UpdateOptionsMenu();
                    if ((u8)(gTouchInfo[gActivePlayerSlot].x - 176) < 56) // unused: x 176..231
                        return;
                    return;
                }
            }
            if ((u8)t6 < 0x4c) { // backlight label box, tx - 6 < 76: x 6..81
                u8 ty4 = gTouchInfo[slot].y;
                if ((u8)(ty4 - 0x56) < 0x24) { // y 86..121
                    tmpv = tx - 8; // button x 8..79
                    if ((u8)tmpv >= OPTIONS_BACKLIGHT_FLIP_WIDTH)
                        return;
                    tmpv = ty4 - 0x58; // button y 88..119
                    if ((u8)tmpv >= MENU_BUTTON_HEIGHT)
                        return;
                    if (sLastSmallButton == OPTIONS_LAST_BACKLIGHT_FLIP) {
                        int t = 0;
                        if (gTouchInfo[slot].held != 0) {
                            if (gTouchInfo[slot].edge != 0)
                                t = 1;
                        }
                        if (t == 0)
                            return;
                    }
                    sLastSmallButton = OPTIONS_LAST_BACKLIGHT_FLIP;
                    if (sSelectedMenuButton != OPTIONS_ROW_BACKLIGHT) {
                        sSelectedMenuButton = OPTIONS_ROW_BACKLIGHT;
                        dScStage_c::PS_UpdateOptionsMenu();
                    }
                    sSelectedBacklightButton = sSelectedBacklightButton ^ 1;
                    if (sSelectedBacklightButton == 0) {
                        TurnBacklightOn();
                    } else {
                        TurnBacklightOff();
                    }
                    sBacklightFlashTimer = gFrameStep << 2;
                    dScStage_c::PS_UpdateOptionsMenu();
                    Sound_PlayBank2_2D(NCS_SE_SYS_OPTION_BACKLIGHT);
                    return;
                }
            }
            {
                int t = 0;
                if (gTouchInfo[slot].held != 0) {
                    if (gTouchInfo[slot].edge != 0)
                        t = 1;
                }
                if (t == 0 || !((relx < firstw && (u8)(gTouchInfo[slot].y - MENU_OK_BACK_Y) < MENU_BUTTON_HEIGHT) ||
                                ((u8)(tx - MENU_BACK_BUTTON_X) < MENU_BUTTON_HEIGHT && (u8)(gTouchInfo[slot].y - MENU_OK_BACK_Y) < MENU_BUTTON_HEIGHT))) {
                    if (IsButtonInputValid() == 0)
                        return;
                }
                if ((relx < firstw && (u8)(gTouchInfo[gActivePlayerSlot].y - MENU_OK_BACK_Y) < MENU_BUTTON_HEIGHT) ||
                    IsButtonInputValid() != 0) {
                    sBackButtonSelected = 0;
                } else {
                    u8 s4 = gActivePlayerSlot;
                    if ((u8)(gTouchInfo[s4].x - MENU_BACK_BUTTON_X) < MENU_BUTTON_HEIGHT && (u8)(gTouchInfo[s4].y - MENU_OK_BACK_Y) < MENU_BUTTON_HEIGHT) {
                        sBackButtonSelected = 1;
                    }
                }
                sSelectedMenuButton = OPTIONS_ROW_OK_BACK;
                sMenuWaitTimer = gFrameStep << 3;
                dScStage_c::PS_UpdateOptionsMenu();
                sOkBackRowPressed = 1;
                sMenuHighlightDelay = gFrameStep << 2;
                dScStage_c::PS_UpdateOkAndBackButtons(0);
                if (sBackButtonSelected == 0) {
                    SetSoundMode(sSelectedSoundMode);
                    if (sSelectedHiddenSetting != 0) {
                        gOptionsHiddenSetting = 1;
                    } else {
                        gOptionsHiddenSetting = 0;
                    }
                    gGamePaused = GAME_PAUSE_CLOSING;
                    Sound_PlayBank2_2D(NCS_SE_MGH_KEY_DECIDE);
                    return;
                }
                Sound_PlayBank2_2D(NCS_SE_SYS_OPTION_BACK);
                if (SublevelToLevel(gCurrentSublevel) == COURSE_CASTLE) {
                    sNextPauseState = PAUSE_STATE_CASTLE_INIT;
                } else {
                    sNextPauseState = PAUSE_STATE_COURSE_INIT;
                }
                return;
            }
        }
    }
    case PAUSE_STATE_NO_MENU: {
        if (IsButtonInputValid() == 0)
            return;
        sMenuHighlightDelay = gFrameStep << 2;
        gGamePaused = GAME_PAUSE_CLOSING;
        Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_OFF);
        return;
    }
    case PAUSE_STATE_QUIT_INIT: {
        G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6800,
                          GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
        Message::DisplaySaveMenuText(MSG_QUIT_MENU);
        sMenuButtonTileOffsets[0] = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, 0);
        sMenuButtonTileOffsets[1] = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, 1);
        sMenuButtonTileOffsets[QUIT_BUTTON_DONT_SAVE] = MENU_ROW_TILES(MENU_TOP_3_BUTTONS, QUIT_BUTTON_DONT_SAVE);
        sNumMenuButtons = QUIT_NUM_BUTTONS;
        sSelectedMenuButton = 0;
        dScStage_c::UpdateMenuButtons(1);
        SetSubBg0Offset(0, 0);
        SetSubBg1Offset(0, 0);
        sNextPauseState = PAUSE_STATE_QUIT;
        return;
    }
    case PAUSE_STATE_QUIT: {
        {
            int touched = 0;
            u8 slot = gActivePlayerSlot;
            if (gTouchInfo[slot].held != 0) {
                if (gTouchInfo[slot].edge != 0)
                    touched = 1;
            }
            if (!touched) {
                if (IsButtonInputValid() == 0)
                    return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, 0)) < MENU_BUTTON_HEIGHT) ||
                (sSelectedMenuButton == QUIT_BUTTON_CONTINUE && IsButtonInputValid() != 0)) {
                if (sSelectedMenuButton == QUIT_BUTTON_CONTINUE)
                    sMenuHighlightDelay = gFrameStep << 2;
                sSelectedMenuButton = QUIT_BUTTON_CONTINUE;
                dScStage_c::UpdateMenuButtons(0);
                sMenuWaitTimer = gFrameStep << 3;
                gGamePaused = GAME_PAUSE_CLOSING;
                Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_OFF);
                if ((u8)(gTouchInfo[gActivePlayerSlot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                    return;
                return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, 1)) < MENU_BUTTON_HEIGHT) ||
                (sSelectedMenuButton == QUIT_BUTTON_SAVE && IsButtonInputValid() != 0)) {
                if (sSelectedMenuButton == QUIT_BUTTON_SAVE)
                    sMenuHighlightDelay = gFrameStep << 2;
                sSelectedMenuButton = QUIT_BUTTON_SAVE;
                dScStage_c::UpdateMenuButtons(0);
                sMenuWaitTimer = gFrameStep << 3;
                sNextPauseState = PAUSE_STATE_SAVE_INIT;
                Sound_PlayBank2_2D(NCS_SE_SYS_QUIT_WITH_SAVE);
                if ((u8)(gTouchInfo[gActivePlayerSlot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                    return;
                return;
            }
        }
        {
            u8 slot = gActivePlayerSlot;
            if (!((u8)(gTouchInfo[slot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH && (u8)(gTouchInfo[slot].y - MENU_ROW_Y(MENU_TOP_3_BUTTONS, QUIT_BUTTON_DONT_SAVE)) < MENU_BUTTON_HEIGHT) &&
                (sSelectedMenuButton != QUIT_BUTTON_DONT_SAVE || IsButtonInputValid() == 0))
                return;
            if (sSelectedMenuButton == QUIT_BUTTON_DONT_SAVE)
                sMenuHighlightDelay = gFrameStep << 2;
            sSelectedMenuButton = QUIT_BUTTON_DONT_SAVE;
            dScStage_c::UpdateMenuButtons(0);
            sMenuWaitTimer = gFrameStep << 3;
            sNextPauseState = PAUSE_STATE_DONT_SAVE_INIT;
            Sound_PlayBank2_2D(NCS_SE_SYS_QUIT_WITHOUT_SAVE);
            if ((u8)(gTouchInfo[gActivePlayerSlot].x - MENU_BUTTON_X) < MENU_BUTTON_WIDTH)
                return;
            return;
        }
    }
    case PAUSE_STATE_SAVE_INIT: {
        G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7000,
                          GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
        sNextPauseState = PAUSE_STATE_SAVING;
        Message::DisplaySaveStatusText(MSG_SAVING);
        gMainScreenLayers &= ~DISPLAY_LAYER_BG1;
        sSaveMenuTimer = SAVE_STATUS_FRAMES;
        return;
    }
    case PAUSE_STATE_SAVING: {
        if (sSaveMenuTimer == 0)
            return;
        if (sSaveMenuTimer == SAVE_STATUS_FRAMES)
            SaveData::SaveCurrentFile();
        if (sSaveMenuTimer == SAVE_STATUS_FRAMES / 2)
            Message::DisplaySaveStatusText(MSG_SAVED);
        sSaveMenuTimer = sSaveMenuTimer - gFrameStep;
        if (sSaveMenuTimer != 0)
            return;
        if (sSelectedMenuButton != QUIT_BUTTON_SAVE) {
            gGamePaused = GAME_PAUSE_CLOSING;
            return;
        }
        dScene_c::StartSceneFade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
        sStopMusicDuringFade = 1;
        dScStage_c::PS_Cleanup();
        gNextActorUpdateMask |= ACTOR_UPDATE_MASK_STAGE_ENDING;
        gActorUpdateMask = gNextActorUpdateMask;
        Sound::StopLoadedMusic_Layer1(MUSIC_QUIT_FADE_FRAMES);
        return;
    }
    case PAUSE_STATE_DONT_SAVE_INIT: {
        G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8800,
                          GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
        sNextPauseState = PAUSE_STATE_DONT_SAVE;
        Message::DisplayDontSaveText(MSG_DONT_SAVE);
        sSelectedMenuButton = DONT_SAVE_BUTTON_BACK;
        dScStage_c::PS_UpdateSaveMenu(1);
        return;
    }
    case PAUSE_STATE_DONT_SAVE: {
        {
            int touched = 0;
            u8 slot = gActivePlayerSlot;
            if (gTouchInfo[slot].held != 0) {
                if (gTouchInfo[slot].edge != 0)
                    touched = 1;
            }
            if (!touched) {
                if (IsButtonInputValid() == 0)
                    return;
            }
        }
        {
            u8 slot;
            u8 tx;
            int rel;
            int rely;
            slot = gActivePlayerSlot;
            tx = gTouchInfo[slot].x;
            rel = tx - DONT_SAVE_QUIT_X;
            if ((u8)rel < DONT_SAVE_BUTTON_WIDTH) {
                rely = gTouchInfo[slot].y - MENU_OK_BACK_Y;
                if ((u8)rely < MENU_BUTTON_HEIGHT) {
                    if (sSelectedMenuButton == DONT_SAVE_BUTTON_QUIT)
                        sMenuHighlightDelay = gFrameStep << 2;
                    if ((u8)rel < DONT_SAVE_BUTTON_WIDTH && (u8)rely < MENU_BUTTON_HEIGHT) {
                        sMenuWaitTimer = gFrameStep << 3;
                        sNextPauseState = PAUSE_STATE_DONT_SAVE_DONE;
                        Sound_PlayBank2_2D(NCS_SE_SYS_QUIT);
                    } else {
                        Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_CURSOR_L);
                    }
                    sSelectedMenuButton = DONT_SAVE_BUTTON_QUIT;
                    dScStage_c::PS_UpdateSaveMenu(0);
                    return;
                }
            }
            {
                rel = tx - DONT_SAVE_BACK_X;
                if ((u8)rel >= DONT_SAVE_BUTTON_WIDTH)
                    return;
                {
                    rely = gTouchInfo[slot].y - MENU_OK_BACK_Y;
                    if ((u8)rely >= MENU_BUTTON_HEIGHT)
                        return;
                    if (sSelectedMenuButton == DONT_SAVE_BUTTON_BACK)
                        sMenuHighlightDelay = gFrameStep << 2;
                    if ((u8)rel < DONT_SAVE_BUTTON_WIDTH && (u8)rely < MENU_BUTTON_HEIGHT) {
                        sMenuWaitTimer = gFrameStep << 3;
                        sNextPauseState = PAUSE_STATE_DONT_SAVE_DONE;
                        Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_OFF);
                    } else {
                        Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_CURSOR_R);
                    }
                    sSelectedMenuButton = DONT_SAVE_BUTTON_BACK;
                    dScStage_c::PS_UpdateSaveMenu(0);
                    return;
                }
            }
        }
    }
    case PAUSE_STATE_DONT_SAVE_DONE: {
        if (sSelectedMenuButton != DONT_SAVE_BUTTON_QUIT) {
            gGamePaused = GAME_PAUSE_CLOSING;
            return;
        }
        dScene_c::StartSceneFade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
        sStopMusicDuringFade = 1;
        dScStage_c::PS_Cleanup();
        gNextActorUpdateMask |= ACTOR_UPDATE_MASK_STAGE_ENDING;
        gActorUpdateMask = gNextActorUpdateMask;
        return;
    }
    case PAUSE_STATE_EXIT_COURSE: {
        if (IsVsMode() && gSessionState == SESSION_NONE) {
            dScene_c::StartSceneFade(PROFILE_ENTRY, ENTRY_START_FROM_COURSE, FADE_COLOR_BLACK);
            sStopMusicDuringFade = 1;
            dScStage_c::PS_Cleanup();
            gNextActorUpdateMask |= ACTOR_UPDATE_MASK_STAGE_ENDING;
            gActorUpdateMask = gNextActorUpdateMask;
            return;
        }
        LoadLevelNoReturn(SUBLEVEL_CASTLE_1F, 0, -1, LEVEL_RETURN_NONE);
        gNextActorUpdateMask |= ACTOR_UPDATE_MASK_STAGE_ENDING;
        gActorUpdateMask = gNextActorUpdateMask;
        sStopMusicDuringFade = 1;
        gGamePaused = GAME_PAUSE_CLOSING;
        return;
    }
    default:
        return;
    }
}
#pragma opt_common_subs on

/* Can the current player pause? Forwards to daPly_c::CanPause on the active
 * entry of the live player list (gPlayers, indexed by gLocalPlayerId).
 * dScStage_c polls it before opening the pause menu. */

int CanLocalPlayerPause(void) {
    return gPlayers[gLocalPlayerId]->CanPause();
}

/* Open the pause screen: clear the pause-menu state, pick the first page from
 * the level-clear/VS/castle situation, pause the music and darken both
 * screens. Static, like the rest of the pause-screen family -- dScStage_c::
 * Behavior calls it with nothing in r0. */
void dScStage_c::PS_Init() {
    int isVsMode;
    u8 specialPauseState;
    u8 mainLayers;
    u8 subLayers;
    int mainBlendTargets;
    int subBlendTargets;

    subLayers = gSubScreenLayers;
    if (subLayers & DISPLAY_LAYER_BG2) {
        gSubScreenLayers = subLayers & ~DISPLAY_LAYER_BG2;
        subLayers = gSubScreenLayers;
        GXS_SetVisiblePlane(subLayers);
    }

    specialPauseState = sPausedWithSelect;
    mainLayers = gMainScreenLayers;
    isVsMode = 0;

    sPauseState = PAUSE_STATE_CASTLE_INIT;
    sSelectedMenuButton = 0;
    sPauseDisplayedCourse = 0;
    sPauseUnusedFlag = 0;
    sCourseArrowsHidden = 0;
    sPauseArrowPressTimer = 0;
    sMenuWaitTimer = 0;
    sOkBackRowPressed = 0;
    sPressedPauseArrow = 0;
    sBacklightFlashTimer = 0;
    sPauseInputLockout = PAUSE_INPUT_LOCKOUT_FRAMES;
    sOptionsRepaintTimer = 0;
    sMenuHighlightDelay = 0;
    sBackButtonSelected = 0;
    sStopMusicDuringFade = 0;

    mainBlendTargets = mainLayers ^ DISPLAY_LAYER_OBJ;
    subBlendTargets = subLayers ^ DISPLAY_LAYER_OBJ;

    if (specialPauseState != 0) {
        sNextPauseState = PAUSE_STATE_CONTROLS_INIT;
    } else {
        if (gGameMode == GAME_MODE_VS)
            isVsMode = 1;
        if (isVsMode != 0 && gSessionState == SESSION_NONE) {
            sNextPauseState = PAUSE_STATE_VS_INIT;
        } else {
            if (SublevelToLevel(gCurrentSublevel) == COURSE_CASTLE)
                sNextPauseState = PAUSE_STATE_CASTLE_INIT;
            else
                sNextPauseState = PAUSE_STATE_COURSE_INIT;
        }
    }

    Sound::PauseMusic();
    G2_SetBlendBrightness(mainBlendTargets | BLEND_PLANE_BACKDROP, -MENU_BACKGROUND_DIM);
    G2S_SetBlendBrightness(subBlendTargets | BLEND_PLANE_BACKDROP, -MENU_BACKGROUND_DIM);
}

/* Whether the actor is on the minimap shown now. Always false during the
 * castle fall cutscene. */
int IsActorOnCurrentMinimap(int actor) {
    if (!IsCastleFallCutsceneRunning()) {
        unsigned char saved = *&gCurrentMinimapID;
        int r = GetMinimapID((dActor_c *)actor, -1);
        if (r == saved)
            return 1;
    }
    return 0;
}

/* Whether a button of the local player's controller mode is pressed, outside every
 * menu and screen. */
extern "C" int IsButtonInputValid(void) {
    int mode;
    int val;

    if (((gGamePaused | gLevelClearScreenActive | gVsExitScreenActive) & 0xff) == 0 && gGameOverScreenActive == 0 &&
        gVsExitScreenActive == 0) {
        mode = gSaveBlock.file.controllerMode;
        if (mode == CONTROLLER_MODE_STANDARD) {
            val = gPadDataPressed[gActivePlayerSlot * 2];
            if (val & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_SELECT | PAD_BUTTON_START))
                return 1;
        }
        if (mode == CONTROLLER_MODE_TOUCH) {
            val = gPadDataPressed[gActivePlayerSlot * 2];
            if (val & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_SELECT | PAD_BUTTON_START | PAD_BUTTON_X | PAD_BUTTON_Y))
                return 1;
        }
        if (mode == CONTROLLER_MODE_DUAL_HAND) {
            val = gPadDataPressed[gActivePlayerSlot * 2];
            if (val & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_SELECT | PAD_BUTTON_START | PAD_PLUS_KEY_MASK | PAD_BUTTON_X | PAD_BUTTON_Y))
                return 1;
        }
        return 0;
    }
    val = gPadDataPressed[gActivePlayerSlot * 2];
    if (val & (PAD_BUTTON_SELECT | PAD_BUTTON_START)) {
        sBuzzerSoundJustPlayed = 0;
        return 1;
    }
    if (val & ~(PAD_BUTTON_SELECT | PAD_BUTTON_START)) {
        if (sBuzzerSoundJustPlayed == 0) {
            Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
            sBuzzerSoundJustPlayed = 1;
        }
    } else {
        sBuzzerSoundJustPlayed = 0;
    }
    return 0;
}

/* Vtable slot 2. Every dispatcher calls it as `ldr r1,[r0]; ldr r1,[r1,#8];
   blx r1` with r0 = the callback object. The matrix at +0x4 stays zero until
   UpdateMinimap; the static initializer does not seed it. */
int dScStage_c::graphCallback_c::GraphCallback2() {
    G2S_SetBG3Affine(&matrix, originX, originY, targetX, targetY);
    return 1;
}

/* Vtable slot 1 of dScStage_c::graphCallback_c: render every particle. */
int dScStage_c::graphCallback_c::GraphCallback1() {
    Particle::RenderAll();
    return 1;
}

/* Copy a 16-byte descriptor into the callback object's matrix (+0x4) and store
   the four affine params after it. The object is one 0x24-byte object; the
   symbols.txt row sStageGraphCallbackMatrix at the matrix stays only because dsd needs a
   symbol at every relocs.txt target, and the copy's pool word points there.
   The MinimapDesc cast stays because the ROM's copy is
   a single ldm/stm block move and a struct copy of four named fields
   scalarizes. */
void UpdateMinimap(MinimapDesc *desc, u32 a, u32 b, u32 c, u32 d) {
    *(MinimapDesc *)(&sStageGraphCallback.matrix) = *desc;
    sStageGraphCallback.originX = a;
    sStageGraphCallback.originY = b;
    sStageGraphCallback.targetX = c;
    sStageGraphCallback.targetY = d;
}

/* The fader wipe array. dScStage_c::InitResources fills sWipes with
   __cxa_vec_new(7, 0x60, 8, &dFdWipe_cC1, &dFdWipe_cD1): seven objects of 0x60,
   which is sizeof(dFdWipe_c). dScStage_c::CleanupResources tears the array
   down and zeroes it. */
void StartEntranceFaderWipe(int index) {
    dFdWipe_c *f = &sWipes[index];
    dScene_c::SetFaders(f);
    f->SetToEnd();
}

/* Start the exit wipe for the current character (per-character wipe table). */
void StartExitCharacterWipe(void) {
    StartExitFaderWipe(sCharacterExitWipes[gSaveBlock.file.mCharacter]);
}

/* Starts exit wipe index (sWipes) as the scene fader. */
extern "C" void StartExitFaderWipe(int index) {
    dFdWipe_c *f = &sWipes[index];
    dScene_c::SetFaders(f);
    f->SetToStart();
}

/* Once the scene fader has stopped, forgets the active wipe and clears the
 * blending. */
extern "C" void ReleaseTransitionFaderIfIdle(void) {
    dFdBrightness_c *o = gSceneFader;
    if (o->IsBetweenStartAndEnd() == 0) {
        gTransitionFader = 0;
        G2_BlendNone();
    }
}

/* The circle wipe (sWipes[WIPE_CIRCLE]) seen through its fader vtable: slots
   3/4 (SetBackwardTime/SetForwardTime) are called here with two arguments,
   slots 8/9 are SetToEnd/SetToStart. Slots 0..2 and 5..7 are not called. */
struct WipeFader {
    virtual void w0();
    virtual void w1();
    virtual void w2();
    virtual void SetBackwardTime(int, int);
    virtual void SetForwardTime(int, int);
    virtual void w5();
    virtual void w6();
    virtual void w7();
    virtual void SetToEnd();
    virtual void SetToStart();
};
/* Opens the circle wipe over 30 frames, unless a scene fade is running. */
extern "C" void OpenCircleWipe(void) {
    if (gSceneFader->IsBetweenStartAndEnd() != 0)
        return;
    dFdWipe_c *wipe = sWipes + WIPE_CIRCLE;
    WipeFader *o2 = (WipeFader *)wipe;
    gTransitionFader = wipe;
    o2->SetToEnd();
    o2->SetBackwardTime(CIRCLE_WIPE_FRAMES, 0);
}

/* Closes the circle wipe over 30 frames, unless a scene fade is running. */
void CloseCircleWipe(void) {
    if (gSceneFader->IsBetweenStartAndEnd() != 0)
        return;
    dFdWipe_c *wipe = sWipes + WIPE_CIRCLE;
    WipeFader *o2 = (WipeFader *)wipe;
    gTransitionFader = wipe;
    o2->SetToStart();
    o2->SetForwardTime(CIRCLE_WIPE_FRAMES, 0);
}

/* Leaves the cannon view: drops the circle wipe if it is the active one. */
extern "C" void EndCannonViewWipe(void) {
    if (gTransitionFader == sWipes + WIPE_CIRCLE) {
        gTransitionFader = 0;
        G2_BlendNone();
    }
    gInCannonView = 0;
}

/* The circle wipe, past the first six wipes, seen as raw words: +0x4 and
   +0x8 are written by StartCannonViewWipe. */
typedef struct WipeEntry {
    u32 pad0;
    u32 currInterp;
    u32 speed;
} WipeEntry;

/* Enters the cannon view through the circle wipe. */
void StartCannonViewWipe(void) {
    WipeEntry *entry;
    dScene_c::SetAndStopColorFader();
    dFdWipe_c *wipe = sWipes + WIPE_CIRCLE;
    entry = (WipeEntry *)wipe;
    gTransitionFader = wipe;
    entry->currInterp = CANNON_WIPE_START_INTERP;
    entry->speed = 0;
    gInCannonView = 1;
}

/* Sends the player into Big Boo's Haunt, star 0. */
void EnterBigBoosHaunt(void) {
    LoadLevel(SUBLEVEL_TERESA_HOUSE, 0, 0, LEVEL_RETURN_NONE, 0);
}

/* Kill the player: if lives remain, leave the level as a death, otherwise
   trigger a game-over scene fade. Then the Bowser wipe and the death sound. */
extern "C" void KillPlayer(void) {
    if (gNumLives != 0)
        SetNextLevel(LEVEL_RETURN_DEATH);
    else
        dScene_c::StartSceneFade(PROFILE_GAME_OVER, 0, FADE_COLOR_BLACK);
    StartExitFaderWipe(WIPE_KOOPA);
    Sound_PlayBank2_2D(NCS_SE_SYS_KUPPA_LAUGH);
}

/* The player hit a death plane: either restart (SetNextLevel) or trigger a
   scene fade, then always exit with StartExitFaderWipe. */
void HitDeathPlane(int returnState) {
    if (gNumLives != 0 || returnState == LEVEL_RETURN_NONE)
        SetNextLevel(returnState);
    else
        dScene_c::StartSceneFade(PROFILE_GAME_OVER, 0, FADE_COLOR_BLACK);
    StartExitFaderWipe(WIPE_CIRCLE);
}

/* Exit the current level alive (SetNextLevel picks where to), then the
   character's exit wipe. */
void ExitLevel(void) {
    SetNextLevel(LEVEL_RETURN_EXIT);
    StartExitCharacterWipe();
}

/* Leaves the level the way back: the return sublevel and entrance (sLevelReturnTable,
 * or the castle grounds), else the castle grounds entrance 13. */
void SetNextLevel(int returnState) {
    int v = gCurrentSublevel;
    unsigned int i;
    struct LevelReturnEntry *p;

    if (v == SUBLEVEL_RAINBOW_MARIO) {
        if (returnState != LEVEL_RETURN_EXIT) {
            gReturnSublevel = SUBLEVEL_MAIN_CASTLE;
            gReturnEntranceId = RAINBOW_MARIO_RETURN_ENTRANCE;
        }
    } else {
        p = sLevelReturnTable;
        for (i = 0; i < NUM_LEVEL_RETURN_ENTRIES; i++) {
            if (v == p->level) {
                gReturnSublevel = p->returnLevel;
                gReturnEntranceId = p->entrance;
                break;
            }
            p++;
        }
    }

    if (gReturnSublevel < 0 || SublevelToLevel(v) == COURSE_CASTLE) {
        gNextSublevel = SUBLEVEL_MAIN_CASTLE;
        sNextEntranceId = CASTLE_FALLBACK_ENTRANCE;
    } else {
        gNextSublevel = gReturnSublevel;
        sNextEntranceId = gReturnEntranceId;
    }

    gReturnSublevel = -1;
    gNextStarId = gCurrentStarId;
    SetNextStar();
    sReturnState = returnState;
}

/* Picks star 1 for the next sublevel unless it is a course with star select, the
 * VS mode, or the star is already 1. */
void SetNextStar(void) {
    int level = SublevelToLevel(gNextSublevel);
    if (gNextStarId == 1)
        return;
    if (IsVsMode())
        return;
    if (level != -1) {
        if (level <= COURSE_RAINBOW_CRUISE)
            return;
        if (level == COURSE_EX_LUIGI)
            return;
    }
    gNextStarId = 1;
}

/* The actor death table: one 16-word row of bits per level part, indexed by
   an actor's deathTableID. */
extern "C" void DeathTable_ClearBit(s32 id) {
    if (id < 0)
        return;
    s32 level = GetLevelPart(gCurrentSublevel);
    u32 *table = sActorDeathTable[level];
    u32 bitMask = ~(1u << (id & 0x1f));
    s32 word = id >> 5;
    table[word] = table[word] & bitMask;
}

/* Marks actor id as dead in the current level part's death table. */
void DeathTable_SetBit(s32 id) {
    if (id < 0)
        return;
    s32 level = GetLevelPart(gCurrentSublevel);
    u32 *table = sActorDeathTable[level];
    s32 word = id >> 5;
    u32 val = table[word];
    u32 bitMask = 1u << (id & DEATH_TABLE_BIT_MASK);
    table[word] = val | bitMask;
}

/* Whether actor id is marked dead in the current level part's death table. */
u32 DeathTable_GetBit(s32 id) {
    if (id < 0)
        return 0;
    s32 level = GetLevelPart(gCurrentSublevel);
    u32 *table = sActorDeathTable[level];
    s32 word = id >> 5;
    s32 bit = id & DEATH_TABLE_BIT_MASK;
    u32 bitMask = 1u << bit;
    return table[word] & bitMask;
}

/* The event-flag bitfield accessors: Clear/Set/Get over the one-word event
   table sEventFlags. */
namespace Event {

/* Clears event flag bit. */
s32 ClearBit(u32 bit) {
    return sEventFlags &= ~(1 << bit);
}

/* Sets event flag bit. */
void SetBit(u32 bit) {
    sEventFlags |= 1 << bit;
}

/* Reads event flag bit. */
s32 GetBit(u32 bit) {
    return sEventFlags & (1 << bit);
}

}

/* Draws the VS "new star appeared" banner while its timer runs, blinking. */
void dScStage_c::RenderVsModeNewStar() {
    u16 timer = sVsNewStarTimer;
    if (timer == 0)
        return;
    if (gGameOverScreenActive != 0)
        return;
    sVsNewStarTimer = timer - gFrameStep;
    if (sVsNewStarTimer % VS_NEW_STAR_BLINK_PERIOD >= VS_NEW_STAR_BLINK_OFF_FRAMES) {
        if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH)
            OAM::Render(0, &OAM::VS_NEW_STAR_APPEARED_ES, STAGE_SCREEN_CENTER_X, VS_BANNER_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN)
            OAM::Render(0, &OAM::VS_NEW_STAR_APPEARED_IT, STAGE_SCREEN_CENTER_X, VS_BANNER_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN)
            OAM::Render(0, &OAM::VS_NEW_STAR_APPEARED_DE, STAGE_SCREEN_CENTER_X, VS_BANNER_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH)
            OAM::Render(0, &OAM::VS_NEW_STAR_APPEARED_FR, STAGE_SCREEN_CENTER_X, VS_BANNER_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        else
            OAM::Render(0, &OAM::VS_NEW_STAR_APPEARED, STAGE_SCREEN_CENTER_X, VS_BANNER_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        if (sVsNewStarSoundPlayed != 0)
            return;
        Sound_PlayBank2_2D(NCS_SE_SYS_ATTENTION);
        sVsNewStarSoundPlayed = 1;
        return;
    }
    sVsNewStarSoundPlayed = 0;
}

/* Shows the VS "new star" banner for 180 frames (three seconds), unless the
 * start countdown is still running. */
extern "C" void ShowVsNewStarBanner(void) {
    if (gVsCountdownNumber != 0)
        return;
    sVsNewStarTimer = VS_NEW_STAR_BANNER_FRAMES;
    sVsNewStarSoundPlayed = 0;
}

/* Draws the VS "get the star" countdown once every player has entered the level. */
void dScStage_c::RenderVsModeCountdown() {
    int count = 0;
    int i;
    for (i = 0; i < NUM_PLAYERS_MAX; i++) {
        if (gPlayers[i]) {
            if (IsLevelEntryDone(gPlayers[i]) == 1)
                count++;
        }
    }
    if ((gSceneFader)->IsAtStart() == 0)
        return;
    if (count < gSessionPlayerCount)
        return;
    if (gVsCountdownNumber != 0) {
        if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH)
            OAM::Render(0, &OAM::VS_GET_THE_STAR_ES, STAGE_SCREEN_CENTER_X, VS_BANNER_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN)
            OAM::Render(0, &OAM::VS_GET_THE_STAR_IT, STAGE_SCREEN_CENTER_X, VS_BANNER_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN)
            OAM::Render(0, &OAM::VS_GET_THE_STAR_DE, STAGE_SCREEN_CENTER_X, VS_BANNER_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH)
            OAM::Render(0, &OAM::VS_GET_THE_STAR_FR, STAGE_SCREEN_CENTER_X, VS_BANNER_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        else
            OAM::Render(0, &OAM::VS_GET_THE_STAR, STAGE_SCREEN_CENTER_X, VS_BANNER_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        OAM::Render(0, OAM::VS_RED_NUMBERS[VS_COUNTDOWN_START - gVsCountdownNumber], STAGE_SCREEN_CENTER_X, VS_COUNTDOWN_Y, -1, -1, FX32_ONE, FX32_ONE, 0,
                    -1);
        return;
    }
    if (sVsCountdownTimer == 0)
        return;
    if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH)
        OAM::Render(0, &OAM::VS_GO_ES, STAGE_SCREEN_CENTER_X, VS_COUNTDOWN_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
    else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN)
        OAM::Render(0, &OAM::VS_GO_IT, STAGE_SCREEN_CENTER_X, VS_COUNTDOWN_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
    else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN)
        OAM::Render(0, &OAM::VS_GO_DE, STAGE_SCREEN_CENTER_X, VS_COUNTDOWN_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
    else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH)
        OAM::Render(0, &OAM::VS_GO_FR, STAGE_SCREEN_CENTER_X, VS_COUNTDOWN_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
    else
        OAM::Render(0, &OAM::VS_GO, STAGE_SCREEN_CENTER_X, VS_COUNTDOWN_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
}

/* The stars all players have collected in this VS round. */
extern "C" s32 NumVsStarsObtained(void) {
    int i = 1;
    signed char sum = gNumStageStars[0];
    signed char *p;
    if (i >= gNumPlayers)
        return sum;
    p = &gNumStageStarsOfPlayer1;
    do {
        sum = (sum + *p);
        i++;
        p++;
    } while (i < gNumPlayers);
    return sum;
}

/* Gives player idx delta VS stars. */
void GiveVsStars(int idx, int delta) {
    gNumStageStars[idx] += delta;
}

/* dScStage_c::IsPauseDisabled(). Static: reads only globals, and no
 * caller sets up an object. */

int dScStage_c::IsPauseDisabled() {
    daPly_c *p = gPlayers[0];
    if (p != 0 && p->HasControl() == 0)
        return 1;
    return 0;
}

/* The level's eight spike-bomb slots (daKirai_c's mSlotIndex). */
void ClearSpikeBomb(int idx) {
    if (idx < 0)
        return;
    if (idx < MAX_SPIKE_BOMBS)
        gSpikeBombs[idx] = 0;
}

/* Records a spike bomb in the first free slot of eight; -1 when all are taken. */
extern "C" int AddSpikeBomb(dActor_c *p) {
    int i;
    for (i = 0; i < 8; i++) {
        if (gSpikeBombs[i] == 0) {
            gSpikeBombs[i] = p;
            return i;
        }
    }
    return -1;
}

/* Records the actor and type of star marker i. */
void SetStarMarker(int i, dActor_c *actor, int markerType) {
    STAR_MARKERS[i] = actor;
    gStarMarkerTypes[i] = markerType;
}

/* Opens the cannon of the current sublevel. */
extern "C" void OpenCannonInCurLevel(void) {
    OpenCannonInLevel(gCurrentSublevel);
}

/* Whether the cannon of the current sublevel is open. */
extern "C" int IsCannonOpenInCurLevel(void) {
    return IsCannonOpenInLevel(gCurrentSublevel);
}

/* Saves star starID of the current sublevel as collected. */
void CollectStarInCurLevel(s32 starID) {
    CollectStarInLevel(gCurrentSublevel, starID);
}

/* Whether star starID of the current sublevel is collected. */
s32 IsStarCollectedInCurLevel(s32 starID) {
    return IsStarCollectedInLevel(gCurrentSublevel, starID);
}

/* The red coins all players have collected. */
signed char NumRedCoins(void) {
    int i = 1;
    signed char sum = gNumRedCoins[0];
    signed char *p;
    if (i >= gNumPlayers)
        return sum;
    p = &gNumRedCoinsOfPlayer1;
    do {
        sum = (sum + *p);
        i++;
        p++;
    } while (i < gNumPlayers);
    return sum;
}

/* Gives player i amt red coins, kept between 0 and 99. */
int GiveRedCoins(int i, int amt) {
    signed char *p = &gNumRedCoins[i];
    gNumRedCoins[i] = (gNumRedCoins[i] + amt);
    int v = gNumRedCoins[i];
    if (v > MAX_NUM_RED_COINS) {
        v = MAX_NUM_RED_COINS;
        *p = v;
        return v;
    }
    if (v < 0) {
        v = 0;
        *p = v;
        return v;
    }
    return v;
}

/* The coins all players have collected. */
short NumCoins(void) {
    int i = 1;
    int n = gNumPlayers;
    short *p = gNumCoins;
    short sum = p[0];
    if (n <= 1)
        return sum;
    do {
        sum = sum + p[i];
        i++;
    } while (i < n);
    return sum;
}

/* Gives player idx amount coins, kept between 0 and 255. */
void GiveCoins(int idx, int amount) {
    short *p = gNumCoins;
    short cur = p[idx];
    short v = cur + amount;
    p[idx] = v;
    v = p[idx];
    if (v > MAX_NUM_COINS) {
        p[idx] = MAX_NUM_COINS;
    } else if (v < 0) {
        p[idx] = 0;
    }
    SpawnHundredCoinStar((char *)gPlayers[idx]);
}

/* Returns the clamped health, which daPly_c::GiveHealth hands straight back. */
extern "C" int GiveHealth(int idx, int amt) {
    int v;
    gPlayerHealth[idx] += amt;
    v = gPlayerHealth[idx];
    if (v > PLAYER_HEALTH_FULL) {
        v = PLAYER_HEALTH_FULL;
        gPlayerHealth[idx] = v;
        return v;
    }
    if (v < 0) {
        v = 0;
        gPlayerHealth[idx] = v;
    }
    return v;
}

/* Stores the level's lowest and highest collision heights, widened by 100
 * units on each side. */
extern "C" void SetLevelHeightBounds(int minY, int maxY) {
    gLevelMinY = minY;
    gLevelMaxY = maxY;
    gLevelMinY -= 100 * FX32_ONE;
    gLevelMaxY += 100 * FX32_ONE;
}

/* The save file keeps the active player's controller mode at
   gSaveBlock+0x42 (FileSaveData::controllerMode, include/SaveBlock.h). */
void InitControllerMode(int idx, u8 val) {
    gControllerInputs[idx].mode = val;
    if (idx == gActivePlayerSlot)
        gSaveBlock.file.controllerMode = val;
}

/* Sets the local player's controller mode, in the input state and the save file. */
void SetControllerMode(unsigned char mode) {
    gControllerInputs[gActivePlayerSlot].mode = mode;
    gSaveBlock.file.controllerMode = mode;
}

/* Takes the first free one of the nine minimap cap icons for an actor and a
 * character. Returns its slot, or -1 when all nine are taken. */
int ClaimMapCapIconSlot(int owner, unsigned char character) {
    int i;
    for (i = 0; i < NUM_MAP_CAP_ICONS; i++) {
        if (gMapCapIconOwners[i] == 0) {
            gMapCapIconOwners[i] = owner;
            gMapCapIconCharacters[i] = character;
            return i;
        }
    }
    return -1;
}

/* Member, not static: LoadSkybox reaches it with r0 still holding `this` and
 * no argument set up. The body reads the level record through the global at
 * rather than through a field, so the bytes cannot show the
 * `this` -- the call site is the evidence. */
int dScStage_c::GetSkyboxID() {
    unsigned int *p = (unsigned int *)sLevelInfo;
    return (p[LEVEL_INFO_SKYBOX_WORD] >> LEVEL_INFO_SKYBOX_SHIFT) & LEVEL_INFO_SKYBOX_MASK;
}

/* The level's minimap scale. */
int GetLevelMinimapScale(void) {
    return sLevelInfo->minimapScale;
}

/* The level's minimap palette file. */
int GetMinimapPaletteFile(void) {
    return sLevelInfo->minimapPaletteFile;
}

/* The level's minimap tile file. */
int GetMinimapTilesFile(void) {
    return sLevelInfo->minimapTilesFile;
}

/* sStageAreas points at mAreas (InitResources stores it). In each
   0xc-byte area record, HideArea/ShowArea toggle mShowing, and
   mBlockList heads a sorted list of these minimap-change
   records, threshold at +0, next at +0xc (the link CleanupResources walks
   when it frees them). GetMinimapID walks next from the head and answers
   minimapId for the first record whose height an actor is above. */
struct MinimapChangeNode {
    int height; /* 0x00 */
    /* 0xf from the loader becomes -1. */
    s8 minimapId; /* 0x04 */
    char pad5[3];
    /* Only LoadMinimapChangeObject reads it, to find the new list head. */
    struct MinimapChangeNode *prev; /* 0x08 */
    struct MinimapChangeNode *next; /* 0x0c */
};

/* Adds a minimap change at height val to area idx's list, kept highest first. */
void LoadMinimapChangeObject(int idx, fx32 val, s8 h) {
    struct MinimapChangeNode *nn = (MinimapChangeNode *)::operator new(sizeof(MinimapChangeNode));
    StageArea *e = &sStageAreas[idx];
    struct MinimapChangeNode *cur = (MinimapChangeNode *)e->mBlockList;
    struct MinimapChangeNode *prev = cur;
    if (cur != 0) {
        for (;;) {
            prev = cur;
            if (val > cur->height)
                break;
            cur = cur->next;
            if (cur == 0)
                break;
        }
    }
    nn->next = prev;
    if (prev == 0) {
        nn->prev = 0;
    } else {
        nn->prev = prev->prev;
        prev->prev = nn;
    }
    if (nn->prev == 0)
        e->mBlockList = nn;
    {
        int hh = h;
        nn->height = val;
        if (hh == MINIMAP_ID_UNSET_RAW)
            hh = -1;
        nn->minimapId = hh;
    }
}

/* Hides area idx. */
void HideArea(int idx) {
    sStageAreas[idx].mShowing = 0;
}

/* Shows area idx. */
void ShowArea(int idx) {
    sStageAreas[idx].mShowing = 1;
}

/* Whether area idx is shown. */
unsigned char IsAreaShowing(int idx) {
    return sStageAreas[idx].mShowing;
}

/* Hides the current area and shows areaID. */
extern "C" void ChangeArea(int areaID) {
    if (gCurrentAreaId >= 0)
        HideArea(gCurrentAreaId);
    gCurrentAreaId = areaID;
    ShowArea(areaID);
}

/* Gives delta lives, kept between 0 and 100. */
extern "C" void GiveLives(int delta) {
    int v = gNumLives + delta;
    if (v < 0)
        v = 0;
    else if (v > MAX_NUM_LIVES)
        v = MAX_NUM_LIVES;
    gNumLives = v;
}

/* The four register parameters are spelled wide because LoadLevelNoReturn
   (int, u32, u32, u32 in decl_common.h) forwards its own four with no
   narrowing; the stack-passed returnEntranceId is read back with ldrsb, so it is
   a signed byte. When it is 0 or more, the current sublevel and that entrance
   become the way back (gReturnSublevel, gReturnEntranceId): an exit passes its
   third parameter byte here, 0xff (-1) for none. */
void LoadLevel(int levelID, u32 entranceID, int starID, u32 loadMode, s8 returnEntranceId) {
    int cur;
    int chk;

    if (gNextSublevel < 0) {
        dScene_c::SetAndStopColorFader();
        gSceneColorFader.color = 0;
    }
    gNextSublevel = levelID;
    sNextEntranceId = entranceID;
    if (starID < 0)
        gNextStarId = gCurrentStarId;
    else
        gNextStarId = starID;
    SetNextStar();
    sReturnState = loadMode;
    if (returnEntranceId >= 0) {
        gReturnSublevel = gCurrentSublevel;
        gReturnEntranceId = returnEntranceId;
        chk = gCheckpointSublevel;
        if (chk < 0)
            return;
        cur = SublevelToLevel(gNextSublevel);
        chk = SublevelToLevel(chk);
        if (cur != chk) {
            gCheckpointSublevel = -1;
            return;
        }
        gNextSublevel = gCheckpointSublevel;
        sNextEntranceId = sCheckpointEntranceId;
        gNextStarId = sCheckpointStarId;
    } else {
        cur = SublevelToLevel(gCurrentSublevel);
        if (gReturnSublevel >= 0 &&
            (cur == COURSE_FIRE_LAND || cur == COURSE_DESERT_LAND || cur == COURSE_HIGH_MT)) {
            gCheckpointSublevel = gNextSublevel;
            sCheckpointEntranceId = sNextEntranceId;
            sCheckpointStarId = gNextStarId;
        } else {
            gCheckpointSublevel = -1;
        }
    }
}

/* LoadLevel with no way back: clears the return and checkpoint sublevels. */
extern "C" void LoadLevelNoReturn(int levelID, u32 entranceID, u32 starID, u32 loadMode) {
    LoadLevel(levelID, entranceID, starID, loadMode, -1);
    gReturnSublevel = -1;
    gCheckpointSublevel = -1;
}

/* Initialise the player globals: lives, health, controller mode. */
extern "C" void SetPlayerGlobals(void) {
    gNumLives = START_NUM_LIVES;
    s32 i = 0;
    do {
        u8 mode = gSaveBlock.file.controllerMode;
        gPlayerHealth[i] = PLAYER_HEALTH_FULL;
        InitControllerMode(i, mode);
        i++;
    } while (i < NUM_PLAYERS_MAX);
    /* A signed byte here: decl_common.h types it unsigned for its other readers.
       Measured (#821 r68): declared signed char, dScStarSel_c's two stores
       lose the `and #0xff` they share with gPlayerCharacters[0]. */
    /* Kept (#821 r76): no block-copy or type lever (r72-r75) applies to this scalar pin; the r68
       measurement above stands.
       Kept (#821 r80): getter tried -> a store with no read to route; `= -1` and `= 0xff` emit
       mov r3,#0xff, not mvn r3,#0. */
    *(s8 *)&gStarSelectPickedCharacter = -1;
    gCarriedYoshiEggParams = 0;
}

/* Leave the minigame menu, either back to the rec room or fading to the main
   menu. */
extern "C" void ExitMinigameMenu(void) {
    if (sReturnToRecRoom) {
        LoadLevelNoReturn(SUBLEVEL_PLAYROOM, PLAYROOM_REC_ROOM_ENTRANCE, 1, LEVEL_RETURN_NONE);
        gCurrentSublevel = SUBLEVEL_BOMBHEI_MAP;
        dScene_c::StartSceneFade(PROFILE_STAGE, 0, FADE_COLOR_WHITE);
    } else {
        dScene_c::StartSceneFade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
    }
}

/* Start the minigame menu scene; the argument says whether to return to the
   rec room afterwards. */
void StartMinigameMenu(u8 returnToRecRoom) {
    sReturnToRecRoom = returnToRecRoom;
    dScene_c::SetAndStopColorFader();
    dScene_c::StartSceneFade(PROFILE_MINIGAME, 0, FADE_COLOR_WHITE);
}

/* Set up VS mode: mark the game mode, initialise the player globals, start
   the scene fade, then reset the save data to its defaults. */
void PrepareVsMode(void) {
    gGameMode = GAME_MODE_VS;
    SetPlayerGlobals();
    dScene_c::StartSceneFade(PROFILE_STAGE, 0, FADE_COLOR_WHITE);
    SaveData::SetDefaultValues(&gSaveBlock.file);
}

/* After a game over: start again at the castle grounds. */
extern "C" void ContinueAfterGameOver(void) {
    StartFile(SUBLEVEL_MAIN_CASTLE, 0);
}

/* Start a single-player file: clear the game mode, load the level, set the
   player globals, copy the current character to gPlayerCharacters, one player,
   clear the star/level flags, then start the scene fade. */
extern "C" void StartFile(s8 levelID, u8 entranceID) {
    gGameMode = GAME_MODE_ADVENTURE;
    LoadLevelNoReturn(levelID, entranceID, 1, LEVEL_RETURN_NONE);
    SetPlayerGlobals();
    gPlayerCharacters[0] = gSaveBlock.file.mCharacter;
    SetNumPlayers(1);
    gLastCourseSublevel = SUBLEVEL_BOMBHEI_MAP;
    gCollectedStarId = 0;
    dScene_c::StartSceneFade(PROFILE_STAGE, 0, FADE_COLOR_WHITE);
}

/* Whether the level starts with the far camera (bit 0 of its camera flags). */
int StartWithFarCamera(void) {
    return (sLevelInfo->cameraFlags & 1) != 0;
}

/* The star camera setting idx: one nibble of gStarCameraSettings. */
unsigned char GetStarCameraSetting(int idx) {
    return (gStarCameraSettings >> (idx * STAR_CAMERA_SETTING_BITS)) & STAR_CAMERA_SETTING_MASK;
}

/* The minimap scale of minimap idx, 0xa00 when it has none. */
int GetMinimapScale(int idx) {
    if (idx >= 0) {
        if (idx < sNumMinimapScaleObjs)
            return sMinimapScaleObjs[idx];
    }
    return FX32_CONST(0.625);
}

/* The six table setters below each store a pointer and its count. Each is
   called by one LevelObjects loader with that object type's table:
   LoadMinimapScaleObjects, LoadMinimapTileObjects, LoadFogObjects,
   LoadTeleportDestObjects, LoadViewObjects and LoadEntranceObjects.
   InitResources zeroes every count but the entrances' before the level's
   objects load. */
void SetMinimapScaleObjs(short *table, int count) {
    sMinimapScaleObjs = table;
    sNumMinimapScaleObjs = count;
}

/* The minimap for an actor: its area's height bands, read at the actor's
   height, or the level's own map when the area has none. */
int GetMinimapID(dActor_c *actor, int arg) {
    int idx = actor->mAreaId;
    StageArea *areas;
    int val;
    struct MinimapChangeNode *node;
    if (idx < 0)
        idx = gCurrentAreaId;
    areas = sStageAreas;
    if (areas != 0) {
        node = (MinimapChangeNode *)areas[idx].mBlockList;
        if (node != 0) {
            val = actor->mPos.y;
            while (node != 0) {
                int d = val - node->height;
                if (d > 0) {
                    if (arg >= 0 && d < FX32_CONST(200))
                        return arg;
                    break;
                }
                node = node->next;
            }
            if (node != 0)
                return node->minimapId;
        }
    }
    return sLevelInfo->entries[idx].minimapId;
}

/* Records the level's minimap tile objects. */
void SetMinimapTileObjs(u16 *table, int count) {
    gMinimapTileObjs = table;
    gNumMinimapTileObjs = count;
}

/* Records the level's fog objects. */
void SetFogObjs(char *table, int count) {
    sFogObjs = table;
    sNumFogObjs = count;
}

/* The level's teleport destinations, eight bytes apart. */
struct ObjTeleport {
    int a;
    int b;
};
/* Teleport destination i of the level. */
struct ObjTeleport *GetTeleportDestObj(int i) {
    return (ObjTeleport *)sTeleportDestObjs + i;
}

/* Records the level's teleport destinations. */
void SetTeleportDestObjs(void *table, int count) {
    sTeleportDestObjs = table;
    sNumTeleportDestObjs = count;
}

/* The level's camera view records, 0xe bytes apart. */
struct ViewObj {
    unsigned char d[0xe];
};
/* View object idx of the level. */
struct ViewObj *GetViewObj(int idx) {
    return &((ViewObj *)sViewObjs)[idx];
}

/* Records the level's view objects. */
void SetViewObjs(void *table, int count) {
    sViewObjs = table;
    gNumViewObjs = count;
}

/* Records the level's entrance table. */
void LVL_Overlay::StandardEntry::SetEntranceObjs(int count) {
    sEntranceObjs = this;
    sNumEntranceObjs = count;
}

/* Ask the level record which skybox to use and, if there is one, allocate a
 * dExtSimpleModel_c, construct it and load the file for that ID. mSkyboxModel is typed in
 * include/dScStage_c.h because of this store and the virtual destroy in
 * CleanupResources.
 */
void dScStage_c::LoadSkybox() {
    u32 skyboxID = GetSkyboxID();
    if (!skyboxID)
        return;
    mSkyboxModel = new dExtSimpleModel_c;
    u16 fileID = sSkyboxFileIds[skyboxID - 1];
    mSkyboxModel->LoadAndSetFile(fileID, 0, SKYBOX_POLYGON_ID);
}

struct Inner {
    char pad[0x30];
    u16 count;
    u8 *ids;
    char pad38[0x8];
};

struct Component {
    char pad[0x24];
    u32 flags;
    char pad28[0x8];
};

/* Local view of the real ModelComponents (include/dExtModel_c.h): `sub` is that
   type's `modelFile` (offset 0x0); `components` is its `materials` (offset
   0x4, 0x30-byte records). */
struct LocalModelComponents {
    void *sub;             // offset 0x0 -> *(sub+8) is Inner*
    Component *components; // offset 0x4
};

/* Before the translucent pass: marks the materials of the shown areas by whether
 * they are opaque. */
void dScStage_c::RenderModelTransparent() {
    ModelComponents *components = &mModel.data;
    BMD_Bone *bone = components->modelFile->bones;
    StageArea *area = mAreas;
    int areaIndex;
    for (areaIndex = 0; areaIndex < sLevelInfo->count; areaIndex++, area++, bone++) {
        if (area->mShowing != 0) {
            u8 *materialIds = bone->materialIds;
            u16 materialIndex;
            for (materialIndex = 0; materialIndex < bone->numMaterials; materialIndex++) {
                BMD_Material *material = &components->materials[*materialIds];
                if ((material->flags & BMD_MATERIAL_POLYGON_ID_MASK) != BMD_MATERIAL_POLYGON_ID_MASK)
                    material->flags &= ~BMD_MATERIAL_FLAG_HIDDEN;
                else
                    material->flags |= BMD_MATERIAL_FLAG_HIDDEN;
                materialIds++;
            }
        }
    }
    mModel.Render(&sStageModelScale);
}

/* Draws the shown areas of the level model. */
void dScStage_c::RenderModel() {
    ModelComponents *components = &mModel.data;
    BMD_Bone *bone = components->modelFile->bones;
    StageArea *area = mAreas;
    int areaIndex;

    for (areaIndex = 0; areaIndex < sLevelInfo->count; areaIndex++) {
        u8 showing = area->mShowing;
        u8 *materialIds = bone->materialIds;

        if (showing != 0) {
            u16 materialIndex;
            for (materialIndex = 0; materialIndex < bone->numMaterials; materialIndex++) {
                u8 materialId = *materialIds;
                BMD_Material *material = &components->materials[materialId];
                materialIds++;
                u32 flagsTest = material->flags;
                if ((flagsTest & BMD_MATERIAL_POLYGON_ID_MASK) == BMD_MATERIAL_POLYGON_ID_MASK) {
                    u32 *flags = &material->flags;
                    *flags &= ~BMD_MATERIAL_FLAG_HIDDEN;
                } else {
                    u32 *flags = &material->flags;
                    *flags |= BMD_MATERIAL_FLAG_HIDDEN;
                }
            }
            if (area->mTransformer != 0)
                area->mTransformer->Update(mModel.data);
        } else {
            u16 materialIndex;
            for (materialIndex = 0; materialIndex < bone->numMaterials; materialIndex++) {
                u8 materialId = *materialIds;
                BMD_Material *material = &components->materials[materialId];
                material->flags |= BMD_MATERIAL_FLAG_HIDDEN;
                materialIds++;
            }
        }

        area++;
        bone++;
    }

    mModel.Render(&sStageModelScale);
}

/* Copy each material's texture/palette parameters from the level model's
   material of the same texture and palette names; returns 0 if any material
   found no partner. The level model's pair is the one LoadModel leaves in
   sLevelModelData. */
struct Tex {
    char *name;
    char pad[0x10];
}; /* stride 0x14 */
struct Pal {
    char *name;
    char pad[0xc];
}; /* stride 0x10 */

struct TexPalEntry {
    u32 texIdx;      /* 0x00 */
    u32 palIdx;      /* 0x04 */
    char pad1[0x14]; /* 0x08 */
    u32 f1c;         /* 0x1c */
    u32 f20;         /* 0x20 */
    char pad2[0xc];  /* 0x24 */
}; /* 0x30 */

struct TexPalModel {
    char pad0[0x18];
    struct Tex *texArr; /* 0x18 */
    char pad1[4];       /* 0x1c */
    struct Pal *palArr; /* 0x20 */
    u32 count;          /* 0x24 */
};

struct Arg {
    struct TexPalModel *model;   /* 0x00 */
    struct TexPalEntry *entries; /* 0x04 */
};

/* Points a model's textures and palettes at the level model's copies of the same name. */
extern "C" int CopyTexPalFromLevelModel(void *p) {
    struct Arg *arg = (struct Arg *)p;
    struct Arg *level = (struct Arg *)sLevelModelData;
    int ret = 1;
    struct TexPalEntry *sbase = level->entries;
    struct TexPalModel *a = arg->model;
    struct Tex *atex = a->texArr;
    struct TexPalModel *sm = level->model;
    struct Tex *mtex = sm->texArr;
    struct Pal *mpal = sm->palArr;
    struct Pal *apal = a->palArr;
    struct TexPalEntry *e = arg->entries;
    u32 i;

    for (i = 0; i < a->count; i++) {
        char *texName = atex[e->texIdx].name;
        char *palName = apal[e->palIdx].name;
        struct TexPalEntry *s = sbase;
        int found = 0;
        u32 j;
        for (j = 0; j < sm->count; j++) {
            if (strcmp(texName, mtex[s->texIdx].name) == 0 &&
                strcmp(palName, mpal[s->palIdx].name) == 0) {
                e->f1c = s->f1c;
                e->f20 = s->f20;
                found = 1;
            }
            s++;
        }
        if (!found)
            ret = 0;
        e++;
    }
    return ret;
}

/* Loads the texture animation of each area that has one. */
void dScStage_c::LoadTextureTransformers() {
    struct LevelTexAnim *entry = sLevelInfo->entries;
    StageArea *area = mAreas;
    BMD_File *modelFile = mModel.data.modelFile;
    int areaIndex;
    for (areaIndex = 0; areaIndex < sLevelInfo->count; areaIndex++) {
        if (entry->bta) {
            dExtAnmTexSRT_c::Prepare(*modelFile, *entry->bta);
            area->mTransformer = new dExtAnmTexSRT_c;
            area->mTransformer->SetFile(*entry->bta, ANIM_LOOP, FX32_ONE, 0);
        }
        entry++;
        area++;
    }
}

/* Loads the level model and sets up its materials. */
void dScStage_c::LoadModel() {
    mModel.LoadAndSetFile(sLevelInfo->modelFile, 1, -1);
    BMD_File *modelFile;
    unsigned int materialCount;
    BMD_Material *material;
    unsigned int materialIndex;
    ModelComponents *components;

    components = &mModel.data;
    modelFile = components->modelFile;
    material = components->materials;
    materialCount = modelFile->numMaterials;
    materialIndex = 0;
    while (materialIndex < materialCount) {
        unsigned int flags = material->flags;
        materialIndex++;
        if ((flags & BMD_MATERIAL_POLYGON_ID_MASK) != BMD_MATERIAL_POLYGON_ID_MASK) {
            material->flags = (flags & ~BMD_MATERIAL_ALPHA_FOG_MASK) | BMD_MATERIAL_ALPHA_FOG_DEFAULT;
        }
        material++;
    }
    sLevelModelData = (int)components;
}

/* Sets the fog: the Castle 2F endless-stairs fog when active, else the level's fog,
 * its underwater variant when the camera is underwater. */
void dScStage_c::RenderFog() {
    Fog *fog = 0;
    if (gCurrentSublevel == SUBLEVEL_CASTLE_2F)
        fog = daMugenBGM_c::GetActiveFog();
    if (fog == 0) {
        dCamera_c *camera = gCamera;
        fog = mFog;
        if (camera->IsUnderwater())
            fog++;
    }
    G3X_SetFog(fog->mEnabled, 0, fog->mShift, fog->mOffset);
    G3X_SetFogColor(fog->mColor, FOG_COLOR_ALPHA);
    G3X_SetFogTable(fog);
}

/* dScStage_c::LoadFog. Lays down two default ramps -- a shallow one in mFog[0] and
   a steeper one in mFog[1] -- then lets the level's own fog records, if it has
   any, overwrite them through Fog::Init. */
void dScStage_c::LoadFog() {
    unsigned char normalDensity = 0;
    unsigned char underwaterDensity = FOG_DEFAULT_UNDERWATER_DENSITY;
    int densityIndex;
    for (densityIndex = 0; densityIndex < FOG_NUM_DENSITIES; densityIndex++) {
        mFog[0].mDensity[densityIndex] = normalDensity;
        mFog[1].mDensity[densityIndex] = underwaterDensity;
        normalDensity += FOG_NORMAL_DENSITY_STEP;
        underwaterDensity += FOG_UNDERWATER_DENSITY_STEP;
    }
    mFog[0].mEnabled = 0;
    mFog[1].mEnabled = 1;
    mFog[1].mShift = FOG_DEFAULT_SHIFT;
    mFog[1].mOffset = 0;
    mFog[1].mColor = GX_RGB(0, 0, 24);
    if (sNumFogObjs == 0) {
        return;
    }
    {
        FogObjEntry *fogRecord = (FogObjEntry *)sFogObjs;
        Fog *fog = mFog;
        int fogIndex;
        for (fogIndex = 0; fogIndex < sNumFogObjs; fogIndex++) {
            if (fogRecord->enabled != 1) {
                fog->mEnabled = 0;
            } else {
                unsigned short color = ((fogRecord->red >> 3) | ((fogRecord->green >> 3) << 5)) |
                                       ((fogRecord->blue >> 3) << 10);
                fog->Init(color, fogRecord->nearv, fogRecord->farv);
            }
            fogRecord++;
            fog++;
        }
    }
}

/* Static: five globals, no object. */
int dScStage_c::CanPause() {
    if (!IsVsMode())
        return 1;
    if (gSessionState != SESSION_NONE)
        return 0;
    if (gVsCountdownNumber != 0 || (gVsTimerTickTimer == 0 && gGameOverScreenActive != 0))
        return 0;
    return 1;
}

/* dScStage_c::OnPendingDestroy()
 * fBase_c vtable slot 12 (0x30), called when the dScStage_c scene is marked for
 * destruction, before CleanupResources(). dScStage_c overrides it with an empty body
 * -- no teardown work needed at this point.
 * `this` is dScStage_c* (dScStage_c derives from dScene_c <- dBase_c <- fBase_c).
 */

void dScStage_c::OnPendingDestroy() {
}

void StageRenderHookStub(void);
extern "C" void Session_DrawLinkIcon(void);
void CapIconMgr_Update(void);
/* Draws the stage: area texture animations, particles, fog, skybox and level model. */
int dScStage_c::Render() {
    if (((gVsExitScreenActive | (gGamePaused | gLevelClearScreenActive)) & 0xff) == 0) { // the flags are bytes
        StageArea *area = mAreas;
        int areaIndex;
        for (areaIndex = 0; areaIndex < sLevelInfo->count; areaIndex++, area++) {
            if (area->mShowing != 0 && area->mTransformer != 0)
                area->mTransformer->Advance();
        }
        mParticle.Update();
    }
    StageRenderHookStub();
    RenderFog();
    {
        dExtSimpleModel_c *skybox = mSkyboxModel;
        if (skybox != 0) {
            Matrix4x3 *transform = &skybox->mat4x3;
            Vector3 *cameraPosition = &gCamera->pos;
            transform->t.x = cameraPosition->x >> 3;
            transform->t.y = cameraPosition->y >> 3;
            transform->t.z = cameraPosition->z >> 3;
            mSkyboxModel->Render(0);
        }
    }
    RenderModel();
    dExtShadowModel_c::RenderAll();
    RenderModelTransparent();
    {
        if (IsVsMode()) {
            if (gVsMsgBoxOpen == 0 && gGamePaused == GAME_PAUSE_NONE) {
                RenderVsModeCountdown();
                RenderVsModeNewStar();
                if (gVsExitScreenActive != 0 && sVsExitScreenStep != VS_EXIT_STEP_DONE)
                    RenderBouncingArrows();
            }
            Session_DrawLinkIcon();
        }
    }
    dCc_c::Process();
    CapIconMgr_Update();
    {
        int positionXor = 0;
        int wingBits = 0;
        int playerIndex = 0;
        int playerCount = gNumPlayers;
        for (; playerIndex < playerCount; playerIndex++) {
            daPly_c *player = gPlayers[playerIndex];
            if (player != 0) {
                u8 hasWings = player->mHasWings;
                Vector3 *position = &player->mPos;
                positionXor ^= (u8)(position->z ^ (position->x ^ position->y));
                wingBits |= (u8)((hasWings & 1) << playerIndex);
            }
        }
        /* The link's desync check (LinkSettings.h). Both indices are
           the same byte on the cartridge, so the wing bits overwrite the
           position XOR before it is ever sent. */
        SetLinkByte(LINK_BYTE_SYNC_POSITION, positionXor);
        SetLinkByte(LINK_BYTE_SYNC_WINGS, wingBits);
    }
    if (gGamePaused != GAME_PAUSE_NONE) {
        PS_Render();
    } else if (gLevelClearScreenActive != 0 && gLevelClearStep != LC_STEP_INIT) {
        int coinCounterY = (SublevelToLevel(gLastCourseSublevel) < COURSE_KOOPA1) ? LC_COIN_COUNTER_Y : LC_COIN_COUNTER_Y_BELOW_CONGRATS;
        if (sLevelClearNewRecord != 0)
            coinCounterY += LC_NEW_RECORD_SHIFT_Y;
        OAM::Render(0, &OAM::COIN, LC_COIN_ICON_X, coinCounterY, -1, -1, 0);
        OAM::Render(0, &OAM::TIMES, LC_COIN_TIMES_X, coinCounterY + LC_COIN_TIMES_DY, -1, -1, 0);
        RenderNumber(sLevelClearCoinCount, LC_COIN_NUMBER_X, coinCounterY, 1, 8); // x 128; 1, 8 as the other RenderNumber calls
    }
    LC_Render();
    return 1;
}

void UpdateOpenMessageVS();
void PauseMusicImmediately();
void OpenMessageVS(int a);
extern "C" {
void RunLinkErrorLoop();
void TurnScreensBackOn();
void Session_Leave();
}

/* State 6 is written by the wireless teardown path. */
static inline int HasConnectionError() {
    return gSessionState == SESSION_CONNECTION_ERROR;
}

static inline u32 MaskOff(u32 x, u32 m) {
    return x & ~m;
}

/* Per frame of the stage: input, pause and menus, scripts, messages and level changes. */
int dScStage_c::Behavior() {
    gActorUpdateMask = gNextActorUpdateMask;
    CheckCameraInput();
    CheckInput();
    if (sPauseInputLockout != 0)
        sPauseInputLockout -= 1;
    if (gGamePaused == GAME_PAUSE_CLOSING && sMenuWaitTimer == 0)
        PS_Cleanup();
    KuppaScript::Process();
    if (gSceneFader->IsAtStart() == 0) {
        dExtShadowModel_c::CleanAll();
        return 1;
    }
    {
        if (!IsVsMode()) {
            UpdateMessage();
        } else {
            u8 c9c = gVsMsgBoxOpen;
            if (c9c != 0) {
                Message::UpdateOpenMessageVS();
                if (gVsMsgState >= (unsigned)MSG_STATE_WAIT_PAGE)
                    RunLinkErrorLoop();
                return 1;
            }
            if (gSessionState != SESSION_NONE) {
                if (HasConnectionError()) {
                    if (c9c == 0) {
                        TurnScreensBackOn();
                        Sound_PlayBank2_2D(NCS_SE_BTL_CONNECT_ERROR);
                        PauseMusicImmediately();
                        Session_Leave();
                        Message::OpenMessageVS(MSG_VS_CONNECTION_ERROR);
                    }
                    return 1;
                }
            }
            {
                int cnt = 0;
                int i;
                for (i = 0; i < NUM_PLAYERS_MAX; i++) {
                    daPly_c *p = gPlayers[i];
                    if (p != 0) {
                        if (IsLevelEntryDone(p) == 1)
                            cnt++;
                    }
                }
                if (cnt >= gSessionPlayerCount) {
                    if (sVsCountdownTimer == VS_COUNTDOWN_STEP_FRAMES && gVsCountdownNumber == VS_COUNTDOWN_START)
                        Sound_PlayBank2_2D(NCS_SE_SYS_START_COUNT_1);
                    if (gGamePaused == GAME_PAUSE_NONE) {
                        if (sVsCountdownTimer != 0 || gVsCountdownNumber != 0) {
                            sVsCountdownTimer -= gFrameStep;
                            if (sVsCountdownTimer == 0 && gVsCountdownNumber != 0) {
                                gVsCountdownNumber -= 1;
                                sVsCountdownTimer = VS_COUNTDOWN_STEP_FRAMES;
                                if (gVsCountdownNumber != 0) {
                                    Sound_PlayBank2_2D(NCS_SE_SYS_START_COUNT_1);
                                } else {
                                    Sound_PlayBank2_2D(NCS_SE_SYS_START_COUNT_0);
                                    Sound::LoadAndSetMusic_Layer1(NCS_BGM_VSATHRETIC);
                                }
                            }
                        }
                    }
                }
            }
            if (gVsTimerTickTimer == 0 && gGameOverScreenActive != 0) {
                if (gSessionState == SESSION_NONE) {
                    if (gNextSublevel < 0 && gTransitionFader == 0) {
                        if (gVsExitScreenActive == 0 && sVsExitScreenStep == VS_EXIT_STEP_MENU)
                            VE_Init();
                        else
                            VE_Update();
                    }
                } else {
                    dScene_c::StartSceneFade(PROFILE_RESULT, 0, FADE_COLOR_BLACK);
                    gSessionActive = 1;
                    gTransitionFader = 0;
                }
                Sound::StopLoadedMusic_Layer1(MUSIC_FADE_FRAMES);
            }
        }
    }
    if (gNextSublevel >= 0) {
        int lvl = SublevelToLevel(gNextSublevel);
        int lvl2 = SublevelToLevel(gCurrentSublevel);
        if (!IsCastleFallCutsceneRunning() && lvl <= COURSE_RAINBOW_CRUISE && lvl != lvl2 &&
            gCheckpointSublevel < 0 &&
            (gNextSublevel != SUBLEVEL_TERESA_HOUSE || sNextEntranceId != TERESA_HOUSE_MAIN_ENTRANCE)) {
            dScene_c::SetSceneToSpawn(PROFILE_STAR_SELECT, 0);
        } else {
            dScene_c::SetSceneToSpawn(PROFILE_STAGE, 0);
        }
        if ((IsLevelInsideCastle(gCurrentSublevel) == 0 ||
             IsLevelInsideCastle(gNextSublevel) == 0) &&
            (IsLevelTinyHugeIslandOutside(gCurrentSublevel) == 0 ||
             IsLevelTinyHugeIslandOutside(gNextSublevel) == 0)) {
            if (!IsCastleFallCutsceneRunning())
                Sound::StopLoadedMusic_Layer1(MUSIC_FADE_FRAMES);
        }
    } else if (gLevelClearScreenActive != 0) {
        LC_Update();
    } else if (gGamePaused != GAME_PAUSE_NONE) {
        PS_Update();
    } else {
        u32 pi = gActivePlayerSlot;
        u16 h1 = gPadData[pi].held;
        if ((((h1 & PAD_BUTTON_L) == 0 && (h1 & PAD_BUTTON_R) == 0) || (gPadData[pi].pressed & PAD_BUTTON_START) == 0) &&
            gMsgBoxOpen == 0 && gTransitionFader == 0 && CanPause() != 0 && IsPauseDisabled() == 0 &&
            (u8)(gVsExitScreenActive | (gGamePaused | gLevelClearScreenActive)) == 0 &&
            MaskOff(gNextActorUpdateMask, 0) == 0) {
            int isVsMode = IsVsMode();
            if ((isVsMode && gSessionState == SESSION_NONE) ||
                (gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE)) {
                if (!IsCastleFallCutsceneRunning()) {
                    if (!IsKuppaScriptRunning()) {
                        if (sPauseInputLockout == 0) {
                            u32 pj = gActivePlayerSlot;
                            int h2 = gPadData[pj].pressed;
                            int t8 = h2 & PAD_BUTTON_START;
                            if ((t8 != 0 && (gPadData[pj].held & PAD_BUTTON_SELECT) == 0) ||
                                (!isVsMode && t8 == 0 && (h2 & PAD_BUTTON_SELECT) != 0)) {
                                gGamePaused = GAME_PAUSE_OPEN;
                                Sound_PlayBank2_2D(NCS_SE_SYS_PAUSE_ON);
                                if (gRaceTimer.mIsRunning != 0) {
                                    gRaceTimer.StopTimer();
                                    sPausedDuringTimer = 1;
                                }
                                if (gPadData[gActivePlayerSlot].held & PAD_BUTTON_SELECT)
                                    sPausedWithSelect = 1;
                                else
                                    sPausedWithSelect = 0;
                                PS_Init();
                                PS_Update();
                            }
                        }
                    }
                }
            }
        }
    }
    if ((u8)(gVsExitScreenActive | (gGamePaused | gLevelClearScreenActive)) == 0) {
        if ((gNextActorUpdateMask & ~ACTOR_UPDATE_MASK_KUPPA_SCRIPT) == 0)
            dExtShadowModel_c::CleanAll();
    }
    return 1;
}

/* Clears every player's input during cutscenes, before the intro is done, or while a
 * Kuppa script runs; otherwise reads the touch screen. */
void dScStage_c::CheckInput() {
    if (!IsVsMode()) {
        if (IsCastleFallCutsceneRunning() || !(gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) ||
            (gMsgBoxOpen == 0 && IsKuppaScriptRunning())) {
            {
                ControllerInput *control = gControllerInputs;
                int playerIndex;
                for (playerIndex = 0; playerIndex < NUM_PLAYERS_MAX; playerIndex++) {
                    control->touching = 0;
                    control->delay = 0;
                    control->cnt = 0;
                    control->mag = 0;
                    control->nx = 0;
                    control->ny = 0;
                    control->ang = 0;
                    control->held = 0;
                    control->pressed = 0;
                    control++;
                }
            }
            return;
        }
    }
    ControllerInput *control = gControllerInputs;
    int playerIndex = 0;
    int playerCount = gNumPlayers;
    int touchX;
    int touchY;
    u8 *playerInputState;
    if (playerCount <= 0)
        return;
    playerInputState = gCameraPressState;
    do {
        u32 held = gPadData[playerIndex].held;
        u32 pressed = gPadData[playerIndex].pressed;
        u8 touched = gTouchInfo[playerIndex].held;
        if ((touched != 0 && gMsgBoxOpen != 0) || (*playerInputState != 1 && touched != 0)) {
            control->touching = 1;
            DecIfAbove0_Byte(&control->cnt);
            {
                int touchStarted =
                    (gTouchInfo[playerIndex].held != 0 && gTouchInfo[playerIndex].edge != 0);
                if (touchStarted != false) {
                    if (control->cnt != 0) {
                        int originY = gTouchInfo[playerIndex].y - control->dy;
                        int originX = gTouchInfo[playerIndex].x - control->dx;
                        if (originX < 0)
                            originX = 0;
                        else if (originX > SCREEN_MAX_X)
                            originX = SCREEN_MAX_X;
                        if (originY < 0)
                            originY = 0;
                        else if (originY > SCREEN_MAX_Y)
                            originY = SCREEN_MAX_Y;
                        control->tx = originX;
                        control->ty = originY;
                    } else {
                        control->delay = TOUCH_DELAY_FRAMES;
                    }
                }
            }
            if (DecIfAbove0_Byte(&control->delay) != 0) {
                control->tx = gTouchInfo[playerIndex].x;
                control->ty = gTouchInfo[playerIndex].y;
                control->mag = 0;
                control->nx = 0;
                control->ny = 0;
                control->ang = 0;
            } else {
                int deltaX;
                int deltaY;
                int distance;
                int maxDistance;
                touchX = gTouchInfo[playerIndex].x;
                touchY = gTouchInfo[playerIndex].y;
                deltaX = touchX - control->tx;
                deltaY = touchY - control->ty;
                control->dx = deltaX;
                control->dy = deltaY;
                {
                    s64 distanceSquared = (s64)deltaX * deltaX;
                    distanceSquared += (s64)deltaY * deltaY;
                    distance = cstd::sqrt(distanceSquared);
                }
                if (control->mode == CONTROLLER_MODE_DUAL_HAND)
                    maxDistance = TOUCH_STICK_RADIUS_DUAL_HAND;
                else
                    maxDistance = TOUCH_STICK_RADIUS;
                if (distance > maxDistance) {
                    int scale = FX_Div(maxDistance, distance);
                    deltaX = FX_MUL(deltaX, scale);
                    control->tx = touchX - deltaX;
                    deltaY = FX_MUL(deltaY, scale);
                    control->ty = touchY - deltaY;
                    distance = maxDistance;
                } else if (distance < TOUCH_STICK_DEAD_ZONE) {
                    distance = 0;
                }
                control->mag = (distance << 12) / maxDistance;
                control->nx = (deltaX << 12) / maxDistance;
                control->ny = (deltaY << 12) / maxDistance;
                control->ang = cstd::atan2(deltaX, deltaY);
            }
        } else {
            int touchEnded;
            int directionButtons;
            touchEnded = (touched == 0 && gTouchInfo[playerIndex].edge != 0);
            if (touchEnded != false)
                control->cnt = TOUCH_DELAY_FRAMES;
            DecIfAbove0_Byte(&control->cnt);
            control->touching = 0;
            directionButtons = 0;
            if (control->mode == CONTROLLER_MODE_STANDARD)
                directionButtons = gPadData[playerIndex].held & PAD_PLUS_KEY_MASK;
            control->ang = sDPadAngles[directionButtons >> 4];
            if (directionButtons != 0) {
                control->mag = FX32_ONE;
                control->nx = FX_SinIdx((u16)control->ang >> 4);
                control->ny = FX_CosIdx((u16)control->ang >> 4);
            } else {
                control->mag = 0;
                control->nx = 0;
                control->ny = 0;
            }
        }
        {
            if (!IsKuppaScriptRunning()) {
                u16 *buttonMap = gButtonMapsByControlMode[control->mode];
                u32 buttonIndex = 0;
                do {
                    if (held & 1)
                        control->held |= *buttonMap;
                    held >>= 1;
                    if (pressed & 1)
                        control->pressed |= *buttonMap;
                    pressed >>= 1;
                    buttonMap++;
                    buttonIndex++;
                } while (buttonIndex < NUM_PAD_BUTTON_BITS);
                if (control->mode != CONTROLLER_MODE_DUAL_HAND && (control->held & (PAD_BUTTON_L | PAD_BUTTON_R)) == (PAD_BUTTON_L | PAD_BUTTON_R)) {
                    control->held |= PLAYER_INPUT_CAM_CENTER;
                    if (control->pressed & (PAD_BUTTON_L | PAD_BUTTON_R)) {
                        control->pressed |= PLAYER_INPUT_CAM_CENTER;
                    }
                }
            }
        }
        playerInputState++;
        playerIndex++;
        control++;
    } while (playerIndex < gNumPlayers);
}

/* Fills the density ramp from a near/far pair, then writes the fog registers.
   The ramp is walked with a running `p`, not `mDensity[i]`: MEASURED,
   the indexed spelling changes the function's size. */
void Fog::Init(unsigned short color, fx32 nearv, fx32 farv) {
    int dist;
    int step;
    int i;
    u8 *p;

    this->mEnabled = 1;
    dist = FX32_CONST(40) - (nearv << 4);
    this->mColor = color;
    this->mShift = FOG_DEFAULT_SHIFT;
    this->mOffset = 0;
    if (dist >= FX32_CONST(128))
        dist = FX32_CONST(128) - 1;
    step = (FX32_CONST(256) - (farv << 4) - dist) >> 5;
    p = this->mDensity;
    for (i = 0; i < FOG_NUM_DENSITIES; i++) {
        if (dist <= 0) {
            *p = 0;
        } else if (dist > FX32_CONST(128)) {
            *p = FOG_DENSITY_MAX;
        } else {
            *p = (dist >> 12);
        }
        p++;
        dist += step;
    }
}

/* Holds every player's touch-screen input for 5 frames. */
void SetTouchScreenDelay(void) {
    ControllerInput *p = gControllerInputs;
    int i;
    for (i = 0; i < gNumPlayers; i++) {
        p->delay = TOUCH_DELAY_FRAMES;
        p++;
    }
}

/* Clears every player's input but keeps the controller mode. */
void ResetInput(void) {
    ControllerInput *p = gControllerInputs;
    int i;
    for (i = 0; i < gNumPlayers; i++) {
        u8 mode;
        if (!IsVsMode())
            mode = p->mode;
        else
            mode = GetControllerMode(i);
        MI_CpuClear8(p, sizeof(ControllerInput));
        p->mode = mode;
        p->delay = TOUCH_DELAY_FRAMES;
        p++;
    }
}

/* dScStage_c::CleanupResources() (arm9, size 0x264)
 * Releases the level file handles, tears down fader/mesh-collider/message
 * state and unloads the level overlays/archive. Returns 1.
 */
extern "C" {
void UnloadArchive(int);
}

/* Destroy through vtable slot 1 (D0). */
static inline void DestroyVirt(void **o) {
    if (o)
        ((void (*)(void *))((void **)o[0])[1])(o);
}

/* Releases what the stage loaded: common models, voices, scripts, skybox and level. */
int dScStage_c::CleanupResources() {
    u32 fileIndex;

    for (fileIndex = 0; fileIndex < NUM_STAGE_COMMON_MODEL_FILES; fileIndex++)
        sStageCommonModelFiles[fileIndex]->Release();

    {
        if (!IsCastleFallCutsceneRunning())
            Sound::ResetPlayerVoiceGroup();
    }
    KuppaScript::End();
    gGraphCallback = 0;

    {
        dExtSimpleModel_c *skybox = mSkyboxModel;
        if (skybox)
            delete skybox;
    }

    {
        StageArea *area = mAreas;
        int areaIndex;
        for (areaIndex = 0; areaIndex < sLevelInfo->count; areaIndex++, area++) {
            dExtAnmTexSRT_c *transformer = area->mTransformer;
            if (transformer)
                delete transformer;
            {
                MinimapChangeNode *block = (MinimapChangeNode *)area->mBlockList;
                while (block) {
                    MinimapChangeNode *next = block->next;
                    ::operator delete(block);
                    block = next;
                }
            }
        }
    }

    sLevelModelData = 0;
    sStageAreas = 0;
    dScene_c::SetAndStopColorFader();
    gTransitionFader = 0;
    delete[] sWipes;
    sWipes = 0;
    CleanCommonModelDataArr();
    mMeshCollider.Disable();
    dScStage_c::ResetMeshColliders();
    Deallocate(mMeshCollider.GetFile());
    UnloadLevelOverlays(gCurrentSublevel);
    if (gCurrentSublevel == SUBLEVEL_MAIN_CASTLE)
        UnloadArchive(ARCHIVE_AR1);

    {
        int playerIndex;
        for (playerIndex = 0; playerIndex < NUM_PLAYERS_MAX; playerIndex++)
            gPlayers[playerIndex] = 0;
    }
    gCamera = 0;
    gGamePaused = GAME_PAUSE_NONE;
    Message::ResetAllGlobals();

    {
        u8 mode = gGameMode;
        int resetSequenceCounts = 0;
        sSelectedMenuButton = 0;
        gLevelClearStep = LC_STEP_INIT;
        sMenuHighlightDelay = 0;
        sLevelClearNewRecord = 0;
        gLevelClearScreenActive = 0;
        if (mode == CONTROLLER_MODE_TOUCH)
            resetSequenceCounts = 1;
        if (resetSequenceCounts) {
            Sound::Player::SetPlayableSeqCount(NCS_PLAYER_SE_PLAYER_TRG, PLAYER_TRG_SEQS_DEFAULT);
            Sound::Player::SetPlayableSeqCount(NCS_PLAYER_SE_PLAYER_LEV, 1);
        }
    }
    return 1;
}

// MATCHING. dScStage_c::InitResources (arm9, size 0xa84), mwccarm 2004/b56.
//
// This function sat at a declared floor of 3-4 words for two campaigns. The residue was
// never an allocator preference: GetSoundGroupID takes TWO arguments and this file
// declared it with one. The callee reads r1 before it ever writes it --
// `cmp r1,#1`, `cmp r1,#4`, `cmp r1,#2` -- so the second argument is real, and
// GetSoundGroupID (later in this file) is defined as `(int group, int sub)`. A `bl` is
// byte-identical whether or not an argument is passed, so no byte gate, linkcheck or
// fdiff run could see the error.
//
// Passing gCurrentStarId (already loaded and compared at +0x514/+0x520) keeps that value
// live in r1 all the way to the call at +0x570. That blocks r1 for the `bank` web, so
// bank is coloured r2 (`mov r2,#0x36` at +0x524, `ldrb r2,[r1,r2]` at +0x580) and the
// join copy `mov r1,r2` at +0x584 becomes necessary -- all three residual words at once.
//
// The levers are coupled: the old draft's widening cast on the LoadGroupAndSetBank
// argument existed only to buy back the size the missing copy cost. With the copy
// restored it overshoots, so the plain spelling is the matching one.
//   (2-arg, plain) = MATCH   (2-arg, widened) = 1   (1-arg, plain) = 0xa80   (1-arg, widened) = 3
//
// The two pairs of stores below (f284/f294 and gLevelClearStep/gLevelClearScreenActive) are in ROM statement order.
// Swapping either pair is byte-identical -- the literal-pool words are relocations and
// therefore wildcards to the byte gate -- but sends each address to the wrong pool slot.
// match.py --strict-relocs is what distinguishes them; keep this order.
void ResetInput(void);
extern "C" int SublevelToLevel(int i);
extern "C" void Initialise3dGraphics(int arg);
extern "C" void InitialiseVramGlobals(void);
void ClearActiveMeshColliders(void);
int GetSoundGroupID(int level, int mode);
extern "C" void LoadDebugFont(void);
int IsLevelInsideCastle(int level);
int IsLevelTinyHugeIslandOutside(int level);
extern "C" int Link_GetMode(void);
extern "C" u32 Link_GetFrameCounter(void);
extern "C" {

void Enable3dEngines(void);
void UnloadArchive(int i);
void LoadTextNarcs(void);
int LoadArchive(int idx);
int Session_IsHandshakeDone(void);
void RandomState_Seed(int *p, int v);
}
void CapIconMgr_ResetLists(void);

/* Loads the stage: players, overlays, level data, models, sound and the 2D screens. */
int dScStage_c::InitResources() {

    if (mWaitingForLoad == 0) {
        if (IsVsMode()) {
            Sound::Player::SetPlayableSeqCount(NCS_PLAYER_SE_PLAYER_TRG, PLAYER_TRG_SEQS_VS);
            int sequenceCount = PLAYER_SEQS_VS;
            Sound::Player::SetPlayableSeqCount(sequenceCount, sequenceCount);
        }
        dScene_c::Initialise3dGraphics();
        Enable3dEngines();
        gNumPlayers = gMatchPlayerCount;
        gLocalPlayerId = GetLocalPlayerId();
        ResetInput();
        gGamePaused = GAME_PAUSE_NONE;

        int nextLevel = SublevelToLevel(gNextSublevel);
        int previousLevel = SublevelToLevel(gCurrentSublevel);
        /* Bit n stands for sublevel SUBLEVEL_KOOPA1_BOSS + n. */
        u32 sublevelBit = ((u8)gNextSublevel + (u8)-SUBLEVEL_KOOPA1_BOSS) & 0xFF; // a byte: sublevels before the first boss wrap to large bit numbers
        int isBossFight = 0;
        if (sublevelBit <= SUBLEVEL_EX_WARIO - SUBLEVEL_KOOPA1_BOSS) {
            if ((1 << sublevelBit) & BOSS_FIGHT_SUBLEVEL_BITS)
                isBossFight = 1;
        }

        if (IsVsMode() || sReturnState == LEVEL_RETURN_DEATH || isBossFight ||
            nextLevel == COURSE_CASTLE || nextLevel != previousLevel) {
            int row = 0;
            sEventFlags = 0;
            do {
                int column = 0;
                do {
                    sActorDeathTable[row][column] = 0;
                    column += 1;
                } while (column < DEATH_TABLE_WORDS);
                row += 1;
            } while (row < NUM_DEATH_TABLE_LEVEL_PARTS);

            if ((s32)gNumPlayers > 0) {
                int count = gNumPlayers;
                int idx = 0;
                s8 *p1 = gNumRedCoins;
                s8 *vsStars = gNumStageStars;
                /* Sampled once, before the loop: IsVsMode() here, or IsGameMode(GAME_MODE_VS)
                   tested inside the loop, is 12 bytes short or 12 long. */
                int vsModeCounters = IsGameMode(GAME_MODE_VS);
                u8 loadMode = sReturnState;
                do {
                    if (vsModeCounters || (isBossFight == 0 && loadMode != LEVEL_RETURN_EXIT)) {
                        gNumCoins[idx] = 0;
                    }
                    *p1 = 0;
                    *vsStars = 0;
                    idx += 1;
                    p1 += 1;
                    vsStars += 1;
                } while (idx < count);
            }
        }

        gPrevReturnState = sReturnState;
        if (gPrevReturnState == 1) {
            gLastCourseSublevel = gCurrentSublevel;
            gCheckpointSublevel = -1;
        }

        s8 previousSublevel = gCurrentSublevel;
        gCurrentSublevel = gNextSublevel;
        gCurrentEntranceId = sNextEntranceId;
        gCurrentStarId = gNextStarId;
        gCurrentAreaId = -1;
        sStageAreas = mAreas;
        gWaterHeight = WATER_HEIGHT_NONE;
        gInCannonView = 0;
        SublevelToLevel(gCurrentSublevel);

        s32 levelArchive = ARCHIVE_NONE;
        if (gCurrentSublevel == SUBLEVEL_VS_MAIN)
            levelArchive = ARCHIVE_VS1;
        else if (gCurrentSublevel == SUBLEVEL_VS_ISLAND)
            levelArchive = ARCHIVE_VS2;
        else if (gCurrentSublevel == SUBLEVEL_PEACH_SLIDER)
            levelArchive = ARCHIVE_VS3;
        else if (gCurrentSublevel == SUBLEVEL_VS_CROSS)
            levelArchive = ARCHIVE_VS4;

        u32 archiveToUnload = ARCHIVE_VS1;
        do {
            if (archiveToUnload != levelArchive) {
                UnloadArchive(archiveToUnload);
            }
            archiveToUnload += 1;
        } while (archiveToUnload <= ARCHIVE_VS4);

        LoadTextNarcs();
        LoadArchive(ARCHIVE_AR0);
        if (gCurrentSublevel == SUBLEVEL_MAIN_CASTLE) {
            mHeap::Heap_t *previousHeap = GAME_HEAP_PTR->SetDefault();
            LoadArchive(ARCHIVE_AR1);
            previousHeap->SetDefault();
        }
        if (levelArchive != ARCHIVE_NONE) {
            LoadArchive(levelArchive);
        }

        ::Initialise3dGraphics(GX_ALL_DISPLAY_LAYERS);
        GX::DisableAllBanks();
        dScStage_c::SetVramBanks();

        GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
        GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
        GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
        GXS_SetGraphicsMode(GX_BGMODE_3);
        GX_SetBGScrOffset(1);
        GX_SetPower(GX_POWER_ALL);
        GX_DispOn();
        GXS_DispOn();
        InitialiseVramGlobals();

        G2_SetBG1Priority(0);
        G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xf800,
                         GX_BG_CHARBASE_0x1c000, GX_BG_EXTPLTT_01);
        G2_BG1Mosaic(false);
        gSubScreenLayers = DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
        gGameOverScreenActive = 0;
        gGraphCallback = &sStageGraphCallback;
        gNextActorUpdateMask = 0;
        ClearActiveMeshColliders();
        KuppaScript::Reset();

        if (IsVsMode()) {
            gVsCountdownNumber = VS_COUNTDOWN_START;
            sVsCountdownTimer = VS_COUNTDOWN_STEP_FRAMES;
            sVsNewStarTimer = 0;
        } else {
            gVsCountdownNumber = 0;
            sVsCountdownTimer = 0;
        }

        {
            int i;
            for (i = 0; i < MAX_STAR_MARKERS; i++) {
                STAR_MARKERS[i] = 0;
            }
        }
        {
            int i;
            for (i = 0; i < NUM_MAP_CAP_ICONS; i++) {
                gMapCapIconOwners[i] = 0;
            }
        }
        CapIconMgr_ResetLists();
        {
            int i;
            for (i = 0; i < MAX_SPIKE_BOMBS; i++) {
                gSpikeBombs[i] = 0;
            }
        }

        gNumViewObjs = 0;
        sNumTeleportDestObjs = 0;
        sNumFogObjs = 0;
        gNumMinimapTileObjs = 0;
        sNumMinimapScaleObjs = 0;
        gUnusedType13Objs = 0;
        gStarCameraSettings = STAR_CAMERA_SETTINGS_ALL_DEFAULT;
        LoadLevelOverlays(gCurrentSublevel);

        if (!IsCastleFallCutsceneRunning()) {
            s8 sublevel = gCurrentSublevel;
            int soundGroup = 0;
            u8 bank = STAGE_SOUND_BANK_DEFAULT;
            if (gCurrentStarId == STAR_ID_VS_SOUND_GROUP) {
                if (sublevel == SUBLEVEL_MAIN_CASTLE || sublevel == SUBLEVEL_VS_MAIN)
                    soundGroup = STAGE_SOUND_GROUP_VS_MAIN;
                else if (sublevel == SUBLEVEL_PEACH_SLIDER)
                    soundGroup = STAGE_SOUND_GROUP_PEACH_SLIDER;
                else if (sublevel == SUBLEVEL_VS_CROSS)
                    soundGroup = STAGE_SOUND_GROUP_VS_CROSS;
                else if (sublevel == SUBLEVEL_VS_ISLAND)
                    soundGroup = STAGE_SOUND_GROUP_VS_ISLAND;
            }
            if (soundGroup == 0) {
                int idx = sublevel * STAGE_SOUND_ENTRIES_PER_LEVEL;
                soundGroup = GetSoundGroupID(sublevel, gCurrentStarId);
                bank = sStageSoundBanks[idx];
            }
            Sound::LoadGroupAndSetBank(soundGroup, bank);
        }

        G2_SetBG0Priority(STAGE_BG0_PRIORITY);
        LoadGraphics2D(gGameMode == GAME_MODE_VS, gCurrentSublevel);

        {
            u32 i;
            for (i = 0; i < NUM_STAGE_COMMON_MODEL_FILES; i++) {
                dExtSimpleModel_c::LoadFile(*sStageCommonModelFiles[i]);
            }
        }

        u16 *faderFileIds;
        if (IsVsMode() && levelArchive != ARCHIVE_NONE) {
            faderFileIds = sVsWipeFileIds;
        } else if (gCurrentSublevel == SUBLEVEL_CASTLE_2F) {
            faderFileIds = sCastle2fWipeFileIds;
        } else {
            faderFileIds = sWipeFileIds;
        }

        sWipes = new dFdWipe_c[NUM_STAGE_WIPES];
        int faderIndex = 0;
        int faderOffset = 0;
        do {
            ((dFdWipe_c *)((char *)sWipes + faderOffset))->LoadAndSetFile(faderFileIds[faderIndex]);
            faderIndex += 1;
            faderOffset += sizeof(dFdWipe_c);
        } while (faderIndex < NUM_STAGE_WIPES);

        sLevelInfo = gLevelInfoTable[gCurrentSublevel];
        LoadModel();
        gFrameStep = STAGE_START_FRAME_STEP;
        LVL_Overlay *level = (LVL_Overlay *)sLevelInfo;
        dScStage_c::LoadClsnAndObjects(*level, gCurrentEntranceId, mMeshCollider);

        if (!IsVsMode()) {
            if (!IsKuppaScriptRunning()) {
                if (!IsLevelInsideCastle(gCurrentSublevel) ||
                    !IsLevelInsideCastle(previousSublevel)) {
                    if (!IsLevelTinyHugeIslandOutside(gCurrentSublevel) ||
                        !IsLevelTinyHugeIslandOutside(previousSublevel)) {
                        if (gCurrentSublevel != SUBLEVEL_CASTLE_1F ||
                            (gSaveBlock.file.flags2 & SAVE_FLAG2_CASTLE_MUSIC)) {
                            Sound::LoadAndSetMusic_Layer1(sStageMusicIds[gCurrentSublevel * STAGE_SOUND_ENTRIES_PER_LEVEL]);
                            u8 localPlayer = gLocalPlayerId;
                            if (gPlayers[localPlayer]->mHasWings != 0) {
                                Sound::SetMusic(localPlayer, NCS_BGM_MUTEKI);
                            }
                        }
                    }
                }
            }
        }

        if (Link_GetMode() != LINK_MODE_CHILD && levelArchive != ARCHIVE_NONE) {
            UnloadArchive(levelArchive);
        }
        LoadDebugFont();
        LoadFog();
        LoadTextureTransformers();
        LoadSkybox();
        gStageResourcesReady = 1;
        mParticle.Initialise();

        u8 f2fc = gPrevReturnState;
        gVsExitScreenActive = 0;
        sVsExitScreenStep = VS_EXIT_STEP_MENU;
        gShowTouchScreenArrows = 0;
        sPauseInputLockout = 0;
        if (f2fc != 1) {
            gLevelClearScreenActive = 0;
            gLevelClearStep = LC_STEP_INIT;
        }
        gMainScreenLayers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;

        GX_SetVisiblePlane(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ);
        if (!IsCastleFallCutsceneRunning()) {
            GXS_SetVisiblePlane(gSubScreenLayers);
        }
        dCc_c::listHead = 0;
        dExtShadowModel_c::CleanAll();
        gNextSublevel = -1;

        if (gSessionState != SESSION_NONE) {
            mWaitingForLoad = 1;
        }
    }

    if (mWaitingForLoad != 0) {
        if (Session_IsHandshakeDone() == 0)
            return -1;
    }

    gSessionActive = 0;
    RandomState_Seed(&gActorRng.value, Link_GetFrameCounter());
    gNumVsStarsCollected = 0;
    u32 idx = Link_GetFrameCounter() % NUM_VS_STAR_SPAWN_ORDERS;
    gVsStarSpawnOrder = (u8 *)VS_STAR_SPAWN_ORDERS[idx];

    return 1;
}

/* Runtime asset handles resolved through the overlay 0 file table. */
enum ZN10dScStage_c14LoadGraphics2DEbi_AssetId {
    ASSET_D_2D_FRAMEWORK_PAGE_NSC_BIN = 0x022f,
    ASSET_D_2D_FRAMEWORK_SELECT_PAUSE_NSC_BIN = 0x0230,
    ASSET_D_2D_OP_BG_CL01_NCG_BIN = 0x0239,
    ASSET_D_2D_OP_BG_CL01_NSC_BIN = 0x023a,
    ASSET_D_2D_OP_BG_CL02_NSC_BIN = 0x023b,
    ASSET_D_2D_OP_BG_CL_NCL_BIN = 0x023c,
    ASSET_D_2D_OP_OBJ_CL_NCG_BIN = 0x023d,
    ASSET_D_2D_OP_OBJ_CL_NCL_BIN = 0x023e,
    ASSET_D_2D_UPR_TOUCH_TO_SELECT_NSC_BIN = 0x025c
};

extern "C" void LoadFont(u8 arg);
extern "C" int GetOwnerLanguage(void);
void LoadControllerModeText(int a);
void LoadFont3D(void);
extern "C" {
void SetBg0Offset(int a, int b);
u32 LoadCompressedFileAt(int fileID, void *target);
int LoadFileAt(int handle, void *dest);
void SetSubBg0Offset(int a, int b);
void SetSubBg1Offset(int a, int b);
void SetSubBg2Offset(int a, int b);
}

/* Sets up the 2D layers: font, bottom screen backgrounds and the menu graphics. */
void dScStage_c::LoadGraphics2D(bool vsMode, int sublevel) {
    char *screenMap;
    char *subBg2Screen;

    G2_SetBG3Priority(0);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8800,
                         GX_BG_CHARBASE_0x00000);
    G2_BG3Mosaic(0);
    SetBg0Offset(0, 0);

    G2_SetBG2Priority(1);
    G2_BG2Mosaic(0);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6800,
                         GX_BG_CHARBASE_0x10000);

    if (vsMode == 0) {
        LoadFont(0);
        if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
            LoadCompressedFileAt(FILE_D_2D_UPR_PLAY_MODE_SELECT_S_NCG_BIN, G2_GetBG2CharPtr());
        } else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN) {
            LoadCompressedFileAt(FILE_D_2D_UPR_PLAY_MODE_SELECT_I_NCG_BIN, G2_GetBG2CharPtr());
        } else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
            LoadCompressedFileAt(FILE_D_2D_UPR_PLAY_MODE_SELECT_G_NCG_BIN, G2_GetBG2CharPtr());
        } else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH) {
            LoadCompressedFileAt(FILE_D_2D_UPR_PLAY_MODE_SELECT_F_NCG_BIN, G2_GetBG2CharPtr());
        } else {
            LoadCompressedFileAt(FILE_D_2D_UPR_PLAY_MODE_SELECT_E_NCG_BIN, G2_GetBG2CharPtr());
        }
        LoadFileAt(FILE_D_2D_UPR_PLAY_MODE_SELECT_NCL_BIN, (void *)HW_BG_PLTT);
        screenMap = (char *)G2_GetBG2ScrPtr();
        LoadCompressedFileAt(FILE_D_2D_UPR_PLAY_MODEA_SELECT_NSC_BIN, screenMap);
        LoadCompressedFileAt(FILE_D_2D_UPR_PLAY_MODEB_SELECT_NSC_BIN, screenMap + BG1_MAP_SELECT);
        LoadCompressedFileAt(FILE_D_2D_UPR_PLAY_MODEC_SELECT_NSC_BIN, screenMap + BG1_MAP_SAVE);
        LoadControllerModeText(MSG_CONTROLLER_MODE);
    } else {
        LoadFont3D();
    }

    if (IsGameMode(GAME_MODE_ADVENTURE) && (gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) == 0 &&
        !IsKuppaScriptRunning()) {
        G2S_SetBG0Priority(0);
        G2S_BG0Mosaic(0);
        G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_512x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8000,
                          GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
        G2S_SetBG1Priority(0);
        G2S_BG1Mosaic(0);
        G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_512x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                          GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
        G2S_SetBG1Priority(0);
        G2S_BG1Mosaic(0);
        G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xc000,
                              GX_BG_CHARBASE_0x00000);

        LoadCompressedFileAt(ASSET_D_2D_OP_BG_CL01_NCG_BIN, G2S_GetBG0CharPtr());
        LoadFileAt(ASSET_D_2D_OP_BG_CL_NCL_BIN, (void *)HW_DB_BG_PLTT);
        LoadCompressedFileAt(ASSET_D_2D_OP_BG_CL02_NSC_BIN, G2S_GetBG0ScrPtr());
        LoadCompressedFileAt(ASSET_D_2D_OP_BG_CL01_NSC_BIN, G2S_GetBG1ScrPtr());
        LoadCompressedFileAt(ASSET_D_2D_OP_OBJ_CL_NCG_BIN, G2S_GetOBJCharPtr());
        LoadFileAt(ASSET_D_2D_OP_OBJ_CL_NCL_BIN, (void *)HW_DB_OBJ_PLTT);
        {
            char *clearScreenMap = (char *)G2S_GetBG2ScrPtr();
            volatile u16 fillTile = CLEAR_SCREEN_FILL_TILE;
            MI_CpuFill16(clearScreenMap, fillTile, BG_SCREEN_MAP_SIZE);
        }
        gSubScreenLayers =
            DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_OBJ;
        SetSubBg0Offset(0, 0);
        SetSubBg1Offset(0, 0);
        SetSubBg2Offset(0, 0);
        return;
    }

    G2S_SetBG0Priority(0);
    G2S_BG0Mosaic(0);
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                      GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(0);
    G2S_BG1Mosaic(0);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6000,
                      GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
    G2S_SetBG2Priority(STAGE_BG2_PRIORITY);
    G2S_BG2Mosaic(0);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9800,
                          GX_BG_CHARBASE_0x00000);

    if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
        LoadCompressedFileAt(FILE_D_2D_TOUCH_SELECT_4BIT_S_NCG_BIN, G2S_GetBG0CharPtr());
    } else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN) {
        LoadCompressedFileAt(FILE_D_2D_TOUCH_SELECT_4BIT_I_NCG_BIN, G2S_GetBG0CharPtr());
    } else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
        LoadCompressedFileAt(FILE_D_2D_TOUCH_SELECT_4BIT_G_NCG_BIN, G2S_GetBG0CharPtr());
    } else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH) {
        LoadCompressedFileAt(FILE_D_2D_TOUCH_SELECT_4BIT_F_NCG_BIN, G2S_GetBG0CharPtr());
    } else {
        LoadCompressedFileAt(FILE_D_2D_TOUCH_SELECT_4BIT_E_NCG_BIN, G2S_GetBG0CharPtr());
    }

    LoadFileAt(FILE_D_2D_TOUCH_SELECT_4BIT_NCL_BIN, (void *)HW_DB_BG_PLTT);
    screenMap = (char *)G2S_GetBG1ScrPtr();
    LoadCompressedFileAt(FILE_D_2D_FRAMEWORK_SELECT_NSC_BIN, screenMap + BG1_MAP_SELECT);
    LoadCompressedFileAt(FILE_D_2D_FRAMEWORK_SAVE_NSC_BIN, screenMap + BG1_MAP_SAVE);

    if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
        LoadCompressedFileAt(FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_S_NSC_BIN,
                             screenMap + BG1_MAP_PLAY_MODE);
        LoadCompressedFileAt(FILE_D_2D_FRAMEWORK_OPTION_S_NSC_BIN, screenMap + BG1_MAP_OPTION);
    } else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN) {
        LoadCompressedFileAt(FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_I_NSC_BIN,
                             screenMap + BG1_MAP_PLAY_MODE);
        LoadCompressedFileAt(FILE_D_2D_FRAMEWORK_OPTION_I_NSC_BIN, screenMap + BG1_MAP_OPTION);
    } else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
        LoadCompressedFileAt(FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_G_NSC_BIN,
                             screenMap + BG1_MAP_PLAY_MODE);
        LoadCompressedFileAt(FILE_D_2D_FRAMEWORK_OPTION_G_NSC_BIN, screenMap + BG1_MAP_OPTION);
    } else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH) {
        LoadCompressedFileAt(FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_F_NSC_BIN,
                             screenMap + BG1_MAP_PLAY_MODE);
        LoadCompressedFileAt(FILE_D_2D_FRAMEWORK_OPTION_F_NSC_BIN, screenMap + BG1_MAP_OPTION);
    } else {
        LoadCompressedFileAt(FILE_D_2D_BTM_FRAMEWORK_PLAY_MODE_SELECT_E_NSC_BIN,
                             screenMap + BG1_MAP_PLAY_MODE);
        LoadCompressedFileAt(FILE_D_2D_FRAMEWORK_OPTION_E_NSC_BIN, screenMap + BG1_MAP_OPTION);
    }

    subBg2Screen = (char *)G2S_GetBG2ScrPtr();
    LoadCompressedFileAt(FILE_D_2D_TOUCH_AREA_MODEAB_NSC_BIN, subBg2Screen);
    LoadCompressedFileAt(FILE_D_2D_TOUCH_AREA_MODEC_NSC_BIN, subBg2Screen + BG2_MAP_TOUCH_AREA_MODEC);

    if (vsMode != 0) {
        if (gSessionState != SESSION_NONE) {
            return;
        }
        if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
            LoadCompressedFileAt(FILE_D_2D_UPR_PLAY_MODE_SELECT_S_NCG_BIN, G2_GetBG2CharPtr());
        } else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN) {
            LoadCompressedFileAt(FILE_D_2D_UPR_PLAY_MODE_SELECT_I_NCG_BIN, G2_GetBG2CharPtr());
        } else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
            LoadCompressedFileAt(FILE_D_2D_UPR_PLAY_MODE_SELECT_G_NCG_BIN, G2_GetBG2CharPtr());
        } else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH) {
            LoadCompressedFileAt(FILE_D_2D_UPR_PLAY_MODE_SELECT_F_NCG_BIN, G2_GetBG2CharPtr());
        } else {
            LoadCompressedFileAt(FILE_D_2D_UPR_PLAY_MODE_SELECT_E_NCG_BIN, G2_GetBG2CharPtr());
        }
        LoadFileAt(FILE_D_2D_UPR_PLAY_MODE_SELECT_NCL_BIN, (void *)HW_BG_PLTT);
        LoadCompressedFileAt(ASSET_D_2D_UPR_TOUCH_TO_SELECT_NSC_BIN,
                             (char *)G2_GetBG2ScrPtr() + BG2_MAP_PAGE_OR_TOUCH_TO_SELECT);
        LoadCompressedFileAt(FILE_D_2D_FRAMEWORK_GAMEOVER_NSC_BIN, screenMap + BG1_MAP_GAMEOVER_NO_SAVE);
        return;
    }

    if (SublevelToLevel(sublevel) == COURSE_CASTLE) {
        volatile u16 blankTile = 0;
        MI_CpuFill16(screenMap, blankTile, BG_SCREEN_ROW_BYTES);
        LoadCompressedFileAt(ASSET_D_2D_FRAMEWORK_SELECT_PAUSE_NSC_BIN, screenMap + BG_SCREEN_ROW_BYTES);
        LoadCompressedFileAt(ASSET_D_2D_FRAMEWORK_PAGE_NSC_BIN, (char *)G2_GetBG2ScrPtr() + BG2_MAP_PAGE_OR_TOUCH_TO_SELECT);
        LoadCompressedFileAt(ASSET_D_2D_UPR_TOUCH_TO_SELECT_NSC_BIN,
                             (char *)G2_GetBG2ScrPtr() + BG2_MAP_TOUCH_TO_SELECT_CASTLE);
        LoadCompressedFileAt(FILE_D_2D_FRAMEWORK_NO_SAVE_NSC_BIN, screenMap + BG1_MAP_GAMEOVER_NO_SAVE);
        return;
    }

    LoadCompressedFileAt(ASSET_D_2D_UPR_TOUCH_TO_SELECT_NSC_BIN,
                         (char *)G2_GetBG2ScrPtr() + BG2_MAP_PAGE_OR_TOUCH_TO_SELECT);
    LoadCompressedFileAt(ASSET_D_2D_FRAMEWORK_SELECT_PAUSE_NSC_BIN, screenMap);
}

/* Slot 1 keeps the fader/sound reset and skips Scene's graphics setup.
 * The boolean result and this pointer pass through the ROM's tail call. */
bool dScStage_c::BeforeInitResources() {
    return ResetFadersAndSound();
}

/* Whether sublevel is one of Tiny-Huge Island's two outside sides. */
int IsLevelTinyHugeIslandOutside(int sublevel) {
    return sublevel == SUBLEVEL_TIBI_DEKA_D || sublevel == SUBLEVEL_TIBI_DEKA_T;
}

/* Whether sublevel is inside the castle: ground floor, basement, upper floors or the rec room. */
int IsLevelInsideCastle(int sublevel) {
    if (sublevel == SUBLEVEL_CASTLE_1F || sublevel == SUBLEVEL_CASTLE_B1 ||
        sublevel == SUBLEVEL_CASTLE_2F || sublevel == SUBLEVEL_PLAYROOM)
        return 1;
    return 0;
}

/* The sound group of sublevel group; Bob-omb Battlefield has its own for stars 1, 2, 4. */
int GetSoundGroupID(int group, int sub) {
    unsigned char v = sStageSoundGroups[group * STAGE_SOUND_ENTRIES_PER_LEVEL];
    if (group != SUBLEVEL_BOMBHEI_MAP)
        return v;
    if (sub == 1 || sub == 4) // stars 1 and 4 share a sound group
        return STAGE_SOUND_GROUP_BOB_STARS_1_4;
    if (sub == 2) // star 2 has its own
        return STAGE_SOUND_GROUP_BOB_STAR_2;
    return v;
}

/* Unloads the per-level overlay (if any) then the object overlays. A free
 * C++ function: the ROM symbol is the compiler's mangling of
 * UnloadLevelOverlays(int). */
extern "C" void UnloadOverlay(int ovID);

/* Unloads the level overlay and the object overlays of levelID. */
void UnloadLevelOverlays(int levelID) {
    if (sLoadedLevelOverlay != -1) {
        UnloadOverlay(sLoadedLevelOverlay);
        sLoadedLevelOverlay = -1;
    }
    LoadOrUnloadObjectOverlays(UnloadOverlay, levelID);
}

/* The entry scene's early load: bring a level's overlays in before the
   stage starts, and leave sLevelOverlaysPreloaded set so the stage's own
   LoadLevelOverlays call only checks the overlay and clears it. Coined name. */
void PreloadLevelOverlays(int levelID) {
    LoadLevelOverlays(levelID);
    sLevelOverlaysPreloaded = 1;
}

/* Loads the level overlay and the object overlays of level (or checks the preloaded one). */
void LoadLevelOverlays(int level) {
    if (sLevelOverlaysPreloaded) {
        if (sLoadedLevelOverlay != sLevelOverlayIds[level])
            OS_Terminate();
        sLevelOverlaysPreloaded = 0;
        return;
    }
    int ov = sLevelOverlayIds[level];
    if (ov != -1) {
        LoadOverlay(ov);
        sLoadedLevelOverlay = ov;
    }
    LoadOrUnloadObjectOverlays(LoadOverlay, level);
}

/* Loads or unloads, through fn, the actor-bank overlays sublevel idx uses and the
 * Bowser fight and common overlays. */
void LoadOrUnloadObjectOverlays(void (*fn)(int), int idx) {
    unsigned int i;
    if (IsVsMode())
        return;
    for (i = 0; i < NUM_ACTOR_BANK_OVERLAYS; i++) {
        if (!IsVsMode() || i == NUM_ACTOR_BANK_OVERLAYS - 1) {
            unsigned char v = sLevelActorBanks[idx][i];
            if (v != 0) {
                fn(sActorBankOverlayIds[i].t[v]);
            }
        }
    }
    if (idx == SUBLEVEL_KOOPA1_BOSS || idx == SUBLEVEL_KOOPA2_BOSS || idx == SUBLEVEL_KOOPA3_BOSS) {
        fn((int)&OVERLAY_60_ID);
        return;
    }
    if (!IsVsMode()) {
        fn((int)&OVERLAY_98_ID);
    }
    fn((int)&OVERLAY_102_ID);
}

/* The STAGE registry factory. Every instruction falls out of the one `new`:
 * fBase_c::operator new(sizeof(dScStage_c)), fBase_c's C2, the inlined
 * dBase_c and dScene_c vptr stores and pauseFlags ORs, this class's vptr,
 * then the out-of-line constructors of mParticle, mModel and
 * mMeshCollider in member order. The null check is `new`'s own.
 * Reconstructed source-style name (later EAD lineage supplies classInit);
 * historical alias Stage_Spawn. */
dScStage_c *dScStage_c_classInit() {
    return new dScStage_c();
}

extern "C" {
/* The decimal divisors RenderNumber uses, the stage OAM/camera tables and the
   twelve-overlay pointer record, the six VS star spawn orders, and the stage
   sound records GetSoundGroupID and LoadAndSetMusic_Layer1 read. */
extern const u8 sDecimalDivisors[4] = {
    0x64,
    0x0a,
    0x01,
    0x00,
};
extern const u8 sCharacterExitWipes[308] = {
    0x00, 0x01, 0x02, 0x03, 0xc3, 0x00, 0x83, 0x01, 0x6e, 0x01, 0x76, 0x01, 0x65, 0x02, 0x71, 0x02,
    0x6c, 0x02, 0x7b, 0x02, 0x6a, 0x02, 0x7b, 0x02, 0x00, 0xd0, 0x07, 0x00, 0x00, 0xd0, 0x07, 0x00,
    0x00, 0xd0, 0x07, 0x00, 0x05, 0x08, 0x04, 0x08, 0x07, 0x08, 0x08, 0x08, 0x03, 0x08, 0x06, 0x08,
    0xc5, 0x80, 0x00, 0x00, 0xc5, 0x80, 0xc5, 0x80, 0xc5, 0x80, 0xc5, 0x80, 0x03, 0x08, 0x06, 0x08,
    0xc5, 0x80, 0x00, 0x00, 0xc5, 0x80, 0xc5, 0x80, 0xc5, 0x80, 0xc5, 0x80, 0xc5, 0x80, 0xc5, 0x80,
    0xc5, 0x80, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00,
    0x04, 0x00, 0x00, 0x00, 0xf8, 0x07, 0xf9, 0x07, 0xfa, 0x07, 0xfb, 0x07, 0xfc, 0x07, 0xfd, 0x07,
    0xfe, 0x07, 0xff, 0x07, 0x00, 0x08, 0x01, 0x08, 0x02, 0x08, 0x00, 0x00, 0x23, 0x02, 0x0a, 0x25,
    0x04, 0x09, 0x27, 0x05, 0x09, 0x27, 0x05, 0x09, 0x2c, 0x32, 0x03, 0x2e, 0x0c, 0x04, 0x30, 0x05,
    0x0b, 0x0c, 0x03, 0x00, 0x01, 0x00, 0x02, 0x00, 0x04, 0x00, 0x08, 0x00, 0x10, 0x00, 0x20, 0x00,
    0x40, 0x00, 0x80, 0x00, 0x00, 0x04, 0x00, 0x40, 0x00, 0x80, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x02, 0x00, 0x04, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x40, 0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x04, 0x04, 0x00, 0x08, 0x00, 0x01, 0x00, 0x00, 0x40,
    0x02, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0xc0, 0x00, 0x40, 0x00, 0x80, 0x00, 0x60,
    0x00, 0xa0, 0x00, 0x60, 0x00, 0x00, 0x00, 0x20, 0x00, 0xe0, 0x00, 0x20, 0x00, 0x80, 0x00, 0x60,
    0x00, 0xa0, 0x00, 0x60, 0x96, 0x01, 0x97, 0x01, 0x98, 0x01, 0x99, 0x01, 0x9a, 0x01, 0x9b, 0x01,
    0x9c, 0x01, 0x9d, 0x01, 0x9e, 0x01, 0x9f, 0x01, 0xa0, 0x01, 0xa1, 0x01, 0xa2, 0x01, 0xa3, 0x01,
    0xa4, 0x01, 0xb3, 0x01,
};
/* The twelve overlay model files every stage loads and releases. */
extern ModelFile gCoinYellowPoly4ModelFile;
extern ModelFile gCoinYellowPoly32ModelFile;
extern ModelFile gCoinRedPoly4ModelFile;
extern ModelFile gCoinRedPoly32ModelFile;
extern ModelFile gMarioCapModelFile;
extern ModelFile gLuigiCapModelFile;
extern ModelFile gWarioCapModelFile;
extern ModelFile gYoshiEggModelFile;
extern ModelFile gYoshiCubeEggModelFile;
extern ModelFile gPowerStarModelFile;
extern ModelFile gTransparentStarModelFile;
extern ModelFile gNumberModelFile;
extern SharedFilePtr *const sStageCommonModelFiles[12] = {
    &gCoinYellowPoly4ModelFile,  // data/normal_obj/coin/coin_poly4.bmd
    &gCoinYellowPoly32ModelFile, // data/normal_obj/coin/coin_poly32.bmd
    &gCoinRedPoly4ModelFile,     // data/normal_obj/coin/coin_red_poly4.bmd
    &gCoinRedPoly32ModelFile,    // data/normal_obj/coin/coin_red_poly32.bmd
    &gMarioCapModelFile,        // data/normal_obj/obj_mario_cap/mario_cap.bmd
    &gLuigiCapModelFile,        // data/normal_obj/obj_mario_cap/luigi_cap.bmd
    &gWarioCapModelFile,        // data/normal_obj/obj_mario_cap/wario_cap.bmd
    &gYoshiEggModelFile,        // data/player/yoshi_egg.bmd
    &gYoshiCubeEggModelFile,        // data/player/yoshi_cube_egg.bmd
    &gPowerStarModelFile,        // data/normal_obj/star/obj_star.bmd
    &gTransparentStarModelFile,  // data/normal_obj/star/obj_star_kara.bmd
    &gNumberModelFile,        // data/normal_obj/number/number.bmd
};
extern const char VS_STAR_SPAWN_ORDERS[6][12] = {
    {0, 1, 2, 3, 4, 0, 0, 0, 0, 0, 0, 0}, {0, 1, 3, 2, 4, 0, 0, 0, 0, 0, 0, 0},
    {0, 2, 1, 3, 4, 0, 0, 0, 0, 0, 0, 0}, {0, 2, 3, 1, 4, 0, 0, 0, 0, 0, 0, 0},
    {0, 3, 2, 1, 4, 0, 0, 0, 0, 0, 0, 0}, {0, 3, 1, 2, 4, 0, 0, 0, 0, 0, 0, 0},
};
extern const u8 sStageSoundGroups[156] = {
    0x03, 0x20, 0xff, 0x03, 0x20, 0xff, 0x03, 0x20, 0x39, 0x03, 0x20, 0xff, 0x03, 0x20, 0x39, 0x03,
    0x20, 0x39, 0x06, 0x21, 0x3a, 0x07, 0x22, 0x3a, 0x08, 0x23, 0x3b, 0x08, 0x23, 0x3b, 0x09, 0x24,
    0x3c, 0x09, 0x24, 0x41, 0x0a, 0x25, 0x3d, 0x0b, 0x28, 0x3e, 0x0c, 0x29, 0x3f, 0x0c, 0x29, 0x3f,
    0x0d, 0x2a, 0x3f, 0x0e, 0x2a, 0x3e, 0x0f, 0x2b, 0x3b, 0x10, 0x2d, 0x3c, 0x10, 0x2d, 0x3e, 0x11,
    0x2e, 0x3e, 0x12, 0x2f, 0x3a, 0x12, 0x2f, 0x41, 0x13, 0x30, 0x3a, 0x13, 0x30, 0x3a, 0x14, 0x30,
    0x3e, 0x15, 0x31, 0x41, 0x16, 0x32, 0x41, 0x18, 0x26, 0x41, 0x19, 0x26, 0x3b, 0x17, 0x26, 0x41,
    0x1d, 0x26, 0x41, 0x1c, 0x26, 0x3e, 0x20, 0x26, 0x41, 0x1a, 0x27, 0x40, 0x1b, 0x27, 0x42, 0x1e,
    0x2c, 0x40, 0x1f, 0x2c, 0x42, 0x21, 0x33, 0x40, 0x22, 0x33, 0x43, 0x03, 0x20, 0xff, 0x23, 0x34,
    0x41, 0x24, 0x35, 0x44, 0x28, 0x37, 0x3e, 0x28, 0x37, 0xff, 0x29, 0x37, 0x3d, 0x29, 0x37, 0xff,
    0x2a, 0x37, 0x3c, 0x2a, 0x37, 0xff, 0x03, 0x20, 0x39, 0x03, 0x20, 0xff,
};
extern const OvTbl sActorBankOverlayIds[7] = {
    {{0, 62, 63, 64, 65, 66, 67}}, {{0, 69, 70, 71, 72, 73, 74}}, {{0, 77, 78, 79, 80, 81, 82}},
    {{0, 84, 85, 86, 87, 0, 0}},   {{0, 89, 90, 91, 92, 0, 0}},   {{0, 94, 95, 96, 97, 0, 0}},
    {{0, 100, 101, 0, 0, 0, 0}},
};
extern const int sLevelOverlayIds[52] = {
    8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25,
    26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43,
    44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59,
};
extern const unsigned char sLevelActorBanks[52][7] = {
    {0, 0, 5, 1, 4, 0, 0}, {1, 1, 0, 2, 1, 1, 1}, {2, 0, 4, 2, 1, 1, 1}, {2, 0, 0, 2, 1, 0, 1},
    {0, 0, 4, 2, 1, 0, 1}, {0, 0, 4, 2, 1, 0, 1}, {1, 1, 2, 1, 3, 2, 1}, {1, 0, 3, 1, 3, 1, 1},
    {3, 0, 0, 1, 0, 1, 1}, {3, 0, 0, 0, 0, 0, 0}, {0, 4, 5, 1, 1, 1, 1}, {0, 0, 0, 0, 1, 0, 1},
    {2, 3, 4, 1, 1, 2, 1}, {4, 3, 4, 1, 1, 2, 1}, {3, 3, 4, 1, 0, 2, 0}, {3, 0, 4, 0, 1, 2, 1},
    {1, 2, 4, 1, 4, 3, 0}, {5, 2, 0, 1, 3, 0, 0}, {3, 2, 3, 1, 2, 1, 1}, {3, 2, 5, 1, 0, 1, 0},
    {0, 0, 5, 1, 0, 0, 0}, {1, 2, 1, 1, 2, 0, 0}, {1, 2, 4, 1, 3, 1, 1}, {0, 0, 0, 0, 0, 0, 0},
    {1, 2, 1, 1, 3, 1, 1}, {1, 2, 0, 1, 0, 1, 1}, {0, 2, 0, 1, 0, 0, 0}, {4, 2, 1, 1, 3, 0, 0},
    {1, 2, 1, 1, 3, 2, 0}, {0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 1, 1}, {0, 0, 0, 1, 0, 0, 0},
    {0, 2, 0, 1, 3, 2, 0}, {4, 0, 0, 1, 0, 0, 0}, {0, 0, 0, 1, 0, 0, 0}, {0, 2, 0, 1, 3, 2, 0},
    {0, 0, 0, 0, 1, 0, 0}, {3, 2, 4, 1, 3, 2, 0}, {0, 0, 0, 0, 1, 0, 0}, {1, 2, 3, 1, 3, 2, 0},
    {0, 0, 0, 0, 1, 0, 0}, {0, 0, 0, 0, 4, 0, 0}, {1, 0, 1, 1, 0, 0, 1}, {1, 0, 1, 1, 0, 0, 1},
    {3, 0, 1, 1, 3, 0, 0}, {6, 6, 0, 1, 1, 0, 0}, {2, 3, 0, 1, 1, 0, 1}, {2, 0, 0, 2, 1, 0, 0},
    {3, 0, 5, 1, 3, 0, 0}, {3, 5, 0, 0, 1, 0, 0}, {0, 0, 4, 2, 1, 0, 1}, {0, 0, 0, 2, 0, 0, 1},
};
}
