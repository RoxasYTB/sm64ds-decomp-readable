//cpp
/* dScMgBase_c keeps one of these by value and drives it once a frame: Behavior
 * counts the state timer down and calls the current state's per-frame handler,
 * Render calls the current state's draw handler, and SetState swaps both out.
 * Every handler is a pointer to a dMgState_c member, so the table below is a
 * table of member pointers rather than of plain function addresses.
 *

 *
 * mwccarm emits one .text section per function and lays them out in the reverse
 * of source order, so the functions are written here highest-ROM-address first.
 *
 * The cartridge proves the 0x28-byte layout, the twenty-entry enter table, the
 * construction order and the three callback roles. The class and member names
 * are inferred from the dMg* minigame family; see include/dMgState_c.h.
 *
 * Many states share one shape. The enter handler sets mTimer, shows a
 * graphic through Mg_ShowBanner and installs a
 * behavior. sMgNextBanner replaces the next such file index once;
 * 0x1d there means no override. The behavior waits for mTimer to run out
 * and for the scene's CanEndState(mState) to return nonzero, in several
 * states around a screen fade (SetForwardTime out, then SetBackwardTime
 * once the fader IsAtEnd). It then frees every graphics slot
 * (FreeGfxSlotsById(0x1d)), passes mState to the scene's CallStartRound and
 * returns the machine to idle (mState -1).
 */

#include "mg_number.h"
#include "ProfileId.h"

#define MG_STATE_CENTRE_X        0x80 /* middle of the 256x192 screen */
#define MG_STATE_CENTRE_Y        0x60
#define MG_STATE_SCREEN_HEIGHT   0xc0 /* one DS screen */
#define MG_STATE_FADE_FRAMES     0x1e /* scene fader, both directions */
#define MG_STATE_SOUND_FADE_FRAMES 0x3c /* music and sounds fade out over one second */
#define MG_STATE_SCENE_WIPE_TYPE 2
#define MG_STATE_HOLD_1S         60
#define MG_STATE_HOLD_2S         120
#define MG_STATE_HOLD_3S         180
#define MG_STATE_HOLD_5S         300
#define MG_STATE_RESULTS_Y       0x60  /* the results banner starts this far above the screen */
#define MG_STATE_NEXT_ROUND_FRAMES 15
#define MG_STATE_RESULT_WAIT     100   /* the win and lose banners wait until mTimer is below this */
#define MG_STATE_RETRY_WAIT_FRAMES 10
#define MG_STATE_HI_SCORE_Y      0x14
#define MG_STATE_COUNT           20    /* entries of sEnterTable */
#define MG_STATE_HUNDREDS_DX     4     /* x offsets (px) of the score digits and labels from sMgScoreDigitsX */
#define MG_STATE_TENS_DX         0x1c
#define MG_STATE_ONES_DX         0x2c
#define MG_STATE_LABEL_DX        0x24
#define MG_STATE_SUFFIX_DX       0x10
#define MG_STATE_TEXT_LABEL      3 /* entry of sMgStateTextSpritesByLanguage drawn left of the score digits */
#define MG_STATE_TEXT_SUFFIX     7 /* entry drawn right of the score digits */
#define MG_STATE_TOP_BANNER_Y    0x1c  /* banners placed on the top screen sit this far above it */
#define MG_STATE_BLINK_X         0xe0
#define MG_STATE_BLINK_Y         0xa0

#include "dMgState_c.h"
#include "dScMgBase_c.h"
#include "dScene_c.h"
#include "dWipe_c.h"
#include "OamAttr.h"
#include "PlayerInput.h"
#include "Sound.h"
#include "math/Approach.h"
#include "sound_data.h"
#include "mg_banner_ids.h"

extern "C" {
extern void FreeGfxSlotsById(int arg);
extern int GetGameLanguage(void);
extern void Mg_CommitRecords(void);
extern int Mg_GetSubmittedScore(void);
extern int Mg_IsNewRecord(void);
extern void Mg_RestoreMusic(void);
extern void Mg_PlayJingle(void *c);
extern void Mg_StartMusic(void);
extern void Mg_RenderSubSpriteMtx(OamAttr *a, int b, int c, struct Matrix2x2 *d);
extern int Mg_GetTopScreenYOffset(void);
extern int Mg_CheckBannerButton(int arg);
extern void Mg_ShowBanner(int c, int a1, int a2, int a3, int arg5, short arg6);
extern void Mg_DrawBigNumber(int a, int b, int c, int d, int e, int f, int g);
}
extern void StopMinigameMusicAndSounds(void *c);
extern void Mg_SetNextBanner(int);

extern void (dMgState_c::*__ptmf_null)(); /* the null member pointer */
extern dFdBrightness_c *gSceneFader;
extern int sMgTopScreenYOffset;
extern int sMgBannerButtonsArmed;
extern int gMgCoinsShowDelta;
extern int sMgCoinsDeltaShown;

