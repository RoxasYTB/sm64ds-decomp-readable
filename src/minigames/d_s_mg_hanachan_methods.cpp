//cpp
/* Which Wiggler? Up to fifteen wigglers, one of them with the star.
 * Touch it before mTimeLeft runs out.
 *
 * The destructor pair and the ten functions from Wiggler's destructor to
 * Wiggler::DrawTarget came from one-function files. Their bodies are kept
 * as they matched there. The two popup arrays are declared once; where a
 * function spelled a record differently, its tag is renamed per function
 * and the access casts. The wiggler array's element destructor
 * (formerly Wiggler_Destroy) is Wiggler's own inline destructor.
 *
 * leftovers:
 * - the popup at sHanaStarPopup is declared as the file-local
 *   HanaStarPopup record, and StarPopup_Update reaches its timer byte
 *   through a separate symbol, sHanaStarPopups.
 * - Wiggler::DrawTarget repeats Wiggler::DrawField's segment
 *   walk with Vector2 points, whose declared destructor is part of
 *   the match.
 * - Wiggler::GetFlag reads the four 2-bit colours in color (+0x74) through
 *   the B72 bitfield view.
 * - Wiggler::DrawField: OAM::Render(int, OamAttr*, int, int, int,
 *   int, int, int) does not typecheck (the sprite table is void*).
 */

/* .text in source order (ROM-ascending; do not reorder) and per-function
   pragmas bind: one O3, on Wiggler::Update. Without it the 49-function version matched 44/49
   and failed the order check. */
/* Runtime asset handles resolved through the overlay 0 file table. */
#define HANA_NUM_POPUPS        16
#define HANA_NUM_SEGMENTS      5 /* a wiggler has five body segments */
#define HANA_MAX_LEVEL         9998
#define HANA_FRAMES_PER_SECOND 60
#define HANA_ROUND_SECONDS     20 /* mTimeLeft at the start of a round */
#define HANA_MISS_PENALTY_SECONDS 10 /* taken off mTimeLeft by a wrong touch */
#define HANA_COUNT_SOUND_1_ABOVE  2  /* above this the tick is COUNT_TIMER_1, else COUNT_TIMER_0 */
#define HANA_PLAY_FRAMES       1200
#define HANA_INTRO_FRAMES      60
#define HANA_RESULT_FRAMES_HIT  180
#define HANA_RESULT_FRAMES_MISS 228
#define HANA_RESULT_HIT_TOUCH_AT 90  /* mPhaseTimer value at which the hit wiggler reacts */
#define HANA_RESULT_MISS_STOP_AT 138 /* ... and at which the target stops after a miss */
#define HANA_SCRIPTED_LEVELS    10   /* levels below this use sHanaRoundPatterns */
#define HANA_ALL_MOVES_WIGGLERS 15
#define HANA_MIN_RANDOM_WIGGLERS 3
#define HANA_RANDOM_WIGGLER_SPAN 3
#define HANA_RAND_MASK          0x7fffffff /* RandomIntInternal result without the sign bit */

/* Popups. */
#define STAR_POPUP_GRAVITY   0x100
#define HANA_POPUP_FRAMES    0x18
#define HANA_POPUP_MIN_X     20
#define HANA_POPUP_MAX_X     240

/* Wiggler keep-in-screen box (fx32 coordinates) and the edge bits it reports. */
#define WIGGLER_MIN            24
#define WIGGLER_MAX_X          232
#define WIGGLER_MAX_Y          168
#define WIGGLER_EDGE_RIGHT     1
#define WIGGLER_EDGE_LEFT      2
#define WIGGLER_EDGE_TOP       4
#define WIGGLER_EDGE_BOTTOM    8
#define WIGGLER_EDGE_MASK      0xff
#define WIGGLER_TURN_JITTER    0x1e
#define WIGGLER_TURN_FRAMES    0x3c /* base number of frames before a wiggler picks a new heading */

/* Screen layout, px. */
#define HANA_SCREEN_W          0x100
#define HANA_SCREEN_H          0xc0
#define HANA_TALLY_X           0xe0
#define HANA_TALLY_Y           0x14
#define HANA_CAPTION_X         128
#define HANA_CAPTION_Y         16
#define HANA_TIMER_X           0x80
#define HANA_TIMER_Y           0x28
#define HANA_BANNER_X          0x80
#define HANA_BANNER_Y          0x50
#define HANA_TOP_SCREEN_Y_OFFSET 0x20
#define HANA_OBJ_PLTT_BYTES    0xc0
#define HANA_BG_PLTT_OFFSET    0x60
#define HANA_BG_PLTT_BYTES     0x1a0
#define HANA_SCREEN_BYTES      0x800 /* one 32x32 BG screen */
#define HANA_BGPART_KEEP_MASK  0xc1fffcff /* bits of the background part's word that are kept */
#define HANA_BGPART_SET        0x100      /* bit set on each background part's word */

enum dScMgHanachan_c_AssetId {
    ASSET_D_2D_MG_BG_HANA_SAGASE1_NCG_BIN = 0x003b,
    ASSET_D_2D_MG_BG_HANA_SAGASE1_NCL_BIN = 0x003c,
    ASSET_D_2D_MG_BG_HANA_SAGASE1_NSC_BIN = 0x003d,
    ASSET_D_2D_MG_BG_HANA_SAGASE2_NCG_BIN = 0x003e,
    ASSET_D_2D_MG_BG_HANA_SAGASE2_NCL_BIN = 0x003f,
    ASSET_D_2D_MG_BG_HANA_SAGASE2_NSC_BIN = 0x0040,
    ASSET_D_2D_MG_HANA_SAGASE_NCG_BIN = 0x00cb,
    ASSET_D_2D_MG_HANA_SAGASE_NCL_BIN = 0x00cc
};

/* Popups: sprite indices in the language's text table and in sMgDigitSprites, and timings. */
#define HANA_POPUP_STAR_TEXT_SPRITE  13 /* index in the language's text sprite table */
#define HANA_POPUP_STAR_DIGIT_SPRITE 25 /* index in sMgDigitSprites */
#define HANA_POPUP_STAR_HALF_GAP     8  /* px between the star popup's two sprites, each side of its x */
#define HANA_POPUP_HOLD_FRAMES       64 /* frames a popup stays after its rise */
#define HANA_POPUP_TICK_FRAMES       8  /* frames between two steps of mTimeLeft */
#define HANA_POPUP_TIME_TARGET       0x32 /* value the scene's mTimeLeft is stepped toward, one per tick */
#define HANA_STAR_POPUP_NUM_TICKS    5
#define HANA_STAR_POPUP_RISE_SPEED   FX32_CONST(0.5) /* initial upward speed of the star popup */
#define HANA_POPUP_TEXT_SPRITE       14 /* index in the language's text sprite table */
#define HANA_POPUP_DIGIT_SPRITE_A    41 /* indices in sMgDigitSprites of the two sprites right of the text */
#define HANA_POPUP_DIGIT_SPRITE_B    40
#define HANA_POPUP_SPRITE_SPACING    16 /* px between the three sprites of a popup */

/* Wiggler body: each segment is swayed 33.75 degrees later than the one before it, with
   an amplitude 0.125 smaller. */
#define WIGGLER_SWAY_PHASE_STEP    DEG(33.75)
#define WIGGLER_SWAY_AMP_START     FX32_CONST(1.5)
#define WIGGLER_SWAY_AMP_STEP      FX32_CONST(0.125)
#define WIGGLER_TARGET_PULSE_BASE  FX32_CONST(0.75)
#define WIGGLER_FIRST_GAP          FX32_CONST(2.0) /* extra spacing of the head's segment on the target screen */
#define WIGGLER_CROWD_MIN          6          /* from this many field wigglers the sprite angle is snapped */
#define WIGGLER_CROWD_ROT_MASK     0xfc00     /* ... to 64 steps */
#define WIGGLER_STAR_ROT_MASK      0xf800     /* angle of the hint sprite, 32 steps */
#define WIGGLER_BLOOM_START        0x3000     /* flower value when the star blooms; >> 12 picks the target sprite */
#define WIGGLER_BLOOM_DECAY        0x200      /* flower drop per frame */
#define WIGGLER_HOLD_START         0x31       /* hold value after a wrong touch / on retarget (+ speed / 4) */
#define WIGGLER_HOLD_NOTICE        0x30       /* hold value at which the wiggler turns alarmed (and growls) */
#define WIGGLER_HINT_FIRST_HOLD    0x1a       /* hint sprite drawn while hold is in (this, WIGGLER_HOLD_NOTICE) */
#define WIGGLER_HINT_RISE_HOLD     0x26       /* below this hold the hint rises */
#define WIGGLER_HINT_RISE_SPEED    0x600
#define WIGGLER_RETARGET_FRAMES    96         /* frames of a StateMoveA after a touch */
#define WIGGLER_BLINK_BIT          0x10       /* bit of the timer that blinks the face */
#define WIGGLER_BLINK_AFTER        0x38       /* timer below this: always blinking */
#define WIGGLER_RUN_FLASH          0x78       /* frames the wiggler flashes while running off */
#define WIGGLER_HOLD_FLASH         0x21       /* ... and after a hold */
#define WIGGLER_FLASH_FAST         0x20       /* flash above this: frame 1; above 0x10: frame 5; else 4 */
#define WIGGLER_FLASH_SLOW         0x10
#define WIGGLER_HOLD_FRAME_NEAR    0x10       /* hold below this: frame 5, below 0x20: frame 4 */
#define WIGGLER_HOLD_FRAME_FAR     0x20
#define WIGGLER_BOB_RATE_RUN       0x900      /* bob angle step per frame while running */
#define WIGGLER_BOB_RATE_CRUISE    0x600      /* ... and while cruising */
#define WIGGLER_VOICE_VOLUME_BUSY  0x1f4
#define WIGGLER_VOICE_TRACKS       2
#define WIGGLER_SLOW_SPEED_SHIFT   2          /* below cruise speed the speed step is divided by 4 */
#define WIGGLER_MAX_RETRIES        3
#define WIGGLER_RETARGET_FRAMES_BASE 0x60
#define WIGGLER_RETARGET_FRAMES_RAND 0x20
#define WIGGLER_COLOR_SPRITE_BASE  7          /* sWigglerSprites index of the first body colour */
#define WIGGLER_ASYM_TARGET        0x9800     /* stretch the segments approach after a pop */
#define WIGGLER_ASYM_RATE          0x400
#define WIGGLER_POP_SCALE_STEP     0x140
#define WIGGLER_POP_SEGMENT_DELAY  3          /* frames between two segments popping */
#define WIGGLER_FACE_IDLE    0 /* wiggler head sprite indices (sWigglerSprites) */
#define WIGGLER_FACE_BLINK   1
#define WIGGLER_FACE_CRUISE  2
#define WIGGLER_FACE_NOTICE  3
#define WIGGLER_FACE_RUSH    4
#define WIGGLER_FACE_TOUCHED 5
#define WIGGLER_FACE_HURT    6

