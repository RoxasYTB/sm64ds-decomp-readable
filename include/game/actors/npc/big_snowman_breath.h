#ifndef DASNMBTH_C_H
#define DASNMBTH_C_H

#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_position.h"
#include "engine/math/matrix_types.h"

struct daPly_c;

struct SnowmanBreathParticle {
    dCcPos_c m_collider;
    u32 mParticleID;
    Vector3 m_pos;
    u8 m_pad4_c[0xc];
    s16 m_angle_x;
    s16 m_angle_y;
    s16 m_angle_z;
    u8 m_timer;
    u8 m_pad5_f;

    SnowmanBreathParticle();
    ~SnowmanBreathParticle();

    void HitPlayer();
    void check_snowman();
    void update_position();
    void Render();
    void Behavior();
    int try_spawn(daPly_c &player);
};

typedef char SnowmanBreathParticleSizeMustBe0x60[
    sizeof(SnowmanBreathParticle) == 0x60 ? 1 : -1];

struct daSnmBth_c : dActor_c {
    static const int PARTICLE_NUM = 50;
    SnowmanBreathParticle m_particles[PARTICLE_NUM];
    Matrix4x3 m_inv_model_mat;
    daPly_c *m_talk_player;
    s32 m_talk_timer;
    u32 m_sound_handle;
    u8 m_talk_done;
    u8 m_pad13_d1;
    u8 m_talk_state;
    u8 m_next_particle;

    virtual ~daSnmBth_c();

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();
    virtual void on_pending_destroy();

    int is_player_in_range();
};

typedef char SnowmanBreathSizeMustBe0x13d4[
    sizeof(daSnmBth_c) == 0x13d4 ? 1 : -1];

#endif
