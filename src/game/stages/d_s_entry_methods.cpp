//cpp
/* leftovers:
 * - defer_codegen off stays, and the file stays in ROM order, the
 *   same form as d_s_entry.cpp directly below. Reordering moves the
 *   run.
 * - This is the upper part of dScEntry_c's translation unit. The
 *   lower part is d_s_entry.cpp, an
 *   intact object that owns the vtable, the typeinfo and the entry_*
 *   .data claims. The two now abut. Joining them makes one intact
 *   object over the whole unit that must also own the
 *   unit's .bss step sets and its initializer __sinit_ov075_0211bb00,
 *   which is still a shard. That join is its own promotion.
 * - The host steps are members with coined
 *   names (recruit, solo confirm, solo start, session start).
 * - The transition helpers use native Step member-pointer copies.
 * - The destructor, the key function, is in d_s_entry.cpp. This file
 *   defines no virtual the class declares first, so it emits no
 *   dScEntry_c vtable or typeinfo.
 * - OamAnimation() and icon_c() stay out of line, closing the run
 *   after the RESULT factory. Both profile factories are
 *   `return new dScEntry_c`.
 * - The header names the entry object and shared step workspace. The
 *   transition helpers use the typed pending StepSet pointer at 0x6c.
 * - InitResources keeps its `int isResult = (actorID == 7)' flag locals.
 *   Folding the first one into its condition rewrites the function
 *   (999 words, measured).
 * - The arm9 globals and the dEntObj_c helpers it calls keep their
 *   linker names. Naming belongs with recovered members.
 *
 * dScEntry_c, the course-entry / results scene. ov075 .text
 * of this file: the round tally, the two InitResources
 * halves, the settings, quit, rematch and results steps, the
 * course-select and match-loading steps, the player-select and sync
 * steps, the
 * waiting-text render, the helpers through SetSteps, the
 * six scene methods, the RESULT factory, then the OamAnimation and
 * icon_c constructors. The ENTRY factory is not in
 * this file. It sits past the constructor tail that closes this
 * run. The code after it is reached from dEntObj_c (d_ent_obj.cpp)
 * and through tables __sinit_ov075_0211c51c reads, not from this
 * class.
 */
#pragma defer_codegen off

#include "types.h"
#include "GameMode.h"
#include "ProfileId.h"
#include "nitro/os/ownerInfo.h"
#include "nitro/hw/registers.h"
#include "PlayerInput.h"
#include "private/controller_input.h"
#include "Sound.h"
#include "decl_common.h"
#include "LinkSettings.h"
#include "dScEntry_c.h"
#include "dFdBrightness_c.h"
#include "AsyncJob.h"
#include "Heap.h"

/* The Nitro SDK's sub-engine palette loader. No header in the tree
 * declares the namespace yet; d_s_star_sel_methods.cpp spells it the
 * same way. */

extern "C" void Session_ArmHandshake(void);
extern int gSessionState;

extern "C" void Enable3dEngines(void);
extern "C" void MultiplayerScreens_SetUpDisplay(void);
extern "C" int Link_IsHost(void);
extern "C" void LoadTextNarcs(void);
extern "C" int LoadArchive(int idx);
extern "C" void MultiplayerScreens_LoadSubGraphics(void);
extern "C" void *LoadFile(int handle);
extern "C" void SetBg0Offset(int a, int b);
extern "C" void SetBg2Offset(int a, int b);
extern "C" void SetBg3Offset(int a, int b);
extern "C" void SetSubBg0Offset(int a, int b);
extern "C" void SetSubBg2Offset(int a, int b);
extern "C" void SetSubBg3Offset(int a, int b);
void LoadFont3D(void);
extern "C" int Link_GetMode(void);
extern "C" void UnloadArchive(int i);
extern "C" void Session_Start(int arg);

/* The scene's graph callback: the scene registers its own object here and
   clears it on the way out. The frame calls its four slots: GraphCallback0 at
   the frame start (BeginFrame), GraphCallback1 before the frame wait
   (RunGraphCallback1), GraphCallback2 and GraphCallback3 in the VBlank IRQ
   (CommitDisplayState, RunGraphCallback3). dGraph_c::callback_c is the ROM-proven base
   of every scene's nested graphCallback_c (include/dGraph_c.h). */
extern dGraph_c::callback_c *gGraphCallback;
extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;
extern s32 gFrameStep;

/* The scene manager Behavior polls through its slot 5. */
extern dFdBrightness_c *gSceneFader;

#include "dEntObj_c.h"
#include "OAM.h"
#include "OamAttr.h"
#include "nitro/gx/g2.h"
#include "dBase_c.h"
#include "nitro/gx/gx_bgcnt.h"
#include "Message.h"
#include "nitro/gx/gx_load.h"
#include "nitro/mi/memory.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"
#include "nitro/pad/pad_keys.h"
#include "Link.h"

/* ChangeStepsAfterDelay delays: after a menu choice, after a sync. */
#define ENTRY_MENU_DELAY_FRAMES 20
#define ENTRY_SYNC_DELAY_FRAMES 5
/* The VS "one moment, please" message the sync screens show. */
#define VS_MSG_ONE_MOMENT 0x145

/* Durations in frames (mStepDelay and the waiting counters). */
#define ENTRY_QUIT_FRAMES                 20  /* EnterQuit: before the fade */
#define ENTRY_RESULTS_FRAMES              600 /* the results stay up at most this long */
#define ENTRY_RESULTS_SKIP_DELAY          540 /* below it a touch skips them */
#define ENTRY_RESULTS_READY_DELAY         480
#define ENTRY_MATCH_LOAD_MAX_FRAMES       240
#define ENTRY_PLAYER_SELECT_INTRO_FRAMES  180
#define ENTRY_PLAYER_WAIT_TIMEOUT         900  /* playerWaitTicks: then the session aborts */
#define ENTRY_SYNC_TIMEOUT                2700 /* syncTicks: then the session aborts */
#define ENTRY_WAVE_PAUSE_FRAMES           120  /* between two waves of the waiting text */
/* StopLoadedMusic_Layer1's argument: the fade-out in frames. */
#define ENTRY_MUSIC_FADE_FRAMES           60
#define ENTRY_ERROR_MUSIC_FADE_FRAMES     4

/* The sound settings' icons (mIcons) and rows (mSelectedIcon). */
#define ENTRY_SOUND_ICON_LEFT_ARROW        0
#define ENTRY_SOUND_ICON_RIGHT_ARROW       1
#define ENTRY_SOUND_ICON_MODE              2
#define ENTRY_SOUND_ICON_BACKLIGHT_ON      3
#define ENTRY_SOUND_ICON_BACKLIGHT_OFF     4
#define ENTRY_SOUND_ICON_OK                5
#define ENTRY_SOUND_ICON_SOUND_CAPTION     6
#define ENTRY_SOUND_ICON_BACKLIGHT_CAPTION 7
#define ENTRY_SOUND_ICON_BACK              8
#define ENTRY_SOUND_NUM_ICONS              9
#define ENTRY_SOUND_ROW_SOUND              0
#define ENTRY_SOUND_ROW_BACKLIGHT          1
#define ENTRY_SOUND_ROW_OK                 2
/* The control settings: icons 0-2 and their rows are the CONTROLLER_MODE_*. */
#define ENTRY_CONTROL_ICON_OK              3
#define ENTRY_CONTROL_ICON_BACK            4
#define ENTRY_CONTROL_NUM_ICONS            5
/* The sound settings' row labels on BG2: palette 4 lit, 3 plain. */
#define ENTRY_PLTT_SELECTED                0x4000
#define ENTRY_PLTT_NORMAL                  0x3000
#define BG_SCR_ENTRY_NO_PALETTE            0xfff /* a screen entry's tile and flip bits */

/* The archive files this unit loads, named after their ROM file names. An id
 * is the archive (ar0 0x8000, en1 0x8400, c2d 0x9800, ar1 0x9c00, then one archive per
 * language from 0xa000: English, French, German, Italian, Spanish) plus the
 * file index inside it. */
enum EntryFileId {
    FILE_D_2D_BATTLE_BTM_RESULTS_LOSES_NSC_BIN = 0x8401,
    FILE_D_2D_BATTLE_BTM_RESULTS_NCG_BIN = 0x8402,
    FILE_D_2D_BATTLE_BTM_RESULTS_NCL_BIN = 0x8403,
    FILE_D_2D_BATTLE_BTM_RESULTS_WINS_NSC_BIN = 0x8404,
    FILE_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG_NCL_BIN = 0x8406,
    FILE_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG_NSC_BIN = 0x8407,
    FILE_D_2D_BATTLE_FRAMEWORK_WAITING_NSC_BIN = 0x8409,
    FILE_D_2D_BATTLE_PLAYER_SELECT_BG1_NSC_BIN = 0x840a,
    FILE_D_2D_BATTLE_PLAYER_SELECT_BG2_NSC_BIN = 0x840b,
    FILE_D_2D_BATTLE_UPR_2VS_WINNER_NSC_BIN = 0x840c,
    FILE_D_2D_BATTLE_UPR_2VS_WINNER_TRANSLUCENT_NSC_BIN = 0x840d,
    FILE_D_2D_BATTLE_UPR_3VS_WINNER_NSC_BIN = 0x840e,
    FILE_D_2D_BATTLE_UPR_3VS_WINNER_TRANSLUCENT_NSC_BIN = 0x840f,
    FILE_D_2D_BATTLE_UPR_4VS_WINNER_NSC_BIN = 0x8410,
    FILE_D_2D_BATTLE_UPR_4VS_WINNER_TRANSLUCENT_NSC_BIN = 0x8411,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_NCL_BIN = 0x8412,
    FILE_D_2D_BATTLE_UPR_RESULTS_BG_NCG_BIN = 0x8413,
    FILE_D_2D_BATTLE_UPR_RESULTS_BG_NCL_BIN = 0x8414,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCL_BIN = 0x8415,
    FILE_D_2D_FRAMEWORK_GAMEOVER_NSC_BIN = 0x9801,
    FILE_D_2D_FRAMEWORK_NO_SAVE_NSC_BIN = 0x9802,
    FILE_D_2D_TOUCH_SELECT_4BIT_NCL_BIN = 0x9807,
    FILE_D_2D_UPR_PLAY_MODE_SELECT_NCL_BIN = 0x980b,
    FILE_D_2D_BATTLE_PLAYER_SELECT_BG1_FGIS_NSC_BIN = 0x980c,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_E_NSC_BIN = 0xa001,
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_ENG = 0xa002,
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_E_NSC_BIN = 0xa005,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_ENG = 0xa006,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_ENG = 0xa008,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_F_NSC_BIN = 0xa401,
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_FRA = 0xa402,
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_F_NSC_BIN = 0xa405,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_FRA = 0xa406,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_FRA = 0xa408,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_G_NSC_BIN = 0xa801,
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_GER = 0xa802,
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_G_NSC_BIN = 0xa805,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_GER = 0xa806,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_GER = 0xa808,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_I_NSC_BIN = 0xac01,
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_ITA = 0xac02,
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_I_NSC_BIN = 0xac05,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_ITA = 0xac06,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_ITA = 0xac08,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_S_NSC_BIN = 0xb001,
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_SPA = 0xb002,
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_S_NSC_BIN = 0xb005,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_SPA = 0xb006,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_SPA = 0xb008,
};

extern "C" int Link_IsNotHost(void);
extern "C" int Link_GetPostedPlayerCount(void);
extern "C" u32 LoadCompressedFileAt(int, void *);
int Sound_PlayIfNotActive(int, int, int, short);

void DisplayMessageVS(int, int, short, int);
void DrawPlayerNameVS(int, int, int);
extern "C" void Session_Stop(void);
extern "C" void Session_Leave(void);
extern "C" void Link_ReleaseDownloadPlayWait_Veneer(void);
void DisplayRecruitTextVS(void);

extern u8 gLinkedPlayerCount;
extern OamAttr *gLanguageObjSprites[];
extern dScEntry_c::StepSet sEntryPlayerSyncSteps;
// Behavior slot of the player-sync step set, at sEntryPlayerSyncSteps + 8.
extern dScEntry_c::Step sEntryPlayerSyncBehaviorStep;
extern dScEntry_c::StepSet sEntrySoloStartSteps;
extern dScEntry_c::StepSet sEntryQuitConfirmSteps;
extern OamAttr *sRecruitTextSpritesByLanguage[];
extern u8 gSessionDisconnectBits;
extern u8 gSessionSlotPresent[];
extern dScEntry_c::StepSet sEntrySoloConfirmSteps;
extern dScEntry_c::StepSet sEntrySessionStartSteps;

