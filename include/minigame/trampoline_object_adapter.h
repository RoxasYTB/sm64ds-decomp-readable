#ifndef DMGTRMPOBJADAPTER_C_H
#define DMGTRMPOBJADAPTER_C_H

#include "base_types.h"

struct dMgTrmpObjAdapter_c {
    dMgTrmpObjAdapter_c();
    ~dMgTrmpObjAdapter_c() {}

    virtual Vector3 *GetPos() = 0;
    virtual Vector3 *GetPrevPos() = 0;
    virtual Vector3 *GetVelocity() = 0;
    virtual int IsActive() = 0;
    virtual void Clear();

    Vector3 mContactNormal;
    s32 mContactOffset;
    s32 mContactHalfWidth;
    u16 mContact;
    u8 pad_1a[0x2];
};

struct dMgTrmpRingObjAdapter_c : dMgTrmpObjAdapter_c {
    dMgTrmpRingObjAdapter_c();
    ~dMgTrmpRingObjAdapter_c() {}

    virtual void Clear();

    u8 pad_1c[0x4];
    u16 mItemHitCount;
    s16 mItemPushCount;
};

typedef char dMgTrmpObjAdapter_c_size_must_be_0x1c[sizeof(dMgTrmpObjAdapter_c) == 0x1c ? 1 : -1];
typedef char
    dMgTrmpRingObjAdapter_c_size_must_be_0x24[sizeof(dMgTrmpRingObjAdapter_c) == 0x24 ? 1 : -1];

#endif
