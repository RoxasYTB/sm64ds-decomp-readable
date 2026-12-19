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

struct DMgStateC {
    typedef void (DMgStateC::*Callback)();

    Callback m_enter;
    Callback m_behavior;
    Callback m_render;
    s32 m_state;
    s32 m_timer;
    s32 m_unused_value;
    s32 m_suspended; 

    DMgStateC();
    void Render();
    void Behavior();
    void set_state(s32 state);

    void draw_record_table();
    void draw_score_digits();
    void draw_score();
    void finished_update();
    void finished_enter();
    void game_over_update();
    void game_over_enter();
    void results_new_record_update();
    void results_new_record_enter();
    void results_update();
    void results_enter();
    void banner_e_then_round_enter();
    void update_fade_then_resume();
    void digits_then_round_enter();
    void update_retry_prompt();
    void retry_prompt_wide_b_enter();
    void retry_prompt_wide_enter();
    void score_then_round_update();
    void score_then_round_enter();
    void retry_prompt_b_update();
    void retry_prompt_b_enter();
    void round_clear_top_update();
    void round_clear_top_enter();
    void update_wait_then_resume();
    void tie_enter();
    void draw_enter();
    void update_after_hidden();
    void lose_resume_update();
    void lose_resume_enter();
    void update_game_over_to_menu();
    void lose_update();
    void lose_enter();
    void win_update();
    void win_enter();
    void update_retry_fade_out();
    void retry_prompt_update();
    void retry_prompt_enter();
    void round_banner5_update();
    void round_banner5_enter();
    void next_round_update();
    void next_round_enter();
    void round_clear_update();
    void round_clear_enter();
};

typedef char DMgStateCSizeMustBe0x28[
    sizeof(DMgStateC) == 0x28 ? 1 : -1];

#endif