/* Course-select and match-loading steps, directly below the player-select
 * run in ROM order. The declarations below are the union of the six shards'
 * extern blocks, minus names this file already declares. */

extern "C" int Link_IsLoadSignalRaised(void);
extern "C" int AsyncJob_IsDone(void);
extern "C" void Link_DropLoadRequest(void);
extern unsigned char EntryCourseLoadStarted;
void PreloadLevelOverlays(int level);
extern "C" void Link_RaiseLoadRequest();
extern u8 gMatchPlayerCount;
extern s8 sVsCourseSublevels[4];
extern u8 gGameMode;
extern u8 gVsCourseIndex;

extern dScEntry_c::StepSet sEntryControlSettingsSteps;
extern dScEntry_c::StepSet sEntrySoundSettingsSteps;
extern struct OamAttr sCourseSelectTitleSprite[];

/* Result tally, the two InitResources halves and the settings, quit,
 * rematch and results steps, in ROM order ahead of the course-select
 * steps. */

extern s8 gNumStageStars[];
extern s16 gNumCoins[];
extern u8 gVsRoundWinners[];
extern u8 gVsRoundWins[];
extern u8 gSessionPlayerCount;
extern u8 gSessionDisconnectBits;
/* Raw on purpose: gDebugSettings (untyped arm9 .bss, 8 TUs) has no recovered layout. */
extern char gDebugSettings[];
extern u8 gBacklightEnabled;
extern PadData gPadData[];
extern ControllerInput gControllerInputs[];
extern int sResultsTopCharFiles[];
extern int sResultsBottomCharFiles[];
extern int sCoursePlayerSelectCharFiles[];
extern int sOptionScreenFiles[];
extern int sPlayModeSelectScreenFiles[];
extern int *sControllerModeTextsByLanguage[];
extern OamAttr *sLoseTextSpritesByLanguage[];
extern OamAttr *sWinTextSpritesByLanguage[];
/* {frame table, frame count} pair OamAnimation::Init reads as int[2]. */
typedef struct {
    const OamAnimFrame *frames;
    s32 count;
} EntryAnim;

extern OamAttr sSelectionCursorSprite[];
extern OamAttr sDigitSprite[];
extern OamAttr sResultsTitleSprite[];
extern EntryAnim sWinnerOamAnim0;
extern EntryAnim sWinnerOamAnim1;
extern EntryAnim sWinnerOamAnim2;
extern int sLoserOamAnim0;
extern int sLoserOamAnim1;
extern int sLoserOamAnim2;
extern int sLoserOamAnim3;
extern void *gLanguageObjGraphics[];
extern fBase_c *gCurrentScene;
extern int OVERLAY_100_ID;
extern int OVERLAY_102_ID;

extern "C" int GetLanguageIndex(void);
extern "C" void SetBg1Offset(int a, int b);
void ClearTextLayerVS(int a);
void DisplayWinnerTextVS(int a);
extern "C" int Session_GetSlotOfRank(int val);
extern "C" void MultiplayerScreens_LoadMainGraphics(void);
extern "C" void DecompressLZ16(void *src, void *dst);
extern "C" int GetSoundMode(void);
extern "C" void SetSoundMode(int mode);
extern "C" void TurnBacklightOn(void);
extern "C" void TurnBacklightOff(void);
void SetControllerMode(unsigned char mode);
void DisplayControlSettingsTextVS(int a);
extern "C" void UnloadOverlay(int id);
extern "C" void Session_RankPresentPlayers(void);
void OamAnimation_Draw(OamAnimation *dst, int a, int b);
extern "C" void OamAnimation_Update(OamAnimation *anim);
void DisplayPlayerNameVS(int a, int b, int c);
void PrepareVsMode(void);
extern "C" void LoadLevelNoReturn(int levelID, u32 entranceID, u32 starID, u32 loadMode);
extern u8 gSessionActive;

extern dScEntry_c::StepSet sEntryResultsSteps;
extern dScEntry_c::StepSet sEntryRematchPromptSteps;
extern dScEntry_c::StepSet sEntrySettingsSyncSteps;
extern dScEntry_c::StepSet sEntryRematchSyncSteps;
extern dScEntry_c::StepSet sEntryRecruitSteps;
extern dScEntry_c::StepSet sEntryQuitSteps;
extern const short sLeftButtonXByLanguage[6];

/* Counts each player's round wins and marks the players with the most. */
void dScEntry_c::TallyRoundWinners() {
    int max;
    u8 b;
    int t;
    u8 *pb;
    int i;
    int n;
    u8 *pc;

    i = 0;
    pc = gVsRoundWinners;
    do {
        i = i + 1;
        *pc = 0;
        pc = pc + 1;
    } while (i < 4);

    if (gNumStageStars[0] != 0 || gNumStageStars[1] != 0 || gNumStageStars[2] != 0 ||
        gNumStageStars[3] != 0 || gNumCoins[0] != 0 || gNumCoins[1] != 0 || gNumCoins[2] != 0 ||
        gNumCoins[3] != 0) {
        max = 0;
        i = max;
        pc = (u8 *)gNumStageStars;
        do {
            t = (s8)*pc;
            i = i + 1;
            pc = pc + 1;
            if (max < t) {
                max = t & 0xff;
            }
        } while (i < 4);

        n = 0;
        pb = (u8 *)gNumStageStars;
        pc = gVsRoundWinners;
        i = n;
        do {
            t = (s8)*pb;
            i = i + 1;
            pb = pb + 1;
            if (t >= max) {
                *pc = 1;
                n = n + 1;
            } else {
                *pc = 0;
            }
            pc = pc + 1;
        } while (i < 4);

        if (n >= 2) {
            {
                int w;
                w = 0;
                pc = gVsRoundWinners;
                i = w;
                do {
                    if (*pc != 0 && w < gNumCoins[i]) {
                        w = gNumCoins[i] & 0xff;
                    }
                    i = i + 1;
                    pc = pc + 1;
                } while (i < 4);

                pc = gVsRoundWinners;
                i = 0;
                do {
                    if (*pc != 0 && gNumCoins[i] < w) {
                        *pc = 0;
                    }
                    i = i + 1;
                    pc = pc + 1;
                } while (i < 4);
            }
        }

        pc = gVsRoundWinners;
        pb = gVsRoundWins;
        i = 0;
        do {
            if (*pc != 0 && *pb < 99) {
                *pb = *pb + 1;
            }
            i = i + 1;
            pc = pc + 1;
            pb = pb + 1;
        } while (i < 4);
    }

    b = gVsRoundWins[0];
    pc = &gSessionSlotPresent[1];
    pb = &gVsRoundWins[1];
    i = 1;
    do {
        if (*pc != 0) {
            if (*pb > b) {
                b = *pb;
            }
        }
        i = i + 1;
        pc = pc + 1;
        pb = pb + 1;
    } while (i < 4);

    pc = gSessionSlotPresent;
    pb = gVsRoundWins;
    i = 0;
    do {
        if (*pc != 0 && *pb >= b && b != 0) {
            mResultLeaderFlags[i] = 1;
        } else {
            mResultLeaderFlags[i] = 0;
        }
        i = i + 1;
        pc = pc + 1;
        pb = pb + 1;
    } while (i < 4);
}

/* Loads the results screen: the top and bottom graphics, palettes and the player figures. */
s32 dScEntry_c::InitResultResources() {
    int k;
    void *pltt;
    int id0;
    int id1;
    int i;
    int z;
    int found;
    int j;
    int acc;
    int base;
    int step;
    int n;

    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                     GX_BG_CHARBASE_0x08000, GX_BG_EXTPLTT_01);
    G2_BG1Mosaic(0);

    LoadCompressedFileAt(FILE_D_2D_BATTLE_UPR_RESULTS_BG_NCG_BIN, G2_GetBG2CharPtr());
    pltt = LoadFile(FILE_D_2D_BATTLE_UPR_RESULTS_BG_NCL_BIN);
    GX_LoadBGPltt(pltt, 0, 0x1c0);
    Deallocate(pltt);

    n = gSessionPlayerCount;
    if (n == 2) {
        id0 = FILE_D_2D_BATTLE_UPR_2VS_WINNER_NSC_BIN;
        id1 = FILE_D_2D_BATTLE_UPR_2VS_WINNER_TRANSLUCENT_NSC_BIN;
    } else if (n == 3) {
        id0 = FILE_D_2D_BATTLE_UPR_3VS_WINNER_NSC_BIN;
        id1 = FILE_D_2D_BATTLE_UPR_3VS_WINNER_TRANSLUCENT_NSC_BIN;
    } else {
        id0 = FILE_D_2D_BATTLE_UPR_4VS_WINNER_NSC_BIN;
        id1 = FILE_D_2D_BATTLE_UPR_4VS_WINNER_TRANSLUCENT_NSC_BIN;
    }
    LoadCompressedFileAt(id0, G2_GetBG1ScrPtr());
    LoadCompressedFileAt(id1, G2_GetBG2ScrPtr());

    i = 0;
    if (n > 0) {
        z = i;
        do {
            SetSlotBorderPalette(i, z);
            i = i + 1;
        } while (i < n);
    }

    LoadCompressedFileAt(sResultsTopCharFiles[GetLanguageIndex()], G2_GetOBJCharPtr());
    pltt = LoadFile(FILE_D_2D_BATTLE_UPR_RESULTS_NCL_BIN);
    GX_LoadOBJPltt(pltt, 0, 0x140);
    Deallocate(pltt);

    G2_SetBG1Priority(2);
    SetBg1Offset(0, 0);
    LoadCompressedFileAt(FILE_D_2D_BATTLE_BTM_RESULTS_NCG_BIN, G2S_GetOBJCharPtr());
    LoadCompressedFileAt(sResultsBottomCharFiles[GetLanguageIndex()],
                         (u8 *)G2S_GetOBJCharPtr() + 0x6000);
    pltt = LoadFile(FILE_D_2D_BATTLE_BTM_RESULTS_NCL_BIN);
    GXS_LoadOBJPltt(pltt, 0, 0x200);
    Deallocate(pltt);

    TallyRoundWinners();

    found = -1;
    if (gVsRoundWinners[GetLocalPlayerId()] != 0) {
        found = GetLocalPlayerId();
    } else {
        j = 0;
        do {
            if (gVsRoundWinners[(u8)j] != 0) {
                found = j;
                break;
            }
            j = j + 1;
        } while (j < 4);
    }
    if (found >= 0) {
        Message::DisplayWinnerTextVS((s8)(u8)found);
    } else {
        Message::ClearTextLayerVS(1);
    }

    k = 0;
    if (n > 0) {
        acc = k;
        step = (4 - n) * 0x20 + 0xa0;
        base = (4 - n) * 0x40 + 0xa5;
        do {
            unsigned char ch = Session_GetSlotOfRank(k);
            Message::DrawPlayerNameVS((unsigned short)(base + acc), (signed char)ch, 1);
            k = k + 1;
            acc = acc + step;
        } while (k < n);
    }

    SetSteps(&sEntryResultsSteps);
    mEntObj = (dEntObj_c *)dBase_c::Spawn(PROFILE_ENTRY_OBJECT, gCurrentScene, ENT_OBJ_RESULTS, 0);
    return 1;
}

/* Runtime asset handles resolved through the overlay 0 file table. */
enum EntryAssetId { ASSET_D_2D_BATTLE_FRAMEWORK_GAMESTART_P_NSC_BIN = 0x025e };

/* Loads the entry screen and picks its first steps: recruiting, or the player select. */
s32 dScEntry_c::InitEntryResources() {
    void *pltt;
    int mode;

    if (param1 != ENTRY_START_NEW || Link_IsHost() != 0) {
        MultiplayerScreens_LoadMainGraphics();
        if (Link_IsHost() != 0) {
            LoadCompressedFileAt(ASSET_D_2D_BATTLE_FRAMEWORK_GAMESTART_P_NSC_BIN,
                                 G2S_GetBG2ScrPtr());
        }
        DecompressLZ16(gLanguageObjGraphics[GetLanguageIndex()], G2S_GetOBJCharPtr());
    }
    LoadCompressedFileAt(sCoursePlayerSelectCharFiles[GetLanguageIndex()], G2_GetOBJCharPtr());

    pltt = LoadFile(FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_NCL_BIN);
    GX_LoadOBJPltt(pltt, 0, 0xc0);
    Deallocate(pltt);

    pltt = LoadFile(FILE_D_2D_UPR_PLAY_MODE_SELECT_NCL_BIN);
    GX_LoadBGPltt(pltt, 0, 0xc0);
    Deallocate(pltt);

    mStepDelay = 0;
    mIconCount = 0;

    if (param1 == ENTRY_START_NEW) {
        if (Link_GetMode() == LINK_MODE_LOCAL) {
            Session_Start(0);
            SetSteps(&sEntryRecruitSteps);
        } else {
            SetSteps(&EntryPlayerSelectIntroSteps);
        }
        ResetMatchRecords();
        mode = ENT_OBJ_PLAYER_SELECT;
    } else {
        SetSteps(&EntryCourseSelectSteps);
        mode = ENT_OBJ_COURSE_SELECT;
    }

    mEntObj = (dEntObj_c *)dBase_c::Spawn(PROFILE_ENTRY_OBJECT, gCurrentScene, mode, 0);
    return 1;
}