int sMgScoreX = 0x80;
int sMgRecordBannerX = 0x80;
int sMgDrawBannerY = 0x58; /* px */
int sMgScoreDigitsX = 0x80;
int sMgWinBannerY = 0x60;
int sMgResultsBannerY = -MG_STATE_RESULTS_Y;
int sMgDrawBannerX = 0x80;
int sMgQuitX = 0x80;
int sMgScoreDigitsY = 0x80; /* px */
int sMgRetryBannerY = 0x28; /* px */
int sMgLoseBannerX = 0x80;
int sMgRecordBannerY = 0x60;
int sMgClearBannerX = 0x80;
int sMgClearBannerY = 0x60;
int sMgResultsBannerX = 0x80;
int sMgWinBannerX = 0x80;
int sMgLoseBannerY = 0x60;
int sMgRetryBannerX = 0x80;
int sMgPlayAgainY = 0x6c; /* px, the retry button */
int sMgScoreY = 0x60;
int sMgNextBanner = MG_BANNER_NONE;
int sMgQuitY = 0x9c; /* px, the quit button */
int sMgPlayAgainX = 0x80;
int sMgTopBannerY = 0x60;
int sMgTopBannerX = 0x80;
int sMgMainBannerY = 0x40; /* px */
int sMgMainBannerX = 0x80;
extern OamAttr *sMgTextSpritesEnglish[];
extern OamAttr *sMgTextSpritesSpanish[];
extern OamAttr *sMgTextSpritesFrench[];
extern OamAttr *sMgTextSpritesGerman[];
extern OamAttr *sMgTextSpritesItalian[];
OamAttr **sMgStateTextSpritesByLanguage[] = {
    sMgTextSpritesEnglish, sMgTextSpritesSpanish, sMgTextSpritesFrench,
    sMgTextSpritesGerman,  sMgTextSpritesItalian,
};

void Mg_ResetBannerLayout(void) {
    sMgClearBannerX = MG_STATE_CENTRE_X;
    sMgRecordBannerX = MG_STATE_CENTRE_X;
    sMgClearBannerY = MG_STATE_CENTRE_Y;
    sMgResultsBannerX = MG_STATE_CENTRE_X;
    sMgMainBannerX = MG_STATE_CENTRE_X;
    sMgRecordBannerY = MG_STATE_CENTRE_Y;
    sMgWinBannerX = MG_STATE_CENTRE_X;
    sMgWinBannerY = MG_STATE_CENTRE_Y;
    sMgLoseBannerX = MG_STATE_CENTRE_X;
    sMgLoseBannerY = MG_STATE_CENTRE_Y;
    sMgResultsBannerY = -MG_STATE_RESULTS_Y;
    sMgMainBannerY = 0x40; /* px */
    sMgDrawBannerY = 0x58; /* px */
    sMgRetryBannerY = 0x28; /* px */
    sMgPlayAgainY = 0x6c; /* px, the retry button */
    sMgQuitY = 0x9c; /* px, the quit button */
    sMgNextBanner = MG_BANNER_NONE;
    sMgBannerButtonsArmed = 1;
    sMgDrawBannerX = MG_STATE_CENTRE_X;
    sMgTopBannerX = MG_STATE_CENTRE_X;
    sMgTopBannerY = MG_STATE_CENTRE_Y;
    sMgRetryBannerX = MG_STATE_CENTRE_X;
    sMgPlayAgainX = MG_STATE_CENTRE_X;
    sMgQuitX = MG_STATE_CENTRE_X;
    sMgScoreX = MG_STATE_CENTRE_X;
    sMgScoreY = MG_STATE_CENTRE_Y;
    sMgScoreDigitsX = MG_STATE_CENTRE_X;
    sMgScoreDigitsY = 0x80; /* px */
}

dMgState_c::dMgState_c() : mState(-1), mTimer(0), mUnusedValue(0), mSuspended(0) {}

void dMgState_c::SetState(s32 state) {
    static Callback sEnterTable[MG_STATE_COUNT] = {
        &dMgState_c::RoundClear_Enter,       /*  0 */
        &dMgState_c::NextRound_Enter,        /*  1 */
        &dMgState_c::RoundBanner5_Enter,     /*  2 */
        &dMgState_c::RetryPrompt_Enter,      /*  3 */
        &dMgState_c::Win_Enter,              /*  4 */
        &dMgState_c::Lose_Enter,             /*  5 */
        &dMgState_c::LoseResume_Enter,       /*  6 */
        &dMgState_c::Draw_Enter,             /*  7 */
        &dMgState_c::Tie_Enter,              /*  8 */
        &dMgState_c::RoundClearTop_Enter,    /*  9 */
        &dMgState_c::RetryPromptB_Enter,     /* 10 */
        &dMgState_c::ScoreThenRound_Enter,   /* 11 */
        &dMgState_c::RetryPromptWide_Enter,  /* 12 */
        &dMgState_c::RetryPromptWideB_Enter, /* 13 */
        &dMgState_c::DigitsThenRound_Enter,  /* 14 */
        &dMgState_c::BannerEThenRound_Enter, /* 15 */
        &dMgState_c::Results_Enter,          /* 16 */
        &dMgState_c::ResultsNewRecord_Enter, /* 17 */
        &dMgState_c::GameOver_Enter,         /* 18 */
        &dMgState_c::Finished_Enter,         /* 19 */
    };

    mState = state;
    mEnter = sEnterTable[mState];
    mRender = 0;
    if (mEnter)
        (this->*mEnter)();
}

