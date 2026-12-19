#ifndef BCA_FILE_H
#define BCA_FILE_H

#include "base_types.h"

struct BCAChannel {
    u8 shift;
    u8 animated;
    u16 index;
};

struct BCABoneTrack {
    struct BCAChannel scale[3];
    struct BCAChannel rotation[3];
    struct BCAChannel translation[3];
};

struct BCAFile {
    u8 pad_00[2];
    u16 num_frames;
    u8 looping;
    u8 pad_05[3];
    s32* scale_values;
    s16* rotation_values;
    s32* translation_values;
    struct BCABoneTrack* bone_tracks;
};

#endif