#define HANA_LAST_SEGMENT          (HANA_NUM_SEGMENTS - 1)
#define WIGGLER_PATTERN_PATH_C     0 /* sHanaRoundPattern values: how the field wigglers enter */
#define WIGGLER_PATTERN_PATH_B     1
#define WIGGLER_PATTERN_BOUNCE     2
#define WIGGLER_PATTERN_PATH_A     3
#define WIGGLER_COLOR_ID_MASK      0xff       /* Hana_PickUnused mask for a wiggler's colour word */
#define WIGGLER_COLOR_SHARED_MASK  0xf        /* low nibble the star wigglers share (sHanaPickedLow) */
#define WIGGLER_COLOR_OWN_MASK     0xf0       /* high nibble that stays the wiggler's own */
#define WIGGLER_HEAD_TURN_DIV      8
#define WIGGLER_FOLLOW_TURN_DIV    2
#define WIGGLER_FIRST_FOLLOWER     2          /* segments 0 and 1 are placed first; the rest follow */
#define WIGGLER_SEGMENT_SPACING    FX32_CONST(2.0)
#define WIGGLER_SEGMENT_LENGTH_BASE 16        /* px; a segment's length is 2 px per index more */
#define WIGGLER_TAIL_SPACING       FX32_CONST(8.0)
#define WIGGLER_PATH_A_GROUP       3          /* path A lines the wigglers up in groups of three */
#define WIGGLER_PATH_B_TOP_Y       0x28       /* px, row of the first wiggler */
#define WIGGLER_PATH_B_BOTTOM_Y    0x98       /* px, row of the last wiggler */
#define WIGGLER_PATH_C_TOP_Y       0x40       /* px, same for path C */
#define WIGGLER_PATH_SPREAD_FROM   2
#define WIGGLER_FILE_SPACING       FX32_CONST(32.0) /* gap between neighbouring segments when a path starts */
#define WIGGLER_BOUNCE_FIRST_TURN  30         /* frames before the first heading change of a bounce */
#define WIGGLER_BOB_RATE_SLOW      0x200
#define WIGGLER_BOB_PHASE_MASK     0xfff0
#define HANA_STARS_SCRIPTED 2 /* star wigglers chosen among the field wigglers in the scripted levels */
#define HANA_STARS_RANDOM   3 /* ... and in the random levels */
#define HANA_SUB_BG3_PRIORITY 2
#define WIGGLER_STRETCH_START      FX32_CONST(16.0)
#define HANA_TIMER_SCALE           FX32_CONST(0.5)

#pragma defer_codegen off

#include "types.h"
#include "Vector2.h"
#include "OAM.h"
#include "OamAttr.h"
#include "nitro/hw/registers.h"
#include "dScMgHanachan_c.h"
#include "decl_common.h"
#include "PlayerInput.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "SpawnInfo.h"
#include "Sound.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "LevelRng.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/gx_load.h"
#include "nitro/fx/fx_cp.h"
#include "sound_data.h"
#include "mg_banner_ids.h"
#include "mg_limits.h"

/* One bit of the actor RNG decides whether a field Wiggler enters heading left or right. */
#define WIGGLER_RANDOM_HEADING_BIT 0x08000000

int sHanaStartCredits = 10;
int sHanaFieldWigglerCount = 3;

void *dScMgHanachan_c_classInit();
extern "C" BaseSpawnInfo<void> g_profile_MG_HANACHAN = {dScMgHanachan_c_classInit, 0x182, 0x182};

/* Kept (#821 r72): DrawField's vb0 and s3.vc0 as Vector2 give 0x3d8 against
   the ROM's 0x3e0; this plain pair keeps the frame. Re-measured 2026-11-19:
   vb0 as Vector2 still differs by 22 words, while the grouped points in `s`
   are Vector2 with identical bytes. */
typedef struct {
    int x, y;
} Vec2;

struct B72 {
    unsigned short f0 : 2;
    unsigned short f1 : 2;
    unsigned short f2 : 2;
    unsigned short f3 : 2;
};

/* The shared record types the three native member-function pointers before
   the segment coordinates. ang[1] is the movement heading; decoy is cleared
   when this wiggler becomes the target and set after the result. */
typedef dScMgHanachan_c::Wiggler Wiggler;

/* Nothing uses this shim: InitResources reaches slot 18 as StartRound and
   0xa8/0xac as dScMgBase_c's mCredits/mCreditsShown (the names its two
   fields carry here), which is the same
   dispatch and the same bytes.  The DECLARATION still has to stay.  mwccarm
   numbers the TU's compiler-local symbols in declaration order, and the 35
   native pointer-to-member constants this file emits land on the @NNNN names
   that dScMgHanachan_c.json's defined_symbol_renames rows are keyed to.
   Dropping the struct shifts every one of them down by one, which silently
   renames the wrong constants. Recovering that is matching work, not a
   rewrite, so the type stays until those rows are re-derived. */
struct SelfV {
    virtual void v00();
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual void v06();
    virtual void v07();
    virtual void v08();
    virtual void v09();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18(int a);
    char pad[0xa4];
    int mCredits;
    int mCreditsShown;
};

/* ROM symbols this TU calls or reads. decl_common.h's declarations are not
   repeated. The C++ helpers must stay outside the extern "C" block so that
   they mangle. */
namespace Sound {
u32 PlayBank2_2D(u32 id);
}
namespace cstd {
s16 atan2(s32, s32);
}

extern "C" {
/* This TU's own functions. */

extern OamAttr *sWigglerSprites[];
OamAttr sHanaWigglerTargetSprite0[1] = {{0x00f0, 0x81f0, 0x3104, 0xffff}};
OamAttr sHanaWigglerTargetSprite1[1] = {{0x00f8, 0x41f8, 0x305e, 0xffff}};
OamAttr sHanaWigglerTargetSprite2[1] = {{0x00f8, 0x41f8, 0x301e, 0xffff}};
OamAttr *sHanaWigglerTargetSprites[] = {sHanaWigglerTargetSprite0, sHanaWigglerTargetSprite1,
                                        sHanaWigglerTargetSprite2};
OamAttr sHanaWigglerFieldSprite0[1] = {{0x40f8, 0x81f0, 0x314a, 0xffff}};
OamAttr sHanaWigglerFieldSprite1[1] = {{0x40f8, 0x81f0, 0x310a, 0xffff}};
OamAttr *sHanaWigglerFieldSprites[] = {sHanaWigglerFieldSprite0, sHanaWigglerFieldSprite1};

/* The per-language text sprites, in GetGameLanguage order. */
extern OamAttr *sMgTextSpritesEnglish[];
extern OamAttr *sMgTextSpritesSpanish[];
extern OamAttr *sMgTextSpritesFrench[];
extern OamAttr *sMgTextSpritesGerman[];
extern OamAttr *sMgTextSpritesItalian[];
OamAttr **sHanaTextSpritesByLanguage[5] = {
    sMgTextSpritesEnglish, sMgTextSpritesSpanish, sMgTextSpritesFrench,
    sMgTextSpritesGerman,  sMgTextSpritesItalian,
};

extern short sHanaPickedCount;
extern unsigned short sHanaPickedIds[];
extern unsigned short sHanaUsedIds[];
extern void Mg_CommitRecords(void);
extern int GetGameLanguage(void);
extern void DrawOamSprite(OamAttr *attr, int x, int y, Matrix2x2 *mtx);
extern void Mg_DrawNumberRotated(int a, int b, int c, int d, int e, int f, u16 g);
extern const s16 sHanaRoundPatterns[10] = {0, 0, 0, 1, 1, 2, 2, 2, 3, 3};
extern const int sHanaFieldWigglerCounts[10] = {3, 4, 5, 4, 6, 3, 4, 5, 15, 15};
extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;

/* sHanaPickedLow is only read where it is unsigned and only written as a
   halfword, so the unsigned spelling costs the writer nothing. */
extern unsigned short sHanaPickedLow;
/* sHanaRoundPattern: Phase_SetupRound spelled it volatile and only ever
   stores to it (never re-reads), so the plain spelling emits the same strh. */
extern s16 sHanaRoundPattern;
/* LoadFile returns the buffer; one file typed it int and casts at each use. */
extern void *LoadFile(int handle);
extern void DecompressLZ16(void *src, void *dst);
extern void FreeGfxSlotsById(int x);
}
extern int Hana_PickUnused(int n, int mask);
extern void Hana_ChooseStarWiggler(int count);
extern int Hana_PickMoveKind(void);
extern void Hana_LoadBackground(void);
extern int Sound_KeepLoopingWithTrackParams(int a, int b, int c, int d, int e, int f, int g, short h);
extern void StarPopup_Start(int x, int y);
extern void HanaPopup_Spawn(int x, int y);

/* One of the sixteen popups at sHanaPopups, 0x14 bytes each. */
struct HanaPopup {
    int x;                 /* +0x00 */
    int y;                 /* +0x04 */
    int velY;              /* +0x08 */
    unsigned short timer;  /* +0x0c */
    unsigned char active;  /* +0x0e */
    unsigned char visible; /* +0x0f */
    unsigned char phase;   /* +0x10 */
    unsigned char pad[3];
};

extern "C" {
extern struct HanaPopup sHanaPopups[];
extern OamAttr *sMgDigitSprites[];
}

/* Empty: the compiler destroys the fifteen 0x98-byte wigglers at 0x4678
   through __cxa_vec_cleanup with Wiggler's destructor, as dScMgBase_c's own
   destructor does for its array. The vptr store, the base destructor call
   and D0's delete are the compiler's too. */
dScMgHanachan_c::~dScMgHanachan_c() {}

/* Wiggler's empty inline destructor (dScMgHanachan_c.h), emitted here after
   the class destructor that first uses it: the compiler tears the five
   Vector2 segment points at +0x18 down through __cxa_vec_cleanup. */

/* The single popup at sHanaStarPopup, as StarPopup_Start, StarPopup_Update,
   StarPopup_Draw and StarPopup_Clear use it. Its byte fields differ from the
   sixteen popups' HanaPopup layout. */
struct HanaStarPopup {
    int x;      /* 0x00 fx32; clamped to 0x10000..0xf4000 at start */
    int y;      /* 0x04 fx32; kept at or above 0x8000 */
    int vy;     /* 0x08 added to y in phase 0, -0x800 at start, minus 0x100 a frame */
    u8 timer;   /* 0x0c 0x18 at start, 0x40 for the hold; counts to 8 in phase 2 */
    u8 active;  /* 0x0d Update skips the popup while clear */
    u8 phase;   /* 0x0e 0 move, 1 hold and score, 2 count down */
    u8 ticks;   /* 0x0f 5 at start; one per eight frames in phase 2 */
    u8 visible; /* 0x10 Draw draws only while this is 1 */
    u8 pad[3];
};
typedef char HanaStarPopup_size_must_be_0x14[sizeof(HanaStarPopup) == 0x14 ? 1 : -1];
extern "C" HanaStarPopup sHanaStarPopup[];

/* Draws the single popup while its visible flag is 1: a sprite from the
   language's table 8 pixels left of it and one from sMgDigitSprites
   8 pixels right. */