/* Leaves the settings for the settings sync (host) or the course select, after 20 frames. */
void dScEntry_c::LeaveSettings() {
    if (gSessionState) {
        ChangeStepsAfterDelay(&sEntrySettingsSyncSteps, ENTRY_MENU_DELAY_FRAMES);
    } else {
        ChangeStepsAfterDelay(&EntryCourseSelectSteps, ENTRY_MENU_DELAY_FRAMES);
    }
}

/* Starts the VS match on the picked course. */
void dScEntry_c::StartMatch() {
    PrepareVsMode();
    u8 course = gVsCourseIndex;
    LoadLevelNoReturn(sVsCourseSublevels[course], 0, 2, 0);
    Sound::StopLoadedMusic_Layer1(ENTRY_MUSIC_FADE_FRAMES);
    gSessionActive = 1;
}

/* ArePlayersReady's twin for the rematch handshake (coined name): every
 * joined player must show the rematch ready bit (link settings byte 2,
 * bit 4) that EnterRematchSync raises through SetLocalPlayerReadyForRematch. */
int dScEntry_c::ArePlayersReadyForRematch() {
    int i;
    for (i = 0; i < 4; i++) {
        if (gSessionSlotPresent[i]) {
            int r = IsPlayerReadyForRematch(i);
            if (!r)
                return 0;
        }
    }
    return 1;
}

/* Whether every connected player is ready. */
int dScEntry_c::ArePlayersReady() {
    int player = 0;
    u8 *active = gSessionSlotPresent;
    for (;;) {
        if (*active != 0) {
            int ready = IsPlayerReady(player);
            if (ready == 0)
                return 0;
        }
        ++player;
        ++active;
        if (player >= 4)
            break;
    }
    return 1;
}

/* Whether player (the local one when negative) pressed a confirm button; other buttons
 * play the error sound. */
int dScEntry_c::CheckMenuConfirm(int player) {
    u16 pressed;
    if (player >= 0)
        pressed = gPadData[player].pressed;
    else
        pressed = gPadData[GetLocalPlayerId()].pressed;
    if (pressed != 0) {
        if (pressed & (PAD_BUTTON_SELECT | PAD_BUTTON_START))
            return 1;
        Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
    }
    return 0;
}

/* Clears the round wins, the match records and the picked course. */
void dScEntry_c::ResetMatchRecords() {
    int i;
    for (i = 0; i < 4; i++) {
        gVsRoundWinners[i] = 0;
        gVsRoundWins[i] = 0;
    }
    gVsCourseIndex = 0;
}

/* Waits until every player is ready, then moves on to the course select. */
void dScEntry_c::UpdateSettingsSync() {
    if (IsGoSignalRaised()) {
        ClearLocalPlayerReady();
        ClearGoSignal();
        G2_BlendNone();
        ChangeStepsAfterDelay(&EntryCourseSelectSteps, ENTRY_SYNC_DELAY_FRAMES);
        return;
    }
    int a = Link_IsHost();
    if (a == 0)
        return;
    int b = ArePlayersReady();
    if (b == 0)
        return;
    RaiseGoSignal();
}

/* Shows the waiting message and marks the local player ready. */
void dScEntry_c::EnterSettingsSync() {
    gMainScreenLayers &= ~DISPLAY_LAYER_BG2;
    gSubScreenLayers &= ~DISPLAY_LAYER_BG0;
    sEntryGraphCallback.SetBg2ScreenBase(6);
    Message::DisplayMessageVS(VS_MSG_ONE_MOMENT, 0xb0, 0x1d, -1);
    gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;
    mIconCount = 0;
    SetLocalPlayerReady();
    Sound_PlayBank2_2D(NCS_SE_BTL_ONE_MOMENT_PLEASE);
}