void dMgState_c::Behavior() {
    if (mState == -1)
        return;
    ApproachLinear(mTimer, 0, 1);
    if (mBehavior == 0)
        return;
    (this->*mBehavior)();
}

void dMgState_c::Render() {
    if (mState == -1)
        return;
    if (mRender == 0)
        return;
    (this->*mRender)();
}

void dMgState_c::RoundClear_Enter() {
    int prevId, id;
    mTimer = MG_STATE_HOLD_3S;
    prevId = sMgNextBanner;
    id = MG_BANNER_LEVEL_CLEAR;
    if (prevId != MG_BANNER_NONE) {
        sMgNextBanner = MG_BANNER_NONE;
        id = prevId;
    }
    Mg_ShowBanner(id, sMgClearBannerX, sMgClearBannerY, -1, -1, MG_BANNER_STYLE_AUTO);
    Mg_PlayJingle((void *)NCS_BGM_MINICLEAR);
    mBehavior = &dMgState_c::RoundClear_Update;
}

void dMgState_c::RoundClear_Update() {
    dScMgBase_c *scene = gMgScene;
    if (gSceneFader->IsAtEnd()) {
        gSceneFader->SetBackwardTime(MG_STATE_FADE_FRAMES, 0);
        FreeGfxSlotsById(MG_BANNER_NONE);
        Mg_RestoreMusic();
        Mg_StartMusic();
        scene->CallStartRound(mState);
        mTimer = 0;
        mState = -1;
        mUnusedValue = 0;
        mSuspended = 0;
    } else {
        if (mTimer != 0)
            return;
        if (gSceneFader->IsBetweenStartAndEnd())
            return;
        if (scene == 0)
            return;
        if (scene->CanEndState(mState) == 0)
            return;
        gSceneFader->SetForwardTime(MG_STATE_FADE_FRAMES, 0);
    }
}

void dMgState_c::NextRound_Enter() {
    mTimer = MG_STATE_NEXT_ROUND_FRAMES;
    mBehavior = &dMgState_c::NextRound_Update;
}

void dMgState_c::NextRound_Update() {
    if (gSceneFader->IsAtEnd() != 0) {
        dScMgBase_c *scene = gMgScene;
        if (scene == 0)
            return;
        if (scene->CanEndState(mState) == 0)
            return;
        gSceneFader->SetBackwardTime(MG_STATE_FADE_FRAMES, 0);
        FreeGfxSlotsById(MG_BANNER_NONE);
        scene->CallStartRound(mState);
        mTimer = 0;
        mState = -1;
        mUnusedValue = 0;
        mSuspended = 0;
    } else {
        if (mTimer != 0)
            return;
        if (gSceneFader->IsBetweenStartAndEnd() != 0)
            return;
        gSceneFader->SetForwardTime(MG_STATE_FADE_FRAMES, 0);
    }
}

void dMgState_c::RoundBanner5_Enter() {
    mTimer = MG_STATE_HOLD_3S;
    Mg_ShowBanner(MG_BANNER_HI_SCORE, sMgRecordBannerX, sMgRecordBannerY, -1, -1, MG_BANNER_STYLE_AUTO);
    Mg_PlayJingle((void *)NCS_BGM_MINIHISCORE);
    mBehavior = &dMgState_c::RoundBanner5_Update;
}

void dMgState_c::RoundBanner5_Update() {
    if (gSceneFader->IsAtEnd()) {
        dScMgBase_c *scene = gMgScene;
        if (scene == 0)
            return;
        if (scene->CanEndState(mState) == 0)
            return;
        gSceneFader->SetBackwardTime(MG_STATE_FADE_FRAMES, 0);
        FreeGfxSlotsById(MG_BANNER_NONE);
        Mg_RestoreMusic();
        Mg_StartMusic();
        scene->CallStartRound(mState);
        mTimer = 0;
        mState = -1;
        mUnusedValue = 0;
        mSuspended = 0;
    } else {
        if (mTimer != 0)
            return;
        if (gSceneFader->IsBetweenStartAndEnd() == 0)
            gSceneFader->SetForwardTime(MG_STATE_FADE_FRAMES, 0);
    }
}

void dMgState_c::RetryPrompt_Enter() {
    int prevId, id;
    mTimer = MG_STATE_HOLD_1S;
    prevId = sMgNextBanner;
    id = MG_BANNER_GAME_OVER;
    if (prevId != MG_BANNER_NONE) {
        sMgNextBanner = MG_BANNER_NONE;
        id = prevId;
    }
    Mg_ShowBanner(id, sMgMainBannerX, sMgMainBannerY, -1, -1, MG_BANNER_STYLE_AUTO);
    Mg_PlayJingle((void *)NCS_BGM_MINIOVER);
    mBehavior = &dMgState_c::RetryPrompt_Update;
}

