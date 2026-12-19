#ifndef DMGTRMPOBJADAPTER_C_H
#define DMGTRMPOBJADAPTER_C_H

#include "base_types.h"

struct dMgTrmpObjAdapter_c {
    dMgTrmpObjAdapter_c();
    ~dMgTrmpObjAdapter_c()
    { }

    virtual Vector3* get_pos() = 0;
    virtual Vector3* get_prev_pos() = 0;
    virtual Vector3* get_velocity() = 0;
    virtual int is_active() = 0;
    virtual void clear();

    Vector3 m_contact_normal;
    s32 m_contact_offset;
    s32 m_contact_half_width;
    u16 m_contact;
    u8 pad_1a[0x2];
};

struct dMgTrmpRingObjAdapter_c : dMgTrmpObjAdapter_c {
    dMgTrmpRingObjAdapter_c();
    ~dMgTrmpRingObjAdapter_c()
    { }

    virtual void clear();

    u8 pad_1c[0x4];
    u16 m_item_hit_count;
    s16 m_item_push_count;
};

typedef char DMgTrmpObjAdapterCSizeMustBe0x1c[sizeof(dMgTrmpObjAdapter_c) == 0x1c ? 1 : -1];
typedef char DMgTrmpRingObjAdapterCSizeMustBe0x24[sizeof(dMgTrmpRingObjAdapter_c) == 0x24 ? 1 : -1];

#endif
