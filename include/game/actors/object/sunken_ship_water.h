#ifndef DAOBJKSWATER_C_H
#define DAOBJKSWATER_C_H

#include "game/actor/terrain_actor.h"
#include "engine/model/model_texture_srt.h"

struct daObjKsWater_c : dBgActor_c {
    virtual ~daObjKsWater_c() {}

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();

    u8  pad_31e[0x2];
    dExtAnmTexSRT_c m_texture_transformer;          
    s32 m_original_pos_y;                            

    u8  m_chests_open;                              
    u8  pad_339[0x3];
    s32 m_sound_id;                                 
};

typedef char DaObjKsWaterCSizeMustBe0x340[sizeof(daObjKsWater_c) == 0x340 ? 1 : -1];

#endif
