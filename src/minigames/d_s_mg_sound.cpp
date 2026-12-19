//cpp
/* Boom-box minigame. Each round deals mNotes on the touch screen; a touch
 * plays that pitch and pops icons in mPops. The class is a
 * dScMgSingle3DBase_c.
 *
 * The compiler emits .text in reverse source order, so the functions run
 * here from the highest address down. Do not reorder.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum dScMgSound_c_AssetId {
    ASSET_D_2D_MG_BG_SOUND2_NCG_BIN = 0x0098,
    ASSET_D_2D_MG_BG_SOUND2_NCL_BIN = 0x0099,
    ASSET_D_2D_MG_BG_SOUND2_NSC_BIN = 0x009a,
    ASSET_D_2D_MG_SOUND_NCG_BIN = 0x00ff,
    ASSET_D_2D_MG_SOUND_NCL_BIN = 0x0100
};

#define SOUND_MAX_TRIES        3
#define SOUND_INTRO_FRAMES     32
#define SOUND_RESULT_FRAMES    80
#define SOUND_MAX_NOTES        10 /* note cards on the board */
#define SOUND_MAX_PAIRS        5  /* two cards per pair */
#define SOUND_MAX_PAIR_USES    2
#define SOUND_NUM_PATTERNS     5  /* levels 0..4 each have a pattern; later levels pick one at random */
#define SOUND_PATTERN_TRIPLE   3  /* the pattern that deals three adjacent pitches */
#define SOUND_PITCHES_PER_GROUP 3
#define SOUND_TOUCH_RADIUS     0x18 /* a touch this close (pixels) to a card picks it */
#define SOUND_OBJ_PLTT_BYTES   0x100
#define SOUND_BG_PLTT_OFFSET   0x60  /* byte offset and size of the BG palette part loaded for the sub-screen background */
#define SOUND_BG_PLTT_BYTES    0x1a0
#define SOUND_BG_SCREEN_BYTES  0x800 /* 32x32 tile map */
#define SOUND_BANNER_X         0x80
#define SOUND_BANNER_Y         0xa8
#define SOUND_TALLY_X          0xe0
#define SOUND_TALLY_Y          0x14
#define SOUND_PATTERN_SFX_A    0  /* the deal patterns; their notes play through Sound_PlayBank2_2D */
#define SOUND_PATTERN_VOICES   1  /* notes are character voices on mBank (PlayCharVoice2D) */
#define SOUND_PATTERN_SFX_B    2
#define SOUND_PATTERN_MIXED    4  /* each note's sSoundNotePlaybackKinds entry picks an effect or a voice */
#define SOUND_PLAYBACK_SFX     2  /* sSoundNotePlaybackKinds: play the note as a sound effect */
#define SOUND_BANKS            4  /* character voice banks; also the voices per group in the pattern-1 note table */
#define SOUND_VOICE_NOTE_BASE  0x1a /* first note id of the pattern-1 voice groups in sSoundNoteSfx */
#define SOUND_NOTE_LAST_FRAME  6  /* the last frame of the card-open animation */
#define SOUND_FLY_CATCHUP_PX   4  /* a scrolling card this close to the next pulls it along */
#define SOUND_NUM_ROWS         2  /* rows of note cards */
#define SOUND_POPS_PER_NOTE    3  /* icons popped when a card opens */
#define SOUND_STAGGER_NOTE     7  /* the note id whose pops start with a timer head start */
#define SOUND_WIN_A_FRAMES     2  /* frames of the first win sprite animation */
#define SOUND_WIN_B_FRAMES     3
#define SOUND_POP_ORIGIN_X     8  /* offset from a pop's position to its sprite origin, px */
#define SOUND_POP_ORIGIN_Y     0x10

#include "dScMgSound_c.h"
#include "OamAttr.h"
#include "SpawnInfo.h"
#include "nitro/hw/registers.h"
#include "types.h"
#include "decl_common.h"
#include "LevelRng.h"
#include "PlayerInput.h"
#include "nitro/fx/fx.h"
#include "Sound.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/g2.h"
#include "nitro/gx/gx_load.h"
#include "math/CalcLib.h"
#include "nitro/fx/fx_trig.h"
#include "Matrix2x2.h"
#include "sound_data.h"
#include "mg_banner_ids.h"
#include "mg_limits.h"

/* mPops[].phase: the row of the pop's own table (sSoundPop00Table to
   sSoundPop12Table) it runs; every table has the same three rows. */
#define POP_START  0
#define POP_FLY    1
#define POP_FINISH 2

/* mState, as Behavior dispatches it. */
#define ROUND_START      0
#define ROUND_PLAY       1
#define ROUND_RESULT     2 /* waits for the result, then celebrates a win */
#define ROUND_LOSS_DELAY 3


/* Indices into sSoundNoteStateTable, named after the state each row runs. */
#define NOTE_WAIT    0
#define NOTE_OPENING 1
#define NOTE_OPEN    2
#define NOTE_CLOSING 3
#define NOTE_SCROLL  4


/* The state/phase dispatch tables hold pointers to members. The compiler
   gives each &dScMgSound_c::... its own {pmf, delta} constant in .data and
   the sinit copies those into the tables. */
typedef void (dScMgSound_c::*Pmf)(int);
struct PmfEntry {
    Pmf pmf;
};

#define RND (((u32)RandomIntInternal(&gMinigameRng.value) >> 16) & 0x7fff)