/* Draws the selection cursor and the bobbing arrows of the sound settings. */
void dScEntry_c::RenderSoundSettings() {
    unsigned char idx = mSelectedIcon;
    int cursorX, cursorY;
    if (idx < ENTRY_SOUND_ROW_OK) {
        cursorY = (short)(idx * 48 + 56);
        cursorX = 14;
    } else {
        int j = GetLanguageIndex();
        cursorX = sLeftButtonXByLanguage[j];
        cursorY = 168;
    }
    OAM::RenderSub(sSelectionCursorSprite, cursorX, cursorY);

    /* mStepWork[1] counts frames; its bit 3 bobs the three arrows. */
    mStepWork[1] += 1;
    int arrowY = (mStepWork[1] & 8) ? 172 : 174;
    OAM::Render(false, OAM::BOUNCING_ARROW, 64, arrowY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
    OAM::Render(false, OAM::BOUNCING_ARROW, 128, arrowY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
    OAM::Render(false, OAM::BOUNCING_ARROW, 192, arrowY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
}

/* Per frame of the sound settings: leave, or change the sound mode and the backlight. */
void dScEntry_c::UpdateSoundSettings() {
    int w = GetLocalPlayerId();
    int dir;
    u16 flags;

    if (mIcons[ENTRY_SOUND_ICON_OK].TouchArea_Update(-1) != 0 || mIcons[ENTRY_SOUND_ICON_BACK].TouchArea_Update(-1) != 0 ||
        ((flags = gPadData[w].pressed) & PAD_BUTTON_START) != 0 || (flags & PAD_BUTTON_SELECT) != 0 ||
        (CheckMenuConfirm(-1) != 0 && mSelectedIcon == ENTRY_SOUND_ROW_OK)) {
        mIcons[ENTRY_SOUND_ICON_OK].Select();
        mSelectedIcon = ENTRY_SOUND_ROW_OK;
        LeaveSettings();
        Sound_PlayBank2_2D(NCS_SE_BTL_OPT_DECIDE);
    } else {
        dir = 0;
        if (mIcons[ENTRY_SOUND_ICON_MODE].mReady != 0) {
            if (mIcons[ENTRY_SOUND_ICON_MODE].TouchArea_Update(-1) != 0 || mIcons[ENTRY_SOUND_ICON_RIGHT_ARROW].TouchArea_Update(-1) != 0 ||
                mIcons[ENTRY_SOUND_ICON_SOUND_CAPTION].TouchArea_Update(-1) != 0) {
                mSelectedIcon = ENTRY_SOUND_ROW_SOUND;
                dir = 1;
            } else if (mIcons[ENTRY_SOUND_ICON_LEFT_ARROW].TouchArea_Update(-1) != 0) {
                mSelectedIcon = dir;
                dir = -1;
            } else if (CheckMenuConfirm(-1) != 0) {
                if (mSelectedIcon == ENTRY_SOUND_ROW_SOUND)
                    dir = 1;
            }
            if (dir != 0 && mSelectedIcon == ENTRY_SOUND_ROW_SOUND) {
                int mode = GetSoundMode();
                unsigned newmode;
                if (dir > 0) {
                    if (mode == NUM_SOUND_MODES - 1)
                        newmode = 0;
                    else
                        newmode = (mode + 1) & 0xff;
                    mIcons[ENTRY_SOUND_ICON_RIGHT_ARROW].mOn = 0;
                    mIcons[ENTRY_SOUND_ICON_RIGHT_ARROW].Press();
                } else {
                    if (mode == 0)
                        newmode = NUM_SOUND_MODES - 1;
                    else
                        newmode = (mode - 1) & 0xff;
                    mIcons[ENTRY_SOUND_ICON_LEFT_ARROW].mOn = 0;
                    mIcons[ENTRY_SOUND_ICON_LEFT_ARROW].Press();
                }
                SetSoundMode(newmode);
                Message::DisplayOptionsMenuTextVS((GetSoundMode() + VS_MSG_SOUND_MODES));
                mIcons[ENTRY_SOUND_ICON_MODE].Select();
                Sound_PlayBank2_2D(NCS_SE_SYS_OPTION_SOUNDMODE);
            }
        }
        if (mIcons[ENTRY_SOUND_ICON_BACKLIGHT_ON].mReady != 0 && mIcons[ENTRY_SOUND_ICON_BACKLIGHT_OFF].mReady != 0) {
            if ((CheckMenuConfirm(-1) != 0 && mSelectedIcon == ENTRY_SOUND_ROW_BACKLIGHT) ||
                mIcons[ENTRY_SOUND_ICON_BACKLIGHT_CAPTION].TouchArea_Update(-1) != 0) {
                dir = 1;
                mSelectedIcon = ENTRY_SOUND_ROW_BACKLIGHT;
                if (mIcons[ENTRY_SOUND_ICON_BACKLIGHT_ON].mOn == 0)
                    dir = -1;
            }
            if (mIcons[ENTRY_SOUND_ICON_BACKLIGHT_ON].TouchArea_Update(-1) != 0 || (dir < 0 && mSelectedIcon == ENTRY_SOUND_ROW_BACKLIGHT)) {
                TurnBacklightOn();
                mIcons[ENTRY_SOUND_ICON_BACKLIGHT_ON].Select();
                mIcons[ENTRY_SOUND_ICON_BACKLIGHT_OFF].mOn = 0;
                mSelectedIcon = ENTRY_SOUND_ROW_BACKLIGHT;
                Sound_PlayBank2_2D(NCS_SE_SYS_OPTION_BACKLIGHT);
            } else if (mIcons[ENTRY_SOUND_ICON_BACKLIGHT_OFF].TouchArea_Update(-1) != 0 || (dir > 0 && mSelectedIcon == ENTRY_SOUND_ROW_BACKLIGHT)) {
                TurnBacklightOff();
                mIcons[ENTRY_SOUND_ICON_BACKLIGHT_ON].mOn = 0;
                mIcons[ENTRY_SOUND_ICON_BACKLIGHT_OFF].Select();
                mSelectedIcon = ENTRY_SOUND_ROW_BACKLIGHT;
                Sound_PlayBank2_2D(NCS_SE_SYS_OPTION_BACKLIGHT);
            }
        }
    }

    /* Light the selected option's label: two 11 x 2-tile strips of the
       BG2 screen from tile (2, 6), six rows apart, take palette 4 when
       their index is mSelectedIcon and palette 3 otherwise. */
    {
        int i;
        for (i = 0; i < 2; i++) {
            u16 *p = static_cast<u16 *>(G2S_GetBG2ScrPtr()) + 6 * 32 + 2 + i * 6 * 32;
            int pal = (i == mSelectedIcon) ? ENTRY_PLTT_SELECTED : ENTRY_PLTT_NORMAL;
            int j;
            for (j = 0; j < 11; j++, p++) {
                *p = (*p & BG_SCR_ENTRY_NO_PALETTE) | pal;
                p[32] = (p[32] & BG_SCR_ENTRY_NO_PALETTE) | pal;
            }
        }
    }
}

/* Opens the sound settings: the option screen, its text and the icons. */
void dScEntry_c::EnterSoundSettings() {
    sEntryGraphCallback.QueueBg2Screen(LoadFile(sOptionScreenFiles[GetLanguageIndex()]));

    Message::DisplayOptionsMenuTextVS((GetSoundMode() + VS_MSG_SOUND_MODES));

    gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;
    G2_SetBlendBrightness(0xb, ~5);

    mSelectedIcon = 0;

    mIcons[ENTRY_SOUND_ICON_SOUND_CAPTION].Place(ENTRY_ICON_SOUND_CAPTION, 0,
                    sSoundCaptionHalfExtentsByLanguage[GetLanguageIndex()].w + 8, 56);
    mIcons[ENTRY_SOUND_ICON_BACKLIGHT_CAPTION].Place(ENTRY_ICON_BACKLIGHT_CAPTION, 0,
                    sBacklightCaptionHalfExtentsByLanguage[GetLanguageIndex()].w + 8, 104);
    mIcons[ENTRY_SOUND_ICON_BACK].Place(ENTRY_ICON_LEFT_BUTTON, 0, 86, 168);
    mIcons[ENTRY_SOUND_ICON_MODE].Place(ENTRY_ICON_SOUND_MODE, 0, 172, 56);
    mIcons[ENTRY_SOUND_ICON_LEFT_ARROW].Place(ENTRY_ICON_LEFT_ARROW, 0, 100, 56);
    mIcons[ENTRY_SOUND_ICON_RIGHT_ARROW].Place(ENTRY_ICON_RIGHT_ARROW, 0, 244, 56);

    mIcons[ENTRY_SOUND_ICON_MODE].mOn = 1;

    mIcons[ENTRY_SOUND_ICON_BACKLIGHT_ON].Place(ENTRY_ICON_BACKLIGHT_SWITCH, 0, 140, 104);
    mIcons[ENTRY_SOUND_ICON_BACKLIGHT_OFF].Place(ENTRY_ICON_BACKLIGHT_SWITCH, 0, 204, 104);

    if (gBacklightEnabled != 0)
        mIcons[ENTRY_SOUND_ICON_BACKLIGHT_ON].mOn = 1;
    else
        mIcons[ENTRY_SOUND_ICON_BACKLIGHT_OFF].mOn = 1;

    mIcons[ENTRY_SOUND_ICON_OK].Place(ENTRY_ICON_CENTER_BUTTON, 0, 128, 168);

    mIconCount = ENTRY_SOUND_NUM_ICONS;

    ClearLocalPlayerReady();
}

#undef SH

/* Draws the controller mode text and the selection cursor of the control settings. */
void dScEntry_c::RenderControlSettings() {
    int *tbl = sControllerModeTextsByLanguage[GetLanguageIndex()];
    OamAttr *attr = (OamAttr *)tbl[mStepWork[0]];
    OAM::Render(false, attr, 128, 96, -1, -1, FX32_ONE, FX32_ONE, 0, -1);

    int cursorX, cursorY;
    unsigned char idx = mSelectedIcon;
    if (idx < ENTRY_CONTROL_ICON_OK) {
        cursorY = (short)(idx * 40 + 48);
        cursorX = 38;
    } else {
        int j = GetLanguageIndex();
        cursorX = sLeftButtonXByLanguage[j];
        cursorY = 168;
    }
    OAM::RenderSub(sSelectionCursorSprite, cursorX, cursorY);
}

/* Per frame of the control settings: keep the picked mode and leave, or move the cursor. */
void dScEntry_c::UpdateControlSettings() {
    int w = GetLocalPlayerId();

    if (mIcons[ENTRY_CONTROL_ICON_OK].TouchArea_Update(-1) != 0 || mIcons[ENTRY_CONTROL_ICON_BACK].TouchArea_Update(-1) != 0 ||
        (gPadData[w].pressed & PAD_BUTTON_START) != 0 || (gPadData[w].pressed & PAD_BUTTON_SELECT) != 0 ||
        (CheckMenuConfirm(-1) != 0 && mSelectedIcon == ENTRY_CONTROL_ICON_OK)) {
        int i;
        for (i = 0; i <= CONTROLLER_MODE_DUAL_HAND; i++) {
            if (mIcons[i].mOn != 0) {
                SetControllerMode(i);
                PostControllerMode(w, i);
            }
        }
        mIcons[ENTRY_CONTROL_ICON_OK].Select();
        mSelectedIcon = ENTRY_CONTROL_ICON_OK;
        LeaveSettings();
        Sound_PlayBank2_2D(NCS_SE_BTL_KEY_DECIDE);
        return;
    }

    if (mIcons[CONTROLLER_MODE_STANDARD].TouchArea_Update(-1) != 0 || (CheckMenuConfirm(-1) != 0 && mSelectedIcon == CONTROLLER_MODE_STANDARD)) {
        mSelectedIcon = CONTROLLER_MODE_STANDARD;
        if (mIcons[CONTROLLER_MODE_STANDARD].mOn != 0) {
            SetControllerMode(CONTROLLER_MODE_STANDARD);
            PostControllerMode(w, CONTROLLER_MODE_STANDARD);
            LeaveSettings();
            Sound_PlayBank2_2D(NCS_SE_BTL_KEY_DECIDE);
        } else {
            mIcons[CONTROLLER_MODE_TOUCH].mOn = 0;
            mIcons[CONTROLLER_MODE_DUAL_HAND].mOn = 0;
            mStepWork[0] = mSelectedIcon;
            SetBg2Offset(0, 0);
            Sound_PlayBank2_2D(NCS_SE_SYS_KEY_SELECT);
        }
        mIcons[CONTROLLER_MODE_STANDARD].Select();
        return;
    }

    if (mIcons[CONTROLLER_MODE_TOUCH].TouchArea_Update(-1) != 0 || (CheckMenuConfirm(-1) != 0 && mSelectedIcon == CONTROLLER_MODE_TOUCH)) {
        mSelectedIcon = CONTROLLER_MODE_TOUCH;
        if (mIcons[CONTROLLER_MODE_TOUCH].mOn != 0) {
            SetControllerMode(CONTROLLER_MODE_TOUCH);
            PostControllerMode(w, CONTROLLER_MODE_TOUCH);
            LeaveSettings();
            Sound_PlayBank2_2D(NCS_SE_BTL_KEY_DECIDE);
        } else {
            mIcons[CONTROLLER_MODE_STANDARD].mOn = 0;
            mIcons[CONTROLLER_MODE_DUAL_HAND].mOn = 0;
            mStepWork[0] = mSelectedIcon;
            SetBg2Offset(256, 0);
            Sound_PlayBank2_2D(NCS_SE_SYS_KEY_SELECT);
        }
        mIcons[CONTROLLER_MODE_TOUCH].Select();
        return;
    }

    if (mIcons[CONTROLLER_MODE_DUAL_HAND].TouchArea_Update(-1) != 0 || (CheckMenuConfirm(-1) != 0 && mSelectedIcon == CONTROLLER_MODE_DUAL_HAND)) {
        mSelectedIcon = CONTROLLER_MODE_DUAL_HAND;
        if (mIcons[CONTROLLER_MODE_DUAL_HAND].mOn != 0) {
            SetControllerMode(CONTROLLER_MODE_DUAL_HAND);
            PostControllerMode(w, CONTROLLER_MODE_DUAL_HAND);
            LeaveSettings();
            Sound_PlayBank2_2D(NCS_SE_BTL_KEY_DECIDE);
        } else {
            mIcons[CONTROLLER_MODE_STANDARD].mOn = 0;
            mIcons[CONTROLLER_MODE_TOUCH].mOn = 0;
            mStepWork[0] = mSelectedIcon;
            SetBg2Offset(0, 256);
            Sound_PlayBank2_2D(NCS_SE_SYS_KEY_SELECT);
        }
        mIcons[CONTROLLER_MODE_DUAL_HAND].Select();
        return;
    }
}

/* Opens the control settings: one icon per controller mode, then the two bottom buttons. */
void dScEntry_c::EnterControlSettings() {
    int i;
    int r;
    int y;
    icon_c *icon;

    i = 0;
    icon = mIcons;
    y = 48;
    mSelectedIcon = gControllerInputs[gActivePlayerSlot].mode;

    for (; i <= CONTROLLER_MODE_DUAL_HAND; i++) {
        icon->Place(ENTRY_ICON_OPTION_ROW, 0, 128, y);
        y += 40;
        icon++;
    }

    mIcons[mSelectedIcon].mOn = 1;

    mIcons[ENTRY_CONTROL_ICON_OK].Place(ENTRY_ICON_CENTER_BUTTON, 0, 128, 168);

    r = GetLanguageIndex();
    mIcons[ENTRY_CONTROL_ICON_BACK].Place(ENTRY_ICON_LEFT_BUTTON, 0, sLeftButtonXByLanguage[r], 168);

    mIconCount = ENTRY_CONTROL_NUM_ICONS;
    gSubScreenLayers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);

    r = GetLanguageIndex();
    sEntryGraphCallback.QueueBg2Screen(LoadFile(sPlayModeSelectScreenFiles[r]));

    if (mSelectedIcon == CONTROLLER_MODE_STANDARD)
        SetBg2Offset(0, 0);
    else if (mSelectedIcon == 1)
        SetBg2Offset(256, 0);
    else
        SetBg2Offset(0, 256);

    Message::DisplayControlSettingsTextVS(5);
    gMainScreenLayers |= DISPLAY_LAYER_BG2;
    gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;
    G2_SetBlendBrightness(0xb, ~5);

    mStepWork[0] = mSelectedIcon;
    ClearLocalPlayerReady();
}

/* Shows the quit message on the bottom screen. */
void dScEntry_c::EnterQuitMessage() {
    gMainScreenLayers =
        gMainScreenLayers & ~(DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3);
    gSubScreenLayers = gSubScreenLayers & (~DISPLAY_LAYER_BG0);
    sEntryGraphCallback.SetBg2ScreenBase(6);
    Message::DisplayMessageVS(VS_MSG_ONE_MOMENT, 0xb0, 0x17, -1);
    gSubScreenLayers = gSubScreenLayers | (DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);
    mIconCount = 0;
    G2_SetBlendBrightness(0x1f, ~5);
    mStepDelay = 2;
}

/* Fades back to the main menu once the delay runs out. */
void dScEntry_c::UpdateQuit() {
    mStepDelay -= gFrameStep;
    if (mStepDelay > 0)
        return;
    dScene_c::StartSceneFade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
    Sound::StopLoadedMusic_Layer1(ENTRY_MUSIC_FADE_FRAMES);
    gSessionActive = 1;
}

/* Unloads the VS overlays before quitting. */
void dScEntry_c::EnterQuit() {
    gMainScreenLayers &= ~(DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3);
    mStepDelay = ENTRY_QUIT_FRAMES;
    UnloadOverlay((int)&OVERLAY_100_ID);
    UnloadOverlay((int)&OVERLAY_102_ID);
}

static inline unsigned IsMode6(dScEntry_c *scene) {
    /* materialized: returning the comparison directly shrinks the caller (0x15c) */
    unsigned dok = (scene->actorID == PROFILE_ENTRY);
    return dok;
}

/* Per frame of the quit prompt: yes quits, no goes back. */
void dScEntry_c::UpdateQuitConfirm() {
    int id;

    id = GetLocalPlayerId();
    if (mIcons[0].TouchArea_Update(id) != 0 || (CheckMenuConfirm(id) != 0 && mSelectedIcon == 0)) {
        mIcons[1].mOn = 0;
        mIcons[0].Select();
        if (Link_IsHost() != 0 && IsMode6(this)) {
            ChangeStepsAfterDelay(&sEntryQuitSteps, ENTRY_MENU_DELAY_FRAMES);
        } else {
            Session_Leave();
            ChangeStepsAfterDelay(&sEntryQuitMessageSteps, ENTRY_MENU_DELAY_FRAMES);
        }
        Sound_PlayBank2_2D(NCS_SE_SYS_TITLE_RETBUTTON);
        return;
    }
    if (mIcons[1].TouchArea_Update(id) == 0) {
        if (CheckMenuConfirm(id) == 0)
            return;
        if (mSelectedIcon != 1)
            return;
    }
    mIcons[0].mOn = 0;
    mIcons[1].Select();
    if (IsMode6(this)) {
        ChangeStepsAfterDelay(&sEntryRecruitSteps, ENTRY_MENU_DELAY_FRAMES);
        Session_Start(3);
    } else {
        ChangeStepsAfterDelay(&sEntryRematchPromptSteps, ENTRY_MENU_DELAY_FRAMES);
    }
    Sound_PlayBank2_2D(NCS_SE_SYS_MENU_DECIDE);
}

/* The ENTRY scene (actorID 6) only has Message::DisplayDontSaveTextVS draw sub-screen
 * message 0x19; the RESULT scene loads file 0x9802, draws message 0x16
 * and takes the rematch prompt's render step. The mode test is a static
 * inline predicate (the ROM materializes the bool), and the render step
 * is one aggregate copy, which keeps both loads ahead of the flag
 * read-modify-write. */
static inline int IsEntryScene(const dScEntry_c *scene) {
    return scene->actorID == PROFILE_ENTRY;
}

static inline int IsResultScene(const dScEntry_c *scene) {
    return scene->actorID == PROFILE_RESULT;
}

/* Opens the quit prompt, with the don't-save text of the entry or the results screen. */
void dScEntry_c::EnterQuitConfirm() {
    void *fh;

    gSubScreenLayers = gSubScreenLayers & ~DISPLAY_LAYER_BG0;
    if (IsEntryScene(this)) {
        Message::DisplayDontSaveTextVS(0x19);
    } else {
        gSubScreenLayers = gSubScreenLayers & ~DISPLAY_LAYER_BG2;
        fh = LoadFile(FILE_D_2D_FRAMEWORK_NO_SAVE_NSC_BIN);
        sEntryGraphCallback.QueueBg2Screen(fh);
        Message::DisplayDontSaveTextVS(0x16);
        gSubScreenLayers = gSubScreenLayers | DISPLAY_LAYER_BG2;
        mRenderStep = sEntryRematchPromptSteps.render;
    }
    gSubScreenLayers = gSubScreenLayers | DISPLAY_LAYER_BG0;
    mIconCount = 2;
    mSelectedIcon = 1;
    mIcons[0].Place(ENTRY_ICON_HALF_BUTTON, 0, 80, 168);
    mIcons[1].Place(ENTRY_ICON_HALF_BUTTON, 0, 176, 168);
}

/* Waits for every player to choose a rematch, then starts it. */
void dScEntry_c::UpdateRematchSync() {
    if (gSessionDisconnectBits != 0) {
        ClearLocalPlayerReadyForRematch();
        HandlePlayerDisconnect(&sEntryRematchSyncSteps);
        return;
    }
    if (IsGoSignalRaised()) {
        ClearLocalPlayerReadyForRematch();
        ClearGoSignal();
        Session_RankPresentPlayers();
        gMainScreenLayers =
            gMainScreenLayers & ~(DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3);
        mDisconnectHideMask = 0;
        mRenderStep = 0;
        dScene_c::StartSceneFade(PROFILE_ENTRY, ENTRY_START_REMATCH, FADE_COLOR_BLACK);
        gSessionActive = 1;
        return;
    }
    if (Link_IsHost() == 0)
        return;
    if (ArePlayersReadyForRematch() == 0)
        return;
    RaiseGoSignal();
}

/* Shows the waiting message and marks the local player ready for a rematch. */
void dScEntry_c::EnterRematchSync() {
    gSubScreenLayers &= ~DISPLAY_LAYER_BG0;
    sEntryGraphCallback.SetBg2ScreenBase(6);
    Message::DisplayMessageVS(VS_MSG_ONE_MOMENT, 0xb0, 0x1d, -1);
    gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;
    mIconCount = 0;
    if (gSessionDisconnectBits == 0) {
        SetLocalPlayerReadyForRematch();
    }
    ClearLocalPlayerReady();
    Sound_PlayBank2_2D(NCS_SE_BTL_ONE_MOMENT_PLEASE);
}

/* Renders each joined player's two-digit count (the shared base at
 * gDebugSettings+0x1d4 plus that player's gVsRoundWins, mod 100) as
 * tens/ones OAM digits, then every 3 calls toggles a blink flag and has
 * SetSlotBorderPalette repaint each round winner's slot border bright or
 * dim by it. mStepWork[0] counts frames and mStepWork[1] is the flag. */
void dScEntry_c::RenderWinCounts() {
    int count = gSessionPlayerCount;
    int d = 4 - count;
    int yBase = d * 16 + 48;
    int stride = d * 8 + 40;
    int n, tens;
    int i = 0;

    if (count > 0) {
        int yOff = 0;

        do {
            int *p;

            n = *(int *)(gDebugSettings + 0x1d4) + gVsRoundWins[Session_GetSlotOfRank(i)];
            n = n % 100;
            tens = n / 10;
            if (tens != 0) {
                p = (int *)OAM::Render(false, sDigitSprite, 206, yBase + yOff, 8, -1, 0x1000,
                                       0);
                if (p != 0) {
                    int *q = (p + 1);
                    int val = *q;
                    *q = (val & ~0x3ff) | ((tens + ((u32)(val << 22) >> 22)) & 0x3ff);
                }
            }
            p = (int *)OAM::Render(false, sDigitSprite, 216, yBase + yOff, 8, -1, FX32_ONE, 0);
            if (p != 0) {
                int *q = (p + 1);
                int val = *q;
                *q = (val & ~0x3ff) | ((((u32)(val << 22) >> 22) + n % 10) & 0x3ff);
            }
        } while (yOff += stride, ++i < count);
    }

    mStepWork[0]++;
    if (mStepWork[0] < 3)
        return;

    mStepWork[0] = 0;
    mStepWork[1] ^= 1;

    if (count <= 0)
        return;

    {
        int j = 0;
        do {
            if (gVsRoundWinners[Session_GetSlotOfRank(j)] != 0)
                SetSlotBorderPalette(j, mStepWork[1]);
            j++;
        } while (j < count);
    }
}

/* Per frame of the rematch prompt: yes waits for the others, no goes to the quit prompt. */
void dScEntry_c::UpdateRematchPrompt() {
    int id;
    if (gSessionDisconnectBits != 0) {
        HandlePlayerDisconnect(&sEntryRematchPromptSteps);
        return;
    }
    id = GetLocalPlayerId();
    if (mIcons[0].TouchArea_Update(id) != 0 || (CheckMenuConfirm(id) != 0 && mSelectedIcon == 0)) {
        mIcons[1].mOn = 0;
        mIcons[0].Select();
        ChangeStepsAfterDelay(&sEntryRematchSyncSteps, ENTRY_MENU_DELAY_FRAMES);
        Sound_PlayBank2_2D(NCS_SE_BTL_RESULT_CONTINUE);
        return;
    }
    if (mIcons[1].TouchArea_Update(id) == 0) {
        if (CheckMenuConfirm(id) == 0)
            return;
        if (mSelectedIcon != 1)
            return;
    }
    mIcons[0].mOn = 0;
    mIcons[1].Select();
    ChangeStepsAfterDelay(&sEntryQuitConfirmSteps, ENTRY_MENU_DELAY_FRAMES);
    Sound_PlayBank2_2D(NCS_SE_BTL_RTN);
}

/* Sets gMainScreenLayers bits 0xe and records them in mDisconnectHideMask; on
 * a player disconnect HandlePlayerDisconnect clears gMainScreenLayers by
 * ~mDisconnectHideMask, and UpdateRematchSync clears both on its own. */
void dScEntry_c::EnterRematchPrompt() {
    gSubScreenLayers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);
    sEntryGraphCallback.SetBg2ScreenBase(1);
    sEntryGraphCallback.QueueBg2Screen(LoadFile(FILE_D_2D_FRAMEWORK_GAMEOVER_NSC_BIN));
    LoadCompressedFileAt(FILE_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG_NSC_BIN,
                         G2S_GetBG3ScrPtr());
    Message::DisplayVsExitText(0x1f);

    gMainScreenLayers |= DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;
    gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;
    mSelectedIcon = 0;
    mIcons[0].Place(ENTRY_ICON_WIDE_BUTTON, 0, 128, 72);
    mIcons[1].Place(ENTRY_ICON_WIDE_BUTTON, 0, 128, 120);
    mIconCount = 2;
    G2_SetBlendAlpha(4, 0x11, 0xc, 4);
    mDisconnectHideMask = 0xe;
    if (gSessionState != SESSION_NONE)
        gSessionState = SESSION_SYNC_HOST_MASK;
    ClearLocalPlayerReadyForRematch();
    mStepWork[0] = 0;
    mStepWork[1] = 0;
    Sound_PlayBank2_2D(NCS_SE_BTL_RESULT_MENU_LAUNCH);
    Sound::LoadAndSetMusic_Layer1(NCS_BGM_VSSHIRO);
}

/* Draws the results: the title, every score and the win or lose text. */
void dScEntry_c::RenderResults() {
    int id = GetLocalPlayerId();
    OAM::Render(false, sResultsTitleSprite, 128, 32, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
    RenderPlayerScores();

    u8 *p = gVsRoundWinners + id;
    OamAttr *sb;
    if (*p != 0)
        sb = sWinTextSpritesByLanguage[GetLanguageIndex()];
    else
        sb = sLoseTextSpritesByLanguage[GetLanguageIndex()];

    {
        int i = 0;
        do {
            int fix = (i == mStepWork[1]) ? 0xe00 : 0x1000;
            OAM::Render(true, sb, 128, 96, -1, -1, fix, 0);
            if (sb->attr3 == 0xffff)
                break;
            sb++;
            i++;
        } while (1);

        /* mStepWork[1] is the sprite drawn at 0xe00 scale; every third
           frame (mStepWork[0]) it moves one along the string and wraps. */
        mStepWork[0]++;
        if (mStepWork[0] >= 3) {
            mStepWork[0] = 0;
            mStepWork[1]++;
            if (mStepWork[1] > i)
                mStepWork[1] = 0;
        }
    }

    if (*p != 0) {
        OamAnimation_Draw(&mOamAnimations[2], 128, 136);
        OamAnimation_Draw(&mOamAnimations[0], 128, 136);
    } else {
        OamAnimation_Draw(&mOamAnimations[0], 128, 136);
        OamAnimation_Draw(&mOamAnimations[3], 108, 110);
        OamAnimation_Draw(&mOamAnimations[2], 166, 110);
    }
    OamAnimation_Draw(&mOamAnimations[1], 128, 136);
}

/* Per frame of the results: waits for the go signal or the timer, then the rematch prompt. */
void dScEntry_c::UpdateResults() {
    int id;
    int acc;
    int i;
    u8 *p;

    id = GetLocalPlayerId();
    if (IsGoSignalRaised() != 0) {
        ClearLocalPlayerReady();
        ClearGoSignal();
        ChangeStepsAfterDelay(&sEntryRematchPromptSteps, ENTRY_SYNC_DELAY_FRAMES);
        Sound_PlayBank2_2D(NCS_SE_BTL_RESULT_MENU_LAUNCH_USER);
    } else {
        if (Link_IsHost() != 0) {
            /* mStepWork[3]: set once the mStepDelay countdown has run out
               and SetLocalPlayerReady has been sent; this step reads it back. */
            if (mStepWork[3] == 0) {
                acc = 0;
                for (i = 0; i < 4; i++) {
                    if (gSessionSlotPresent[i] != 0) {
                        acc |= gPadData[i].pressed & (PAD_BUTTON_SELECT | PAD_BUTTON_START);
                        acc |= gTouchInfo[i].held && gTouchInfo[i].edge;
                    }
                }
                mStepDelay -= gFrameStep;
                if (mStepDelay <= 0 || (mStepDelay < ENTRY_RESULTS_SKIP_DELAY && acc != 0)) {
                    SetLocalPlayerReady();
                    mStepWork[3] = 1;
                }
            } else {
                if (ArePlayersReady() != 0)
                    RaiseGoSignal();
            }
        } else if (mStepWork[3] == 0) {
            mStepDelay -= gFrameStep;
            if (mStepDelay < ENTRY_RESULTS_READY_DELAY) {
                SetLocalPlayerReady();
                mStepWork[3] = 1;
            }
        }
        if ((gPadData[GetLocalPlayerId()].pressed & ~(PAD_BUTTON_SELECT | PAD_BUTTON_START)) != 0)
            Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
    }

    OamAnimation_Update(&mOamAnimations[0]);
    OamAnimation_Update(&mOamAnimations[1]);
    OamAnimation_Update(&mOamAnimations[2]);
    p = gVsRoundWinners + id;
    if (*p == 0)
        OamAnimation_Update(&mOamAnimations[3]);
    if (mOamAnimations[0].enabled == 0) {
        if (mOamAnimations[1].enabled == 0) {
            mOamAnimations[0].affine = 0;
            mOamAnimations[1].enabled = 1;
            mOamAnimations[1].affine = 1;
            if (*p == 0) {
                mOamAnimations[2].enabled = 1;
                mOamAnimations[2].affine = 1;
                mOamAnimations[3].enabled = 1;
                mOamAnimations[3].affine = 1;
            }
        }
    }
}

/* Opens the results: the win or lose screen and its animations, for 600 frames. */
void dScEntry_c::EnterResults() {
    int id;

    id = GetLocalPlayerId();
    mStepDelay = ENTRY_RESULTS_FRAMES;
    mStepWork[0] = 0;
    mStepWork[1] = 0;

    if (gVsRoundWinners[id] != 0) {
        LoadCompressedFileAt(FILE_D_2D_BATTLE_BTM_RESULTS_WINS_NSC_BIN, G2S_GetBG3ScrPtr());
        mOamAnimations[0].Init((int *)&sWinnerOamAnim0, 1, 1, 1, 1);
        mOamAnimations[1].Init((int *)&sWinnerOamAnim1, 1, 0, 0, 0);
        mOamAnimations[2].Init((int *)&sWinnerOamAnim2, 1, 1, 1, 1);
    } else {
        LoadCompressedFileAt(FILE_D_2D_BATTLE_BTM_RESULTS_LOSES_NSC_BIN, G2S_GetBG3ScrPtr());
        mOamAnimations[0].Init(&sLoserOamAnim0, 1, 1, 1, 1);
        mOamAnimations[1].Init(&sLoserOamAnim1, 1, 0, 0, 0);
        mOamAnimations[2].Init(&sLoserOamAnim2, 1, 0, 0, 0);
        mOamAnimations[3].Init(&sLoserOamAnim3, 1, 0, 0, 0);
    }

    mOamAnimations[0].palette = id + 0xa;
    mOamAnimations[1].palette = id + 0xa;

    {
        void *bg0 = G2S_GetBG0ScrPtr();
        volatile int zero = 0;
        MI_CpuFill32(bg0, zero, 0x800);
    }

    Message::ClearTextLayerVS(0);

    Message::DisplayPlayerNameVS(0x40, 0x20, GetLocalPlayerId() << 24 >> 24);

    gSubScreenLayers |= DISPLAY_LAYER_BG0;

    ClearLocalPlayerReady();

    mStepWork[3] = 0;
}

/* The behavior of the step set at sEntryArmLinkHandshakeSteps, which the static
 * initializer fills and no code installs. It only arms the link
 * handshake (Session_ArmHandshake). */
void dScEntry_c::ArmLinkHandshake() {
    Session_ArmHandshake();
}


/* Per frame of the match loading: loads the course, then waits for every station. */
void dScEntry_c::UpdateMatchLoading() {
    if (mSawLoadSignal == 0) {
        if (Link_IsLoadSignalRaised() != 0)
            mSawLoadSignal = 1;
    }
    if (mStepPhase == MATCH_LOAD_RESOURCES) {
        if (gSessionState != SESSION_NONE) {
            if (EntryCourseLoadStarted == 0) {
                AsyncJob_Start(&dScEntry_c::LoadCourseResources, gVsCourseIndex, 0xf, 0, 0x1000);
                EntryCourseLoadStarted = 1;
            }
            if (EntryCourseLoadStarted != 0 && AsyncJob_IsDone() != 0) {
                mStepPhase = MATCH_LOAD_WAIT_FOR_SIGNAL_CLEAR;
                EntryCourseLoadStarted = 0;
                Link_DropLoadRequest();
            }
        } else {
            mStepPhase = MATCH_LOAD_READY;
        }
    }
    if (mStepPhase == MATCH_LOAD_WAIT_FOR_SIGNAL_CLEAR && mSawLoadSignal != 0) {
        if (Link_IsLoadSignalRaised() == 0)
            mStepPhase = MATCH_LOAD_READY;
    }
    if (mStepDelay > 0) {
        mStepDelay -= gFrameStep;
    }
    if (mStepPhase < MATCH_LOAD_READY)
        return;
    if (mStepDelay > 0)
        return;
    StartMatch();
    mBehaviorStep = 0;
}

/* Loads the archive of the picked course, unloads the other course archives and
 * preloads the course's overlays. */
void dScEntry_c::LoadCourseResources(int course) {
    mHeap::Heap_t *previousHeap = GAME_HEAP_PTR->SetDefault();
    LoadArchive(7);
    int selectedArchive = course + 2;
    unsigned int archive;
    for (archive = 2; archive <= 5; ++archive) {
        if (archive == selectedArchive)
            continue;
        UnloadArchive(archive);
    }
    LoadArchive(selectedArchive);
    previousHeap->SetDefault();
    gGameMode = GAME_MODE_VS;
    PreloadLevelOverlays(sVsCourseSublevels[course]);
}

/* Opens the match loading: the figures walk out and the load takes 240 frames at most. */
void dScEntry_c::EnterMatchLoading() {
    mEntObj->SendPlayersToExits();
    mStepDelay = ENTRY_MATCH_LOAD_MAX_FRAMES;
    mStepPhase = MATCH_LOAD_RESOURCES;
    mSawLoadSignal = 0;
    if (gSessionState != SESSION_NONE)
        gMatchPlayerCount = 4;
    Link_RaiseLoadRequest();
}

/* Draws the course select title. */
void dScEntry_c::RenderCourseSelectTitle() {
    OAM::Render(0, sCourseSelectTitleSprite, 128, 32, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
}

/* Per frame of the course select: follows the host's pick and its go signal. */
void dScEntry_c::UpdateCourseSelect() {
    if (Link_IsNotHost() && GetParentCourseIndex() != gVsCourseIndex) {
        gVsCourseIndex = GetParentCourseIndex();
    }
    if (IsGoSignalRaised()) {
        u8 action;
        ClearLocalPlayerReady();
        ClearGoSignal();
        action = GetCourseSelectAction();
        if (action == 0) {
            int index;
            mIcons[gVsCourseIndex].Press();
            mIcons[gVsCourseIndex].mReady = 0;
            index = 0;
            for (; index < 4; index++) {
                if (index != gVsCourseIndex)
                    mIcons[index].mOn = 0;
            }
            SetSteps(&EntryMatchLoadingSteps);
            Sound_PlayBank2_2D(NCS_SE_SYS_BATTLE_DECIDE);
            Sound_PlayBank2_2D(NCS_SE_BTL_YOSHI_GO);
            return;
        }
        if (action == 1) {
            SetSteps(&sEntryControlSettingsSteps);
            Sound_PlayBank2_2D(NCS_SE_SYS_BATTLE_KEY);
            return;
        }
        SetSteps(&sEntrySoundSettingsSteps);
        Sound_PlayBank2_2D(NCS_SE_SYS_BATTLE_OPTION);
        return;
    }
    if (Link_IsHost()) {
        if (ArePlayersReady()) {
            bool touched;
            int index;
            touched = false;
            index = 0;
            icon_c *icon = mIcons;
            for (; index < 4; index++) {
                if (icon->TouchArea_Update(0)) {
                    touched = true;
                    gVsCourseIndex = index;
                    break;
                }
                ++icon;
            }
            if (touched) {
                SetCourseSelectAction(0);
                RaiseGoSignal();
            } else {
                if (gPadData[gActivePlayerSlot].pressed & PAD_BUTTON_SELECT) {
                    SetCourseSelectAction(1);
                    RaiseGoSignal();
                } else if (gPadData[gActivePlayerSlot].pressed & PAD_BUTTON_START) {
                    SetCourseSelectAction(2);
                    RaiseGoSignal();
                }
            }
            SetParentCourseIndex(gVsCourseIndex);
        }
    }
    G2_BlendNone();
    if (gPadData[GetLocalPlayerId()].pressed & ~(PAD_BUTTON_SELECT | PAD_BUTTON_START)) {
        Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
    }
}

/* Opens the course select: its screens, message and one icon per course. */
void dScEntry_c::EnterCourseSelect() {
    int index;
    int x;
    icon_c *icon;

    gMainScreenLayers &= ~DISPLAY_LAYER_BG2;
    gSubScreenLayers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);
    sEntryGraphCallback.SetBg2ScreenBase(1);
    sEntryGraphCallback.QueueBg2Screen(LoadFile(FILE_D_2D_BATTLE_FRAMEWORK_WAITING_NSC_BIN));
    LoadCompressedFileAt(FILE_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG_NSC_BIN,
                         G2S_GetBG3ScrPtr());

    if (Link_IsHost() != 0)
        Message::DisplayMessageVS(0x205, 0xb0, 0x21, -1);
    else
        Message::DisplayMessageVS(0x225, 0xb0, 0x1d, -1);

    gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;

    icon = mIcons;
    index = 0;
    x = 32;
    for (; index < 4; index++) {
        icon->Place(ENTRY_ICON_COURSE_CHOICE, index, x, 72);
        mIcons[index].mOn = 1;
        mIcons[index].mPressTime = 8;
        x += 64;
        ++icon;
    }

    gVsCourseIndex = 4;
    mIcons[4].Place(ENTRY_ICON_COURSE_MARKER, 4, 128, -20);
    mIconCount = 5;
    SetLocalPlayerReady();
    ClearGoSignal();
}

/* Per frame of the player select intro: the figures walk to their slots, then the select. */
void dScEntry_c::UpdatePlayerSelectIntro() {
    if (Link_IsNotHost()) {
        if (!mPlayerSelectReady) {
            mEntObj->WalkPlayersToSlots();
            if (mEntObj->PlaySelectAnimWhenIdle(GetLocalPlayerId()))
                mPlayerSelectReady = 1;
        }
        if (mPlayerSelectReady)
            mStepPhase = 1;
    }

    if (IsGoSignalRaised()) {
        ClearLocalPlayerReady();
        ClearGoSignal();
        ChangeStepsAfterDelay(&EntryCourseSelectSteps, ENTRY_SYNC_DELAY_FRAMES);
        return;
    }

    if (mStepDelay > 0) {
        mStepDelay -= gFrameStep;
        return;
    }
    if (!mStepPhase)
        return;
    SetLocalPlayerReady();
    if (!Link_IsHost())
        return;
    if (!ArePlayersReady())
        return;
    RaiseGoSignal();
}

/* Opens the player select: its backgrounds and the panel of the local station. */
void dScEntry_c::EnterPlayerSelectIntro() {
    int row;
    int col;
    u16 *tiles;
    u32 palette;
    gSubScreenLayers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);
    if (GetLanguageIndex() == 0)
        LoadCompressedFileAt(FILE_D_2D_BATTLE_PLAYER_SELECT_BG1_NSC_BIN, G2S_GetBG2ScrPtr());
    else
        LoadCompressedFileAt(FILE_D_2D_BATTLE_PLAYER_SELECT_BG1_FGIS_NSC_BIN, G2S_GetBG2ScrPtr());
    LoadCompressedFileAt(FILE_D_2D_BATTLE_PLAYER_SELECT_BG2_NSC_BIN, G2S_GetBG3ScrPtr());

    // Color the 9-by-10 tile panel for this player's wireless station.
    tiles = static_cast<u16 *>(G2S_GetBG2ScrPtr()) + 11 * 32 + 11;
    palette = (static_cast<u32>(GetLocalPlayerId() + 10) << 28) >> 16;
    for (row = 0; row < 10; ++row) {
        for (col = 0; col < 9; ++col)
            tiles[col] = palette | (tiles[col] & 0xfff);
        tiles += 32;
    }
    gSubScreenLayers |= DISPLAY_LAYER_BG2;
    mIconCount = 0;
    mStepDelay = ENTRY_PLAYER_SELECT_INTRO_FRAMES;
    if (Link_IsNotHost()) {
        mStepPhase = 0;
        mPlayerSelectReady = 0;
        mWaiting.syncTicks = 0;
    } else {
        mStepPhase = 1;
    }
    Sound_PlayBank2_2D(NCS_SE_BTL_YOU_ARE);
}

/* Per frame of the player sync: waits for every station, 900 frames at most. */
void dScEntry_c::UpdatePlayerSync() {
    mSoundHandle = Sound_PlayIfNotActive(mSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_BTL_DOWNLOADING, 0);

    switch (mStepPhase) {
    case 0: {
        u8 activePlayers = gSessionPlayerCount;
        int sessionPlayers = Link_GetPostedPlayerCount();
        if (activePlayers == sessionPlayers) {
            Session_ArmHandshake();
            ++mStepPhase;
        } else {
            ++mWaiting.playerWaitTicks;
            if (mWaiting.playerWaitTicks >= ENTRY_PLAYER_WAIT_TIMEOUT)
                gSessionAbortRequested = 1;
        }
        break;
    }
    case 1:
        if (Session_IsHandshakeDone())
            ++mStepPhase;
        break;
    case 2: {
        int hostReady = Link_IsLoadSignalRaised();
        if (hostReady) {
            Session_ArmHandshake();
            ++mStepPhase;
        }
        break;
    }
    case 3:
        if (Session_IsHandshakeDone()) {
            ChangeStepsWithFade(&EntryPlayerSelectIntroSteps);
            u8 observedPlayers = gLinkedPlayerCount;
            int sessionPlayers = Link_GetPostedPlayerCount();
            if (observedPlayers == sessionPlayers) {
                Sound_PlayBank2_2D(NCS_SE_BTL_FINISH_DOWNLOAD);
                return;
            }
        }
        break;
    }

    if (mStepPhase < 1)
        return;
    ++mWaiting.syncTicks;
    if (mWaiting.syncTicks >= ENTRY_SYNC_TIMEOUT)
        gSessionAbortRequested = 1;
}

/* Opens the player sync: the waiting screen on the stations that are not the host. */
void dScEntry_c::EnterPlayerSync() {
    // Download-play clients and non-host stations install the waiting screen.
    if (Link_IsNotHost()) {
        gSubScreenLayers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);
        void *screen = LoadFile(FILE_D_2D_BATTLE_FRAMEWORK_WAITING_NSC_BIN);
        sEntryGraphCallback.QueueBg2Screen(screen);
        Message::DisplayMessageVS(0x225, 0xb0, 0x1d, -1);
        gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;
        mIconCount = 0;
        mWaiting.wavePhase = 0;
        mWaiting.waveDelay = ENTRY_WAVE_PAUSE_FRAMES;
    }
    mStepPhase = 0;
    mWaiting.playerWaitTicks = 0;
    mWaiting.syncTicks = 0;
}