void StarPopup_Draw(void) {
    int x;
    int y;
    s32 r;
    HanaStarPopup *popup = sHanaStarPopup;
    if (popup->visible != 1) {
        return;
    }
    x = popup->x >> 12;
    y = popup->y >> 12;
    r = GetGameLanguage();
    Mg_RenderSubSpriteMtx(sHanaTextSpritesByLanguage[r][HANA_POPUP_STAR_TEXT_SPRITE], x - HANA_POPUP_STAR_HALF_GAP, y, 0);
    Mg_RenderSubSpriteMtx(sMgDigitSprites[HANA_POPUP_STAR_DIGIT_SPRITE], x + HANA_POPUP_STAR_HALF_GAP, y, 0);
}

/* Steps the single popup through three phases. Phase 0 moves it by its
   velocity until its timer runs out, phase 1 holds for 0x40 frames and then
   adds one to the scene's mHudScore (capped at 9999, raising
   mBestHudScore to match), and phase 2 counts ticks down every eighth
   frame, stepping the int behind timeLeft (the scene's mTimeLeft) toward
   0x32 each time. The compound assignments view the record through (int)f;
   the plain spelling reuses the field address and changes the object. */
typedef struct {
    u8 t;
    u8 pad[0x13];
} Timer20;
extern "C" Timer20 sHanaStarPopups[];

void StarPopup_Update(int *timeLeft) {
    int i;
    HanaStarPopup *f = sHanaStarPopup;
    for (i = 0; i < 1; i++, f++) {
        u8 ph;
        if (f->active != 1)
            continue;
        if (f->y < FX32_CONST(8))
            f->y = FX32_CONST(8);
        ph = f->phase;
        if (ph == 0) {
            f->y += f->vy;
            f->vy -= STAR_POPUP_GRAVITY;
            if (f->timer != 0) {
                int v;
                sHanaStarPopups[i].t--;
                v = sHanaStarPopups[i].t;
                if (v < 0)
                    sHanaStarPopups[i].t = 0;
                return;
            }
            f->timer = HANA_POPUP_HOLD_FRAMES;
            f->phase += 1;
        } else if (ph == 1) {
            if (f->timer != 0) {
                int v;
                sHanaStarPopups[i].t--;
                v = sHanaStarPopups[i].t;
                if (v < 0)
                    sHanaStarPopups[i].t = 0;
                return;
            }
            f->visible = 0;
            f->phase += 1;
            {
                dScMgBase_c *g = gMgScene;
                if (g != 0) {
                    if (g->mHudScore < MG_COUNTER_MAX)
                        g->mHudScore += 1;
                    if (g->mHudScore > g->mBestHudScore)
                        g->mBestHudScore = g->mHudScore;
                }
            }
            Mg_SubmitScore(gMgScene != 0 ? gMgScene->mHudScore : 0);
        } else {
            if (f->ticks != 0) {
                f->timer += 1;
                if (f->timer >= HANA_POPUP_TICK_FRAMES) {
                    f->timer = 0;
                    f->ticks -= 1;
                    if (timeLeft != 0)
                        ApproachLinear(*timeLeft, HANA_POPUP_TIME_TARGET, 1);
                }
            } else {
                f->active = 0;
            }
        }
    }
}

/* Starts the single popup at (x, y), x kept between 0x10000 and 0xf4000,
   unless it is already active. */
void StarPopup_Start(int x, int y) {
    HanaStarPopup *g = sHanaStarPopup;
    if (g->active != 0)
        return;
    g->active = 1;
    if (x < FX32_CONST(16))
        x = FX32_CONST(16);
    else if (x > FX32_CONST(244))
        x = FX32_CONST(244);
    g->x = x;
    g->y = y;
    g->timer = HANA_POPUP_FRAMES;
    g->phase = 0;
    g->visible = 1;
    g->ticks = HANA_STAR_POPUP_NUM_TICKS;
    g->vy = -HANA_STAR_POPUP_RISE_SPEED;
}

/* Clears the single popup's active and draw flags. */
unsigned char StarPopup_Clear(void) {
    sHanaStarPopup->active = 0;
    sHanaStarPopup->visible = 0;
    return 0;
}

/* Draws each of the sixteen visible popups as three sprites 0x10 pixels
   apart. */
void HanaPopup_DrawAll(void) {
    Matrix2x2 *a = 0, *b = 0, *c = 0;
    int i;
    for (i = 0; i < HANA_NUM_POPUPS; i++) {
        HanaPopup *e = &sHanaPopups[i];
        if (e->visible != 0) {
            int sb = e->x >> 12;
            int r8 = e->y >> 12;
            int idx = GetGameLanguage();
            OamAttr **obj = sHanaTextSpritesByLanguage[idx];
            Mg_RenderSubSpriteMtx(obj[HANA_POPUP_TEXT_SPRITE], sb - HANA_POPUP_SPRITE_SPACING, r8, a);
            Mg_RenderSubSpriteMtx(sMgDigitSprites[HANA_POPUP_DIGIT_SPRITE_A], sb, r8, b);
            Mg_RenderSubSpriteMtx(sMgDigitSprites[HANA_POPUP_DIGIT_SPRITE_B], sb + HANA_POPUP_SPRITE_SPACING, r8, c);
        }
    }
}

/* Steps the sixteen popups: y is kept at or below 0xb8000, phase 0 moves
   each by its velocity until its timer runs out, and phase 1 holds for 0x40
   frames and then clears it. The compound assignments go through (int)e,
   as StarPopup_Update's do. */
void HanaPopup_UpdateAll(void) {
    int i;
    for (i = 0; i < HANA_NUM_POPUPS; i++) {
        HanaPopup *e = &sHanaPopups[i];
        if (e->active) {
            if (e->y > FX32_CONST(184))
                e->y = FX32_CONST(184);
            if (e->phase == 0) {
                if (e->timer != 0) {
                    ((HanaPopup *)(int)e)->timer -= 1;
                    if ((s16)e->timer < 0)
                        e->timer = 0;
                    ((HanaPopup *)(int)e)->y += e->velY;
                    ((HanaPopup *)(int)e)->velY += FX32_CONST(0.0625);
                } else {
                    e->timer = HANA_POPUP_HOLD_FRAMES;
                    ((HanaPopup *)(int)e)->phase += 1;
                }
            } else {
                if (e->timer != 0) {
                    ((HanaPopup *)(int)e)->timer -= 1;
                    if ((s16)e->timer < 0)
                        e->timer = 0;
                } else {
                    e->timer = 0;
                    e->active = 0;
                    e->visible = 0;
                }
            }
        }
    }
}

/* Starts a popup in the first free one of the sixteen slots at (r0, r1),
   r0 kept between 0x14000 and 0xf0000. */

void HanaPopup_Spawn(int r0, int r1) {
    int i;
    for (i = 0; i < HANA_NUM_POPUPS; i++) {
        if (sHanaPopups[i].active == 0) {
            sHanaPopups[i].active = 1;
            sHanaPopups[i].visible = 1;
            sHanaPopups[i].timer = HANA_POPUP_FRAMES;
            if (r0 < FX32_CONST(HANA_POPUP_MIN_X))
                r0 = FX32_CONST(HANA_POPUP_MIN_X);
            else if (r0 > FX32_CONST(HANA_POPUP_MAX_X))
                r0 = FX32_CONST(HANA_POPUP_MAX_X);
            sHanaPopups[i].x = r0;
            sHanaPopups[i].y = r1;
            sHanaPopups[i].velY = FX32_CONST(0.5);
            sHanaPopups[i].phase = 0;
            return;
        }
    }
}

/* Clears the active and visible flags of every one of the sixteen popups
   that is already inactive. */
void HanaPopup_ClearAll(void) {
    int i;
    for (i = 0; i < HANA_NUM_POPUPS; i++) {
        if (sHanaPopups[i].active == 0) {
            sHanaPopups[i].active = 0;
            sHanaPopups[i].visible = 0;
        }
    }
}

/* Draws a wiggler's five segments from the tail forward, then one more
   sprite by the head when bloom is set and IsStarVisible agrees. The
   Vector2's declared destructor and the strength-reduction bracket are
   both part of the match. */
void dScMgHanachan_c::Wiggler::DrawTarget() {
    s32 i;
    s16 rot;
    s16 ang;
    s32 A;
    s32 B;
    s32 a2i;
    s32 px;
    s32 py;
    s32 res;
    s32 j;

    Vector2 pos;
    Vector2 va;
    Vector2 vb;
    Vector2 vout;
    Vector2 pts[HANA_NUM_SEGMENTS];

    pts[HANA_LAST_SEGMENT].x = FX32_CONST(180);
    pts[HANA_LAST_SEGMENT].y = FX32_CONST(128);
    for (j = HANA_LAST_SEGMENT - 1; j >= 1; j--) {
        pts[j].x = pts[j + 1].x;
        pts[j].y = pts[j + 1].y;
        pts[j].x = pts[j].x - (stretch[j] + ((j + 1) << 13));
    }
    pts[0].x = pts[1].x;
    pts[0].y = pts[1].y;
    pts[0].x = pts[0].x - (stretch[0] + WIGGLER_FIRST_GAP);

    for (i = 0, A = 0, B = 0; i < HANA_NUM_SEGMENTS; i++) {
        rot = -DEG(90);
        va.y = FX32_ONE;
        va.x = 0;
        pos.x = pts[i].x;
        pos.y = pts[i].y;
        ang = (s16)(bob - A);
        va.Rotate(-DEG(90));
        if (bloom == 0) {
            if (i == 0) {
                rot += FX_SinIdx((u16)ang >> 4) >> 1;
            } else {
                s32 v = FX_SinIdx((u16)ang >> 4);
                rot += (s16)FX_MUL(v, WIGGLER_SWAY_AMP_START - B);
            }
        }
        vout.SetScaled(&va, FX_SinIdx((u16)(ang * 2) >> 4));
        pos.x = pos.x + vout.x;
        pos.y = pos.y + vout.y;
        res = GetFrame(i);
        px = pos.y >> 12;
        py = pos.x >> 12;
        a2i = GetFlag(i);
        OAM::Render(0, sWigglerSprites[a2i], py, px, res, -1, FX32_ONE, (u16)rot);
        if (i == 0) {
            if (bloom != 0) {
                if (IsStarVisible() != 0) {
                    vb.x = FX32_CONST(2);
                    vb.y = -FX32_CONST(24);
                    vb.Rotate(rot);
                    vb.x = vb.x + pos.x;
                    vb.y = vb.y + pos.y;
                    OAM::Render(0, sHanaWigglerTargetSprites[0], vb.x >> 12, vb.y >> 12, -1, -1,
                                FX_Inv((FX_SinIdx((u16)ang >> 4) >> 2) + WIGGLER_TARGET_PULSE_BASE), (u16)rot);
                }
            }
        }
        A = A + WIGGLER_SWAY_PHASE_STEP;
        B = B + WIGGLER_SWAY_AMP_STEP;
    }
}

