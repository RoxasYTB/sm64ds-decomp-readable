#ifndef CMGSMARTBALL_OBJECT_C_H
#define CMGSMARTBALL_OBJECT_C_H
#include "base_types.h"
#include "engine/math/vector_2d.h"

struct dScMgSmartball_c;
struct Vector2;

struct cMgSmartball_object_c {
    virtual void SaveSnapshot();
    virtual void Update();
    virtual void RestoreInitial();

    int PointInTriangle(Vector2 *p, Vector2 *q0, Vector2 *q1, Vector2 *q2);
    void SetVel(Vector2 *v);

    dScMgSmartball_c *mpManager; 

    Vector2 mCurrent;
    Vector2 mSnapshot;
    Vector2 mInitial;            
    Vector2 mVel;                

    s32 mRadius;                 

    s32 mIndex;       

    u8  mIsActive;    

    cMgSmartball_object_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_object_c() {}
};

typedef char cMgSmartball_object_c_size_must_be_0x34[sizeof(cMgSmartball_object_c) == 0x34 ? 1 : -1];

#endif
