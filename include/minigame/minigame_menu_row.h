#ifndef MGMENUROW_H
#define MGMENUROW_H
#include "base_types.h"

struct MgRecordDefaults {
    s32 v[5];
};

struct MgEntry {
    u16 id;
    u16 pad;
    s32 sceneParam;

    s32 scoringMode;

    s32 scoreCap;

    s32 ownRecords;
    MgRecordDefaults recordDefaults;
    s32 musicTrack;
    s32 musicMode;

    s32 level;
};
typedef char MgEntry_size_must_be_0x34[sizeof(MgEntry) == 0x34 ? 1 : -1];

#endif
