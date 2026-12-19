#ifndef DAOBJFLOATBOARD_C_H
#define DAOBJFLOATBOARD_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

#ifdef __cplusplus

struct SharedFilePtr;
struct CLPSBlock;

struct DaObjFloatBoardCResources {
    SharedFilePtr *model;
    SharedFilePtr *collision;
    CLPSBlock *clps;
};

typedef char
    DaObjFloatBoardCResourcesSizeMustBe0x0c[sizeof(DaObjFloatBoardCResources) == 0x0c ? 1
                                                                                              : -1];

struct daObjFloatBoard_c : dBgActor_c {
    s32 m_rest_pos_x;
    s32 m_water_y;
    s32 m_rest_pos_z;
    DaObjFloatBoardCResources *m_file_table;
    s32 m_sink_offset;
    s32 m_bob_offset;
    s16 m_bob_phase;
    u8 pad_33a[0x2];
    dActor_c *m_rider;
    u8 pad_340[0x2];
    u16 m_rider_timeout;
    s32 m_fallback_water_y;

    virtual ~daObjFloatBoard_c() {}

    int cleanup_resources();
    int Behavior();
    s32 Render();
    void update_model_matrix();
    int update_water_y();

    int init_resources_from(DaObjFloatBoardCResources *resources);
    void on_stood_on(dActor_c *rider);
    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);

    virtual int init_resources() = 0;
};

typedef char DaObjFloatBoardCSizeMustBe0x348[sizeof(daObjFloatBoard_c) == 0x348 ? 1 : -1];

#endif

#endif