void dMgState_c ::RetryPrompt_Update() {
    dFdBrightness_c *fader;
    if (Mg_CheckBannerButton(MG_BANNER_RETRY)) {
        fader = gSceneFader;
        fader->SetForwardTime(MG_STATE_FADE_FRAMES, 0);
        mBehavior = &dMgState_c::UpdateRetryFadeOut;
        return;
    }
    if (Mg_CheckBannerButton(MG_BANNER_QUIT) || Mg_CheckBannerButton(MG_BANNER_GIVE_UP)) {
        fader = gSceneFader;
        if (fader->IsBetweenStartAndEnd())
            return;
        dScene_c::SetFaders(&gSceneWipe);
        gSceneWipe.SetType(MG_STATE_SCENE_WIPE_TYPE);
        dScene_c::StartSceneFade(PROFILE_MINIGAME, 0, 0);
        StopMinigameMusicAndSounds((void *)MG_STATE_SOUND_FADE_FRAMES);
        return;
    }
    if (mTimer != 0)
        return;
    Mg_ShowBanner(MG_BANNER_RETRY, sMgPlayAgainX, sMgPlayAgainY, -1, -1, MG_BANNER_STYLE_AUTO);
    Mg_ShowBanner(MG_BANNER_QUIT, sMgQuitX, sMgQuitY, -1, -1, MG_BANNER_STYLE_AUTO);
}

void dMgState_c::UpdateRetryFadeOut() {
    if (gSceneFader->IsAtEnd() == 0)
        return;
    dScMgBase_c *scene = gMgScene;
    if (scene == 0)
        return;
    gSceneFader->SetBackwardTime(MG_STATE_FADE_FRAMES, 0);
    FreeGfxSlotsById(MG_BANNER_NONE);
    Mg_RestoreMusic();
    Mg_StartMusic();
    scene->CallStartRound(mState);
    mTimer = 0;
    mState = -1;
    mUnusedValue = 0;
    mSuspended = 0;
}

void dMgState_c::Win_Enter() {
    int prevId, id;
    mTimer = MG_STATE_HOLD_2S;
    prevId = sMgNextBanner;
    id = MG_BANNER_YOU_WIN;
    if (prevId != MG_BANNER_NONE) {
        sMgNextBanner = MG_BANNER_NONE;
        id = prevId;
    }
    Mg_ShowBanner(id, sMgWinBannerX, sMgWinBannerY, -1, -1, MG_BANNER_STYLE_AUTO);
    Sound::PlayBank2_2D(NCS_SE_MGM_CASINO_WIN);
    mBehavior = &dMgState_c::Win_Update;
}

void dMgState_c::Win_Update() {
    if (mTimer > MG_STATE_RESULT_WAIT)
        return;
    if (mTimer != 0)
        return;
    dScMgBase_c *scene = gMgScene;
    if (scene == 0)
        return;
    if (scene->CanEndState(mState) == 0)
        return;
    FreeGfxSlotsById(MG_BANNER_NONE);
    Mg_RestoreMusic();
    Mg_StartMusic();
    scene->CallStartRound(mState);
    mTimer = 0;
    mState = -1;
    mUnusedValue = 0;
    mSuspended = 0;
}

void dMgState_c::Lose_Enter() {
    mTimer = MG_STATE_HOLD_2S;
    Mg_ShowBanner(MG_BANNER_TOO_BAD, sMgLoseBannerX, sMgLoseBannerY, -1, -1, MG_BANNER_STYLE_AUTO);
    Sound::PlayBank2_2D(NCS_SE_MGM_CASINO_BAD);
    mBehavior = &dMgState_c::Lose_Update;
}

void dMgState_c::Lose_Update() {
    int state = mTimer;
    if (state > MG_STATE_RESULT_WAIT)
        return;
    dScMgBase_c *p = gMgScene;
    int a8 = (p != 0) ? p->mCredits : 0;
    if (a8 == 0) {
        if (state != 0)
            return;
        dScMgBase_c *q = gMgScene;
        if (q == 0)
            return;
        if (q->CanEndState(mState) == 0)
            return;
        gMgCoinsShowDelta = 0;
        sMgCoinsDeltaShown = 0;
        Mg_RestoreMusic();
        FreeGfxSlotsById(MG_BANNER_NONE);
        mTimer = MG_STATE_HOLD_3S;
        mBehavior = &dMgState_c::UpdateGameOverToMenu;
    } else {
        if (state != 0)
            return;
        dScMgBase_c *scene = gMgScene;
        if (scene == 0)
            return;
        if (scene->CanEndState(mState) == 0)
            return;
        FreeGfxSlotsById(MG_BANNER_NONE);
        Mg_RestoreMusic();
        Mg_StartMusic();
        scene->CallStartRound(mState);
        mTimer = 0;
        mState = -1;
        mUnusedValue = 0;
        mSuspended = 0;
    }
}

