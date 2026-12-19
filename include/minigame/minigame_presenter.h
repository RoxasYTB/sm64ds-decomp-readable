#ifndef PRESENTER_H
#define PRESENTER_H

#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_blended.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_texture_srt.h"

struct MinigamePresenter {
    typedef void (MinigamePresenter::*state_fn)();

    MinigamePresenter();
    ~MinigamePresenter();

    int load();
    void track_stylus();
    void refresh_frame();
    void draw_self();
    int is_idle();
    int is_anim_done();
    void reset_pose();
    void play_idle();
    void run_idle();
    void play_match();
    void state_win();
    void play_miss();
    void state_mistake();
    void play_cheer();
    void state_surprised_then_smile();
    void play_lose();
    void state_lose_start();
    void play_cheer_loop();
    void state_surprised_then_idle();
    void update_matrix();

    void (MinigamePresenter::*m_state)();

    dExtBlendAnmModel_c m_face;
    dExtSimpleModel_c m_back;
    dExtAnmTexPat_c m_tex_seq;
    dExtAnmTexSRT_c m_tex_anim;
    ModelFileRef m_face_model;
    ModelFileRef m_back_model;
    AnimationFileRef m_wait_anim;
    AnimationFileRef m_mistake_anim;
    AnimationFileRef m_win_anim;
    AnimationFileRef m_lose_anim;
    AnimationFileRef m_lose_start_anim;
    AnimationFileRef m_lose_end_anim;
    AnimationFileRef m_smile_anim;
    AnimationFileRef m_surprised_anim;
    TexPatternFileRef m_wait_tex_seq;
    TexPatternFileRef m_mistake_tex_seq;
    TexPatternFileRef m_win_tex_seq;
    TexPatternFileRef m_lose_tex_seq;
    TexPatternFileRef m_lose_start_tex_seq;
    TexPatternFileRef m_lose_end_tex_seq;
    TexPatternFileRef m_smile_tex_seq;
    TexPatternFileRef m_surprised_tex_seq;
    FxVec3 m_pos;
    s32 m_sway[4];

    s32 m_touch_x;
    s32 m_touch_y;
    s32 m_touch_locked;
    s32 m_quiet;
};

typedef char PresenterSizeMustBe0x1ac[sizeof(MinigamePresenter) == 0x1ac ? 1 : -1];

#endif