void dScMgHanachan_c::Wiggler::DrawField() {
    /* The three anonymous groupings set the stack layout: the ROM spills A,
       B, (u16)rot, the hoisted zero, res and py, and keeps px in a register.
       Measured 2026-11-16 (#821 r22) against 0x3e0 bytes: plain Vector2
       locals give 0x3dc, the same locals unnested 0x3d8, DrawTarget's
       destructor-only point shape 0x3e4, and all 72 declaration orders of A/B with
       the points as Vector2 miss the size. Inside `s` the points are Vector2
       (identical bytes; Vector2::Rotate takes a Vector2 *), at the cost of an
       empty local-class destructor the TU manifest discards. */
    struct {
        int A, B, urot, va0x, res;
    } t;
    Vec2 vb0;
    struct {
        Vec2 vc0;
    } s3;
    struct {
        Vector2 pos, va, vb, vc, vout;
    } s;
    int px, py;
    int a2i;
    int i;
    short rot, sway;

    i = 0;
    vb0.y = -FX32_CONST(24);
    s3.vc0.y = -FX32_CONST(20);
    t.A = 0;
    t.B = 0;
    vb0.x = FX32_CONST(2);
    s3.vc0.x = 0;
    t.va0x = 0;
    for (; i < HANA_NUM_SEGMENTS; i++) {
        rot = ang[i];
        s.pos.x = seg[i].x;
        s.pos.y = seg[i].y;
        s.va.x = t.va0x;
        s.va.y = FX32_ONE;
        sway = (short)(bob - t.A);
        s.va.Rotate(rot);

        if (bloom == 0) {
            if (i == 0) {
                rot = (short)(rot + (FX_SinIdx((unsigned short)sway >> 4) >> 1));
            } else {
                int sinv = FX_SinIdx((unsigned short)sway >> 4);
                rot = (short)(rot + (short)FX_MUL(sinv, WIGGLER_SWAY_AMP_START - t.B));
            }
        }

        if (sHanaFieldWigglerCount >= WIGGLER_CROWD_MIN) {
            rot = (short)(rot & WIGGLER_CROWD_ROT_MASK);
        }
        s.vout.SetScaled(&s.va, FX_SinIdx((unsigned short)(sway << 1) >> 4));
        s.pos.x += s.vout.x;
        s.pos.y += s.vout.y;

        t.res = GetFrame(i);
        px = s.pos.y >> 12;
        py = s.pos.x >> 12;
        OAM::Render(1, sWigglerSprites[(a2i = GetFlag(i), (t.urot = (unsigned short)rot), a2i)], py,
                    px, t.res, -1, FX32_ONE, t.urot);

        if (i == 0) {
            if (bloom != 0 && flower > 0) {
                int fp2;
                int scale;
                fp2 = (WIGGLER_BLOOM_START - flower) >> 12;
                s.vb.x = vb0.x;
                s.vb.y = vb0.y;
                s.vb.Rotate(rot);
                s.vb.x += s.pos.x;
                s.vb.y += s.pos.y;
                if (fp2 != 0)
                    scale = FX32_CONST(1.0);
                else
                    scale = FX_Inv((FX_SinIdx((unsigned short)sway >> 4) >> 2) + WIGGLER_TARGET_PULSE_BASE);
                OAM::Render(1, sHanaWigglerTargetSprites[fp2], s.vb.x >> 12, s.vb.y >> 12, -1, -1,
                            scale, t.urot);
            } else if (state == &Wiggler::StateWait) {
                if (hold > WIGGLER_HINT_FIRST_HOLD && hold < WIGGLER_HOLD_NOTICE) {
                    int idx = s3.vc0.x;
                    s.vc.x = s3.vc0.x;
                    s.vc.y = s3.vc0.y;
                    if (hold < WIGGLER_HINT_RISE_HOLD) {
                        idx = 1;
                        s.vc.y -= (WIGGLER_HOLD_NOTICE - hold) * WIGGLER_HINT_RISE_SPEED;
                    }
                    s.vc.Rotate(rot);
                    s.vc.x += s.pos.x;
                    s.vc.y += s.pos.y;
                    OAM::Render(1, sHanaWigglerFieldSprites[idx], s.vc.x >> 12, s.vc.y >> 12, -1,
                                -1, FX32_ONE, (unsigned short)(short)(rot & WIGGLER_STAR_ROT_MASK));
                }
            }
        }

        t.A += WIGGLER_SWAY_PHASE_STEP;
        t.B += WIGGLER_SWAY_AMP_STEP;
    }
}

#pragma push
#pragma O3 /* the default schedule misses */
void dScMgHanachan_c::Wiggler::Update() {
    (this->*sub)();
    if (face != WIGGLER_FACE_TOUCHED)
        return;
    popCount += 1;
    {
        int i = 0;
        int max = FX32_CONST(0.125);
        int *p = stretch;
        do {
            if (popCount > (HANA_NUM_SEGMENTS - i) * WIGGLER_POP_SEGMENT_DELAY)
                ApproachAsymptotic(p, WIGGLER_ASYM_TARGET, WIGGLER_ASYM_RATE, max);
            i++;
            max += WIGGLER_POP_SCALE_STEP;
            p++;
        } while (i < HANA_NUM_SEGMENTS);
    }
    StepSegmentsB();
}
#pragma pop
void dScMgHanachan_c::Wiggler::StateHold() {
    if (ApproachLinear2(hold, 0, 1)) {
        bloom = 0;
        busy = 1;
        flash = WIGGLER_HOLD_FLASH;
        speedTarget = FX32_CONST(1.0);
        bobRate = WIGGLER_BOB_RATE_RUN;
        face = WIGGLER_FACE_HURT;
    } else {
        (this->*sub)();
        if (hold == WIGGLER_HOLD_NOTICE) {
            if (face != WIGGLER_FACE_RUSH)
                face = WIGGLER_FACE_NOTICE;
        }
    }

    if (face != WIGGLER_FACE_HURT)
        return;

    popCount += 1;

    int i = 0;
    int scale = FX32_CONST(0.125);
    int *q = stretch;
    do {
        if (popCount > (HANA_NUM_SEGMENTS - i) * WIGGLER_POP_SEGMENT_DELAY) {
            ApproachAsymptotic(q, WIGGLER_ASYM_TARGET, WIGGLER_ASYM_RATE, scale);
        }
        scale += WIGGLER_POP_SCALE_STEP;
        q += 1;
        i++;
    } while (i < HANA_NUM_SEGMENTS);

    StepSegmentsB();
}

void dScMgHanachan_c::Wiggler::StateMoveA() {
    Vector2 va;
    Vector2 vb;
    short tgt;

    ApproachLinear(flower, 0, WIGGLER_BLOOM_DECAY);
    if (ApproachLinear2(timer, 0, 1) != 0) {
        if (sub == &Wiggler::TurnTowardAim) {
            bloom = 1;
            flower = WIGGLER_BLOOM_START;
            busy = 0;
            face = WIGGLER_FACE_IDLE;
        }
        return;
    }
    va.x = 0;
    va.y = -FX32_CONST(16);
    tgt = aim - DEG(22.5);
    ApproachLinear(ang[0], tgt, DEG(5.625));
    va.Rotate(ang[0]);
    vb.SetSum(&seg[1], &va);
    seg[0].x = vb.x;
    seg[0].y = vb.y;
    {
        short cnt = timer;
        if ((cnt & WIGGLER_BLINK_BIT) == 0 || cnt < WIGGLER_BLINK_AFTER)
            face = WIGGLER_FACE_BLINK;
        else
            face = WIGGLER_FACE_IDLE;
    }
}

void dScMgHanachan_c::Wiggler::StateWait() {
    short *t = &hold;
    short v = (short)(*t - 1);
    *t = v;
    if (hold == 0) {
        bloom = 0;
        busy = 1;
        speedTarget = FX32_CONST(1.0);
        bobRate = WIGGLER_BOB_RATE_RUN;
        face = WIGGLER_FACE_RUSH;
        flash = WIGGLER_RUN_FLASH;
        {
            state = sub;
        }
        return;
    }
    (this->*sub)();
    if (hold != WIGGLER_HOLD_NOTICE)
        return;
    if (decoy == 0)
        Sound::PlayBank2_2D(NCS_SE_MGS_HGEKIDO);
    face = WIGGLER_FACE_NOTICE;
}

void dScMgHanachan_c::Wiggler::StateMoveB() {
    Vector2 va;
    Vector2 vb;
    short tgt;
    short cnt;

    ApproachLinear(flower, 0, WIGGLER_BLOOM_DECAY);
    timer -= 1;
    if (timer == 0) {
        if (sub == &Wiggler::TurnTowardAim) {
            bloom = 1;
            flower = WIGGLER_BLOOM_START;
            busy = 0;
            face = WIGGLER_FACE_IDLE;
        } else {
            bloom = 0;
            busy = 0;
            speedTarget = FX32_CONST(0.625);
            bobRate = WIGGLER_BOB_RATE_CRUISE;
            face = WIGGLER_FACE_CRUISE;
            voice = 0;
            voiceId = NCS_SE_MGS_HWALK;
        }
        state = sub;
        return;
    }
    va.x = 0;
    va.y = -FX32_CONST(16);
    tgt = aim - DEG(22.5);
    ApproachLinear(ang[0], tgt, DEG(5.625));
    va.Rotate(ang[0]);
    vb.SetSum(&seg[1], &va);
    seg[0].x = vb.x;
    seg[0].y = vb.y;
    cnt = timer;
    if ((cnt & WIGGLER_BLINK_BIT) == 0 || cnt < WIGGLER_BLINK_AFTER)
        face = WIGGLER_FACE_BLINK;
    else
        face = WIGGLER_FACE_IDLE;
}

void dScMgHanachan_c::Wiggler::UpdateSway() {
    if (state == &Wiggler::TurnTowardAim && decoy == 0) {
        short h = bob;
        if (h < 0 && (short)(h + bobRate) > 0) {
            Sound::PlayBank2_2D(NCS_SE_MGS_HANABUE);
        } else if (h > 0 && (short)(h + bobRate) < 0) {
            Sound::PlayBank2_2D(NCS_SE_MGS_IBIKIH);
        }
    }
    bob += bobRate;
}

void dScMgHanachan_c::Wiggler::Move() {
    Vector2 v;
    int step;
    int v93;

    if (alive != 0) {
        step = FX32_ONE;
        if (speed < FX32_CONST(0.625))
            step = step >> WIGGLER_SLOW_SPEED_SHIFT;
        ApproachLinear(speed, speedTarget, step);
        v.y = -speed;
        v.x = 0;
        v.Rotate(ang[1]);
        seg[1].x += v.x;
        seg[1].y += v.y;
        if (busy != 0) {
            flash--;
            if (flash == 0) {
                SetCruiseSpeed();
            }
        }
    }
    if (voiceId != 0 && decoy == 0) {
        v93 = 0;
        if (busy != 0)
            v93 = WIGGLER_VOICE_VOLUME_BUSY;
        voice = Sound_KeepLoopingWithTrackParams(voice, NCS_SEQARC_SYSTEM, voiceId, WIGGLER_VOICE_TRACKS, 0, v93, 0, 0);
    } else {
        voice = 0;
    }
    if (state)
        (this->*state)();
    if (alive == 0)
        return;
    StepSegmentsA();
}

int dScMgHanachan_c::Wiggler::HitTest(const Vector2 *touchPoint) {
    int segmentIndex;
    for (segmentIndex = 0; segmentIndex < HANA_NUM_SEGMENTS; segmentIndex++) {
        if (seg[segmentIndex].Dist(touchPoint) < FX32_CONST(20))
            return 1;
    }
    return 0;
}

int dScMgHanachan_c::Wiggler::IsStarVisible() {
    if (busy == 0) {
        if (state == saved)
            return 1;
    }
    return 0;
}