void dMgState_c::UpdateGameOverToMenu() {
    dFdBrightness_c *fader;
    int v = mTimer;
    if (v == MG_STATE_HOLD_3S - 1) { /* one frame after the 3 s hold starts */
        Mg_ShowBanner(MG_BANNER_GAME_OVER, sMgMainBannerX, sMgMainBannerY, -1, -1, MG_BANNER_STYLE_AUTO);
        Mg_PlayJingle((void *)NCS_BGM_MINIOVER);
        return;
    }
    if (v != 0)
        return;
    fader = gSceneFader;
    if (fader->IsBetweenStartAndEnd() != 0)
        return;
    dScene_c::SetFaders(&gSceneWipe);
    gSceneWipe.SetType(MG_STATE_SCENE_WIPE_TYPE);
    dScene_c::StartSceneFade(PROFILE_MINIGAME, 0, 0);
    StopMinigameMusicAndSounds((void *)MG_STATE_SOUND_FADE_FRAMES);
}

void dMgState_c::LoseResume_Enter() {
    mTimer = MG_STATE_HOLD_2S;
    Mg_ShowBanner(MG_BANNER_TOO_BAD, sMgLoseBannerX, sMgLoseBannerY, -1, -1, MG_BANNER_STYLE_AUTO);
    Sound::PlayBank2_2D(NCS_SE_MGM_CASINO_BAD);
    mBehavior = &dMgState_c::LoseResume_Update;
}

void dMgState_c::LoseResume_Update() {
    int v = mTimer;
    if (v > MG_STATE_RESULT_WAIT)
        return;
    if (v != 0)
        return;
    FreeGfxSlotsById(MG_BANNER_NONE);
    mBehavior = &dMgState_c::UpdateAfterHidden;
    mSuspended = 1;
    gMgCoinsShowDelta = 0;
    sMgCoinsDeltaShown = 0;
}

void dMgState_c::UpdateAfterHidden() {
    dScMgBase_c *g = gMgScene;
    int cond = g ? g->mCredits : 0;
    if (cond == 0) {
        g = gMgScene;
        if (!g)
            return;
        if (!g->CanEndState(mState))
            return;
        Mg_RestoreMusic();
        mTimer = MG_STATE_HOLD_3S;
        mBehavior = &dMgState_c::UpdateGameOverToMenu;
        return;
    }
    g = gMgScene;
    if (!g)
        return;
    if (!g->CanEndState(mState))
        return;
    Mg_RestoreMusic();
    Mg_StartMusic();
    g->CallStartRound(mState);
    mTimer = 0;
    mState = -1;
    mUnusedValue = 0;
    mSuspended = 0;
}

void dMgState_c::Draw_Enter() {
    mTimer = MG_STATE_HOLD_2S;
    Mg_ShowBanner(MG_BANNER_DRAW, sMgDrawBannerX, sMgDrawBannerY, -1, -1, MG_BANNER_STYLE_AUTO);
    mBehavior = &dMgState_c::UpdateWaitThenResume;
}

void dMgState_c::Tie_Enter() {
    mTimer = 0;
    mBehavior = &dMgState_c::UpdateWaitThenResume;
}

void dMgState_c::UpdateWaitThenResume() {
    dScMgBase_c *scene;
    if (mTimer != 0)
        return;
    scene = gMgScene;
    if (scene == 0)
        return;
    if (scene->CanEndState(mState) == 0)
        return;
    FreeGfxSlotsById(MG_BANNER_NONE);
    scene->CallStartRound(mState);
    mTimer = 0;
    mState = -1;
    mUnusedValue = 0;
    mSuspended = 0;
}

void dMgState_c::RoundClearTop_Enter() {
    int id;
    mTimer = MG_STATE_HOLD_3S;
    Mg_PlayJingle((void *)NCS_BGM_MINICLEAR);
    id = MG_BANNER_LEVEL_CLEAR;
    if (sMgNextBanner != MG_BANNER_NONE) {
        id = sMgNextBanner;
        sMgNextBanner = MG_BANNER_NONE;
    }
    Mg_ShowBanner(id, sMgTopBannerX, sMgTopBannerY - (sMgTopScreenYOffset + MG_STATE_SCREEN_HEIGHT), -1, -1, MG_BANNER_STYLE_FALL);
    mBehavior = &dMgState_c::RoundClearTop_Update;
}

void dMgState_c::RoundClearTop_Update() {
    if (mTimer != 0)
        return;
    dScMgBase_c *scene = gMgScene;
    if (scene == 0)
        return;
    if (scene->CanEndState(mState) == 0)
        return;
    FreeGfxSlotsById(MG_BANNER_NONE);
    Mg_RestoreMusic();
    Mg_StartMusic();
    scene->CallStartRound(mState);
    mTimer = 0;
    mState = -1;
    mUnusedValue = 0;
    mSuspended = 0;
}

void dMgState_c::RetryPromptB_Enter() {
    mTimer = MG_STATE_HOLD_3S;
    Mg_PlayJingle((void *)NCS_BGM_MINIOVER);
    Mg_ShowBanner(MG_BANNER_GAME_OVER, sMgRetryBannerX, sMgRetryBannerY, -1, -1, MG_BANNER_STYLE_DROP);
    mBehavior = &dMgState_c::RetryPromptB_Update;
}