/* Draws the waiting text, its glyphs waving one after another. */
void dScEntry_c::RenderWaitingText() {
    OamAttr *glyph = gLanguageObjSprites[GetLanguageIndex()];

    if (mWaiting.waveDelay <= 0) {
        int phase;
        bool waving;

        phase = mWaiting.wavePhase;
        waving = false;
        do {
            int y;
            if (phase >= 0 && phase < 0x10000) {
                waving = true;
                // The intermediate narrowing preserves the retail ARM shifts.
                y = (FX_SinCosTable_[2 * ((u16)(s16)(u16)phase >> 4)] >> 10) + 96;
            } else {
                y = 96;
            }
            OAM::Render(true, glyph, 128, y, -1, -1, FX32_ONE, 0);
            if (glyph->attr3 == 0xffff)
                break;
            ++glyph;
            phase -= 0x2000;
        } while (true);

        mWaiting.wavePhase += 0x800;
        if (!waving)
            mWaiting.waveDelay = ENTRY_WAVE_PAUSE_FRAMES;
    } else {
        OAM::RenderSub(glyph, 128, 96);
        mWaiting.waveDelay -= gFrameStep;
        mWaiting.wavePhase = 0;
    }
}

/* The wireless host's steps, every name coined from the bodies. On the host
 * the scene starts in the recruit steps (sEntryRecruitSteps) while link
 * mode 3 gathers players. The host's start button then leads to the solo
 * confirm steps (sEntrySoloConfirmSteps) when nobody joined, or closes
 * recruiting (Link_ReleaseDownloadPlayWait_Veneer) and takes the session start steps
 * (sEntrySessionStartSteps). Both wait for the link mode to drop back to 0. The
 * solo path goes on to course select through sEntrySoloStartSteps; the session
 * path opens link mode 1 and goes on to player sync. */

