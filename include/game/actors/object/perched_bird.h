#ifndef DASBIRD_C_H
#define DASBIRD_C_H

#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "game/actor/game_actor.h"
#include "engine/file/shared_file_ref.h"

struct daSBird_c : dActor_c {
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_model;
    FxVec3 m_target_pos;
    s16 m_target_pitch;
    s16 m_target_yaw;
    s16 m_bank;
    u8 pad_172[0x2];
    s32 m_fly_speed;
    u32 m_owner_id;
    s32 m_state;
    u8 m_is_leader;
    u8 pad_181[0x3];

    virtual ~daSBird_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();

    void state_spawn_flock();
    void state_wait_for_player();
    void state_launch_flock();
    void state_fly();
    void attach_to_leader(int);
};

extern ModelFileRef g_bird_model_file;
extern AnimationFileRef g_bird_fly_animation_file;

typedef char DaSBirdCSizeMustBe0x184[sizeof(daSBird_c) == 0x184 ? 1 : -1];

#endif
