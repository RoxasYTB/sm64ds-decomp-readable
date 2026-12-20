#ifndef CMGSMARTBALL_OBJECT_C_H
#define CMGSMARTBALL_OBJECT_C_H
#include "base_types.h"
#include "engine/math/vector_2d.h"

struct dScMgSmartball_c;
struct FxVec2;

struct cMgSmartball_object_c {
    virtual void save_snapshot();
    virtual void refresh_frame();
    virtual void restore_initial();

    int point_in_triangle(FxVec2* p, FxVec2* q0, FxVec2* q1, FxVec2* q2);
    void set_vel(FxVec2* velocity);

    dScMgSmartball_c* mp_manager;

    FxVec2 m_current;
    FxVec2 m_snapshot;
    FxVec2 m_initial;
    FxVec2 m_vel;

    s32 m_radius;

    s32 m_index;

    u8 m_is_active;

    cMgSmartball_object_c(dScMgSmartball_c* manager, int index, FxVec2 pos);
    ~cMgSmartball_object_c()
    { }
};

typedef char CMgSmartballObjectCSizeMustBe0x34[sizeof(cMgSmartball_object_c) == 0x34 ? 1 : -1];

#endif
