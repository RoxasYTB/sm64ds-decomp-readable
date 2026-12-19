#ifndef MASCOT_H
#define MASCOT_H

#include "base_types.h"
#include "engine/model/model_blended.h"
#include "minigame/minigame_mascot_walker.h"

struct MinigameMascot {
    MinigameMascot();
    ~MinigameMascot();

    void load();
    void refresh_frame();
    void draw_self();
    void update_matrix();
    void turn_to_face(int* src);
    void stop_looking();

    ModelFileRef m_model_file;
    AnimationFileRef m_wait_anim_file;

    dExtBlendAnmModel_c m_model;
    FxVec3 m_look_target;
    FxVec3 m_pos;
    s16 m_rot[3];
    u8 pad_9e[0x4];
    s16 m_head_pitch;
    s16 m_head_yaw;
    u8 pad_a6[0x2];
    s32 m_looking;
};

typedef char MascotSizeMustBe0xac[sizeof(MinigameMascot) == 0xac ? 1 : -1];

#endif
