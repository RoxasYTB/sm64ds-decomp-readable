#ifndef DMGSTATE_C_H
#define DMGSTATE_C_H

#include "base_types.h"

enum MgSharedState {
    MG_STATE_ROUND_CLEAR = 0,
    MG_STATE_NEXT_ROUND = 1,
    MG_STATE_ROUND_BANNER5 = 2,
    MG_STATE_RETRY_PROMPT = 3,
    MG_STATE_WIN = 4,
    MG_STATE_LOSE = 5,
    MG_STATE_LOSE_RESUME = 6,
    MG_STATE_DRAW = 7,
    MG_STATE_TIE = 8,
    MG_STATE_ROUND_CLEAR_TOP = 9,
    MG_STATE_RETRY_PROMPT_B = 10,
    MG_STATE_SCORE_THEN_ROUND = 11,
    MG_STATE_RETRY_PROMPT_WIDE = 12,
    MG_STATE_RETRY_PROMPT_WIDE_B = 13,
    MG_STATE_DIGITS_THEN_ROUND = 14,
    MG_STATE_BANNER_E_THEN_ROUND = 15,
    MG_STATE_RESULTS = 16,
    MG_STATE_RESULTS_NEW_RECORD = 17,
    MG_STATE_GAME_OVER = 18,
    MG_STATE_FINISHED = 19
};

struct dMgState_c {
    typedef void (dMgState_c::*Callback)();

    Callback mEnter;
    Callback mBehavior;
    Callback mRender;
    s32 mState;
    s32 mTimer;
    s32 mUnusedValue;
    s32 mSuspended; 

    dMgState_c();
    void Render();
    void Behavior();
    void SetState(s32 state);

    void DrawRecordTable();
    void DrawScoreDigits();
    void DrawScore();
    void Finished_Update();
    void Finished_Enter();
    void GameOver_Update();
    void GameOver_Enter();
    void ResultsNewRecord_Update();
    void ResultsNewRecord_Enter();
    void Results_Update();
    void Results_Enter();
    void BannerEThenRound_Enter();
    void UpdateFadeThenResume();
    void DigitsThenRound_Enter();
    void UpdateRetryPrompt();
    void RetryPromptWideB_Enter();
    void RetryPromptWide_Enter();
    void ScoreThenRound_Update();
    void ScoreThenRound_Enter();
    void RetryPromptB_Update();
    void RetryPromptB_Enter();
    void RoundClearTop_Update();
    void RoundClearTop_Enter();
    void UpdateWaitThenResume();
    void Tie_Enter();
    void Draw_Enter();
    void UpdateAfterHidden();
    void LoseResume_Update();
    void LoseResume_Enter();
    void UpdateGameOverToMenu();
    void Lose_Update();
    void Lose_Enter();
    void Win_Update();
    void Win_Enter();
    void UpdateRetryFadeOut();
    void RetryPrompt_Update();
    void RetryPrompt_Enter();
    void RoundBanner5_Update();
    void RoundBanner5_Enter();
    void NextRound_Update();
    void NextRound_Enter();
    void RoundClear_Update();
    void RoundClear_Enter();
};

typedef char dMgState_c_size_must_be_0x28[
    sizeof(dMgState_c) == 0x28 ? 1 : -1];

#endif