void dScMgHanachan_c::Wiggler::StopIfIdle() {
    if (state == &Wiggler::TurnTowardAim) {
        busy = 0;
        timer = WIGGLER_RETARGET_FRAMES;
        if (decoy == 0) {
            Sound::PlayBank2_2D(NCS_SE_MGS_HAJIKE);
        }
        state = &Wiggler::StateMoveA;
    } else {
        if (state != &Wiggler::StateWait) {
            hold = WIGGLER_HOLD_START;
            sub = saved;
            Sound::PlayBank2_2D(NCS_SE_MGS_HDAMAGE);
        }
        popCount = 0;
        state = &Wiggler::StateHold;
    }
}

void dScMgHanachan_c::Wiggler::OnTouched() {
    if (state == &Wiggler::TurnTowardAim) {
        busy = 0;
        timer = WIGGLER_RETARGET_FRAMES;
        if (decoy == 0)
            Sound::PlayBank2_2D(NCS_SE_MGS_HAJIKE);
        state = &Wiggler::StateMoveA;
    } else {
        face = WIGGLER_FACE_TOUCHED;
        popCount = 0;
        sub = saved;
        state = &Wiggler::Update;
    }
}

void dScMgHanachan_c::Wiggler::SetCruiseSpeed() {
    speedTarget = FX32_CONST(0.625);
    bobRate = WIGGLER_BOB_RATE_CRUISE;
    flash = 0;
    busy = 0;
    bloom = 0;
    face = WIGGLER_FACE_CRUISE;
}

void dScMgHanachan_c::Wiggler::Retarget(int v) {
    tries++;
    if (saved == &Wiggler::TurnTowardAim && tries < WIGGLER_MAX_RETRIES) {
        busy = 0;
        timer = (RandomIntInternal(&gActorRng.value) & WIGGLER_RETARGET_FRAMES_RAND) + WIGGLER_RETARGET_FRAMES_BASE;
        if (tries == 1) {
            sub = &Wiggler::TurnTowardAim;
            saved = sub;
        } else {
            sub = &Wiggler::MoveBounce;
            saved = sub;
        }
        if (decoy == 0) {
            Sound::PlayBank2_2D(NCS_SE_MGS_HAJIKE);
        }
        state = &Wiggler::StateMoveB;
    } else {
        speed = 0;
        hold = (v >> 12) / 4 + WIGGLER_HOLD_START;
        sub = saved;
        state = &Wiggler::StateWait;
    }
}

/* Second parameter unused by the body -- DrawField passes an index
   this callee ignores; declaring it keeps the caller's argument setup. */
int dScMgHanachan_c::Wiggler::GetFrame(int) {
    int frame = 0;
    if (busy != 0) {
        if (flash > WIGGLER_FLASH_FAST) {
            frame = 1;
        } else if (flash > WIGGLER_FLASH_SLOW) {
            face = WIGGLER_FACE_NOTICE;
            frame = 5; /* OAM::Render animation frame */
        } else if (flash > 0) {
            frame = 4; /* OAM::Render animation frame */
        }
    } else if (state == &Wiggler::StateWait || state == &Wiggler::StateHold) {
        if (hold < WIGGLER_HOLD_FRAME_NEAR)
            frame = 5; /* OAM::Render animation frame */
        else if (hold < WIGGLER_HOLD_FRAME_FAR)
            frame = 4; /* OAM::Render animation frame */
        else
            frame = 0;
    } else {
        frame = 0;
    }
    return frame;
}

int dScMgHanachan_c::Wiggler::GetFlag(int n) {
    switch (n) {
    case 0:
        return face;
    case 1:
        return ((struct B72 *)&color)->f0 + WIGGLER_COLOR_SPRITE_BASE;
    case 2: /* colour field f1 of the second body segment */
        return ((struct B72 *)&color)->f1 + WIGGLER_COLOR_SPRITE_BASE;
    case 3: /* colour field f2 of the third body segment */
        return ((struct B72 *)&color)->f2 + WIGGLER_COLOR_SPRITE_BASE;
    default:
        return ((struct B72 *)&color)->f3 + WIGGLER_COLOR_SPRITE_BASE;
    }
}

int Hana_PickUnused(int n, int mask) {
    int v;
    int i;
    int found = 0;

    for (i = 0; i < sHanaPickedCount; i++) {
        if (n == sHanaPickedIds[i]) {
            found = 1;
            break;
        }
    }

    v = (unsigned short)(mask & RandomIntInternal(&gActorRng.value));
    if (found)
        v = sHanaPickedLow | (unsigned short)(v & WIGGLER_COLOR_OWN_MASK);

    for (i = 0; i < n; i++) {
        if (v == sHanaUsedIds[i]) {
            v = (unsigned short)(mask & RandomIntInternal(&gActorRng.value));
            if (found)
                v = sHanaPickedLow | (unsigned short)(v & WIGGLER_COLOR_OWN_MASK);
            i = -1;
        }
    }

    sHanaUsedIds[n] = v;
    return v;
}

void Hana_ChooseStarWiggler(int count) {
    int i, j;
    fx32 r;
    sHanaPickedLow = (short)(RandomIntInternal(&gActorRng.value) & WIGGLER_COLOR_SHARED_MASK);
    sHanaPickedCount = (short)count;
    for (i = 0; i < count; i++) {
        r = RAND_FX();
        sHanaPickedIds[i] = (unsigned short)(r * sHanaFieldWigglerCount >> 12);
        j = 0;
        while (j < i) {
            if (sHanaPickedIds[j] == sHanaPickedIds[i]) {
                r = RAND_FX();
                sHanaPickedIds[i] = (unsigned short)(r * sHanaFieldWigglerCount >> 12);
                j = 0;
            } else {
                j++;
            }
        }
    }
}

int Hana_PickMoveKind(void) {
    int v = WIGGLER_PATTERN_PATH_A;
    fx32 r = RAND_FX();
    if (r < FX32_CONST(0.25))
        v = WIGGLER_PATTERN_PATH_C;
    else if (r < FX32_CONST(0.5))
        v = WIGGLER_PATTERN_PATH_B;
    else if (r < FX32_CONST(0.75))
        v = WIGGLER_PATTERN_BOUNCE;
    return v;
}

int dScMgHanachan_c::Wiggler::ClampToScreen() {
    int boundaryMask = 0;
    int coordinate = seg[1].x;
    if (coordinate >= FX32_CONST(WIGGLER_MAX_X)) {
        boundaryMask |= 1;
        coordinate = FX32_CONST(WIGGLER_MAX_X);
        seg[1].x = coordinate;
        boundaryMask &= WIGGLER_EDGE_MASK;
    } else if (coordinate <= FX32_CONST(WIGGLER_MIN)) {
        boundaryMask |= WIGGLER_EDGE_LEFT;
        coordinate = FX32_CONST(WIGGLER_MIN);
        seg[1].x = coordinate;
        boundaryMask &= WIGGLER_EDGE_MASK;
    }
    coordinate = seg[1].y;
    if (coordinate >= FX32_CONST(WIGGLER_MAX_Y)) {
        boundaryMask |= WIGGLER_EDGE_BOTTOM;
        coordinate = FX32_CONST(WIGGLER_MAX_Y);
        seg[1].y = coordinate;
        boundaryMask &= WIGGLER_EDGE_MASK;
    } else if (coordinate <= FX32_CONST(WIGGLER_MIN)) {
        boundaryMask |= WIGGLER_EDGE_TOP;
        coordinate = FX32_CONST(WIGGLER_MIN);
        seg[1].y = coordinate;
        boundaryMask &= WIGGLER_EDGE_MASK;
    }
    return boundaryMask;
}

void dScMgHanachan_c::Wiggler::StepSegmentsA() {
    Vector2 segmentOffset;
    Vector2 headOffset;
    Vector2 segmentPosition;
    Vector2 headPosition;
    int segmentIndex;
    s16 targetAngle;
    int previousIndex;
    s16 bendExcess;
    int angleCorrection;
    Vector2 *previousSegment;
    int zero;
    int step;
    int angleStep;
    Vector2 *segments;

    if (bloom != 0)
        return;

    UpdateAngle(ang[1], aim, WIGGLER_HEAD_TURN_DIV, DEG(1.40625));

    segmentIndex = WIGGLER_FIRST_FOLLOWER;
    step = WIGGLER_FOLLOW_TURN_DIV;
    zero = 0;
    angleStep = DEG(1.40625);

    for (; segmentIndex < HANA_NUM_SEGMENTS; segmentIndex++) {
        previousIndex = segmentIndex - 1;
        previousSegment = &seg[previousIndex];
        segmentOffset.SetDiff(&seg[segmentIndex], previousSegment);
        if (segmentOffset.Normalize() != 0) {
            s16 offsetAngle, previousAngle, angleDifference;
            segmentOffset.Scale(stretch[segmentIndex] + segmentIndex * 0x2000);
            offsetAngle = cstd::atan2(segmentOffset.x, segmentOffset.y);
            previousAngle = ang[previousIndex];
            bendExcess = zero;
            targetAngle = (s16)(-offsetAngle);
            angleDifference = (s16)(previousAngle - (s16)(-offsetAngle));
            if (angleDifference > DEG(45)) {
                bendExcess = (s16)(angleDifference - DEG(45));
                targetAngle = (s16)(previousAngle - DEG(45));
            } else if (angleDifference < -DEG(45)) {
                bendExcess = (s16)(angleDifference + DEG(45));
                targetAngle = (s16)(previousAngle + DEG(45));
            }
            UpdateAngle(ang[segmentIndex], targetAngle, step, angleStep);
            angleCorrection = ang[segmentIndex];
            angleCorrection = targetAngle - angleCorrection;
            segmentOffset.Rotate((s16)(bendExcess - angleCorrection));
        }
        segmentPosition.SetSum(previousSegment, &segmentOffset);
        seg[segmentIndex].x = segmentPosition.x;
        seg[segmentIndex].y = segmentPosition.y;
    }

    {
        s16 dd = (s16)(aim - ang[1]);
        headOffset.x = 0;
        headOffset.y = -FX32_CONST(16);
        UpdateAngle(ang[0], (s16)(ang[1] + dd), WIGGLER_HEAD_TURN_DIV, DEG(1.40625));
    }
    headOffset.Rotate(ang[0]);
    segments = seg;
    headPosition.SetSum(segments + 1, &headOffset);
    seg[0].x = headPosition.x;
    seg[0].y = headPosition.y;
}

