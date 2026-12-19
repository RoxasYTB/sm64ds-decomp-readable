#ifndef CMGSMARTBALL_PROPELLER_C_H
#define CMGSMARTBALL_PROPELLER_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_propeller_c : cMgSmartball_object_c {
    virtual void save_snapshot();
    virtual void refresh_frame();
    virtual void restore_initial();
    cMgSmartball_propeller_c(dScMgSmartball_c* manager, int index, FxVec2 pos);
    ~cMgSmartball_propeller_c()
    { }

    int hit_test(FxVec2* pos);
    void rebuild_verts();

    s16 m_angle;
    s16 m_spin_speed_target;

    s16 m_spin_speed;

    struct PropellerHitVertex {
        s32 x, y;
    };
    PropellerHitVertex m_vertices[8];
};

typedef char CMgSmartballPropellerCollisionVertexSizeMustBe0x8
        [sizeof(cMgSmartball_propeller_c::PropellerHitVertex) == 0x8 ? 1 : -1];
typedef char CMgSmartballPropellerCSizeMustBe0x78[sizeof(cMgSmartball_propeller_c) == 0x78 ? 1 : -1];

#endif
