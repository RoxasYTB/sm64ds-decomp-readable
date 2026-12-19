#ifndef BCA_FILE_H
#define BCA_FILE_H

#include "base_types.h"

struct BCA_Channel {
    u8 shift;
    u8 animated;
    u16 index;
};

struct BCA_BoneTrack {
    struct BCA_Channel scale[3];
    struct BCA_Channel rotation[3];
    struct BCA_Channel translation[3];
};

struct BCA_File {
    u8 pad_00[2];
    u16 numFrames;
    u8 looping;
    u8 pad_05[3];
    s32 *scaleValues;
    s16 *rotationValues;
    s32 *translationValues;
    struct BCA_BoneTrack *boneTracks;
};

#endif