void dScMgHanachan_c::Wiggler::StepSegmentsB() {
    Vector2 segmentOffset;
    Vector2 headOffset;
    Vector2 segmentPosition;
    Vector2 headPosition;
    int segmentIndex = HANA_LAST_SEGMENT;
    Vector2 *segment = &seg[segmentIndex];
    int baseSpacing = WIGGLER_TAIL_SPACING;
    int previousIndex;

    for (; segmentIndex >= 1; segmentIndex--) {
        previousIndex = segmentIndex - 1;
        segmentOffset.SetDiff(segment, &seg[previousIndex]);
        if (segmentOffset.Normalize() != 0) {
            s16 offsetAngle, previousAngle, targetAngle, bendExcess, angleDifference, currentAngle;
            {
                int extraSpacing = stretch[segmentIndex];
                segmentOffset.Scale(extraSpacing + baseSpacing);
            }
            offsetAngle = cstd::atan2(segmentOffset.x, segmentOffset.y);
            previousAngle = ang[previousIndex];
            bendExcess = 0;
            targetAngle = (s16)(-offsetAngle);
            angleDifference = (s16)(previousAngle - (s16)(-offsetAngle));
            if (angleDifference > DEG(45)) {
                bendExcess = (s16)(angleDifference - DEG(45));
                targetAngle = (s16)(previousAngle - DEG(45));
            } else if (angleDifference < -DEG(45)) {
                bendExcess = (s16)(angleDifference + DEG(45));
                targetAngle = (s16)(previousAngle + DEG(45));
            }
            currentAngle = ang[segmentIndex];
            segmentOffset.Rotate((s16)(bendExcess - (targetAngle - currentAngle)));
        }
        segmentPosition.SetDiff(segment, &segmentOffset);
        seg[previousIndex].x = segmentPosition.x;
        seg[previousIndex].y = segmentPosition.y;
        segment--;
        baseSpacing -= WIGGLER_SEGMENT_SPACING;
    }
    headOffset.x = 0;
    headOffset.y = -FX32_CONST(16);
    headOffset.Rotate(ang[0]);
    /* The (Vector2 *) spelling of the array decay is load-bearing: `&seg[1]`
       and `seg + 1` both fold the head address differently (-1 instruction,
       12 words moved, measured). */
    headPosition.SetSum((Vector2 *)(seg) + 1, &headOffset);
    seg[0].x = headPosition.x;
    seg[0].y = headPosition.y;
}

void dScMgHanachan_c::Wiggler::StepSegmentsC() {
    Vector2 segmentOffset;
    Vector2 headOffset;
    Vector2 segmentPosition;
    Vector2 headPosition;
    int segmentIndex = WIGGLER_FIRST_FOLLOWER;
    Vector2 *segment = &seg[segmentIndex];
    int previousIndex;

    for (; segmentIndex < HANA_NUM_SEGMENTS; segmentIndex++) {
        previousIndex = segmentIndex - 1;
        segmentOffset.SetDiff(segment, &seg[previousIndex]);
        if (segmentOffset.Normalize() != 0) {
            s16 offsetAngle, previousAngle, targetAngle, bendExcess, angleDifference, currentAngle;
            segmentOffset.Scale((segmentIndex * 2 + WIGGLER_SEGMENT_LENGTH_BASE) << 12);
            offsetAngle = cstd::atan2(segmentOffset.x, segmentOffset.y);
            previousAngle = ang[previousIndex];
            bendExcess = 0;
            targetAngle = (s16)(-offsetAngle);
            angleDifference = (s16)(previousAngle - (s16)(-offsetAngle));
            if (angleDifference > DEG(45)) {
                bendExcess = (s16)(angleDifference - DEG(45));
                targetAngle = (s16)(previousAngle - DEG(45));
            } else if (angleDifference < -DEG(45)) {
                bendExcess = (s16)(angleDifference + DEG(45));
                targetAngle = (s16)(previousAngle + DEG(45));
            }
            ang[segmentIndex] = targetAngle;
            currentAngle = ang[segmentIndex];
            segmentOffset.Rotate((s16)(bendExcess - (targetAngle - currentAngle)));
        }
        segmentPosition.SetSum(&seg[previousIndex], &segmentOffset);
        seg[segmentIndex].x = segmentPosition.x;
        seg[segmentIndex].y = segmentPosition.y;
        segment++;
    }
    headOffset.x = 0;
    headOffset.y = -FX32_CONST(16);
    ang[0] = (s16)(ang[1] + (((ang[1] - ang[2]) << 14) >> 16));
    headOffset.Rotate(ang[0]);
    headPosition.SetSum((Vector2 *)(seg) + 1, &headOffset);
    seg[0].x = headPosition.x;
    seg[0].y = headPosition.y;
}

void dScMgHanachan_c::Wiggler::CheckOffLeftA() {
    int i;
    s16 v = aim;
    if (v < 0 && seg[0].x < -FX32_CONST(96)) {
        for (i = 0; i < HANA_NUM_SEGMENTS; i++)
            seg[i].x += FX32_CONST(368);
        return;
    }
    if (v > 0 && seg[0].x > FX32_CONST(352)) {
        for (i = 0; i < HANA_NUM_SEGMENTS; i++)
            seg[i].x -= FX32_CONST(368);
    }
}

void dScMgHanachan_c::Wiggler::StartPathA(int n) {
    int b = n % WIGGLER_PATH_A_GROUP;
    int a = n / WIGGLER_PATH_A_GROUP;
    int rA, rB, rC, rD;
    int g1;
    int cm, dm;
    Vector2 base;

    speed = FX32_CONST(0.625);
    speedTarget = FX32_CONST(0.625);
    g1 = sHanaFieldWigglerCount / WIGGLER_PATH_A_GROUP - 1;

    rA = FX_Div(a << 12, g1 << 12);
    rB = FX_Div((g1 - a) << 12, g1 << 12);
    rC = FX_Div(b << 12, FX32_CONST(2));
    rD = FX_Div((WIGGLER_PATH_A_GROUP - 1 - b) << 12, FX32_CONST(WIGGLER_PATH_A_GROUP - 1));

    if (a & 1) {
        aim = -DEG(90);
        bob = -DEG(180);
        cm = FX32_CONST(8);
        dm = FX32_CONST(254);
    } else {
        aim = DEG(90);
        bob = 0;
        cm = FX32_CONST(256);
        dm = FX32_CONST(10);
    }

    {
        int i = 0;
        int delta;

        base.x = 0;
        base.y = 0;
        delta = 0;
        base.x = FX_MUL(cm, rC) + FX_MUL(dm, rD);
        base.y = (int)((((long long)rA << 16) + FX32_CONST(0.5)) >> 12) + FX_MUL(rB, FX32_CONST(176));

        for (; i < HANA_NUM_SEGMENTS; i++) {
            seg[i].x = base.x;
            seg[i].y = base.y;
            if (aim < 0)
                seg[i].x += delta;
            else
                seg[i].x -= delta;
            ang[i] = aim;
            delta += WIGGLER_FILE_SPACING;
        }
    }

    StepSegmentsC();
    voice = 0;
    voiceId = NCS_SE_MGS_HWALK;
    state = &Wiggler::CheckOffLeftA;
    saved = state;
}

void dScMgHanachan_c::Wiggler::MoveBounce() {
    int boundaryMask = ClampToScreen();
    if (boundaryMask != 0) {
        int targetX;
        int targetY;
        int y;
        int x;
        s16 targetAngle;
        s16 angleDifference;
        x = seg[1].x;
        y = seg[1].y;
        targetX = x;
        targetY = y;
        /* Keep the matched OR expressions: any boundary hit targets the centre. */
        if (boundaryMask | (WIGGLER_EDGE_RIGHT | WIGGLER_EDGE_LEFT))
            targetX = FX32_CONST(128);
        if (boundaryMask | (WIGGLER_EDGE_TOP | WIGGLER_EDGE_BOTTOM))
            targetY = FX32_CONST(96);
        targetAngle = cstd::atan2(targetX - x, -(targetY - y));
        angleDifference = (s16)(targetAngle - ang[0]);
        if (angleDifference > DEG(45))
            angleDifference = DEG(45);
        else if (angleDifference < -DEG(45))
            angleDifference = -DEG(45);
        aim = (s16)(ang[1] + angleDifference);
        return;
    }
    {
        int randomX;
        int randomY;
        s16 targetAngle;
        s16 angleDifference;
        timer -= 1;
        if (timer >= 0)
            return;
        timer = (s16)(RAND_FX_SCALE(WIGGLER_TURN_JITTER) + WIGGLER_TURN_FRAMES);
        randomX = RandomIntInternal(&gActorRng.value);
        randomY = RandomIntInternal(&gActorRng.value);
        targetAngle =
            cstd::atan2(((int)((unsigned int)(randomX & HANA_RAND_MASK) >> 19) * HANA_SCREEN_W) - seg[1].x,
                        -(((int)((unsigned int)(randomY & HANA_RAND_MASK) >> 19) * HANA_SCREEN_H) - seg[1].y));
        angleDifference = (s16)(targetAngle - ang[0]);
        if (angleDifference > DEG(45))
            angleDifference = DEG(45);
        else if (angleDifference < -DEG(45))
            angleDifference = -DEG(45);
        aim = (s16)(ang[1] + angleDifference);
    }
}

void dScMgHanachan_c::Wiggler::StartBounce(int) {
    int i;
    speed = FX32_CONST(0.625);
    speedTarget = FX32_CONST(0.625);
    for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
        seg[i].x = RAND_FX() << 8;
        seg[i].y = RAND_FX() * FX32_CONST(0.046875);
        ang[i] = (short)((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10);
    }
    aim = (short)((ang[0] + ang[1]) >> 1);
    ClampToScreen();
    StepSegmentsC();
    timer = WIGGLER_BOUNCE_FIRST_TURN;
    voice = 0;
    voiceId = NCS_SE_MGS_HWALK;
    state = &Wiggler::MoveBounce;
    saved = state;
}

void dScMgHanachan_c::Wiggler::CheckOffLeftB() {
    int i;
    s16 v = aim;
    if (v < 0 && seg[0].x < -FX32_CONST(96)) {
        for (i = 0; i < HANA_NUM_SEGMENTS; i++)
            seg[i].x += FX32_CONST(368);
        return;
    }
    if (v > 0 && seg[0].x > FX32_CONST(352)) {
        for (i = 0; i < HANA_NUM_SEGMENTS; i++)
            seg[i].x -= FX32_CONST(368);
    }
}

void dScMgHanachan_c::Wiggler::StartPathB(int idx) {
    int n1;
    int A, B;
    int p;
    int valY;
    Vector2 pos;
    int i;
    int off;

    speed = FX32_CONST(0.625);
    speedTarget = FX32_CONST(0.625);

    n1 = sHanaFieldWigglerCount - 1;
    A = FX_Div(idx << 12, n1 << 12);
    B = FX_Div((n1 - idx) << 12, n1 << 12);

    p = (n1 - WIGGLER_PATH_SPREAD_FROM) << 3; /* 8 px more per field wiggler beyond three */
    valY = FX_MUL(((WIGGLER_PATH_B_TOP_Y - p) << 12), A) + FX_MUL(((p + WIGGLER_PATH_B_BOTTOM_Y) << 12), B);

    pos.y = 0;
    pos.x = 0;
    pos.y = valY;

    if (RandomIntInternal(&gActorRng.value) & WIGGLER_RANDOM_HEADING_BIT) {
        aim = -DEG(90);
        pos.x = FX32_CONST(128);
        pos.x += RAND_FX() << 7;
    } else {
        aim = DEG(90);
        pos.x = FX32_CONST(128);
        pos.x -= RAND_FX() << 7;
    }

    for (i = 0, off = 0; i < HANA_NUM_SEGMENTS; i++) {
        seg[i].x = pos.x;
        seg[i].y = pos.y;
        if (aim < 0)
            seg[i].x += off;
        else
            seg[i].x -= off;
        ang[i] = aim;
        off += WIGGLER_FILE_SPACING;
    }

    StepSegmentsC();
    voice = 0;
    voiceId = NCS_SE_MGS_HWALK;
    state = &Wiggler::CheckOffLeftB;
    saved = state;
}