void dMgState_c ::RetryPromptB_Update() {
    dFdBrightness_c *fader;
    if (Mg_CheckBannerButton(MG_BANNER_RETRY)) {
        fader = gSceneFader;
        fader->SetForwardTime(MG_STATE_FADE_FRAMES, 0);
        mBehavior = &dMgState_c::UpdateRetryFadeOut;
        return;
    }
    if (Mg_CheckBannerButton(MG_BANNER_QUIT) || Mg_CheckBannerButton(MG_BANNER_GIVE_UP)) {
        fader = gSceneFader;
        if (fader->IsBetweenStartAndEnd())
            return;
        dScene_c::SetFaders(&gSceneWipe);
        gSceneWipe.SetType(MG_STATE_SCENE_WIPE_TYPE);
        dScene_c::StartSceneFade(PROFILE_MINIGAME, 0, 0);
        StopMinigameMusicAndSounds((void *)MG_STATE_SOUND_FADE_FRAMES);
        return;
    }
    if (mTimer != 0)
        return;
    Mg_ShowBanner(MG_BANNER_RETRY, sMgPlayAgainX, sMgPlayAgainY, -1, -1, MG_BANNER_STYLE_AUTO);
    Mg_ShowBanner(MG_BANNER_GIVE_UP, sMgQuitX, sMgQuitY, -1, -1, MG_BANNER_STYLE_AUTO);
}

void dMgState_c::ScoreThenRound_Enter() {
    mTimer = MG_STATE_HOLD_3S;
    Mg_PlayJingle((void *)NCS_BGM_MINIHISCORE);
    mBehavior = &dMgState_c::ScoreThenRound_Update;
    mRender = &dMgState_c::DrawScore;
}

void dMgState_c::ScoreThenRound_Update() {
    if (gSceneFader->IsAtEnd()) {
        dScMgBase_c *scene = gMgScene;
        if (scene == 0)
            return;
        if (scene->CanEndState(mState) == 0)
            return;
        gSceneFader->SetBackwardTime(MG_STATE_FADE_FRAMES, 0);
        FreeGfxSlotsById(MG_BANNER_NONE);
        Mg_RestoreMusic();
        Mg_StartMusic();
        scene->CallStartRound(mState);
        mTimer = 0;
        mState = -1;
        mUnusedValue = 0;
        mSuspended = 0;
    } else {
        if (mTimer != 0)
            return;
        if (gSceneFader->IsBetweenStartAndEnd() == 0)
            gSceneFader->SetForwardTime(MG_STATE_FADE_FRAMES, 0);
    }
}

void dMgState_c::RetryPromptWide_Enter() {
    RetryPromptWideB_Enter();
}

void dMgState_c::RetryPromptWideB_Enter() {
    mTimer = MG_STATE_RETRY_WAIT_FRAMES;
    mBehavior = &dMgState_c::UpdateRetryPrompt;
}

void dMgState_c::UpdateRetryPrompt() {
    if (mTimer == 0) {
        if (Mg_CheckBannerButton(MG_BANNER_RETRY) != 0) {
            gSceneFader->SetForwardTime(MG_STATE_FADE_FRAMES, 0);
            mBehavior = &dMgState_c::UpdateRetryFadeOut;
            return;
        }
        if (Mg_CheckBannerButton(MG_BANNER_QUIT) == 0) {
            if (Mg_CheckBannerButton(MG_BANNER_GIVE_UP) == 0)
                return;
        }
        if (gSceneFader->IsBetweenStartAndEnd() != 0)
            return;
        dScene_c::SetFaders(&gSceneWipe);
        gSceneWipe.SetType(MG_STATE_SCENE_WIPE_TYPE);
        dScene_c::StartSceneFade(PROFILE_MINIGAME, 0, 0);
        StopMinigameMusicAndSounds((void *)MG_STATE_SOUND_FADE_FRAMES);
        return;
    }
    Mg_ShowBanner(MG_BANNER_RETRY, sMgPlayAgainX, sMgPlayAgainY, -1, -1, MG_BANNER_STYLE_AUTO);
    Mg_ShowBanner(MG_BANNER_QUIT, sMgQuitX, sMgQuitY, -1, -1, MG_BANNER_STYLE_AUTO);
    mTimer = 0;
}

void dMgState_c::DigitsThenRound_Enter() {
    mTimer = MG_STATE_HOLD_3S;
    Mg_ShowBanner(MG_BANNER_HI_SCORE, sMgRecordBannerX, sMgRecordBannerY, -1, -1, MG_BANNER_STYLE_AUTO);
    Mg_PlayJingle((void *)NCS_BGM_MINIHISCORE);
    mBehavior = &dMgState_c::UpdateFadeThenResume;
    mRender = &dMgState_c::DrawScoreDigits;
}

