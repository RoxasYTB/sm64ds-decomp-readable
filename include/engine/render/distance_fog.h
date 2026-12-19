#ifndef FOG_H
#define FOG_H
#include "base_types.h"

struct DistanceFog {
    u8 m_density[0x20];
    u8 m_enabled;
    u8 m_shift;
    u16 m_offset;
    u16 m_color;
    u8 pad_026[0x2];
#ifdef __cplusplus
    void init(unsigned short, fx32, fx32);
#endif
};

typedef char FogSizeMustBe0x28[sizeof(struct DistanceFog) == 0x28 ? 1 : -1];
typedef struct DistanceFog DistanceFog;

#endif