void dScMgHanachan_c::Wiggler::TurnTowardAim() {
    ApproachLinear(ang[0], (short)(aim - DEG(45)), DEG(1.40625));
}

void dScMgHanachan_c::Wiggler::StartPathC(int wigglerIndex) {
    Vector2 initialHead;
    Vector2 segmentOffset;
    Vector2 headOffset;
    Vector2 segmentPosition;
    Vector2 headPosition;
    int lastIndex, indexWeight, reverseWeight, spacingOffset, segmentIndex, previousIndex;

    bloom = 1;
    flower = WIGGLER_BLOOM_START;
    face = WIGGLER_FACE_IDLE;
    bobRate = WIGGLER_BOB_RATE_SLOW;
    speed = 0;
    speedTarget = 0;

    lastIndex = sHanaFieldWigglerCount - 1;
    indexWeight = FX_Div(wigglerIndex << 12, lastIndex << 12);
    reverseWeight = FX_Div((lastIndex - wigglerIndex) << 12, lastIndex << 12);
    spacingOffset = (lastIndex - WIGGLER_PATH_SPREAD_FROM) * 8; /* 8 px more per field wiggler beyond three */

    initialHead.y = 0;
    initialHead.y =
        (int)(((long long)((WIGGLER_PATH_C_TOP_Y - spacingOffset) << 12) * indexWeight + FX32_CONST(0.5)) >> 12) +
        (int)(((long long)((spacingOffset + WIGGLER_PATH_B_BOTTOM_Y) << 12) * reverseWeight + FX32_CONST(0.5)) >> 12);
    initialHead.x = 0;
    if (wigglerIndex & 1)
        initialHead.x = FX32_CONST(168);
    else
        initialHead.x = FX32_CONST(56);

    aim = -DEG(180);
    seg[0] = initialHead;
    ang[0] = aim - DEG(45);

    for (segmentIndex = 1; segmentIndex < HANA_NUM_SEGMENTS; segmentIndex++) {
        previousIndex = segmentIndex - 1;
        segmentOffset.x = 0;
        segmentOffset.y = (segmentIndex * 2 + WIGGLER_SEGMENT_LENGTH_BASE) << 12;
        segmentOffset.Rotate((s16)(ang[previousIndex] + DEG(45)));
        ang[segmentIndex] = ang[previousIndex] + DEG(45);
        segmentPosition.SetSum(&seg[previousIndex], &segmentOffset);
        seg[segmentIndex].x = segmentPosition.x;
        seg[segmentIndex].y = segmentPosition.y;
    }

    StepSegmentsC();

    headOffset.x = 0;
    headOffset.y = -FX32_CONST(16);
    ang[0] = aim - DEG(45);
    headOffset.Rotate(ang[0]);
    headPosition.SetSum(&seg[1], &headOffset);
    seg[0].x = headPosition.x;
    seg[0].y = headPosition.y;

    state = &Wiggler::TurnTowardAim;
    saved = state;
}

void dScMgHanachan_c::Wiggler::Spawn(int slot, int roundNo) {
    int i;

    voice = 0;
    voiceId = 0;
    decoy = 1;
    index = slot;
    tries = 0;
    bob = (short)(RandomIntInternal(&gActorRng.value) & WIGGLER_BOB_PHASE_MASK);
    bobRate = WIGGLER_BOB_RATE_CRUISE;
    busy = 0;
    bloom = 0;
    face = WIGGLER_FACE_CRUISE;
    round = roundNo;
    alive = 1;

    for (i = 0; i < HANA_NUM_SEGMENTS; i++)
        stretch[i] = WIGGLER_STRETCH_START;

    color = (short)Hana_PickUnused(slot, WIGGLER_COLOR_ID_MASK);

    switch (sHanaRoundPattern) {
    case WIGGLER_PATTERN_PATH_C:
        StartPathC(slot);
        return;
    case WIGGLER_PATTERN_PATH_B:
        StartPathB(slot);
        return;
    case WIGGLER_PATTERN_BOUNCE:
        StartBounce(slot);
        return;
    case WIGGLER_PATTERN_PATH_A:
    default:
        StartPathA(slot);
        return;
    }
}

s32 dScMgHanachan_c::CleanupResources() {
    Mg_CommitRecords();
    return 1;
}

s32 dScMgHanachan_c::Render() {
    DrawScoreTally(HANA_TALLY_X, HANA_TALLY_Y, 1);
    HanaPopup_DrawAll();
    StarPopup_Draw();

    if (mPhase == &dScMgHanachan_c::Phase_Play) {
        for (int i = 0; i < sHanaFieldWigglerCount; i++)
            mWiggler[i].DrawField();
    } else if (mPhase == &dScMgHanachan_c::Phase_Result) {
        if ((mHit != 0 && mPhaseTimer < HANA_RESULT_HIT_TOUCH_AT) || (mHit == 0 && mPhaseTimer < HANA_RESULT_MISS_STOP_AT)) {
            mTarget->DrawField();
        } else {
            for (int i = 0; i < sHanaFieldWigglerCount; i++)
                mWiggler[i].DrawField();
        }
    } else if (mPhase == &dScMgHanachan_c::Phase_NoneB ||
               mPhase == &dScMgHanachan_c::Phase_WaitTouch) {
        mTarget->DrawField();
    }

    mTarget->DrawTarget();

    if (mPhase != &dScMgHanachan_c::Phase_WaitIntro) {
        int idx = GetGameLanguage();
        OamAttr **e = sHanaTextSpritesByLanguage[idx];
        OamAttr *f = e[3];
        DrawOamSprite(f, HANA_CAPTION_X, HANA_CAPTION_Y, 0);
        Mg_DrawNumberRotated(HANA_TIMER_X, HANA_TIMER_Y, mTimeLeft, 1, -1, HANA_TIMER_SCALE, 0);
    }

    return 1;
}

s32 dScMgHanachan_c::Behavior() {

    sHanaSpinAngle[0] = sHanaSpinAngle[0] + DEG(11.25);
    (this->*mPhase)();
    int i = 0;
    if (sHanaFieldWigglerCount > 0) {
        do {
            mWiggler[i].Move();
            i++;
        } while (i < sHanaFieldWigglerCount);
    }
    int j = 0;
    if (sHanaFieldWigglerCount > 0) {
        do {
            mWiggler[j].UpdateSway();
            j++;
        } while (j < sHanaFieldWigglerCount);
    }
    HanaPopup_UpdateAll();
    StarPopup_Update(&mTimeLeft);
    return 1;
}

void dScMgHanachan_c::Phase_NoneA() {}

void dScMgHanachan_c::Phase_WaitTouch() {
    int idx;
    int b;
    mPhaseTimer -= 1;
    if (mPhaseTimer != 0) {
        idx = gActivePlayerSlot;
        b = 0;
        if (gTouchInfo[idx].held != 0 && gTouchInfo[idx].edge != 0)
            b = 1;
        if (b == 0)
            return;
    }
    mPhase = &dScMgHanachan_c::Phase_NoneA;
}

void dScMgHanachan_c::BeginResultWait() {
    mPhaseTimer = HANA_RESULT_FRAMES_HIT;
    mPhase = &dScMgHanachan_c::Phase_WaitTouch;
}

void dScMgHanachan_c::Phase_NoneB() {}

void dScMgHanachan_c::SetPhaseIdle() {
    mPhase = &dScMgHanachan_c::Phase_NoneB;
}

void dScMgHanachan_c::Phase_Result() {
    int v;
    mPhaseTimer -= 1;
    v = mPhaseTimer;
    if (v == 0) {
        if (mHit != 0) {
            Mg_SetSharedState(MG_STATE_NEXT_ROUND);
            SetPhaseIdle();
        } else {
            mTarget->decoy = 1;
            Mg_SetSharedState(MG_STATE_GAME_OVER);
            BeginResultWait();
        }
        mPromptEnabled = 0;
    } else if (mHit != 0) {
        if (v == HANA_RESULT_HIT_TOUCH_AT) {
            mTarget->OnTouched();
        }
    } else {
        if (v == HANA_RESULT_MISS_STOP_AT) {
            mTarget->StopIfIdle();
        }
    }
}

void dScMgHanachan_c::BeginResult() {
    int i = 0;
    if (i < sHanaFieldWigglerCount) {
        do {
            mWiggler[i].alive = 0;
            i++;
        } while (i < sHanaFieldWigglerCount);
    }
    if (mHit != 0)
        mPhaseTimer = HANA_RESULT_FRAMES_HIT;
    else
        mPhaseTimer = HANA_RESULT_FRAMES_MISS;
    mPhase = &dScMgHanachan_c::Phase_Result;
}

void dScMgHanachan_c::Phase_Play() {
    Vector2 a;
    Vector2 vec;
    Vector2 popup;
    int b = 0;
    int idx = gActivePlayerSlot;

    if (gTouchInfo[idx].held != 0 && gTouchInfo[idx].edge != 0)
        b = 1;

    if (b != 0) {
        Wiggler *p;
        Vector2 *src;
        a.x = gTouchInfo[idx].x << 12;
        a.y = gTouchInfo[idx].y << 12;
        p = mTarget;
        src = p->seg;
        vec.x = src->x;
        vec.y = src->y;

        if (mTarget->IsStarVisible() != 0 && mTarget->HitTest(&a) != 0) {
            mHit = 1;
            Sound_PlayBank2_2D(NCS_SE_SYS_CORRECT_CHIME);
            p = mTarget;
            {
                if (p->state == &Wiggler::TurnTowardAim)
                    Sound::PlayBank2_2D(NCS_SE_MGS_HNIKO);
                else
                    Sound::PlayBank2_2D(NCS_SE_MGS_HNIKORI);
                if (sHanaRoundPattern == 0)
                    vec.x -= FX32_CONST(40);
                StarPopup_Start(vec.x, vec.y);
                BeginResult();
                return;
            }
        }

        {
            int found = -1;
            int i = 0;
            Wiggler *ptr;

            if (sHanaFieldWigglerCount > 0) {
                ptr = mWiggler;
                do {
                    if (ptr->IsStarVisible() != 0 && ptr->HitTest(&a) != 0) {
                        found = i;
                        break;
                    }
                    i++;
                    ptr++;
                } while (i < sHanaFieldWigglerCount);
            }

            if (found != -1) {
                int j;
                Wiggler *ptr2;
                Wiggler *sel = mWiggler + found;
                {
                    if (sel->state == &Wiggler::TurnTowardAim)
                        Sound::PlayBank2_2D(NCS_SE_MGS_HMEZAME);
                    else
                        Sound::PlayBank2_2D(NCS_SE_MGS_HDAMAGE);
                }

                {
                    j = 0;
                    if (sHanaFieldWigglerCount > 0) {
                        ptr2 = mWiggler;
                        do {
                            Vector2 *s2 = ptr2->seg;
                            vec.x = s2->x;
                            vec.y = s2->y;
                            ptr2->Retarget(vec.Dist(&a));
                            j++;
                            ptr2++;
                        } while (j < sHanaFieldWigglerCount);
                    }
                }

                Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
                {
                    Vector2 *s3 = sel->seg;
                    popup.x = s3->x;
                    popup.y = s3->y;
                }
                if (sHanaRoundPattern == 0)
                    popup.x -= FX32_CONST(40);
                HanaPopup_Spawn(popup.x, popup.y);

                {
                    int t = mTimeLeft - HANA_MISS_PENALTY_SECONDS;
                    if (t < 0)
                        t = 0;
                    mTimeLeft = t;
                }
            }
        }
    }

    if (ApproachLinear(mTimeTick, 0, 1) == 0)
        return;

    mTimeTick = HANA_FRAMES_PER_SECOND;
    if (ApproachLinear(mTimeLeft, 0, 1) != 0) {
        Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
        BeginResult();
    }

    if (mTimeLeft > HANA_COUNT_SOUND_1_ABOVE)
        Sound::PlayBank2_2D(NCS_SE_MGT_COUNT_TIMER_1);
    else
        Sound::PlayBank2_2D(NCS_SE_MGT_COUNT_TIMER_0);
}

