#ifndef SOUNDPLAYERRECORD_H
#define SOUNDPLAYERRECORD_H
#include "types.h"
#include "nnsys/fnd.h"

struct SoundPlayerRecord {
    NNSFndList mLists[2];
    u32 mPlayableSeqCount;
};

typedef char SoundPlayerRecord_size_must_be_0x1c[
    sizeof(struct SoundPlayerRecord) == 0x1c ? 1 : -1];

#endif
