#ifndef MASCOTWALKER_H
#define MASCOTWALKER_H

#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_blended.h"
#include "engine/model/model_shadow.h"

struct WalkPath;

struct MascotWalker {
    typedef void (MascotWalker::*state_fn)();

    MascotWalker();
    ~MascotWalker();

    void Load();
    void Update();
    void Draw();
    void update_matrix();
    void start_next_path();
    void state_walk();
    void start_pause();
    void state_pause();

    ModelFile m_model_file;
    AnimFile m_pause_anim_file;
    AnimFile m_walk_anim_file;

    dExtBlendAnmModel_c m_model;
    dExtShadowModel_c m_shadow;
    WalkPath *m_path;
    void (MascotWalker::*m_state)();

    Vector3 m_scale;
    Vector3 m_pos;
    Vector3 m_dir;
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

typedef char MascotWalkerSizeMustBe0xf8[sizeof(MascotWalker) == 0xf8 ? 1 : -1];

#endif