void dScMgHanachan_c::BeginPlay() {
    mPhaseTimer = HANA_PLAY_FRAMES;
    mPhase = &dScMgHanachan_c::Phase_Play;
}

void dScMgHanachan_c::Phase_WaitIntro() {
    if (ApproachLinear(mDelay, 0, 1) == 0)
        return;
    FreeGfxSlotsById(MG_BANNER_NONE);
    if (mPromptBlinkCount == 0) {
        mPromptEnabled = 1;
        mPromptBlinkCount = 1;
        mPromptBlinkTimer = 0;
    }
    BeginPlay();
}

void dScMgHanachan_c::Phase_SetupRound() {
    if ((s32)mLevel < HANA_SCRIPTED_LEVELS) {
        int bc = mLevel;
        sHanaRoundPattern = sHanaRoundPatterns[bc];
        sHanaFieldWigglerCount = sHanaFieldWigglerCounts[bc];
    } else {
        int ret = Hana_PickMoveKind();
        sHanaRoundPattern = ret;
        if (ret == WIGGLER_PATTERN_PATH_A) {
            sHanaFieldWigglerCount = HANA_ALL_MOVES_WIGGLERS;
        } else {
            unsigned int rnd = RandomIntInternal(&gActorRng.value) & HANA_RAND_MASK;
            sHanaFieldWigglerCount = ((int)(rnd >> 19) * HANA_RANDOM_WIGGLER_SPAN >> 12) + HANA_MIN_RANDOM_WIGGLERS;
        }
    }

    if (mLevel < HANA_SCRIPTED_LEVELS)
        Hana_ChooseStarWiggler(HANA_STARS_SCRIPTED);
    else
        Hana_ChooseStarWiggler(HANA_STARS_RANDOM);

    {
        int i = 0;
        if (sHanaFieldWigglerCount > 0) {
            Wiggler *p = mWiggler;
            do {
                p->Spawn(i, mLevel);
                i++;
                p++;
            } while (i < sHanaFieldWigglerCount);
        }
    }

    {
        unsigned int rnd = RandomIntInternal(&gActorRng.value) & HANA_RAND_MASK;
        int k = (int)(rnd >> 19) * sHanaFieldWigglerCount >> 12;
        mTarget = mWiggler + k;
        mTarget->decoy = 0;
        mDelay = HANA_INTRO_FRAMES;
        Mg_ShowBanner(MG_BANNER_LEVEL, HANA_BANNER_X, HANA_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
        mTimeTick = HANA_FRAMES_PER_SECOND;
        mHit = 0;
        mPhase = &dScMgHanachan_c::Phase_WaitIntro;
    }
}

/* StartRound steps the level with a read through this accessor, and the
   cartridge re-issues ldr r1,[r4,#0xbc] for it. A plain `mLevel + 1` lets
   mwccarm keep the +0xbc field address in its own register (add r2,r4,#0xbc /
   ldr [r2] / str [r2]), a word longer. */
inline u32 dScMgBase_c::GetLevel() const {
    return mLevel;
}

void dScMgHanachan_c::StartRound(int state) {
    if (state == MG_STATE_NEXT_ROUND) {
        mLevel = GetLevel() + 1;
        if (mLevel > HANA_MAX_LEVEL)
            mLevel = HANA_MAX_LEVEL;
    } else if (state == MG_STATE_GAME_OVER) {
        mLevel = 0;
        if (mLevel > HANA_MAX_LEVEL)
            mLevel = HANA_MAX_LEVEL;
        if (gMgScene != 0)
            gMgScene->mHudScore = 0;
        Mg_SubmitScore(mHudScore);
        mTimeLeft = HANA_ROUND_SECONDS;
    } else {
        int v = mLevel;
        if (gMgScene != 0)
            gMgScene->mHudScore = v;
        mTimeLeft = HANA_ROUND_SECONDS;
    }
    HanaPopup_ClearAll();
    StarPopup_Clear();
    Phase_SetupRound();
}

s32 dScMgHanachan_c::InitResources() {
    void *ncg;
    void *ncl;

    Hana_LoadBackground();
    ncg = LoadFile(ASSET_D_2D_MG_HANA_SAGASE_NCG_BIN);
    ncl = LoadFile(ASSET_D_2D_MG_HANA_SAGASE_NCL_BIN);
    DecompressLZ16(ncg, G2_GetOBJCharPtr());
    DecompressLZ16(ncg, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(ncl, 0, HANA_OBJ_PLTT_BYTES);
    GX_LoadOBJPltt(ncl, 0, HANA_OBJ_PLTT_BYTES);
    Deallocate(ncg);
    Deallocate(ncl);
    mCredits = sHanaStartCredits;
    mCreditsShown = mCredits;
    Mg_SetTopScreenYOffset(HANA_TOP_SCREEN_Y_OFFSET);
    StartRound(-1);
    *sHanaBackgroundParts[0] = (*sHanaBackgroundParts[0] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET; // part 0 of 12
    *sHanaBackgroundParts[1] = (*sHanaBackgroundParts[1] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET; // part 1 of 12
    *sHanaBackgroundParts[2] = (*sHanaBackgroundParts[2] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET; // part 2 of 12
    *sHanaBackgroundParts[3] = (*sHanaBackgroundParts[3] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET; // part 3 of 12
    *sHanaBackgroundParts[4] = (*sHanaBackgroundParts[4] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET; // part 4 of 12
    *sHanaBackgroundParts[5] = (*sHanaBackgroundParts[5] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET; // part 5 of 12
    *sHanaBackgroundParts[6] = (*sHanaBackgroundParts[6] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET; // part 6 of 12
    *sHanaBackgroundParts[7] = (*sHanaBackgroundParts[7] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET; // part 7 of 12
    *sHanaBackgroundParts[8] = (*sHanaBackgroundParts[8] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET; // part 8 of 12
    *sHanaBackgroundParts[9] = (*sHanaBackgroundParts[9] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET; // part 9 of 12
    *sHanaBackgroundParts[10] = (*sHanaBackgroundParts[10] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET; // part 10 of 12
    *sHanaBackgroundParts[11] = (*sHanaBackgroundParts[11] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET; // part 11 of 12
    return 1;
}

extern "C" {
void Hana_LoadBackground(void) {
    void *ncg = LoadFile(ASSET_D_2D_MG_BG_HANA_SAGASE1_NCG_BIN);
    void *nsc = LoadFile(ASSET_D_2D_MG_BG_HANA_SAGASE1_NSC_BIN);
    void *ncl = LoadFile(ASSET_D_2D_MG_BG_HANA_SAGASE1_NCL_BIN);
    G2_SetBG3Priority(1);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000,
                         GX_BG_CHARBASE_0x14000);
    DecompressLZ16(ncg, (void *)G2_GetBG3CharPtr());
    GX_LoadBG3Scr(nsc, 0, HANA_SCREEN_BYTES);
    GX_LoadBGPltt(ncl, HANA_BG_PLTT_OFFSET, HANA_BG_PLTT_BYTES);
    gMainScreenLayers |= DISPLAY_LAYER_BG3;
    Deallocate(ncg);
    Deallocate(nsc);
    Deallocate(ncl);

    ncg = LoadFile(ASSET_D_2D_MG_BG_HANA_SAGASE2_NCG_BIN);
    nsc = LoadFile(ASSET_D_2D_MG_BG_HANA_SAGASE2_NSC_BIN);
    ncl = LoadFile(ASSET_D_2D_MG_BG_HANA_SAGASE2_NCL_BIN);
    G2S_SetBG3Priority(HANA_SUB_BG3_PRIORITY);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000,
                          GX_BG_CHARBASE_0x14000);
    DecompressLZ16(ncg, G2S_GetBG3CharPtr());
    GXS_LoadBG3Scr(nsc, 0, HANA_SCREEN_BYTES);
    GXS_LoadBGPltt(ncl, HANA_BG_PLTT_OFFSET, HANA_BG_PLTT_BYTES);
    gSubScreenLayers |= DISPLAY_LAYER_BG3;
    Deallocate(ncg);
    Deallocate(nsc);
    Deallocate(ncl);
}

/* The OamAttr* table OAM::Render indexes: the five scalar attributes, the
 * two sHanaBackgroundPartsB entries, then every third pointer out of the
 * vu32* ring sHanaBackgroundParts. Non-constant initializers, so the
 * compiler emits __sinit_d_s_mg_hanachan_methods.cpp to copy them at load. */
OamAttr sWigglerSprite0Oam[1] = {{0x80e0, 0xc1f0, 0x0018, 0xffff}};
OamAttr *sWigglerSprite0 = sWigglerSprite0Oam;
OamAttr sWigglerSprite1Oam[1] = {{0x80e0, 0xc1f0, 0x0100, 0xffff}};
OamAttr *sWigglerSprite1 = sWigglerSprite1Oam;
OamAttr sWigglerSprite2Oam[1] = {{0x80e0, 0xc1f0, 0x0000, 0xffff}};
OamAttr *sWigglerSprite2 = sWigglerSprite2Oam;
extern OamAttr *sWigglerSprite3;
OamAttr sWigglerSprite4Oam[1] = {{0x80e0, 0xc1f0, 0x1006, 0xffff}};
OamAttr *sWigglerSprite4 = sWigglerSprite4Oam;
OamAttr sHanaBackgroundPartB0[1] = {{0x80e8, 0xc1f0, 0x010e, 0xffff}};
OamAttr sHanaBackgroundPartB1[1] = {{0x80e8, 0xc1f0, 0x1112, 0xffff}};
OamAttr *sHanaBackgroundPartsB[] = {sHanaBackgroundPartB0, sHanaBackgroundPartB1};

OamAttr *sWigglerSprites[11] = {
    sWigglerSprite0,
    sWigglerSprite1,
    sWigglerSprite2,
    sWigglerSprite3,
    sWigglerSprite4,
    sHanaBackgroundPartsB[0],
    sHanaBackgroundPartsB[1],
    (OamAttr *)sHanaBackgroundParts[0],
    (OamAttr *)sHanaBackgroundParts[3],
    (OamAttr *)sHanaBackgroundParts[6],
    (OamAttr *)sHanaBackgroundParts[9],
};
}
