#ifndef DSCENTRY_C_H
#define DSCENTRY_C_H

#include "engine/render/sprite_animation.h"
#include "game/scene/scene_base.h"
#include "engine/render/graphics_callback.h"
#include "menu/hud/touch_icon.h"

struct dEntObj_c;

#define ENTRY_ICON_OPTION_ROW        0
#define ENTRY_ICON_SOUND_MODE        1
#define ENTRY_ICON_BACKLIGHT_SWITCH  2
#define ENTRY_ICON_LEFT_ARROW        3
#define ENTRY_ICON_RIGHT_ARROW       4
#define ENTRY_ICON_SOUND_CAPTION     5
#define ENTRY_ICON_BACKLIGHT_CAPTION 6
#define ENTRY_ICON_COURSE_CHOICE     7
#define ENTRY_ICON_HALF_BUTTON       8
#define ENTRY_ICON_UNUSED_PANEL      9
#define ENTRY_ICON_WIDE_BUTTON       10
#define ENTRY_ICON_CENTER_BUTTON     11
#define ENTRY_ICON_LEFT_BUTTON       12
#define ENTRY_ICON_COURSE_MARKER     13

#define ENTRY_SCR_NO_PALETTE      0xfff
#define ENTRY_SCR_WIDTH_TILES     32
#define ENTRY_SCR_ROW_1           ENTRY_SCR_WIDTH_TILES
#define ENTRY_SCR_ROW_2           (ENTRY_SCR_WIDTH_TILES * 2)
#define ENTRY_SCR_ROW_3           (ENTRY_SCR_WIDTH_TILES * 3)
#define ENTRY_BGCNT_SCRBASE_MASK  0x1f00
#define ENTRY_MAX_PLAYERS         4
#define ENTRY_NUM_VS_COURSES      4
#define ENTRY_COURSE_PRESS_FRAMES 8
#define ENTRY_PLAYER_PLTT_BASE    10
#define ENTRY_BORDER_DIM_PLTT     4
#define ENTRY_OAM_TILE_MASK       0x3ff
#define ENTRY_SCORE_MODULUS       100
#define ENTRY_SCORE_BASE          10
#define ENTRY_ARROW_NUDGE         2
#define ENTRY_MARKER_SHOWN_Y      20
#define ENTRY_MARKER_HIDDEN_Y     36
#define ENTRY_MARKER_SPEED        8
#define ENTRY_TOUCH_ON_ENTER      2
#define ENTRY_TOUCH_ON_NEW_TOUCH  1
#define ENTRY_TOUCH_NEVER         0
#define ENTRY_SLOT_BORDER_WIDTH   24
#define ENTRY_SCORE_STRIDE        56
#define ENTRY_SCORE_STAR_ROW_Y    152
#define ENTRY_SCORE_COIN_ROW_Y    176
#define ENTRY_SCORE_STAR_NUMBER_DX 28
#define ENTRY_SCORE_COIN_NUMBER_DX 20
#define ENTRY_DIGIT_ADVANCE       8
#define ENTRY_DIGIT_GAP_ADVANCE   4
#define DEBUG_SETTINGS_WIN_COUNT_ADD 0x1d4
#define ENTRY_PLTT_BUTTON_OFF     0x1000
#define ENTRY_PLTT_BUTTON_ON      0x2000
#define ENTRY_PLTT_LABEL_NORMAL   0x3000
#define ENTRY_PLTT_LABEL_SELECTED 0x4000
#define ENTRY_PLTT_OPTION_OFF     0x5000
#define ENTRY_PLTT_OPTION_ON      0x6000

struct dScEntry_c : dScene_c {
    struct icon_c : dThIcon_c {
        icon_c();
        ~icon_c();
        virtual void Behavior();
        virtual void Render();

        void Place(int, int, s16, s16);
    };

    struct graphCallback_c;

    typedef void (dScEntry_c::*Step)();
    struct StepSet {
        Step enter;
        Step behavior;
        Step render;
    };

    dEntObj_c *mEntObj;
    Step mEnterStep;
    Step mBehaviorStep;
    Step mRenderStep;
    const StepSet *mPendingSteps;
    icon_c mIcons[9];
    OamAnimation mOamAnimations[4];
    struct WaitingWork {
        s32 playerWaitTicks;
        s32 wavePhase;
        s32 waveDelay;
        s32 syncTicks;
    };
    s32 mStepDelay;
    union {
        s32 mStepWork[4];
        WaitingWork mWaiting;
        s32 mSawLoadSignal;
        s32 mPlayerSelectReady;
    };
    s32 mSoundHandle;
    u8 mResultLeaderFlags[4];
    u8 mIconCount;
    u8 mSelectedIcon;
    u8 mStepPhase;
    u8 mFadeBrightness;
    u8 mFadeTick;
    u8 mIsFading;
    u8 pad_286;
    u8 mDisconnectHideMask;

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
    void UpdateSessionStart();
    void EnterSessionStart();
    void UpdateSoloStart();
    void EnterSoloStart();
    void UpdateSoloConfirm();
    void EnterSoloConfirm();
    void RenderRecruitText();
    void UpdateRecruit();
    void EnterRecruit();
    void RenderIcons();
    void SetSlotBorderPalette(int, int);
    void RenderPlayerScores();

    dScEntry_c();

    virtual ~dScEntry_c();

    virtual s32 InitResources();
    virtual bool BeforeInitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();
};

inline dScEntry_c::dScEntry_c() : mEnterStep(0), mBehaviorStep(0), mRenderStep(0) {}

extern dScEntry_c::StepSet EntryPlayerSelectIntroSteps;
extern dScEntry_c::StepSet EntryCourseSelectSteps;
extern dScEntry_c::StepSet EntryMatchLoadingSteps;
extern dScEntry_c::StepSet EntryDelaySteps;
extern dScEntry_c::StepSet EntryFadeOutSteps;
extern dScEntry_c::StepSet sEntryQuitMessageSteps;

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
    void *compressedBg2Screen;
    dScEntry_c *entryScene;
    s32 bg2ScreenBase;

    graphCallback_c();
    virtual int GraphCallback2();

    void Init(dScEntry_c *, int);
    void SetBg2ScreenBase(int);
    void QueueBg2Screen(void *);
};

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
