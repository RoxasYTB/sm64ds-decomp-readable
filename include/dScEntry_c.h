#ifndef DSCENTRY_C_H
#define DSCENTRY_C_H

#include "OamAnimation.h"
#include "dScene_c.h"
#include "dGraph_c.h"
#include "dThIcon_c.h"

struct dEntObj_c;

/* Icon types, the first argument of icon_c::Place. Types 0..2 and 8..11 are
 * panels of the BG2 screen that change palette when on; the others draw OAM
 * sprites. The half extents of each type are in sIconHalfExtents. */
#define ENTRY_ICON_OPTION_ROW        0  /* one of the three control mode rows */
#define ENTRY_ICON_SOUND_MODE        1  /* the sound mode between the two arrows */
#define ENTRY_ICON_BACKLIGHT_SWITCH  2  /* the backlight on and off panels */
#define ENTRY_ICON_LEFT_ARROW        3
#define ENTRY_ICON_RIGHT_ARROW       4
#define ENTRY_ICON_SOUND_CAPTION     5  /* half extents depend on the language */
#define ENTRY_ICON_BACKLIGHT_CAPTION 6  /* half extents depend on the language */
#define ENTRY_ICON_COURSE_CHOICE     7  /* one of the four VS courses */
#define ENTRY_ICON_HALF_BUTTON       8  /* one of two side-by-side buttons */
#define ENTRY_ICON_UNUSED_PANEL      9  /* no screen places it */
#define ENTRY_ICON_WIDE_BUTTON       10
#define ENTRY_ICON_CENTER_BUTTON     11 /* half extents depend on the language */
#define ENTRY_ICON_LEFT_BUTTON       12
#define ENTRY_ICON_COURSE_MARKER     13 /* slides in over the picked course */

/* The entry screens repaint their BG2 panels by palette (screen entry bits
   12-15), keeping the tile and flip bits. */
#define ENTRY_SCR_NO_PALETTE      0xfff
#define ENTRY_SCR_WIDTH_TILES     32
#define ENTRY_SCR_ROW_1           ENTRY_SCR_WIDTH_TILES /* offsets, in entries, of the screen map rows below a start row */
#define ENTRY_SCR_ROW_2           (ENTRY_SCR_WIDTH_TILES * 2)
#define ENTRY_SCR_ROW_3           (ENTRY_SCR_WIDTH_TILES * 3)
#define ENTRY_BGCNT_SCRBASE_MASK  0x1f00 /* BGxCNT bits 8-12: the screen base */
#define ENTRY_MAX_PLAYERS         4
#define ENTRY_NUM_VS_COURSES      4
#define ENTRY_COURSE_PRESS_FRAMES 8 /* a pressed course icon bounces for this long */
#define ENTRY_PLAYER_PLTT_BASE    10 /* palette of player slot 0 on the entry screens */
#define ENTRY_BORDER_DIM_PLTT     4 /* a dim slot border uses the palette this far below */
#define ENTRY_OAM_TILE_MASK       0x3ff /* attr2's tile number */
#define ENTRY_SCORE_MODULUS       100
#define ENTRY_SCORE_BASE          10
#define ENTRY_ARROW_NUDGE         2 /* a pressed sound arrow moves this many pixels outward */
#define ENTRY_MARKER_SHOWN_Y      20 /* the course marker's y once its course is picked */
#define ENTRY_MARKER_HIDDEN_Y     36 /* it slides to -36 when another course is picked */
#define ENTRY_MARKER_SPEED        8
#define ENTRY_TOUCH_ON_ENTER      2 /* icon touch kinds, see icon_c::Place */
#define ENTRY_TOUCH_ON_NEW_TOUCH  1
#define ENTRY_TOUCH_NEVER         0
#define ENTRY_SLOT_BORDER_WIDTH   24 /* a player slot's border, in tiles */
#define ENTRY_SCORE_STRIDE        56 /* distance between two players' scores with all four present */
#define ENTRY_SCORE_STAR_ROW_Y    152
#define ENTRY_SCORE_COIN_ROW_Y    176
#define ENTRY_SCORE_STAR_NUMBER_DX 28
#define ENTRY_SCORE_COIN_NUMBER_DX 20
#define ENTRY_DIGIT_ADVANCE       8 /* a drawn digit is 8 px wide */
#define ENTRY_DIGIT_GAP_ADVANCE   4 /* a skipped leading digit leaves 4 px */
#define DEBUG_SETTINGS_WIN_COUNT_ADD 0x1d4 /* offset in gDebugSettings of an int added to every displayed win or coin count */
#define ENTRY_PLTT_BUTTON_OFF     0x1000
#define ENTRY_PLTT_BUTTON_ON      0x2000
#define ENTRY_PLTT_LABEL_NORMAL   0x3000 /* the sound settings' row labels */
#define ENTRY_PLTT_LABEL_SELECTED 0x4000
#define ENTRY_PLTT_OPTION_OFF     0x5000 /* option rows, sound mode, backlight switch */
#define ENTRY_PLTT_OPTION_ON      0x6000