/* Behavior of the session start steps. */
void dScEntry_c::UpdateSessionStart() {
    mSoundHandle = Sound_PlayIfNotActive(mSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_BTL_DOWNLOADING, 0);
    if (mStepPhase == 0) {
        mEntObj->WalkPlayersToSlots();
        mStepPhase = mEntObj->PlaySelectAnimWhenIdle(GetLocalPlayerId());
    }
    if (Link_GetMode() != LINK_MODE_LOCAL)
        return;
    LoadTextNarcs();
    LoadArchive(0);
    LoadArchive(1);
    Session_Start(1);
    SetSteps(&sEntryPlayerSyncSteps);
}

/* Enter step of the session start steps: the waiting screen InitResources
   loaded (FILE_D_2D_BATTLE_FRAMEWORK_WAITING_NSC_BIN) goes to BG2. */
void dScEntry_c::EnterSessionStart() {
    mEntObj->WalkPlayersToSlots();
    gSubScreenLayers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);
    sEntryGraphCallback.QueueBg2Screen(gSessionWaitingScreen);
    gSessionWaitingScreen = 0;
    Message::DisplayMessageVS(0x225, 0xb0, 0x1d, -1);
    gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;
    mIconCount = 0;
    mWaiting.wavePhase = 0;
    mWaiting.waveDelay = ENTRY_WAVE_PAUSE_FRAMES;
    Sound_PlayBank2_2D(NCS_SE_BTL_START_DOWNLOAD);
    mStepPhase = mEntObj->PlaySelectAnimWhenIdle(GetLocalPlayerId());
}

