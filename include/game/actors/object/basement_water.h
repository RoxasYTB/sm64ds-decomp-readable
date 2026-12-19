#ifndef DAOBJC0WATER_C_H
#define DAOBJC0WATER_C_H

#include "game/actor/terrain_actor.h"
#include "engine/model/model_texture_srt.h"

struct daObjC0Water_c : dBgActor_c {
    virtual ~daObjC0Water_c() {}

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();

    u8  pad_31e[0x2];
    dExtAnmTexSRT_c m_texture_transformer;          
    s32 m_lowered_y;                                

    u32 m_sound_id;                                 
    u16 m_sound_timer;                              
    u8  m_was_just_drained;                          
};

typedef char DaObjC0WaterCSizeMustBe0x340[sizeof(daObjC0Water_c) == 0x340 ? 1 : -1];

#endif