/* Course-entry / results scene. ov075 hosts ENTRY(6) and RESULT(7); both
 * spawn dScEntry_c. Nested icon_c (dThIcon_c leaf) and graphCallback_c
 * (dGraph_c::callback_c leaf). Nine course/character icons on the sub
 * screen; GraphCallback2 decompresses BG2 then steps every live icon
 * through Render.
 */
struct dScEntry_c : dScene_c {
    struct icon_c : dThIcon_c {
        icon_c();
        ~icon_c();
        virtual void Behavior();
        virtual void Render();
        /* Type, index, centre x, centre y. Parameters stay unnamed in this
           shared header: a named one takes a compiler @NNN number in every
           including unit. */
        void Place(int, int, s16, s16);
    };

    struct graphCallback_c;

    typedef void (dScEntry_c::*Step)();
    struct StepSet {
        Step enter;
        Step behavior;
        Step render;
    };

    dEntObj_c *mEntObj;             /* 0x050 -- multiplayer player figures */
    Step mEnterStep;                /* 0x054 -- run as soon as a step set is installed */
    Step mBehaviorStep;             /* 0x05c -- Behavior runs it every frame */
    Step mRenderStep;               /* 0x064 -- Render runs it every frame */
    const StepSet *mPendingSteps;   /* 0x06c -- installed after the delay or fade */
    icon_c mIcons[9];               /* 0x070..0x1b4 */
    OamAnimation mOamAnimations[4]; /* 0x1b4..0x264 */
    // Inferred view of workspace shared with selection, blinking and results
    // steps. Waiting text also uses the wave fields outside player sync.
    struct WaitingWork {
        s32 playerWaitTicks;
        s32 wavePhase;
        s32 waveDelay;
        s32 syncTicks;
    };
    s32 mStepDelay; /* 0x264 -- countdown before the current step advances */
    union {
        s32 mStepWork[4]; /* 0x268 -- reused by each step */
        WaitingWork mWaiting;
        s32 mSawLoadSignal;     /* loading: observed the asserted peer signal */
        s32 mPlayerSelectReady; /* selection intro: figures reached their slots */
    };
    s32 mSoundHandle;         /* 0x278 */
    u8 mResultLeaderFlags[4]; /* 0x27c -- active players tied for the nonzero top score */
    u8 mIconCount;            /* 0x280 -- live entries of mIcons */
    u8 mSelectedIcon;         /* 0x281 */
    u8 mStepPhase;            /* 0x282 -- substate within the current step */
    u8 mFadeBrightness;     /* 0x283 -- sub-screen blend brightness, restored after a step change */
    u8 mFadeTick;           /* 0x284 -- steps the fade every other frame */
    u8 mIsFading;           /* 0x285 -- while set, Behavior runs the fade and nothing else */
    u8 pad_286;             /* 0x286 */
    u8 mDisconnectHideMask; /* 0x287 -- main-screen layers hidden on disconnect */

    // Names inferred from the step table and multiplayer/UI consumers.
    void TallyRoundWinners();
    s32 InitResultResources();
    s32 InitEntryResources();
    void LeaveSettings();
    int ArePlayersReadyForRematch();
    void ResetMatchRecords();
    void UpdateSettingsSync();
    void EnterSettingsSync();
    void RenderSoundSettings();
    void UpdateSoundSettings();
    void EnterSoundSettings();
    void RenderControlSettings();
    void UpdateControlSettings();
    void EnterControlSettings();
    void EnterQuitMessage();
    void UpdateQuit();
    void EnterQuit();
    void UpdateQuitConfirm();
    void EnterQuitConfirm();
    void UpdateRematchSync();
    void EnterRematchSync();
    void RenderWinCounts();
    void UpdateRematchPrompt();
    void EnterRematchPrompt();
    void RenderResults();
    void UpdateResults();
    void EnterResults();
    void ArmLinkHandshake();
    void SetSteps(const StepSet *steps);
    void ChangeStepsAfterDelay(const StepSet *steps, s32 delay);
    void ChangeStepsWithFade(const StepSet *steps);
    void UpdateStepDelay();
    void EnterStepFadeOut();
    void UpdateStepFadeOut();
    // Name and const qualifier are inferred; callers supply a step-set address.
    void HandlePlayerDisconnect(const StepSet *resumeSteps);
    enum MatchLoadPhase {
        MATCH_LOAD_RESOURCES,
        MATCH_LOAD_WAIT_FOR_SIGNAL_CLEAR,
        MATCH_LOAD_READY
    };
    void EnterMatchLoading();
    void UpdateMatchLoading();
    static void LoadCourseResources(int course);
    void StartMatch();
    int CheckMenuConfirm(int player);
    int ArePlayersReady();
    void EnterCourseSelect();
    void UpdateCourseSelect();
    void RenderCourseSelectTitle();
    void EnterPlayerSync();
    void UpdatePlayerSync();
    void RenderWaitingText();
    void EnterPlayerSelectIntro();
    void UpdatePlayerSelectIntro();
    // Wireless host flow, all coined: recruit players, then either confirm
    // a solo game or close recruiting and start the game session.
    void UpdateSessionStart();
    void EnterSessionStart();
    void UpdateSoloStart();
    void EnterSoloStart();
    void UpdateSoloConfirm();
    void EnterSoloConfirm();
    void RenderRecruitText();
    void UpdateRecruit();
    void EnterRecruit();
    // Drawing helpers, coined. Slot and dim flag for the border, unnamed
    // for the reason given at icon_c::Place.
    void RenderIcons();
    void SetSlotBorderPalette(int, int);
    void RenderPlayerScores();

