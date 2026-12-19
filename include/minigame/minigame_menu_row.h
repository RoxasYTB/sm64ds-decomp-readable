#ifndef MGMENUROW_H
#define MGMENUROW_H
#include "base_types.h"

struct MgRecordDefaults {
    s32 v[5];
};

struct MgEntry {
    u16 id;
    u16 pad;
    s32 scene_param;

    s32 scoring_mode;

    s32 score_cap;

    s32 own_records;
    MgRecordDefaults record_defaults;
    s32 music_track;
    s32 music_mode;

    s32 level;
};
typedef char MgEntrySizeMustBe0x34[sizeof(MgEntry) == 0x34 ? 1 : -1];

#endif
