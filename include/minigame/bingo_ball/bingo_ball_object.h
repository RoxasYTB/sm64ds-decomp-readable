#ifndef CMGSMARTBALL_OBJECT_C_H
#define CMGSMARTBALL_OBJECT_C_H
#include "base_types.h"
#include "engine/math/vector_2d.h"

struct dScMgSmartball_c;
struct Vector2;

struct cMgSmartball_object_c {
    virtual void save_snapshot();
    virtual void Update();
    virtual void restore_initial();

    int point_in_triangle(Vector2 *p, Vector2 *q0, Vector2 *q1, Vector2 *q2);
    void set_vel(Vector2 *v);

    dScMgSmartball_c *mp_manager; 

    Vector2 m_current;
    Vector2 m_snapshot;
    Vector2 m_initial;            
    Vector2 m_vel;                

    s32 m_radius;                 

    s32 m_index;       

    u8  m_is_active;    

    cMgSmartball_object_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_object_c() {}
};

typedef char CMgSmartballObjectCSizeMustBe0x34[sizeof(cMgSmartball_object_c) == 0x34 ? 1 : -1];

#endif