extern "C" {
extern void Hud_RenderSprite(OamAttr *a, int b, int c, int d, int e);
extern OamAttr *sSoundWinSpriteBSprites[];
/* WinSpriteB reads indices 0 through 2; the fourth stored value is unused here. */
extern const u16 sSoundWinSpriteBTimes[4] = {50, 3, 3, 50};
extern OamAttr *sSoundWinSpriteASprites[];
/* Stored timing suffixes are retained; WinSpriteA reads only indices 0 and 1. */
extern const u16 sSoundWinSpriteATimes[4] = {50, 4, 50, 0};
extern void Mg_DrawStockCounter(int a, int b);
OamAttr sSoundPopsSprite1 = {0x8000, 0x8000, 0x002e, 0x0000};
OamAttr sSoundPopsSprite0 = {0x8000, 0x8000, 0x2028, 0x0000};
OamAttr sSoundPopsSprite2 = {0x8000, 0x8000, 0x0028, 0x0000};
OamAttr *sSoundPopsSprites[3] = {&sSoundPopsSprite0, &sSoundPopsSprite1, &sSoundPopsSprite2};
extern const int sSoundPop12XOffsets[3] = {0, 32768, -32768};
extern const int sSoundPop12VX[3] = {0, 2560, -2560};
extern const int sSoundPop11XOffsets[3] = {0, 32768, -32768};
extern const int sSoundPop11VX[3] = {0, 3072, -3072};
extern const int sSoundPop10XOffsets[3] = {0, 32768, -32768};
extern const int sSoundPop10VX[3] = {0, 3584, -3584};
extern const int sSoundPop09XOffsets[3] = {0, 32768, -32768};
extern const int sSoundPop09VX[3] = {0, 4096, -4096};
extern const int sSoundPop08XOffsets[3] = {0, 65536, -65536};
extern const int sSoundPop07XOffsets[3] = {0, 65536, -65536};
extern const u32 sSoundPop06VX[3] = {0x0, 0x1000, 0xfffff000};
extern const int sSoundPop05XOffsets[3] = {0, 65536, -65536};
extern const int sSoundPop04VX[3] = {0, 3072, -3072};
extern const int sSoundPop03XOffsets[3] = {0, 32768, -32768};
extern const int sSoundPop03VX[3] = {0, 2048, -2048};
extern const int sSoundPop02XOffsets[3] = {0, 32768, -32768};
extern const int sSoundPop02VX[3] = {0, 2560, -2560};
extern const int sSoundPop01XOffsets[3] = {0, 32768, -32768};
extern const int sSoundPop01VX[3] = {0, 1536, -1536};
extern const int sSoundPop00XOffsets[3] = {0, 32768, -32768};
extern const int sSoundPop00VX[3] = {4096, 8192, -8192};
extern const u8 sSoundPop00Dirs[3] = {0, 0, 1};
/* SpawnPops consumes the first three selectors. The other two stored values
 * are retained; their original grouping is unknown. */
extern const u8 sSoundPopSpawnKinds[5] = {0, 1, 2, 2, 1};
extern const int sSoundScrollRowLengthAlt[4] = {4, 4, 5, 5};
extern const int sSoundScrollRowLength[4] = {3, 4, 4, 4};
extern const int sSoundRowLengthAlt[4] = {4, 4, 5, 5};
extern const int sSoundRowLength[4] = {3, 4, 4, 4};
/* Note frames use indices 0 through 6. The final stored timing value in each
 * array is retained without asserting its original purpose or declared bound. */
extern const u16 sSoundNoteClosingTimes[8] = {2, 2, 3, 4, 4, 4, 4, 4};
extern const u16 sSoundNoteOpeningTimes[8] = {2, 2, 3, 4, 4, 4, 6, 4};
/* Parallel playback selectors and sound IDs retain all 42 stored entries.
 * Some entries are not exercised by the current deal logic. */
u16 sSoundNotePlaybackKinds[42] = {2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2,
                                   2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
u16 sSoundNoteSfx[42] = {70,  71,  72,  73,  74,  75,  76,  77,  78,  79,  56,  57,  58,  59,
                         169, 170, 171, 172, 173, 174, 176, 177, 178, 266, 267, 268, 56,  120,
                         184, 248, 57,  121, 185, 249, 58,  122, 186, 250, 59,  123, 187, 251};
extern const u8 sSoundPitchCounts[5] = {10, 4, 10, 4, 14};
extern const u8 sSoundDealCounts[5] = {6, 6, 8, 6, 8};
extern const u8 sSoundNoteLayoutByPattern[5] = {0, 0, 1, 0, 1};
extern const int sSoundPairNoteOffsets[5] = {0, 10, 0, 14, 0};
/* The level selector uses indices 0 through 3; the fifth stored bank is retained. */
extern const int sSoundBankByLevel[5] = {3, 0, 1, 2, 3};
/* Interleaved x/y pairs for the six-, eight- and ten-note layouts.
 * The pointer table retains the ten-note layout although current dealing
 * selects only the first two. These descriptive names are reconstructed. */
u16 sSoundNotePositions6[12] = {64, 32, 128, 32, 192, 32, 64, 112, 128, 112, 192, 112};
u16 sSoundNotePositions8[16] = {32, 32,  96, 32,  160, 32,  224, 32,
                                32, 112, 96, 112, 160, 112, 224, 112};
u16 sSoundNotePositions10[20] = {32, 32,  80, 32,  128, 32,  176, 32,  224, 32,
                                 32, 112, 80, 112, 128, 112, 176, 112, 224, 112};
u16 *sSoundNotePositions[3] = {sSoundNotePositions6, sSoundNotePositions8, sSoundNotePositions10};
void FreeGfxSlotsById(int id);
void *LoadFile(int handle);
void DecompressLZ16(void *src, void *dst);
extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;
}
unsigned int PlayCharVoice2D(u32 bank, u32 id);

/* The note and pop dispatch tables belong to this scene. Declaration
 * order preserves the cartridge static-initialization sequence. */

PmfEntry sSoundNoteStateTable[5] = {
    {&dScMgSound_c::Note_StateWait},   {&dScMgSound_c::Note_StateOpening},
    {&dScMgSound_c::Note_StateOpen},   {&dScMgSound_c::Note_StateClosing},
    {&dScMgSound_c::Note_StateScroll},
};
PmfEntry sSoundPopUpdateTable[13] = {
    {&dScMgSound_c::Pop00_Update}, {&dScMgSound_c::Pop01_Update}, {&dScMgSound_c::Pop02_Update},
    {&dScMgSound_c::Pop03_Update}, {&dScMgSound_c::Pop04_Update}, {&dScMgSound_c::Pop05_Update},
    {&dScMgSound_c::Pop06_Update}, {&dScMgSound_c::Pop07_Update}, {&dScMgSound_c::Pop08_Update},
    {&dScMgSound_c::Pop09_Update}, {&dScMgSound_c::Pop10_Update}, {&dScMgSound_c::Pop11_Update},
    {&dScMgSound_c::Pop12_Update},
};
Pmf sSoundPop00Table[3] = {
    &dScMgSound_c::Pop00_Start,
    &dScMgSound_c::Pop00_Fly,
    &dScMgSound_c::Pop00_Finish,
};
PmfEntry sSoundPop01Table[3] = {
    {&dScMgSound_c::Pop01_Start},
    {&dScMgSound_c::Pop01_Fly},
    {&dScMgSound_c::Pop01_Finish},
};
PmfEntry sSoundPop02Table[3] = {
    {&dScMgSound_c::Pop02_Start},
    {&dScMgSound_c::Pop02_Fly},
    {&dScMgSound_c::Pop02_Finish},
};
PmfEntry sSoundPop03Table[3] = {
    {&dScMgSound_c::Pop03_Start},
    {&dScMgSound_c::Pop03_Fly},
    {&dScMgSound_c::Pop03_Finish},
};
PmfEntry sSoundPop04Table[3] = {
    {&dScMgSound_c::Pop04_Start},
    {&dScMgSound_c::Pop04_Fly},
    {&dScMgSound_c::Pop04_Finish},
};
PmfEntry sSoundPop05Table[3] = {
    {&dScMgSound_c::Pop05_Start},
    {&dScMgSound_c::Pop05_Fly},
    {&dScMgSound_c::Pop05_Finish},
};
PmfEntry sSoundPop06Table[3] = {
    {&dScMgSound_c::Pop06_Start},
    {&dScMgSound_c::Pop06_Fly},
    {&dScMgSound_c::Pop06_Finish},
};
PmfEntry sSoundPop07Table[3] = {
    {&dScMgSound_c::Pop07_Start},
    {&dScMgSound_c::Pop07_Fly},
    {&dScMgSound_c::Pop07_Finish},
};
PmfEntry sSoundPop08Table[3] = {
    {&dScMgSound_c::Pop08_Start},
    {&dScMgSound_c::Pop08_Fly},
    {&dScMgSound_c::Pop08_Finish},
};
Pmf sSoundPop09Table[3] = {
    &dScMgSound_c::Pop09_Start,
    &dScMgSound_c::Pop09_Fly,
    &dScMgSound_c::Pop09_Finish,
};
Pmf sSoundPop10Table[3] = {
    &dScMgSound_c::Pop10_Start,
    &dScMgSound_c::Pop10_Fly,
    &dScMgSound_c::Pop10_Finish,
};
PmfEntry sSoundPop11Table[3] = {
    {&dScMgSound_c::Pop11_Start},
    {&dScMgSound_c::Pop11_Fly},
    {&dScMgSound_c::Pop11_Finish},
};
PmfEntry sSoundPop12Table[3] = {
    {&dScMgSound_c::Pop12_Start},
    {&dScMgSound_c::Pop12_Fly},
    {&dScMgSound_c::Pop12_Finish},
};

/* The body is empty: everything the factory's `new` runs (dScMgBase_c's
   C2, dScMgSingle3DBase_c's vptr and mParticle, this class's vptr, then
   mTable's constructor) is the compiler's inlining of the base and member
   constructors. */
inline dScMgSound_c::dScMgSound_c() {}

/* The MG_SOUND registry factory. It sits directly after InitResources and
   installs this class's vtable, so it was compiled with the class. */
dScMgSound_c *dScMgSound_c_classInit(void) {
    return new dScMgSound_c;
}

BaseSpawnInfo<dScMgSound_c> g_profile_MG_SOUND = {
    dScMgSound_c_classInit,
    0x16f,
    0x16f,
};

/* Loads the minigame's graphics for both screens, sets up the camera and
   the table, then deals the first round. */
s32 dScMgSound_c::InitResources() {
    void *objChars, *objPltt, *file;

    gMainScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    objChars = LoadFile(ASSET_D_2D_MG_SOUND_NCG_BIN);
    objPltt = LoadFile(ASSET_D_2D_MG_SOUND_NCL_BIN);
    DecompressLZ16(objChars, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(objPltt, 0, SOUND_OBJ_PLTT_BYTES);

    gSubScreenLayers |= DISPLAY_LAYER_BG2;
    file = LoadFile(ASSET_D_2D_MG_BG_SOUND2_NCG_BIN);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                          GX_BG_CHARBASE_0x14000);
    DecompressLZ16(file, G2S_GetBG2CharPtr());
    Deallocate(file);

    file = LoadFile(ASSET_D_2D_MG_BG_SOUND2_NCL_BIN);
    GXS_LoadBGPltt(file, SOUND_BG_PLTT_OFFSET, SOUND_BG_PLTT_BYTES);
    Deallocate(file);

    file = LoadFile(ASSET_D_2D_MG_BG_SOUND2_NSC_BIN);
    GXS_LoadBG2Scr(file, 0, SOUND_BG_SCREEN_BYTES);
    Deallocate(file);

    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Priority(1);
    DecompressLZ16(objChars, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(objPltt, 0, SOUND_OBJ_PLTT_BYTES);
    Deallocate(objChars);
    Deallocate(objPltt);

    Camera_InitPresenterView(&mCamera);
    if (mTable.Load() == 0)
        return 0;

    mTable.mQuiet = 1;
    ResetRound();
    DealNotes();
    mTries = SOUND_MAX_TRIES;
    mState = ROUND_PLAY;
    mIntroTimer = SOUND_INTRO_FRAMES;
    Mg_ResetRecordBannerPos();
    Mg_ShowBanner(MG_BANNER_LEVEL, SOUND_BANNER_X, SOUND_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
    mHudScore = 0;
    return 1;
}

/* One frame of the round, by mState: 0 starts; 1 plays the round while
   mIntroTimer controls the prompt; 2 waits for the result, then celebrates
   a win or advances to 3 for the loss delay. Wins increment the HUD score
   up to 9999. */
s32 dScMgSound_c::Behavior() {

    switch (mState) {
    case ROUND_START:
        mState = ROUND_PLAY;
        break;
    case ROUND_PLAY:
        if (mIntroTimer != 0) {
            mIntroTimer--;
            if (mIntroTimer == 0) {
                FreeGfxSlotsById(MG_BANNER_NONE);
                if (mPromptBlinkCount == 0) {
                    mPromptEnabled = 1;
                    mPromptBlinkCount = 1;
                    mPromptBlinkTimer = 0;
                }
            }
        }
        UpdateNotes();
        CheckPair();
        UpdatePops();
        CheckRoundOver();
        break;
    case ROUND_RESULT:
        UpdateNotes();
        UpdatePops();
        if (mResultTimer != 0) {
            mResultTimer--;
            if (mResultTimer == 0) {
                if (mTries != 0) {
                    mTable.mQuiet = 0;
                    mTable.PlayCheer();
                    if (mTries == SOUND_MAX_TRIES)
                        Mg_SetPerfectBanner();
                    Mg_SetSharedState(MG_STATE_ROUND_CLEAR);
                    {
                        dScMgBase_c *active = gMgScene;
                        if (active != 0) {
                            if (active->mHudScore < MG_COUNTER_MAX)
                                (active->mHudScore)++;
                            if (active->mHudScore > active->mBestHudScore)
                                active->mBestHudScore = active->mHudScore;
                        }
                    }
                    Mg_SubmitScore(gMgScene != 0 ? gMgScene->mHudScore : 0);
                    StartWinSpriteA();
                    StartWinSpriteB();
                    mPromptEnabled = 0;
                } else {
                    mState = ROUND_LOSS_DELAY;
                    mResultTimer = SOUND_INTRO_FRAMES;
                    RevealUnmatched();
                }
            }
        } else {
            UpdateWinSpriteA();
            UpdateWinSpriteB();
        }
        break;
    case ROUND_LOSS_DELAY:
        UpdateNotes();
        UpdatePops();
        if (mResultTimer != 0) {
            mResultTimer--;
            if ((s16)mResultTimer <= 0) {
                mTable.mQuiet = 0;
                mTable.PlayLose();
                Mg_SetSharedState(MG_STATE_GAME_OVER);
                mPromptEnabled = 0;
                mResultTimer = 0;
            }
        }
        break;
    }

    mTable.Update();
    return 1;
}

/* Draws the HUD and each of the scene's layers, then the table. */
s32 dScMgSound_c::Render() {
    DrawScoreTally(SOUND_TALLY_X, SOUND_TALLY_Y, 1);
    DrawPops();
    DrawNotes();
    DrawTries();
    DrawWinSpriteB();
    DrawWinSpriteA();
    mTable.Draw();
    return 1;
}

/* Starts a round. With mode 0 the streak at 0xbc goes up (capped at 9998);
   otherwise it and the scene's total are cleared. */
void dScMgSound_c::StartRound(int mode) {
    dScMgBase_c *active;
    int total;

    mState = ROUND_START;

    if (mode == MG_STATE_ROUND_CLEAR) {
        mLevel = mLevel + 1;
        if (mLevel > FX32_CONST(2.4409179688))
            mLevel = FX32_CONST(2.4409179688);
    } else {
        mLevel = 0;
        if (mLevel > FX32_CONST(2.4409179688))
            mLevel = FX32_CONST(2.4409179688);

        active = gMgScene;
        if (active)
            active->mHudScore = 0;

        active = gMgScene;
        if (active)
            total = active->mHudScore;
        else
            total = 0;
        Mg_SubmitScore(total);
    }

    mTable.mQuiet = 1;
    ResetRound();

    mTries = SOUND_MAX_TRIES;
    DealNotes();

    mIntroTimer = SOUND_INTRO_FRAMES;
    Mg_ShowBanner(MG_BANNER_LEVEL, SOUND_BANNER_X, SOUND_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);

    Sound::LoadAndSetMusic_Layer1(NCS_BGM_OTOATE);
}

/* Slot 20, OnNewRecord: plays the table model's win animation. */
void dScMgSound_c::OnNewRecord() {
    mTable.PlayCheer();
}

void dScMgSound_c::ResetRound() {
    int popSlot;
    int noteSlot;
    int pairIndex;

    for (noteSlot = 0; noteSlot < SOUND_MAX_NOTES; noteSlot++) {
        mNotes[noteSlot].x = 0;
        mNotes[noteSlot].y = 0;
        mNotes[noteSlot].timer = 0;
        mNotes[noteSlot].state = NOTE_WAIT;
        mNotes[noteSlot].alive = 0;
        mNotes[noteSlot].shown = 0;
        mNotes[noteSlot].frame = 0;
        mNotes[noteSlot].note = 0;
    }

    for (pairIndex = 0; pairIndex < SOUND_MAX_PAIRS; pairIndex++) {
        mPairUses[pairIndex] = 0;
        mPairNotes[pairIndex] = 0;
    }

    for (popSlot = 0; popSlot < POP_NUM; popSlot++) {
        mPops[popSlot].x = 0;
        mPops[popSlot].y = 0;
        mPops[popSlot].velX = 0;
        mPops[popSlot].velY = 0;
        mPops[popSlot].scale = 0;
        mPops[popSlot].timer = 0;
        mPops[popSlot].active = 0;
        mPops[popSlot].visible = 0;
        mPops[popSlot].sprite = 0;
        mPops[popSlot].unusedFlag = 0;
        mPops[popSlot].active = 0; /* stored twice, as in the ROM */
        mPops[popSlot].state = 0;
        mPops[popSlot].phase = POP_START;
        mPops[popSlot].kind = 0;
        mPops[popSlot].dir = 0;
    }

    mSpriteB.active = 0;
    mSpriteB.visible = 1;
    mSpriteB.x = FX32_CONST(189);
    mSpriteB.y = FX32_CONST(151);
    mSpriteB.frame = 0;
    mSpriteA.active = 0;
    mSpriteA.visible = 1;
    mSpriteA.x = FX32_CONST(160);
    mSpriteA.y = FX32_CONST(157);
    mSpriteA.frame = 0;

    mQueue[1] = 0;
    mQueue[0] = mQueue[1];
    mQueueTimer = 0;
    mQueueLen = 0;
    mTouchCount = 0;
    mResultTimer = 0;

    mTable.ResetPose();
}

/* Choose distinct pitches, make one pair of each, then deal the pairs
 * into the selected screen layout with exactly two uses per pair. */
void dScMgSound_c::DealNotes() {
    int selectedPattern;
    int pattern;
    int noteCount;
    int noteIndex;
    int pairCount;
    int pitchCount;
    int pairIndex;
    int pair;
    int layout;

    selectedPattern = mLevel;
    mPrevPattern = mPattern;
    if (selectedPattern >= SOUND_NUM_PATTERNS) {
        selectedPattern = (RND * SOUND_NUM_PATTERNS) >> 15;
        if (selectedPattern == mPrevPattern) {
            selectedPattern += ((RND << 2) >> 15) + 1;
            if (selectedPattern >= SOUND_NUM_PATTERNS)
                selectedPattern -= SOUND_NUM_PATTERNS;
        }
    }
    mPattern = selectedPattern;
    pattern = mPattern;
    noteCount = sSoundDealCounts[pattern];
    pitchCount = sSoundPitchCounts[pattern];
    if (pattern == SOUND_PATTERN_TRIPLE) {
        int pitchGroup = (RND << 2) >> 15;
        int firstPitch = (RND * SOUND_PITCHES_PER_GROUP) >> 15;
        mPairNotes[0] = firstPitch;
        mPairNotes[1] = mPairNotes[0] + 1;
        if (mPairNotes[1] >= SOUND_PITCHES_PER_GROUP)
            mPairNotes[1] -= SOUND_PITCHES_PER_GROUP;
        mPairNotes[2] = mPairNotes[1] + 1;
        if (mPairNotes[2] >= SOUND_PITCHES_PER_GROUP)
            mPairNotes[2] -= SOUND_PITCHES_PER_GROUP;
        mPairNotes[0] += pitchGroup * SOUND_PITCHES_PER_GROUP;
        mPairNotes[1] += pitchGroup * SOUND_PITCHES_PER_GROUP;
        mPairNotes[2] += pitchGroup * SOUND_PITCHES_PER_GROUP;
    } else {
        pairCount = noteCount >> 1;
        for (pairIndex = 0; pairIndex < pairCount; pairIndex++) {
            int pitch = (RND * pitchCount) >> 15;
            mPairNotes[pairIndex] = pitch;
            if (pairIndex != 0) {
                int duplicate;
                int previousPair;
                for (;;) {
                    duplicate = 0;
                    previousPair = 0;
                    for (; previousPair < pairIndex; previousPair++) {
                        if (mPairNotes[pairIndex] == mPairNotes[previousPair]) {
                            duplicate = 1;
                            break;
                        }
                    }
                    if (duplicate == 0)
                        break;
                    mPairNotes[pairIndex] = (RND * pitchCount) >> 15;
                }
            }
        }
    }
    pattern = mPattern;
    if (pattern == SOUND_PATTERN_VOICES || pattern == SOUND_PATTERN_MIXED) {
        mBank = sSoundBankByLevel[(mLevel >> 2) & (SOUND_BANKS - 1)]; /* the voice bank changes every 4 levels */
    }
    pairCount = noteCount >> 1;
    for (pairIndex = 0; pairIndex < pairCount; pairIndex++) {
        mPairNotes[pairIndex] += sSoundPairNoteOffsets[mPattern];
    }
    for (noteIndex = 0; noteIndex < noteCount; noteIndex++) {
        layout = sSoundNoteLayoutByPattern[mPattern];
        mNotes[noteIndex].x = sSoundNotePositions[layout][noteIndex * 2] << 12;
        mNotes[noteIndex].y = sSoundNotePositions[layout][noteIndex * 2 + 1] << 12;
        mNotes[noteIndex].timer = 0;
        mNotes[noteIndex].state = NOTE_WAIT;
        mNotes[noteIndex].alive = 1;
        mNotes[noteIndex].shown = 1;
        mNotes[noteIndex].frame = 0;
        mNotes[noteIndex].checked = 0;
        do {
            pair = (RND * pairCount) >> 15;
        } while (mPairUses[pair] >= SOUND_MAX_PAIR_USES);
        mNotes[noteIndex].note = mPairNotes[pair];
        mPairUses[pair]++;
    }
}

void dScMgSound_c::Note_StateWait(int slot) {
    u8 player;
    int touchPressed;
    int dx;
    int dy;

    if (mState != ROUND_PLAY) {
        return;
    }
    if (mTouchCount >= SOUND_MAX_PAIR_USES) {
        return;
    }

    touchPressed = 0;
    player = gActivePlayerSlot;
    if (gTouchInfo[player].held != 0) {
        if (gTouchInfo[player].edge != 0) {
            touchPressed = 1;
        }
    }
    if (touchPressed == 0) {
        return;
    }

    dx = gTouchInfo[player].x - (mNotes[slot].x >> 12);
    dy = gTouchInfo[player].y - (mNotes[slot].y >> 12);

    if (dx > SOUND_TOUCH_RADIUS) {
        return;
    }
    if (dx < -SOUND_TOUCH_RADIUS) {
        return;
    }
    if (dy > SOUND_TOUCH_RADIUS) {
        return;
    }
    if (dy < -SOUND_TOUCH_RADIUS) {
        return;
    }

    mNotes[slot].state = NOTE_OPENING;
    mNotes[slot].timer = 0;
    mNotes[slot].frame = 0;
    mTouchCount++;
    Sound::PlayBank2_2D(NCS_SE_MGS_SSOPEN);
}

void dScMgSound_c::Note_StateOpening(int idx) {
    u8 note;
    u8 pattern;

    mNotes[idx].timer = mNotes[idx].timer + 1;
    if (mNotes[idx].timer < sSoundNoteOpeningTimes[mNotes[idx].frame])
        return;
    mNotes[idx].timer = 0;
    mNotes[idx].frame = mNotes[idx].frame + 1;
    if (mNotes[idx].frame <= SOUND_NOTE_LAST_FRAME)
        return;
    mNotes[idx].frame = SOUND_NOTE_LAST_FRAME;
    mNotes[idx].state = NOTE_OPEN;

    mQueue[mQueueLen] = mNotes[idx].note + 1;
    mQueue[mQueueLen] |= idx << 8;
    mQueueLen++;
    mQueueTimer = SOUND_INTRO_FRAMES;

    SpawnPops(idx);
    note = mNotes[idx].note;

    if (IsAltVariant()) {
        pattern = mPattern;
        if (pattern == SOUND_PATTERN_SFX_A || pattern == SOUND_PATTERN_SFX_B) {
            if (sSoundNotePlaybackKinds[note] == SOUND_PLAYBACK_SFX) {
                Sound_PlayBank2_2D(sSoundNoteSfx[note]);
            } else {
                PlayCharVoice2D(mBank, sSoundNoteSfx[note]);
            }
        } else if (pattern == SOUND_PATTERN_VOICES) {
            int bankIndex = note - SOUND_VOICE_NOTE_BASE;
            int soundGroup = 0;
            while (bankIndex >= SOUND_BANKS) {
                bankIndex -= SOUND_BANKS;
                soundGroup++;
            }
            PlayCharVoice2D(bankIndex, sSoundNoteSfx[SOUND_VOICE_NOTE_BASE + soundGroup * SOUND_BANKS]);
        } else {
            Sound::PlayBank2_2D(sSoundNoteSfx[note]);
        }
    } else {
        pattern = mPattern;
        if (pattern == SOUND_PATTERN_SFX_A || pattern == SOUND_PATTERN_SFX_B) {
            Sound_PlayBank2_2D(sSoundNoteSfx[note]);
        } else if (pattern == SOUND_PATTERN_VOICES) {
            PlayCharVoice2D(mBank, sSoundNoteSfx[note]);
        } else if (pattern == SOUND_PATTERN_MIXED) {
            if (sSoundNotePlaybackKinds[note] == SOUND_PLAYBACK_SFX) {
                Sound::PlayBank2_2D(sSoundNoteSfx[note]);
            } else {
                PlayCharVoice2D(mBank, sSoundNoteSfx[note]);
            }
        } else {
            Sound::PlayBank2_2D(sSoundNoteSfx[note]);
        }
    }

    if (mTouchCount == 1)
        mTable.PlayCheerLoop();
}

void dScMgSound_c::Note_StateOpen(int slot) {
    if (mTouchCount == 0) {
        mNotes[slot].state = NOTE_CLOSING;
    }
}

void dScMgSound_c::Note_StateClosing(int slot) {
    unsigned char frame;
    mNotes[slot].timer = (unsigned short)(mNotes[slot].timer + 1);
    frame = mNotes[slot].frame;
    if (mNotes[slot].timer < sSoundNoteClosingTimes[frame])
        return;
    mNotes[slot].timer = 0;
    mNotes[slot].frame = (unsigned char)(mNotes[slot].frame - 1);
    if (mNotes[slot].frame == 0)
        mNotes[slot].state = NOTE_WAIT;
}

/* Scrolls one note slot left by 0x10 per call and clears it once it has
   gone off screen. Its column comes from the per-mode tables
   sSoundScrollRowLengthAlt and sSoundScrollRowLength. */
void dScMgSound_c::Note_StateScroll(int slot) {
    int column;
    int previousOffset;
    int rowSize;

    mNotes[slot].x -= FX32_CONST(16);

    if (IsAltVariant() != 0) {
        rowSize = sSoundScrollRowLengthAlt[mPattern];
    } else {
        rowSize = sSoundScrollRowLength[mPattern];
    }

    if (mNotes[slot].checked == 0) {
        column = slot;
        if (slot >= rowSize) {
            do {
                column = column - rowSize;
            } while (column >= rowSize);
        }
        if (column == 0) {
            mNotes[slot].checked = 1;
            return;
        }
        for (previousOffset = 0; previousOffset < column; previousOffset++) {
            int previousSlot = slot - previousOffset - 1;
            if (mNotes[previousSlot].alive != 0) {
                if ((mNotes[slot].x - mNotes[previousSlot].x) >> 12 <= SOUND_FLY_CATCHUP_PX) {
                    mNotes[slot].checked = 1;
                    mNotes[previousSlot].state = NOTE_SCROLL;
                }
            }
        }
    }

    if (mNotes[slot].x >> 12 > -SOUND_TOUCH_RADIUS) /* off the left edge by a card width */
        return;

    mNotes[slot].alive = 0;
    mNotes[slot].shown = 0;
}

/* Start scrolling from the last surviving note in each row. Earlier
 * notes follow through Note_StateScroll once their neighbour reaches them. */
void dScMgSound_c::RevealUnmatched() {
    int rowSize;
    int row;
    int lastAliveSlot;
    int rowOffset;
    if (IsAltVariant()) {
        rowSize = sSoundRowLengthAlt[mPattern];
    } else {
        rowSize = sSoundRowLength[mPattern];
    }
    for (row = 0, rowOffset = 0; row < SOUND_NUM_ROWS; row++) {
        int column;
        lastAliveSlot = -1;
        for (column = 0; column < rowSize; column++) {
            int slot = column + rowOffset;
            if (mNotes[slot].alive != 0)
                lastAliveSlot = slot;
        }
        if (lastAliveSlot != -1) {
            mNotes[lastAliveSlot].state = NOTE_SCROLL;
        }
        rowOffset += rowSize;
    }
}

void dScMgSound_c::UpdateNotes() {
    int slot;
    for (slot = 0; slot < SOUND_MAX_NOTES; slot++) {
        if (mNotes[slot].alive != 0) {
            (this->*sSoundNoteStateTable[mNotes[slot].state].pmf)(slot);
        }
    }
}

/* Queue entries pack the note slot in the high byte and pitch + 1 in
 * the low byte. Compare pitches after the reveal delay. */
void dScMgSound_c::CheckPair() {
    if (mQueueLen < SOUND_MAX_PAIR_USES)
        return;
    if (mQueueTimer != 0) {
        mQueueTimer -= 1;
        if ((short)mQueueTimer <= 0)
            mQueueTimer = 0;
        return;
    }
    if ((mQueue[0] & 0xff) == (mQueue[1] & 0xff)) { /* compares the low bytes: note + 1 (the high byte is the card slot) */
        mNotes[mQueue[0] >> 8].alive = 0;
        mNotes[mQueue[1] >> 8].alive = 0;
        Sound_PlayBank2_2D(NCS_SE_SYS_CORRECT_CHIME);
        mTable.PlayMatch();
    } else {
        mNotes[mQueue[0] >> 8].state = NOTE_CLOSING;
        mNotes[mQueue[1] >> 8].state = NOTE_CLOSING;
        Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
        mTries--;
        Sound_PlayBank2_2D(NCS_SE_MGM_HERU_HEART);
        mTable.PlayMiss();
    }
    mQueue[1] = 0;
    mQueue[0] = mQueue[1];
    mQueueLen = 0;
    mTouchCount = 0;
}

void dScMgSound_c::CheckRoundOver() {
    if (mTries == 0) {
        mState = ROUND_RESULT;
        mResultTimer = SOUND_RESULT_FRAMES;
        return;
    }
    {
        int hasAliveNote = 0;
        int slot;
        for (slot = 0; slot < SOUND_MAX_NOTES; slot++) {
            if (mNotes[slot].alive != 0) {
                hasAliveNote++;
                break;
            }
        }
        if (hasAliveNote != 0)
            return;
        mResultTimer = SOUND_RESULT_FRAMES;
        mState = ROUND_RESULT;
    }
}

void dScMgSound_c::SpawnPops(int noteSlot) {
    int spawnIndex;
    int popSlot;
    const u8 *spriteEntry = sSoundPopSpawnKinds;

    for (spawnIndex = 0; spawnIndex < SOUND_POPS_PER_NOTE; spriteEntry++, spawnIndex++) {
        for (popSlot = 0; popSlot < POP_NUM; popSlot++) {
            if (mPops[popSlot].active == 0) {
                mPops[popSlot].active = 1;
                mPops[popSlot].x = mNotes[noteSlot].x;
                mPops[popSlot].y = mNotes[noteSlot].y - FX32_CONST(8);
                mPops[popSlot].startY = mPops[popSlot].y;
                mPops[popSlot].sprite = *spriteEntry;
                mPops[popSlot].kind = *spriteEntry;
                mPops[popSlot].timer = 0;
                if (mNotes[noteSlot].note == SOUND_STAGGER_NOTE) {
                    if (spawnIndex >= SOUND_POPS_PER_NOTE) {
                        mPops[popSlot].timer = 16; /* head start of this pop's timer, frames */
                    } else {
                        mPops[popSlot].timer = 8; /* head start of this pop timer, frames */
                    }
                }
                mPops[popSlot].scale = FX32_CONST(1.0);
                mPops[popSlot].velX = 0;
                mPops[popSlot].velY = 0;
                mPops[popSlot].state = 0;
                mPops[popSlot].phase = POP_START;
                break;
            }
        }
    }
}

void dScMgSound_c::UpdatePops() {
    int slot;
    for (slot = 0; slot < POP_NUM; slot++) {
        if (mPops[slot].active != 0) {
            (this->*sSoundPopUpdateTable[mPops[slot].state].pmf)(slot);
        }
    }
}

void dScMgSound_c::Pop00_Update(int slot) {
    unsigned char phase = mPops[slot].phase;
    (this->*sSoundPop00Table[phase])(slot);
}

void dScMgSound_c::Pop00_Start(int slot) {
    mPops[slot].visible = 1;
    mPops[slot].x += sSoundPop00XOffsets[mPops[slot].kind];
    mPops[slot].velY = 0;
    mPops[slot].velX = sSoundPop00VX[mPops[slot].kind];
    mPops[slot].dir = sSoundPop00Dirs[mPops[slot].kind];
    mPops[slot].phase = POP_FLY;
}

void dScMgSound_c::Pop00_Fly(int slot) {
    int dir;

    mPops[slot].x += mPops[slot].velX;

    dir = mPops[slot].dir;
    if (dir == 0) {
        mPops[slot].velX -= FX32_CONST(0.0625);
        if (mPops[slot].velX < -FX32_CONST(0.75)) {
            mPops[slot].velX = -FX32_CONST(0.75);
            mPops[slot].dir = 1;
        }
    } else if (dir != 0) {
        mPops[slot].velX += FX32_CONST(0.0625);
        if (mPops[slot].velX > FX32_CONST(0.75)) {
            mPops[slot].velX = FX32_CONST(0.75);
            mPops[slot].dir = 0;
        }
    }

    mPops[slot].y += mPops[slot].velY;
    mPops[slot].velY -= FX32_CONST(0.046875);

    if ((mPops[slot].startY - mPops[slot].y) >> 12 >= 0x40) { /* the pop is removed after rising this many pixels */
        mPops[slot].active = 0;
        mPops[slot].visible = 0;
    }
}

void dScMgSound_c::Pop00_Finish(int slot) {}

void dScMgSound_c::Pop01_Update(int slot) {
    unsigned char phase = mPops[slot].phase;
    (this->*sSoundPop01Table[phase].pmf)(slot);
}

void dScMgSound_c::Pop01_Start(int slot) {
    mPops[slot].visible = 1;
    mPops[slot].x += sSoundPop01XOffsets[mPops[slot].kind];
    mPops[slot].velY = -FX32_CONST(2.5);
    mPops[slot].velX = sSoundPop01VX[mPops[slot].kind];
    mPops[slot].timer = 0;
    mPops[slot].phase = POP_FLY;
}

void dScMgSound_c::Pop01_Fly(int slot) {
    mPops[slot].x += mPops[slot].velX;
    mPops[slot].y += mPops[slot].velY;
    mPops[slot].velY += FX32_CONST(0.125);
    if (mPops[slot].velY > 0) {
        mPops[slot].velY = 0;
        mPops[slot].phase = POP_FINISH;
    }
}

void dScMgSound_c::Pop01_Finish(int slot) {
    mPops[slot].x += mPops[slot].velX;
    mPops[slot].y += mPops[slot].velY;
    mPops[slot].velY += FX32_CONST(0.0625);
    if (((mPops[slot].startY - mPops[slot].y) >> 0xc) > 0x18) /* rise in pixels at which this pop changes phase */
        return;
    if (mPops[slot].velY > 0) {
        mPops[slot].active = 0;
        mPops[slot].visible = 0;
    }
}

void dScMgSound_c::Pop02_Update(int slot) {
    unsigned char phase = mPops[slot].phase;
    (this->*sSoundPop02Table[phase].pmf)(slot);
}

void dScMgSound_c::Pop02_Start(int slot) {
    mPops[slot].visible = 1;
    mPops[slot].x += sSoundPop02XOffsets[mPops[slot].kind];
    mPops[slot].velY = -FX32_CONST(2);
    mPops[slot].velX = sSoundPop02VX[mPops[slot].kind];
    mPops[slot].timer = 0;
    mPops[slot].phase = POP_FLY;
}

void dScMgSound_c::Pop02_Fly(int slot) {
    mPops[slot].x += mPops[slot].velX;
    mPops[slot].y += mPops[slot].velY;
    mPops[slot].velY += FX32_CONST(0.0625);
    if (mPops[slot].velY > 0) {
        mPops[slot].velY = 0;
        mPops[slot].phase = POP_FINISH;
    }
}

void dScMgSound_c::Pop02_Finish(int slot) {
    mPops[slot].x += mPops[slot].velX;
    mPops[slot].y += mPops[slot].velY;
    mPops[slot].velY += FX32_CONST(0.0625);
    if (((mPops[slot].startY - mPops[slot].y) >> 0xc) > 0x10) /* rise in pixels at which this pop changes phase */
        return;
    if (mPops[slot].velY > 0) {
        mPops[slot].active = 0;
        mPops[slot].visible = 0;
    }
}

void dScMgSound_c::Pop03_Update(int slot) {
    unsigned char phase = mPops[slot].phase;
    (this->*sSoundPop03Table[phase].pmf)(slot);
}

void dScMgSound_c::Pop03_Start(int slot) {
    mPops[slot].visible = 1;
    mPops[slot].x += sSoundPop03XOffsets[mPops[slot].kind];
    mPops[slot].velY = -FX32_CONST(4.5);
    mPops[slot].velX = sSoundPop03VX[mPops[slot].kind];
    mPops[slot].timer = 0;
    mPops[slot].phase = POP_FLY;
}

void dScMgSound_c::Pop03_Fly(int slot) {
    mPops[slot].x += mPops[slot].velX;
    mPops[slot].y += mPops[slot].velY;
    mPops[slot].velY += FX32_CONST(0.25);
    if (mPops[slot].velY > 0) {
        mPops[slot].velY = 0;
        mPops[slot].phase = POP_FINISH;
    }
}

void dScMgSound_c::Pop03_Finish(int slot) {
    mPops[slot].x += mPops[slot].velX;
    mPops[slot].y += mPops[slot].velY;
    mPops[slot].velY += FX32_CONST(0.125);
    if (((mPops[slot].startY - mPops[slot].y) >> 0xc) > 0x20) /* rise in pixels at which this pop changes phase */
        return;
    if (mPops[slot].velY > 0) {
        mPops[slot].active = 0;
        mPops[slot].visible = 0;
    }
}

void dScMgSound_c::Pop04_Update(int slot) {
    unsigned char phase = mPops[slot].phase;
    (this->*sSoundPop04Table[phase].pmf)(slot);
}

void dScMgSound_c::Pop04_Start(int slot) {
    mPops[slot].scale = FX32_CONST(3.0);
    mPops[slot].visible = 1;
    mPops[slot].velY = -FX32_CONST(1.0);
    mPops[slot].velX = sSoundPop04VX[mPops[slot].kind];
    mPops[slot].phase = POP_FLY;
}

void dScMgSound_c::Pop04_Fly(int slot) {
    mPops[slot].x += mPops[slot].velX;
    mPops[slot].y += mPops[slot].velY;
    if (mPops[slot].scale > FX32_CONST(0.5)) {
        mPops[slot].scale -= FX32_CONST(0.0625);
        if (mPops[slot].scale < FX32_CONST(0.5))
            mPops[slot].scale = FX32_CONST(0.5);
    }
    mPops[slot].velY -= FX32_CONST(0.0078125);
    {
        int risePixels = (mPops[slot].startY - mPops[slot].y) >> 12;
        if (risePixels >= 0x38) { /* the pop is removed after rising this many pixels */
            mPops[slot].active = 0;
            mPops[slot].visible = 0;
        }
    }
}

void dScMgSound_c::Pop04_Finish(int slot) {}

void dScMgSound_c::Pop05_Update(int slot) {
    unsigned char phase = mPops[slot].phase;
    (this->*sSoundPop05Table[phase].pmf)(slot);
}

void dScMgSound_c::Pop05_Start(int slot) {
    unsigned char kind;
    mPops[slot].visible = 1;
    kind = mPops[slot].kind;
    mPops[slot].x += sSoundPop05XOffsets[kind];
    mPops[slot].velY = -FX32_CONST(4);
    mPops[slot].phase = POP_FLY;
}

void dScMgSound_c::Pop05_Fly(int slot) {
    mPops[slot].y += mPops[slot].velY;
    mPops[slot].velY += FX32_CONST(0.25);
    if (mPops[slot].velY > 0) {
        mPops[slot].velY = 0;
        mPops[slot].phase = POP_FINISH;
    }
}

void dScMgSound_c::Pop05_Finish(int slot) {
    mPops[slot].y += mPops[slot].velY;
    mPops[slot].velY += FX32_CONST(0.0625);
    if (((mPops[slot].startY - mPops[slot].y) >> 12) <= 0x18) { /* rise in pixels at which this pop changes phase */
        mPops[slot].active = 0;
        mPops[slot].visible = 0;
    }
}

void dScMgSound_c::Pop06_Update(int slot) {
    unsigned char phase = mPops[slot].phase;
    (this->*sSoundPop06Table[phase].pmf)(slot);
}

/* Arms one pop: visible, no vertical speed, horizontal speed from its kind. */
void dScMgSound_c::Pop06_Start(int slot) {
    mPops[slot].visible = 1;
    mPops[slot].velY = 0;
    mPops[slot].velX = sSoundPop06VX[mPops[slot].kind];
    mPops[slot].phase = POP_FLY;
    mPops[slot].timer = 0;
}

void dScMgSound_c::Pop06_Fly(int slot) {
    int velocityX;
    mPops[slot].x += mPops[slot].velX;
    mPops[slot].y += mPops[slot].velY;
    velocityX = mPops[slot].velX;
    if (velocityX > FX32_CONST(0.0078125)) {
        mPops[slot].velX = velocityX - FX32_CONST(0.0078125);
    } else if (velocityX < -FX32_CONST(0.0078125)) {
        mPops[slot].velX = velocityX + FX32_CONST(0.0078125);
    }
    mPops[slot].velY -= FX32_CONST(0.015625);
    mPops[slot].timer += 1;
    if (mPops[slot].timer >= 40) { /* frames this pop phase lasts */
        mPops[slot].timer = 0;
        mPops[slot].phase = POP_FINISH;
        mPops[slot].dir = 0;
        mPops[slot].velX = FX32_CONST(0.75);
    }
}

void dScMgSound_c::Pop06_Finish(int slot) {
    int direction;
    mPops[slot].x += mPops[slot].velX;
    mPops[slot].y += mPops[slot].velY;
    mPops[slot].velY -= FX32_CONST(0.015625);
    direction = mPops[slot].dir;
    if (direction == 0) {
        mPops[slot].velX -= FX32_CONST(0.0625);
        if (mPops[slot].velX < -FX32_CONST(0.75)) {
            mPops[slot].velX = -FX32_CONST(0.75);
            mPops[slot].dir = 1;
        }
    } else if (direction != 0) {
        mPops[slot].velX += FX32_CONST(0.0625);
        if (mPops[slot].velX > FX32_CONST(0.75)) {
            mPops[slot].velX = FX32_CONST(0.75);
            mPops[slot].dir = 0;
        }
    }
    if ((mPops[slot].startY - mPops[slot].y) >> 12 >= 0x30) { /* the pop is removed after rising this many pixels */
        mPops[slot].active = 0;
        mPops[slot].visible = 0;
    }
}

void dScMgSound_c::Pop07_Update(int slot) {
    unsigned char phase = mPops[slot].phase;
    (this->*sSoundPop07Table[phase].pmf)(slot);
}

void dScMgSound_c::Pop07_Start(int slot) {
    unsigned short delay = mPops[slot].timer;
    if (delay != 0) {
        mPops[slot].timer = delay - 1;
        if ((short)mPops[slot].timer < 0)
            mPops[slot].timer = 0;
        return;
    }
    mPops[slot].visible = 1;
    mPops[slot].x += sSoundPop07XOffsets[mPops[slot].kind];
    mPops[slot].velY = -FX32_CONST(4);
    mPops[slot].phase = POP_FLY;
}

void dScMgSound_c::Pop07_Fly(int slot) {
    int velocityY = mPops[slot].velY;
    int positionY = mPops[slot].y;
    mPops[slot].y = positionY + velocityY;
    velocityY = mPops[slot].velY;
    mPops[slot].velY = velocityY + FX32_CONST(0.25);
    {
        int rise = mPops[slot].startY - mPops[slot].y;
        rise >>= 12;
        if (rise >= 0x20) { /* the pop is removed after rising this many pixels */
            mPops[slot].active = 0;
            mPops[slot].visible = 0;
        }
    }
}

void dScMgSound_c::Pop07_Finish(int slot) {}

void dScMgSound_c::Pop08_Update(int slot) {
    unsigned char phase = mPops[slot].phase;
    (this->*sSoundPop08Table[phase].pmf)(slot);
}

void dScMgSound_c::Pop08_Start(int slot) {
    unsigned char kind;
    mPops[slot].visible = 1;
    kind = mPops[slot].kind;
    mPops[slot].x += sSoundPop08XOffsets[kind];
    mPops[slot].velY = -FX32_CONST(4);
    mPops[slot].phase = POP_FLY;
}

void dScMgSound_c::Pop08_Fly(int slot) {
    mPops[slot].y += mPops[slot].velY;
    mPops[slot].velY += FX32_CONST(0.25);
    if (mPops[slot].velY > 0) {
        mPops[slot].velY = 0;
        mPops[slot].phase = POP_FINISH;
    }
}

void dScMgSound_c::Pop08_Finish(int slot) {
    mPops[slot].y += mPops[slot].velY;
    mPops[slot].velY -= FX32_CONST(0.0234375);
    if ((mPops[slot].startY - mPops[slot].y) >> 0xc >= 0x3c) { /* the pop is removed after rising this many pixels */
        mPops[slot].active = 0;
        mPops[slot].visible = 0;
    }
}

void dScMgSound_c::Pop09_Update(int slot) {
    unsigned char phase = mPops[slot].phase;
    (this->*sSoundPop09Table[phase])(slot);
}

void dScMgSound_c::Pop09_Start(int slot) {
    unsigned char kind;
    mPops[slot].visible = 1;
    kind = mPops[slot].kind;
    mPops[slot].x += sSoundPop09XOffsets[kind];
    mPops[slot].velY = -FX32_CONST(3.5);
    mPops[slot].velX = sSoundPop09VX[mPops[slot].kind];
    mPops[slot].timer = 0;
    mPops[slot].phase = POP_FLY;
}

void dScMgSound_c::Pop09_Fly(int slot) {
    mPops[slot].x += mPops[slot].velX;
    mPops[slot].y += mPops[slot].velY;
    mPops[slot].velY += FX32_CONST(0.125);
    if (mPops[slot].velY <= 0)
        return;
    mPops[slot].velY = 0;
    mPops[slot].phase = POP_FINISH;
    mPops[slot].timer = 0;
}

void dScMgSound_c::Pop09_Finish(int slot) {
    int scale = mPops[slot].scale;
    if (scale > FX32_CONST(0.5)) {
        mPops[slot].scale = scale - FX32_CONST(0.0234375);
        if (mPops[slot].scale < FX32_CONST(0.5))
            mPops[slot].scale = FX32_CONST(0.5);
    }
    mPops[slot].timer += 1;
    if (mPops[slot].timer >= 32) { /* frames this pop phase lasts */
        mPops[slot].active = 0;
        mPops[slot].visible = 0;
    }
}

void dScMgSound_c::Pop10_Update(int slot) {
    unsigned char phase = mPops[slot].phase;
    (this->*sSoundPop10Table[phase])(slot);
}

void dScMgSound_c::Pop10_Start(int slot) {
    unsigned char kind;
    mPops[slot].visible = 1;
    kind = mPops[slot].kind;
    mPops[slot].x += sSoundPop10XOffsets[kind];
    mPops[slot].velY = -FX32_CONST(3.125);
    mPops[slot].velX = sSoundPop10VX[mPops[slot].kind];
    mPops[slot].timer = 0;
    mPops[slot].phase = POP_FLY;
}

void dScMgSound_c::Pop10_Fly(int slot) {
    mPops[slot].x += mPops[slot].velX;
    mPops[slot].y += mPops[slot].velY;
    mPops[slot].velY += FX32_CONST(0.125);
    if (mPops[slot].velY <= 0)
        return;
    mPops[slot].velY = 0;
    mPops[slot].phase = POP_FINISH;
    mPops[slot].timer = 0;
}

void dScMgSound_c::Pop10_Finish(int slot) {
    int scale = mPops[slot].scale;
    if (scale > FX32_CONST(0.5)) {
        mPops[slot].scale = scale - FX32_CONST(0.02734375);
        if (mPops[slot].scale < FX32_CONST(0.5))
            mPops[slot].scale = FX32_CONST(0.5);
    }
    mPops[slot].timer += 1;
    if (mPops[slot].timer >= 32) { /* frames this pop phase lasts */
        mPops[slot].active = 0;
        mPops[slot].visible = 0;
    }
}

void dScMgSound_c::Pop11_Update(int slot) {
    unsigned char phase = mPops[slot].phase;
    (this->*(sSoundPop11Table[phase].pmf))(slot);
}

void dScMgSound_c::Pop11_Start(int slot) {
    mPops[slot].visible = 1;
    mPops[slot].x += sSoundPop11XOffsets[mPops[slot].kind];
    mPops[slot].velY = -FX32_CONST(2.5);
    mPops[slot].velX = sSoundPop11VX[mPops[slot].kind];
    mPops[slot].timer = 0;
    mPops[slot].phase = POP_FLY;
}

void dScMgSound_c::Pop11_Fly(int slot) {
    mPops[slot].x += mPops[slot].velX;
    mPops[slot].y += mPops[slot].velY;
    mPops[slot].velY += FX32_CONST(0.125);
    if (mPops[slot].velY <= 0)
        return;
    mPops[slot].velY = 0;
    mPops[slot].phase = POP_FINISH;
    mPops[slot].timer = 0;
}

void dScMgSound_c::Pop11_Finish(int slot) {
    int scale = mPops[slot].scale;
    if (scale > FX32_CONST(0.65625)) {
        mPops[slot].scale = scale - FX32_CONST(0.0234375);
        if (mPops[slot].scale < FX32_CONST(0.65625))
            mPops[slot].scale = FX32_CONST(0.65625);
    }
    mPops[slot].timer += 1;
    if (mPops[slot].timer >= 24) { /* frames this pop phase lasts */
        mPops[slot].active = 0;
        mPops[slot].visible = 0;
    }
}

void dScMgSound_c::Pop12_Update(int slot) {
    unsigned char phase = mPops[slot].phase;
    (this->*(sSoundPop12Table[phase].pmf))(slot);
}

void dScMgSound_c::Pop12_Start(int slot) {
    unsigned char kind;
    mPops[slot].visible = 1;
    kind = mPops[slot].kind;
    mPops[slot].x += sSoundPop12XOffsets[kind];
    mPops[slot].velY = -FX32_CONST(2.25);
    mPops[slot].velX = sSoundPop12VX[mPops[slot].kind];
    mPops[slot].timer = 0;
    mPops[slot].phase = POP_FLY;
}

void dScMgSound_c::Pop12_Fly(int slot) {
    mPops[slot].x += mPops[slot].velX;
    mPops[slot].y += mPops[slot].velY;
    mPops[slot].velY += FX32_CONST(0.125);
    if (mPops[slot].velY <= 0)
        return;
    mPops[slot].velY = 0;
    mPops[slot].phase = POP_FINISH;
    mPops[slot].timer = 0;
}

void dScMgSound_c::Pop12_Finish(int slot) {
    int scale = mPops[slot].scale;
    if (scale > FX32_CONST(0.84375)) {
        mPops[slot].scale = scale - FX32_CONST(0.0234375);
        if (mPops[slot].scale < FX32_CONST(0.84375))
            mPops[slot].scale = FX32_CONST(0.84375);
    }
    mPops[slot].timer += 1;
    if (mPops[slot].timer >= 24) { /* frames this pop phase lasts */
        mPops[slot].active = 0;
        mPops[slot].visible = 0;
    }
}

extern "C" void Mg_RenderSpriteBothPalMtx(OamAttr *a0, int a1, int a2, int a3, Matrix2x2 *a4);

void dScMgSound_c::DrawPops() {
    int slot;
    /* sin 0 and cos 0, read from the table by hand: FX_SinIdx(0) and
       FX_CosIdx(0) compile to a different body. */
    int sinAngle = FX_SinCosTable_[0];
    long long cosAngle = FX_SinCosTable_[1];

    for (slot = 0; slot < POP_NUM; slot++) {
        if (mPops[slot].visible) {
            Matrix2x2 matrix;
            long long scale = mPops[slot].scale;
            int x = mPops[slot].x;
            int y = mPops[slot].y;
            int scaledCos = (int)((cosAngle * scale + FX32_CONST(0.5)) >> 12);
            int scaledSin = FX_MUL(sinAngle, (int)scale);
            matrix.m00 = scaledCos;
            matrix.m11 = scaledCos;
            matrix.m01 = scaledSin;
            matrix.m10 = -scaledSin;
            Mg_RenderSpriteBothPalMtx(sSoundPopsSprites[mPops[slot].sprite], (x >> 12) - SOUND_POP_ORIGIN_X,
                                      (y >> 12) - SOUND_POP_ORIGIN_Y, -1, &matrix);
        }
        sinAngle = FX_SinCosTable_[0];
    }
}

OamAttr sSoundNotesSprite5[2] = {
    {0x4000, 0xc1e8, 0x3017, 0x0000},
    {0x00e0, 0x8000, 0x4012, 0xffff},
};
OamAttr sSoundNotesSprite4[2] = {
    {0x4000, 0xc1e0, 0x3016, 0x0000},
    {0x40e0, 0xc1e0, 0x4097, 0xffff},
};
OamAttr sSoundNotesSprite6[2] = {
    {0x4000, 0xc1e8, 0x3017, 0x0000},
    {0x40e0, 0xc1e8, 0x408f, 0xffff},
};
OamAttr sSoundNotesSprite2[3] = {
    {0x4000, 0xc1e0, 0x3016, 0x0000},
    {0x00e0, 0x81e8, 0x4081, 0x0000},
    {0x80e0, 0x8008, 0x4085, 0xffff},
};
OamAttr sSoundNotesSprite3[3] = {
    {0x4000, 0xc1e0, 0x3016, 0x0000},
    {0x00e0, 0x81e8, 0x4101, 0x0000},
    {0x80e0, 0x8008, 0x4105, 0xffff},
};
OamAttr sSoundNotesSprite1[3] = {
    {0x40f0, 0x81e0, 0x4040, 0x0000},
    {0x40f0, 0x8000, 0x4044, 0x0000},
    {0x4000, 0xc1e0, 0x3016, 0xffff},
};
OamAttr sSoundNotesSprite0[3] = {
    {0x40f0, 0x81e0, 0x4000, 0x0000},
    {0x40f0, 0x8000, 0x4004, 0x0000},
    {0x4000, 0xc1e0, 0x3016, 0xffff},
};
OamAttr *sSoundNotesSprites[7] = {sSoundNotesSprite0, sSoundNotesSprite1, sSoundNotesSprite2,
                                  sSoundNotesSprite3, sSoundNotesSprite4, sSoundNotesSprite5,
                                  sSoundNotesSprite6};
void dScMgSound_c::DrawNotes() {
    int slot;
    for (slot = 0; slot < SOUND_MAX_NOTES; slot++) {
        if (mNotes[slot].shown != 0 && mNotes[slot].alive != 0) {
            int screenX = mNotes[slot].x >> 12;
            int screenY = mNotes[slot].y >> 12;
            int priority = 0;
            if (mState != ROUND_PLAY)
                priority = 1;
            Hud_RenderSprite(sSoundNotesSprites[mNotes[slot].frame], screenX, screenY, -1,
                             priority);
        }
    }
}

void dScMgSound_c::DrawTries() {
    Mg_DrawStockCounter(mTries, 1);
}

void dScMgSound_c::StartWinSpriteA() {
    mSpriteA.active = 1;
    mSpriteA.timer = 0;
    mSpriteA.frame = 0;
}

void dScMgSound_c::UpdateWinSpriteA() {
    if (mSpriteA.active == 0)
        return;
    if (mSpriteA.frame >= SOUND_WIN_A_FRAMES)
        return;
    mSpriteA.timer++;
    if (mSpriteA.timer < sSoundWinSpriteATimes[mSpriteA.frame])
        return;
    mSpriteA.timer = 0;
    mSpriteA.frame++;
}

void dScMgSound_c::DrawWinSpriteA() {
    if (mSpriteA.visible == 0)
        return;
    Hud_RenderSprite(sSoundWinSpriteASprites[mSpriteA.frame], mSpriteA.x >> 0xc, mSpriteA.y >> 0xc,
                     -1, -1);
}

void dScMgSound_c::StartWinSpriteB() {
    mSpriteB.active = 1;
    mSpriteB.timer = 0;
    mSpriteB.frame = 0;
}

void dScMgSound_c::UpdateWinSpriteB() {
    if (mSpriteB.active == 0)
        return;
    if (mSpriteB.frame >= SOUND_WIN_B_FRAMES)
        return;
    mSpriteB.timer += 1;
    if (mSpriteB.timer < sSoundWinSpriteBTimes[mSpriteB.frame])
        return;
    mSpriteB.timer = 0;
    mSpriteB.frame += 1;
}

void dScMgSound_c::DrawWinSpriteB() {
    if (mSpriteB.visible == 0)
        return;
    Hud_RenderSprite(sSoundWinSpriteBSprites[mSpriteB.frame], mSpriteB.x >> 0xc, mSpriteB.y >> 0xc,
                     -1, -1);
}
/* Both destructor variants come from the inline body in dScMgSound_c.h.
   Declared first in the class, so D1 is emitted before D0. */