void dMgState_c::UpdateFadeThenResume() {
    if (gSceneFader->IsAtEnd()) {
        dScMgBase_c *scene = gMgScene;
        if (scene == 0)
            return;
        if (scene->CanEndState(mState) == 0)
            return;
        gSceneFader->SetBackwardTime(MG_STATE_FADE_FRAMES, 0);
        Mg_RestoreMusic();
        Mg_StartMusic();
        scene->CallStartRound(mState);
        FreeGfxSlotsById(MG_BANNER_NONE);
        mTimer = 0;
        mState = -1;
        mUnusedValue = 0;
        mSuspended = 0;
    } else {
        if (mTimer != 0)
            return;
        if (gSceneFader->IsBetweenStartAndEnd() == 0)
            gSceneFader->SetForwardTime(MG_STATE_FADE_FRAMES, 0);
    }
}

void dMgState_c::BannerEThenRound_Enter() {
    mTimer = MG_STATE_HOLD_1S;
    Mg_ShowBanner(MG_BANNER_TIME_OVER, sMgMainBannerX, sMgMainBannerY, -1, -1, MG_BANNER_STYLE_AUTO);
    Mg_PlayJingle((void *)NCS_BGM_MINIOVER);
    mBehavior = &dMgState_c::UpdateFadeThenResume;
}

void dMgState_c::Results_Enter() {
    if (Mg_IsNewRecord()) {
        ResultsNewRecord_Enter();
        return;
    }
    Mg_ShowBanner(MG_BANNER_RESULT_HI_SCORE, MG_STATE_CENTRE_X, MG_STATE_HI_SCORE_Y, -1, -1, MG_BANNER_STYLE_AUTO);
    mTimer = MG_STATE_HOLD_2S;
    mBehavior = &dMgState_c::Results_Update;
    mRender = &dMgState_c::DrawRecordTable;
    Mg_CommitRecords();
}

void dMgState_c::Results_Update() {
    int ok;
    if (mTimer != 0)
        return;
    ok = 0;
    if (gTouchInfo[gActivePlayerSlot].held != 0) {
        if (gTouchInfo[gActivePlayerSlot].edge != 0)
            ok = 1;
    }
    if (ok == 0)
        return;
    Sound_PlayBank2_2D(NCS_SE_SYS_TITLE_BUTTON);
    FreeGfxSlotsById(MG_BANNER_RESULT_HI_SCORE);
    mRender = __ptmf_null;
    RetryPromptWide_Enter();
}

void dMgState_c::ResultsNewRecord_Enter() {
    Mg_ShowBanner(MG_BANNER_RESULT_HI_SCORE, MG_STATE_CENTRE_X, MG_STATE_HI_SCORE_Y, -1, -1, MG_BANNER_STYLE_AUTO);
    mTimer = MG_STATE_HOLD_5S;
    mBehavior = &dMgState_c::ResultsNewRecord_Update;
    mRender = &dMgState_c::DrawRecordTable;
    Mg_CommitRecords();
}

void dMgState_c::ResultsNewRecord_Update() {
    int idx;
    int flag;
    dScMgBase_c *scene;
    int v;
    int s;
    int id;

    if (mTimer == 0) {
        idx = gActivePlayerSlot;
        flag = 0;
        if (gTouchInfo[idx].held != 0) {
            if (gTouchInfo[idx].edge != 0)
                flag = 1;
        }
        if (flag != 0) {
            FreeGfxSlotsById(MG_BANNER_RESULT_HI_SCORE);
            Sound_PlayBank2_2D(NCS_SE_SYS_TITLE_BUTTON);
            mRender = __ptmf_null;
            RetryPromptWide_Enter();
        }
    }

    if (mTimer != MG_STATE_HOLD_3S)
        return;

    scene = gMgScene;
    if (scene) {
        scene->OnNewRecord();
    }

    id = MG_BANNER_HI_SCORE;
    v = sMgNextBanner;
    if (v != MG_BANNER_NONE) {
        sMgNextBanner = MG_BANNER_NONE;
        id = v;
    }

    s = sMgResultsBannerY;
    if (s < 0)
        s -= Mg_GetTopScreenYOffset();

    Mg_ShowBanner(id, sMgResultsBannerX, s, -1, -1, MG_BANNER_STYLE_AUTO);
    Mg_PlayJingle((void *)NCS_BGM_MINIHISCORE);
}

void dMgState_c::GameOver_Enter() {
    mTimer = MG_STATE_HOLD_3S;
    Mg_ShowBanner(MG_BANNER_GAME_OVER, sMgMainBannerX, sMgMainBannerY, -1, -1, MG_BANNER_STYLE_AUTO);
    Mg_PlayJingle((void *)NCS_BGM_MINIOVER);
    mBehavior = &dMgState_c::GameOver_Update;
}

void dMgState_c::GameOver_Update() {
    int x = mTimer;
    dScMgBase_c *g = gMgScene;
    if (x != 0) {
        int ok = 0;
        if (gTouchInfo[gActivePlayerSlot].held) {
            if (gTouchInfo[gActivePlayerSlot].edge)
                ok = 1;
        }
        if (ok == 0)
            return;
    }
    if (g->CanEndState(mState) == 0)
        return;
    mRender = __ptmf_null;
    FreeGfxSlotsById(MG_BANNER_NONE);
    if (Mg_IsNewRecord() != 0) {
        ResultsNewRecord_Enter();
        return;
    }
    Results_Enter();
}

