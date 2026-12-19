#ifndef CMGSMARTBALL_WING_C_H
#define CMGSMARTBALL_WING_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_wing_c : cMgSmartball_object_c {
    virtual void save_snapshot();
    virtual void refresh_frame();
    virtual void restore_initial();
    cMgSmartball_wing_c(dScMgSmartball_c* manager, int index, FxVec2 pos);
    ~cMgSmartball_wing_c()
    { }

    int is_settled();
    void fire_trigger();
    void rebuild_verts();
    int hit_test(FxVec2* pos);

    s16 m_angle;
    s32 m_trigger_time;
    s32 m_trigger_phase;
    u8 m_trigger_flag;
    u8 pad_03d[0x3];
    s32 m_trigger_count;

    u8 m_angle_settled;

    u8 pad_045[3];

    struct PropellerHitVertex {
        s32 x, y;
    };
    PropellerHitVertex m_vertices[8];
};

typedef char CMgSmartballWingCollisionVertexSizeMustBe0x8
        [sizeof(cMgSmartball_wing_c::PropellerHitVertex) == 0x8 ? 1 : -1];
typedef char CMgSmartballWingCSizeMustBe0x88[sizeof(cMgSmartball_wing_c) == 0x88 ? 1 : -1];

#endif
