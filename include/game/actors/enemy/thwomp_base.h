#ifndef DADSNBASE_C_H
#define DADSNBASE_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_shadow.h"

struct SharedFilePtr;
struct CLPSBlock;

struct DsnBaseFileTable {
    SharedFilePtr* model;
    SharedFilePtr* collision;
    CLPSBlock* clps;
    SharedFilePtr* texAnim;
    int shadow_extent_x;
    int shadow_extent_z;
};

typedef char DsnBaseFileTableSizeMustBe0x18[sizeof(DsnBaseFileTable) == 0x18 ? 1 : -1];

struct daDsnBase_c : dBgActor_c {
    DsnBaseFileTable* m_file_table;
    dExtAnmTexPat_c m_texture_sequence;
    dExtShadowModel_c m_shadow_model;

    Matrix4x3 m_shadow_mtx;
    s32 m_rise_y;
    s32 m_ground_y;
    s32 m_state;
    s16 m_turn_target_angle;
    u8 m_timer;
    u8 m_land_count;

    virtual ~daDsnBase_c()
    { }

    virtual s32 init_resources() = 0;
    virtual s32 behavior() = 0;

    virtual s32 cleanup_resources();
    virtual s32 render();

    s32 init();

    void state_rise();
    void state_hover();
    void state_slam();
    void state_rest();
    void state_recover();
    void update_drop_shadow();
    int wake_near_yoshi_egg();
};

typedef char DaDsnBaseCSizeMustBe0x3a0[sizeof(daDsnBase_c) == 0x3a0 ? 1 : -1];

#endif

#endif