/* Behavior of the solo start steps. */
void dScEntry_c::UpdateSoloStart() {
    int linkMode = Link_GetMode();
    if (linkMode != 0)
        return;
    Deallocate(gSessionWaitingScreen);
    gSessionWaitingScreen = 0;
    LoadTextNarcs();
    LoadArchive(0);
    LoadArchive(1);
    SetSteps(&EntryCourseSelectSteps);
}

/* Enter step of the solo start steps. */
void dScEntry_c::EnterSoloStart() {
    mIconCount = 0;
}

/* Behavior of the solo confirm steps. Yes plays alone; no asks whether to
   quit (sEntryQuitConfirmSteps). */
void dScEntry_c::UpdateSoloConfirm() {
    if (mStepPhase == 0)
        mStepPhase = mEntObj->PlaySelectAnimWhenIdle(GetLocalPlayerId()) != 0;
    if (mStepPhase == 0)
        return;
    if (mIcons[0].TouchArea_Update(-1) != 0 || (CheckMenuConfirm(-1) != 0 && mSelectedIcon == 0)) {
        mIcons[1].mOn = 0;
        mIcons[0].Select();
        SetNumPlayers(1);
        ChangeStepsAfterDelay(&sEntrySoloStartSteps, ENTRY_MENU_DELAY_FRAMES);
        Sound_PlayBank2_2D(NCS_SE_BTL_BTN);
        return;
    }
    if (mIcons[1].TouchArea_Update(-1) == 0) {
        if (CheckMenuConfirm(-1) == 0)
            return;
        if (mSelectedIcon != 1)
            return;
    }
    mIcons[0].mOn = 0;
    mIcons[1].Select();
    ChangeStepsAfterDelay(&sEntryQuitConfirmSteps, ENTRY_MENU_DELAY_FRAMES);
    mEntObj->StopSelectAnim();
    Sound_PlayBank2_2D(NCS_SE_BTL_RTN);
}

/* Enter step of the solo confirm steps: message 0x11 over a yes/no pair,
   and the recruiting link step is asked to wind down (Session_Stop). */
void dScEntry_c::EnterSoloConfirm() {
    gSubScreenLayers = gSubScreenLayers & ~DISPLAY_LAYER_BG0;
    sEntryGraphCallback.SetBg2ScreenBase(2);
    Message::DisplayDontSaveTextVS(0x11);

    gSubScreenLayers = gSubScreenLayers | (DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);
    mSelectedIcon = 1;
    mIcons[0].Place(ENTRY_ICON_HALF_BUTTON, 0, 80, 168);
    mIcons[1].Place(ENTRY_ICON_HALF_BUTTON, 0, 176, 168);

    mIconCount = 2;
    Session_Stop();
    {
        int localPlayer = GetLocalPlayerId();
        mStepPhase = mEntObj->PlaySelectAnimWhenIdle(localPlayer) != 0;
    }
}

/* Render step of the recruit steps: RenderWaitingText's wave, drawn from
   the language's glyph list sRecruitTextSpritesByLanguage at y 0x1c. */
void dScEntry_c::RenderRecruitText() {
    OamAttr *attr;

    attr = sRecruitTextSpritesByLanguage[GetLanguageIndex()];

    if (mWaiting.waveDelay <= 0) {
        int ang;
        bool flag;

        ang = mWaiting.wavePhase;
        flag = false;

        do {
            int y;

            if (ang >= 0 && ang < 0x10000) {
                flag = true;
                y = (FX_SinCosTable_[2 * ((u16)(s16)(u16)ang >> 4)] >> 10) + 28;
            } else {
                y = 28;
            }

            OAM::Render(true, attr, 128, y, -1, -1, FX32_ONE, 0);

            if (attr->attr3 == 0xffff)
                break;

            attr += 1;
            ang -= 0x2000;
        } while (1);

        mWaiting.wavePhase += 0x800;

        if (!flag)
            mWaiting.waveDelay = ENTRY_WAVE_PAUSE_FRAMES;
    } else {
        OAM::RenderSub(attr, 128, 28);
        mWaiting.waveDelay -= gFrameStep;
        mWaiting.wavePhase = 0;
    }
}

/* Behavior of the recruit steps. The host's start button (icon 0) ends
   recruiting; with four players it ends without waiting for it. */
void dScEntry_c::UpdateRecruit() {
    int localPlayer = GetLocalPlayerId();
    int playerCount = gSessionPlayerCount;
    for (int i = 1; i < 4; i++) {
        Message::DrawPlayerNameVS((unsigned char)i, (signed char)i, 0);
    }
    mEntObj->WalkPlayersToSlots();
    mSoundHandle = Sound_PlayIfNotActive(mSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_BTL_CONNECTING, 0);
    if (gSessionSlotPresent[localPlayer] == 0)
        return;
    if (playerCount < 4) {
        if (mIcons[0].TouchArea_Update(0) == 0) {
            if (CheckMenuConfirm(0) == 0)
                return;
        }
    }
    mIcons[0].Press();
    if (playerCount <= 1) {
        ChangeStepsAfterDelay(&sEntrySoloConfirmSteps, ENTRY_MENU_DELAY_FRAMES);
    } else {
        Link_ReleaseDownloadPlayWait_Veneer();
        ChangeStepsAfterDelay(&sEntrySessionStartSteps, ENTRY_MENU_DELAY_FRAMES);
    }
    Sound_PlayBank2_2D(NCS_SE_BTL_TOP_START_BUT);
}

/* Enter step of the recruit steps. */
void dScEntry_c::EnterRecruit() {
    gSubScreenLayers &= ~DISPLAY_LAYER_BG0;
    sEntryGraphCallback.SetBg2ScreenBase(1);
    Message::DisplayRecruitTextVS();
    gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2;
    mIcons[0].Place(ENTRY_ICON_WIDE_BUTTON, 0, 128, 168);
    mIconCount = 1;
    mStepPhase = 0;
    mWaiting.wavePhase = 0;
    mWaiting.waveDelay = ENTRY_WAVE_PAUSE_FRAMES;
}

/* One step of the fade out, every other frame; at full brightness the pending steps start. */
void dScEntry_c::UpdateStepFadeOut() {
    ++mFadeTick;
    if (mFadeTick & 1)
        return;
    ++mFadeBrightness;
    G2S_ChangeBlendBrightness(mFadeBrightness);
    if (mFadeBrightness < 16)
        return;
    mIsFading = 1;
    SetSteps(mPendingSteps);
}

/* Starts the fade out from brightness 0. */
void dScEntry_c::EnterStepFadeOut() {
    G2_BlendNone();
    G2S_SetBlendBrightness(0x1d, 0);
    mFadeBrightness = 0;
    mFadeTick = 0;
}

/* Counts the step delay down, then starts the pending steps. */
void dScEntry_c::UpdateStepDelay() {
    mStepDelay -= gFrameStep;
    if (mStepDelay > 0)
        return;
    SetSteps(mPendingSteps);
}

/* State 6 is written by the wireless teardown path. Keep the materialized
 * predicate: flattening it changes the retail branch sequence. */
static inline int HasConnectionError() {
    return gSessionState == SESSION_CONNECTION_ERROR;
}

/* A player left: hides the screens, shows who left and resumes with resumeSteps. */
void dScEntry_c::HandlePlayerDisconnect(const StepSet *resumeSteps) {
    u8 activePeerMask;
    u8 *peerActive;
    int player;
    u8 disconnectFlags;

    gSubScreenLayers = gSubScreenLayers & ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ);
    activePeerMask = 0;
    peerActive = &gSessionSlotPresent[1];
    for (player = 1; player < 4; player++) {
        if (peerActive[0])
            activePeerMask = activePeerMask | (1 << player);
        peerActive++;
    }
    disconnectFlags = gSessionDisconnectBits;
    if (HasConnectionError()) {
        sEntryGraphCallback.SetBg2ScreenBase(5);
        Session_Leave();
        {
            if ((disconnectFlags & 0x30) != 0 || mBehaviorStep == sEntryPlayerSyncBehaviorStep) {
                if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN)
                    Message::DisplayMessageVS(0xa5, 0xb0, 0x15, -1);
                else
                    Message::DisplayMessageVS(0xc5, 0xb0, 0x15, -1);
            } else {
                Message::DisplayMessageVS(0xc5, 0xb0, 0x13, -1);
            }
        }
        mBehaviorStep = 0;
        gMainScreenLayers = gMainScreenLayers & ~mDisconnectHideMask;
        if (mDisconnectHideMask)
            mRenderStep = 0;
        G2_SetBlendBrightness(0x1f, -6);
        G2S_BlendNone();
        Sound::StopLoadedMusic_Layer1(ENTRY_ERROR_MUSIC_FADE_FRAMES);
        Sound_PlayBank2_2D(NCS_SE_BTL_CONNECT_ERROR);
        mEntObj->mSuspended = 1;
    } else {
        sEntryGraphCallback.SetBg2ScreenBase(6);
        if ((Link_IsNotHost() && gSessionSlotPresent[0] == 0) ||
            (Link_IsHost() && activePeerMask == 0)) {
            if (Link_IsNotHost())
                Message::DisplayMessageVS(0x125, 0xb0, 0x1b, 0);
            else
                Message::DisplayMessageVS(0x125, 0xb0, 0x1a, -1);
            Session_Leave();
            ChangeStepsAfterDelay(&sEntryQuitMessageSteps, 180);
            gMainScreenLayers = gMainScreenLayers & ~mDisconnectHideMask;
            if (mDisconnectHideMask)
                mRenderStep = 0;
            G2_SetBlendBrightness(0x1f, -6);
            Sound_PlayBank2_2D(NCS_SE_BTL_ENTRY_REMOVED);
        } else {
            for (player = 0; player < 4; player++) {
                int bit = 1 << player;
                if (disconnectFlags & bit) {
                    Message::DisplayMessageVS(0x125, 0xb0, 0x1c, (s8)(u8)player);
                    gSessionDisconnectBits = gSessionDisconnectBits & ~bit;
                    ChangeStepsAfterDelay(resumeSteps, 120);
                    Sound_PlayBank2_2D(NCS_SE_BTL_ENTRY_REMOVED);
                    break;
                }
            }
        }
    }
    gSubScreenLayers = gSubScreenLayers | (DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2);
    mIconCount = 0;
}

