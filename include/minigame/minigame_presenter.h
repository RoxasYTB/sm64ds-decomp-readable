#ifndef PRESENTER_H
#define PRESENTER_H

#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_blended.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_texture_srt.h"

struct Presenter {
    typedef void (Presenter::*state_fn)();

    Presenter();
    ~Presenter();

    int load();
    void track_stylus();
    void Update();
    void Draw();
    int is_idle();
    int is_anim_done();
    void reset_pose();
    void play_idle();
    void StateIdle();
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

    void (Presenter::*m_state)();

    dExtBlendAnmModel_c m_face;
    dExtSimpleModel_c m_back;
    dExtAnmTexPat_c m_tex_seq;
    dExtAnmTexSRT_c m_tex_anim;
    ModelFile m_face_model;
    ModelFile m_back_model;
    AnimFile m_wait_anim;
    AnimFile m_mistake_anim;
    AnimFile m_win_anim;
    AnimFile m_lose_anim;
    AnimFile m_lose_start_anim;
    AnimFile m_lose_end_anim;
    AnimFile m_smile_anim;
    AnimFile m_surprised_anim;
    TexSeqFile m_wait_tex_seq;
    TexSeqFile m_mistake_tex_seq;
    TexSeqFile m_win_tex_seq;
    TexSeqFile m_lose_tex_seq;
    TexSeqFile m_lose_start_tex_seq;
    TexSeqFile m_lose_end_tex_seq;
    TexSeqFile m_smile_tex_seq;
    TexSeqFile m_surprised_tex_seq;
    Vector3 m_pos;
    s32 m_sway[4];

    s32 m_touch_x;
    s32 m_touch_y;
    s32 m_touch_locked;
    s32 m_quiet;
};

typedef char PresenterSizeMustBe0x1ac[sizeof(Presenter) == 0x1ac ? 1 : -1];

#endif
