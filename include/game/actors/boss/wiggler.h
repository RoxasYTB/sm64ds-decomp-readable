#ifndef DAHANACHAN_C_H
#define DAHANACHAN_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_material_anim.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor_position.h"

struct daHanachan_c : dEnemyBase_c {
    struct State {
        void (daHanachan_c::*m_init)();
        void (daHanachan_c::*m_main)();
        const char *m_name;
    };

    dExtAnmModel_c m_anm_models[5];
    dExtAnmMaterial_c m_material_changers[5];
    dExtAnmTexPat_c m_texture_sequences[5];
    Vector3 m_segment_pos[5];
    Vector3 m_segment_scale[5];
    Vector3s m_segment_rot[5];
    u8  pad_462[0x2];
    s32 m_segment_spacing[5];
    dCcAcPos_c md_cc_cs1[5];
    dCcAcPos_c md_cc_cs2[5];
    s16 m_segment_bounce_phase[5];
    u8  m_segment_bounce_timer[5];
    u8  pad_707[0x1];
    dBgCh_Actr m_with_mesh_clsn;

    s32 m_state;
    daPly_c *m_player;
    Vector3 m_home_pos;
    s16 m_target_angle_y;
    u8  m_state_timer;
    u8  m_health;
    u8  m_death_delay;
    u8  m_death_segment;
    u8  m_intro_done;
    u8  m_falling;
    u8  m_defeated;
    u8  m_drive_camera;
    u8  mStarID;
    u8  m_star_track_id;
    void *m_particle;

    virtual ~daHanachan_c();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    void state_damage_start_main();
    void state_damage_start_init();
    void state_damage_wait_main();
    void state_damage_wait_init();
    void state_damage_stop_main();
    void state_damage_stop_init();
    void state_dead_main();
    void state_dead_init();
    void state_damage_talk_main();
    void state_damage_talk_init();
    void state_damage_main();
    void state_damage_init();
    void state_move_main();
    void state_move_init();
    void state_move_start_main();
    void state_move_start_init();
    void state_move_stop_main();
    void state_move_stop_init();
    void state_demo_call_main();
    void state_demo_call_init();
    void state_demo_wait_main();
    void state_demo_wait_init();
    void set_state(int state);
    void exec_state();
    int  is_stomped_by(dCcAcPos_c *cyl, dActor_c *actor);
    void handle_player_hits();
    void update_segments();
    void update_segment_models();
};

typedef char DaHanachanCSizeMustBe0x8e8[sizeof(struct daHanachan_c) == 0x8e8 ? 1 : -1];

#endif
