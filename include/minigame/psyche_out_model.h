#ifndef DMG3DESPMODEL_C_H
#define DMG3DESPMODEL_C_H

#include "engine/model/model_animated.h"
#include "engine/model/model_texture_pattern.h"
#include "minigame/psyche_out_anim_set.h"

struct DMg3DEspModelC {
    typedef void (DMg3DEspModelC::*MachineState)();

    DMg3DEspModelC();
    ~DMg3DEspModelC();

    void reset_transform();
    void render();
    void behavior();
    void reset();
    int init_resources();

    void idle();
    void Hit();
    void start_hit();
    void intro();
    void start_intro();
    void state_waiting();
    void start_wait();

    s32 m_unused_pos_x;
    s32 m_unused_pos_y;
    s32 m_unused_pos_z;
    dExtAnmModel_c m_anm_model;
    dExtAnmTexPat_c m_texture_sequence;
    DMg3DEspAnimSetC m_anim_set;
    u32 m_particle_sys;
    s32 m_show_sparks;
    s32 m_muted;
    MachineState m_state;
    s16 m_texture_frame;
    u8 m_polygon_id;
    u8 pad_21b;
};

typedef char DMg3DEspModelCSizeMustBe0x21c[sizeof(DMg3DEspModelC) == 0x21c ? 1 : -1];

#endif