    /* Inlined into both profile factories. The three steps start as a null
       member pointer; icon_c and OamAnimation then construct their arrays. */
    dScEntry_c();

    /* Out of line: the key function, defined first in src/game/stages/d_s_entry.cpp. */
    virtual ~dScEntry_c(); /* slots 16 (D1), 17 (D0) */

    virtual s32 InitResources();        /* slot  0 */
    virtual bool BeforeInitResources(); /* slot  1 */
    virtual s32 CleanupResources();     /* slot  3 */
    virtual s32 Behavior();             /* slot  6 */
    virtual s32 Render();               /* slot  9 */
    virtual void OnPendingDestroy();    /* slot 12 */
};

inline dScEntry_c::dScEntry_c() : mEnterStep(0), mBehaviorStep(0), mRenderStep(0) {}

// Inferred step-set names; storage remains in the overlay's existing BSS.
extern dScEntry_c::StepSet EntryPlayerSelectIntroSteps;
extern dScEntry_c::StepSet EntryCourseSelectSteps;
extern dScEntry_c::StepSet EntryMatchLoadingSteps;
extern dScEntry_c::StepSet EntryDelaySteps;
extern dScEntry_c::StepSet EntryFadeOutSteps;
extern dScEntry_c::StepSet sEntryQuitMessageSteps;

/* A touch icon's width and height, in pixels. d_s_entry.cpp defines the
 * per-language tables the sound-settings and type icons are sized from;
 * d_s_entry_methods.cpp reads the widths when it places the two sound
 * settings icons. */
struct EntryPair {
    short w;
    short h;
    EntryPair(int pw, int ph) : w((short)pw), h((short)ph) {}
    ~EntryPair();
};
extern "C" EntryPair sIconHalfExtents[];
extern "C" EntryPair sSoundCaptionHalfExtentsByLanguage[];
extern "C" EntryPair sBacklightCaptionHalfExtentsByLanguage[];
extern "C" EntryPair sCenterButtonHalfExtentsByLanguage[];

struct dScEntry_c::graphCallback_c : dGraph_c::callback_c {
    void *compressedBg2Screen; /* 0x04 */
    dScEntry_c *entryScene;    /* 0x08 -- the scene whose icons GraphCallback2 renders */
    s32 bg2ScreenBase;         /* 0x0c - BG2 screen block, written to bits 8..12 */

    graphCallback_c();
    virtual int GraphCallback2();
    /* Coined. Init takes the scene and the screen base; QueueBg2Screen
       takes a compressed screen and keeps one already queued. */
    void Init(dScEntry_c *, int);
    void SetBg2ScreenBase(int);
    void QueueBg2Screen(void *);
};

/* The entry scene's one graph callback. */
extern dScEntry_c::graphCallback_c sEntryGraphCallback;

typedef char dScEntry_c_size_must_be_0x288[sizeof(dScEntry_c) == 0x288 ? 1 : -1];
typedef char dScEntry_c_Step_size_must_be_0x8[sizeof(dScEntry_c::Step) == 0x8 ? 1 : -1];
typedef char dScEntry_c_StepSet_size_must_be_0x18[sizeof(dScEntry_c::StepSet) == 0x18 ? 1 : -1];
typedef char icon_c_size_must_be_0x24[sizeof(dScEntry_c::icon_c) == 0x24 ? 1 : -1];
typedef char dScEntry_oam_animation_size_must_be_0x2c[sizeof(OamAnimation) == 0x2c ? 1 : -1];
typedef char dScEntry_graphCallback_c_size_must_be_0x10[sizeof(dScEntry_c::graphCallback_c) == 0x10
                                                            ? 1
                                                            : -1];

#endif
