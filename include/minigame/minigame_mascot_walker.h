#ifndef MASCOTWALKER_H
#define MASCOTWALKER_H

#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_blended.h"
#include "engine/model/model_shadow.h"

struct WalkPath;

struct MinigameMascotWalker {
    typedef void (MinigameMascotWalker::*state_fn)();

    MinigameMascotWalker();
    ~MinigameMascotWalker();

    void load();
    void refresh_frame();
    void draw_self();
    void update_matrix();
    void start_next_path();
    void state_walk();
    void start_pause();
    void state_pause();

    ModelFileRef m_model_file;
    AnimationFileRef m_pause_anim_file;
    AnimationFileRef m_walk_anim_file;

    dExtBlendAnmModel_c m_model;
    dExtShadowModel_c m_shadow;
    WalkPath* m_path;
    void (MinigameMascotWalker::*m_state)();

    FxVec3 m_scale;
    FxVec3 m_pos;
    FxVec3 m_dir;
    s32 m_path_point;
    s32 m_path_index;
    s16 m_angle_x;
    s16 m_angle_y;
    s16 m_angle_z;
    s16 m_target_angle;

    s16 m_head_angle;

    s16 m_state_timer;
    s32 m_paused;
};

typedef char MascotWalkerSizeMustBe0xf8[sizeof(MinigameMascotWalker) == 0xf8 ? 1 : -1];

#endif