void dMgState_c::Finished_Enter() {
    int prevId, id;
    mTimer = MG_STATE_HOLD_3S;
    prevId = sMgNextBanner;
    id = MG_BANNER_LEVEL_CLEAR;
    if (prevId != MG_BANNER_NONE) {
        sMgNextBanner = MG_BANNER_NONE;
        id = prevId;
    }
    Mg_ShowBanner(id, sMgClearBannerX, sMgClearBannerY, -1, -1, MG_BANNER_STYLE_AUTO);
    Mg_PlayJingle((void *)NCS_BGM_MINICLEAR);
    mBehavior = &dMgState_c::Finished_Update;
}

void dMgState_c::Finished_Update() {
    int x = mTimer;
    dScMgBase_c *g = gMgScene;
    if (x != 0) {
        int ok = 0;
        if (gTouchInfo[gActivePlayerSlot].held) {
            if (gTouchInfo[gActivePlayerSlot].edge)
                ok = 1;
        }
        if (ok == 0)
            return;
    }
    if (g->CanEndState(mState) == 0)
        return;
    mRender = __ptmf_null;
    FreeGfxSlotsById(MG_BANNER_NONE);
    if (Mg_IsNewRecord() != 0) {
        ResultsNewRecord_Enter();
        return;
    }
    Results_Enter();
}

void dMgState_c::DrawScore() {
    int r;
    if (gMgScene == 0)
        return;
    r = Mg_GetSubmittedScore();
    Mg_DrawBigNumber(sMgScoreX, sMgScoreY, r, -1, -1, 0, 0);
}

void dMgState_c::DrawScoreDigits() {
    unsigned int r;
    int idx;

    if (gMgScene == 0)
        return;

    r = Mg_GetSubmittedScore();
    Mg_DrawBigNumber(sMgScoreDigitsX + MG_STATE_HUNDREDS_DX, sMgScoreDigitsY, r / 100, -1, -1, MG_BIGNUM_END, 0); /* hundreds digit */

    r = Mg_GetSubmittedScore();
    Mg_DrawBigNumber(sMgScoreDigitsX + MG_STATE_TENS_DX, sMgScoreDigitsY, r % 100 / 10, -1, -1, MG_BIGNUM_END, 0); /* tens digit */

    r = Mg_GetSubmittedScore();
    Mg_DrawBigNumber(sMgScoreDigitsX + MG_STATE_ONES_DX, sMgScoreDigitsY, r % 10, -1, -1, MG_BIGNUM_END, 0); /* ones digit */

    idx = GetGameLanguage();
    Mg_RenderSubSpriteMtx(sMgStateTextSpritesByLanguage[idx][MG_STATE_TEXT_LABEL], sMgScoreDigitsX - MG_STATE_LABEL_DX,
                          sMgScoreDigitsY, 0);

    idx = GetGameLanguage();
    Mg_RenderSubSpriteMtx(sMgStateTextSpritesByLanguage[idx][MG_STATE_TEXT_SUFFIX], sMgScoreDigitsX + MG_STATE_SUFFIX_DX,
                          sMgScoreDigitsY, 0);
}

void dMgState_c::DrawRecordTable() {
    dScMgBase_c *scene = gMgScene;
    if (scene == 0)
        return;
    scene->DrawRecordTable();
    if (mTimer > 0)
        return;
    scene->DrawBlinkSprite(MG_STATE_BLINK_X, MG_STATE_BLINK_Y); /* bottom-right corner of the screen */
}

void Mg_PlaceBannersOnTopScreen(void) {
    int v1 = -MG_STATE_TOP_BANNER_Y - Mg_GetTopScreenYOffset();
    sMgWinBannerX = MG_STATE_CENTRE_X;
    sMgWinBannerY = v1;
    {
        int v2 = -MG_STATE_TOP_BANNER_Y - Mg_GetTopScreenYOffset();
        sMgLoseBannerX = MG_STATE_CENTRE_X;
        sMgLoseBannerY = v2;
    }
    {
        int v3 = -MG_STATE_TOP_BANNER_Y - Mg_GetTopScreenYOffset();
        sMgDrawBannerX = MG_STATE_CENTRE_X;
        sMgDrawBannerY = v3;
        sMgResultsBannerX = MG_STATE_CENTRE_X;
        sMgResultsBannerY = -MG_STATE_TOP_BANNER_Y;
        sMgMainBannerX = MG_STATE_CENTRE_X;
        sMgMainBannerY = MG_STATE_CENTRE_Y;
    }
}

void Mg_ResetRecordBannerPos(void) {
    sMgResultsBannerX = MG_STATE_CENTRE_X;
    sMgResultsBannerY = -MG_STATE_TOP_BANNER_Y;
}

void Mg_SetPerfectBanner(void) {
    Mg_SetNextBanner(MG_BANNER_PERFECT);
}

void Mg_SetNextBanner(int v) {
    sMgNextBanner = v;
}
