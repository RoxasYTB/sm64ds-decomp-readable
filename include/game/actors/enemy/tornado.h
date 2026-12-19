#ifndef DATOR_C_H
#define DATOR_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/model/model_texture_srt.h"

struct daTor_c : dActor_c {
    dCcAc_c md_cc_ac_c;

    dBgCh_Actr m_with_mesh_clsn;

    dExtAnmModel_c m_anm_model;

    dExtAnmTexSRT_c m_texture_transformer;

    dActor_c *m_caught_actor;

    Vector3 m_home_pos;
    s32 m_chase_range;             

    u16 m_state_timer;             

    u16 m_unused_timer;                 
    u16 m_chase_timer;             

    s16 m_angle_to_home;            

    s16 m_angle_to_player;          
    s16 m_spin_phase;              

    s32 m_state;                  
    u8  m_trigger_count;           

    u8  pad_361[0x3];
    s32 m_particle_handle0;        

    s32 m_particle_handle1;
    s32 m_sound_handle;            

    virtual ~daTor_c();

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();

    void update_spin(s32 scale);
    void State2();
    void State1();
    void State0();
};

typedef char DaTorCSizeMustBe0x370[sizeof(daTor_c) == 0x370 ? 1 : -1];

#endif