/* Fades out, then runs steps; the current render step stays during the fade. */
void dScEntry_c::ChangeStepsWithFade(const StepSet *steps) {
    mPendingSteps = steps;
    Step render = mRenderStep;
    SetSteps(&EntryFadeOutSteps);
    mRenderStep = render;
}

/* Waits delay frames, then runs steps; the current render step stays meanwhile. */
void dScEntry_c::ChangeStepsAfterDelay(const StepSet *steps, s32 delay) {
    mPendingSteps = steps;
    mStepDelay = delay;
    Step render = mRenderStep;
    SetSteps(&EntryDelaySteps);
    mRenderStep = render;
}

/* Switches to steps and runs its enter step. */
void dScEntry_c::SetSteps(const StepSet *steps) {
    mEnterStep = steps->enter;
    mBehaviorStep = steps->behavior;
    mRenderStep = steps->render;
    if (mEnterStep != 0)
        (this->*mEnterStep)();
}

/* Slot 3. Releases the level-entry scratch buffer, unregisters the
 * graph callback, drops the voice group and clears the shared
 * model-data array. */
s32 dScEntry_c::CleanupResources() {
    Session_ArmHandshake();
    if (gSessionWaitingScreen != 0) {
        Deallocate(gSessionWaitingScreen);
        gSessionWaitingScreen = 0;
    }
    gGraphCallback = 0;
    Sound::UnsetPlayerVoiceGroup();
    CleanCommonModelDataArr();
    return 1;
}

/* Slot 12. Empty override. */
void dScEntry_c::OnPendingDestroy() {}

/* Slot 9. */
s32 dScEntry_c::Render() {
    if (mRenderStep != 0)
        (this->*mRenderStep)();
    Session_DrawLinkIcon();
    return 1;
}

/* Slot 6. Restores the sub-screen brightness after a step change, then the
 * per-frame step, then every live icon. */
s32 dScEntry_c::Behavior() {
    if (mIsFading != 0) {
        mFadeTick++;
        if ((mFadeTick & 1) == 0) {
            mFadeBrightness--;
            G2S_ChangeBlendBrightness(mFadeBrightness);
            if (mFadeBrightness == 0) {
                G2S_BlendNone();
                mFadeBrightness = 0;
                mIsFading = 0;
            }
        }
    }

    if (gSceneFader->IsAtStart() == 0 || mIsFading != 0)
        return 1;

    if (gSessionState != SESSION_NONE) {
        if (HasConnectionError())
            HandlePlayerDisconnect(&sEntryQuitMessageSteps);
    }

    if (mBehaviorStep != 0)
        (this->*mBehaviorStep)();

    {
        int i = 0;
        int n = mIconCount;
        if (n > 0) {
            icon_c *o = mIcons;
            do {
                o->Behavior();
                i++;
                o++;
            } while (i < mIconCount);
        }
    }
    return 1;
}

/* Slot 0. */
s32 dScEntry_c::InitResources() {
    Enable3dEngines();
    MultiplayerScreens_SetUpDisplay();

    {
        if (IsResultScene(this) || param1 != ENTRY_START_NEW || Link_IsHost() != 0) {
            LoadTextNarcs();
            LoadArchive(0);
            LoadArchive(1);
            MultiplayerScreens_LoadSubGraphics();
        }
    }

    {
        void *paletteData = LoadFile(FILE_D_2D_TOUCH_SELECT_4BIT_NCL_BIN);
        GXS_LoadBGPltt(paletteData, 0, 0xe0);
        Deallocate(paletteData);
    }
    {
        void *paletteData = LoadFile(FILE_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG_NCL_BIN);
        GXS_LoadBGPltt(paletteData, 0xe0, 0x120);
        Deallocate(paletteData);
    }

    G2_SetBG0Priority(3);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(1);
    SetBg0Offset(0, 0);
    SetBg2Offset(0, 0);
    SetBg3Offset(0, 0);
    gMainScreenLayers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;

    G2S_SetBG0Priority(1);
    G2S_SetBG2Priority(3);
    G2S_SetBG3Priority(3);
    SetSubBg0Offset(0, 0);
    SetSubBg2Offset(0, 0);
    SetSubBg3Offset(0, 0);
    gSubScreenLayers = DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;

    mFadeBrightness = 0;
    mFadeTick = 0;
    mIsFading = 0;

    if (gSessionWaitingScreen != 0) {
        Deallocate(gSessionWaitingScreen);
        gSessionWaitingScreen = 0;
    }
    mDisconnectHideMask = 0;
    LoadFont3D();

    {
        if (IsEntryScene(this)) {
            InitEntryResources();
            if (param1 == ENTRY_START_NEW) {
                if (Link_GetMode() == LINK_MODE_LOCAL) {
                    gSessionWaitingScreen = LoadFile(FILE_D_2D_BATTLE_FRAMEWORK_WAITING_NSC_BIN);
                    UnloadArchive(0);
                    Session_Start(3);
                }
                {
                    int localPlayer = GetLocalPlayerId();
                    PostControllerMode(localPlayer, gControllerInputs[gActivePlayerSlot].mode);
                }
            }
        } else {
            InitResultResources();
        }
    }

    sEntryGraphCallback.Init(this, 1);
    gGraphCallback = &sEntryGraphCallback;
    Sound::LoadInitialGroup(0x2b);

    {
        if (IsEntryScene(this)) {
            if (param1 < ENTRY_START_REMATCH) {
                Sound::LoadAndSetMusic_Layer1(NCS_BGM_VSSHIRO);
            }
        } else {
            if (gVsRoundWinners[GetLocalPlayerId()] != 0) {
                Sound::LoadAndSetMusic_Layer1(NCS_BGM_VSWIN);
            } else {
                Sound::LoadAndSetMusic_Layer1(NCS_BGM_VSLOSE);
            }
        }
    }

    gFrameStep = 2;
    gSessionActive = 0;
    return 1;
}

/* Slot 1 forwards this and the boolean result through an interworking
 * tail call. ResetFadersAndSound returns only false or true on its two
 * exits. */
bool dScEntry_c::BeforeInitResources() {
    return ResetFadersAndSound();
}

/* The RESULT profile's factory: the results screen is a dScEntry_c too. */
void *dScEntry_c_classInit_RESULT(void) {
    return new dScEntry_c;
}

OamAnimation::OamAnimation() {}

dScEntry_c::icon_c::icon_c() {}

/* Language glyph lists, file ids, and the two four-sprite templates.
 * Five languages, so each pointer or id row is five words. The animation
 * pairs are the {frames, count} records Init copies. Definition order
 * inside one section is address order: equal sizes keep source order. */
extern OamAttr sRecruitTextSpritesEn[];
extern OamAttr sRecruitTextSpritesFr[];
extern OamAttr sRecruitTextSpritesDe[];
extern OamAttr sRecruitTextSpritesIt[];
extern OamAttr sRecruitTextSpritesEs[];
extern OamAttr *gControllerModeTextsEs[];
extern OamAttr *gControllerModeTextsIt[];
extern OamAttr *gControllerModeTextsDe[];
extern OamAttr *gControllerModeTextsFr[];
extern OamAttr sWinTextSpritesEn[];
extern OamAttr sLoseTextSpritesEn[];
extern OamAttr sLoseTextSpritesIt[];
extern OamAttr sWinTextSpritesIt[];
extern OamAttr sWinTextSpritesFr[];
extern OamAttr sLoseTextSpritesFr[];
extern OamAttr sWinTextSpritesDe[];
extern OamAttr sLoseTextSpritesDe[];
extern OamAttr sLoseTextSpritesEs[];
extern OamAttr sWinTextSpritesEs[];
extern OamAnimFrame sWinnerOamAnim1Frames[];
extern OamAnimFrame sWinnerOamAnim0Frames[];
extern OamAnimFrame sWinnerOamAnim2Frames[];

OamAttr sSelectionCursorSprite[1] = {
    {0x00f8, 0x41f8, 0xf5d2, 0xffff},
};

OamAttr *sRecruitTextSpritesByLanguage[5] = {sRecruitTextSpritesEn, sRecruitTextSpritesFr, sRecruitTextSpritesDe, sRecruitTextSpritesIt,
                                   sRecruitTextSpritesEs};
int sResultsBottomCharFiles[5] = {
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_ENG,
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_FRA,
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_GER,
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_ITA,
    FILE_D_2D_BATTLE_BTM_RESULTS_EU_NCG_BIN_SPA,
};
int sResultsTopCharFiles[5] = {
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_ENG,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_FRA,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_GER,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_ITA,
    FILE_D_2D_BATTLE_UPR_RESULTS_NCG_BIN_SPA,
};
int sCoursePlayerSelectCharFiles[5] = {
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_ENG,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_FRA,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_GER,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_ITA,
    FILE_D_2D_BATTLE_UPR_COURSE_PLAYER_SELECT_EU_NCG_BIN_SPA,
};
int sPlayModeSelectScreenFiles[5] = {
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_E_NSC_BIN,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_F_NSC_BIN,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_G_NSC_BIN,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_I_NSC_BIN,
    FILE_D_2D_BATTLE_BTM_FRAMEWORK_PLAY_MODE_SELECT_S_NSC_BIN,
};
int *sControllerModeTextsByLanguage[5] = {(int *)OAM::CONTROLLER_MODE_TEXTS, (int *)gControllerModeTextsFr,
                               (int *)gControllerModeTextsDe, (int *)gControllerModeTextsIt,
                               (int *)gControllerModeTextsEs};
OamAttr *sLoseTextSpritesByLanguage[5] = {sLoseTextSpritesEn, sLoseTextSpritesFr, sLoseTextSpritesDe,
                                   sLoseTextSpritesIt, sLoseTextSpritesEs};
OamAttr *sWinTextSpritesByLanguage[5] = {sWinTextSpritesEn, sWinTextSpritesFr, sWinTextSpritesDe,
                                   sWinTextSpritesIt, sWinTextSpritesEs};
int sOptionScreenFiles[5] = {
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_E_NSC_BIN,
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_F_NSC_BIN,
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_G_NSC_BIN,
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_I_NSC_BIN,
    FILE_D_2D_BATTLE_FRAMEWORK_OPTION_S_NSC_BIN,
};

EntryAnim sWinnerOamAnim0 = {sWinnerOamAnim0Frames, 5};
EntryAnim sWinnerOamAnim1 = {sWinnerOamAnim1Frames, 3};
EntryAnim sWinnerOamAnim2 = {sWinnerOamAnim2Frames, 5};

OamAttr sResultsTitleSprite[4] = {
    {0x40f0, 0xc180, 0x2000, 0x0000},
    {0x40f0, 0xc1c0, 0x2008, 0x0000},
    {0x40f0, 0xc000, 0x2010, 0x0000},
    {0x40f0, 0xc040, 0x2018, 0xffff},
};
OamAttr sCourseSelectTitleSprite[4] = {
    {0x40f0, 0xc180, 0x0000, 0x0000},
    {0x40f0, 0xc1c0, 0x0008, 0x0000},
    {0x40f0, 0xc000, 0x0010, 0x0000},
    {0x40f0, 0xc040, 0x0018, 0xffff},
};
