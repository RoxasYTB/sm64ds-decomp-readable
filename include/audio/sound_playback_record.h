#ifndef SOUNDPLAYERRECORD_H
#define SOUNDPLAYERRECORD_H
#include "base_types.h"
#include "nnsys/fnd/nns_foundation.h"

struct SoundPlayerRecord {
    NNSFndList m_lists[2];
    u32 m_playable_seq_count;
};

typedef char SoundPlayerRecordSizeMustBe0x1c[
    sizeof(struct SoundPlayerRecord) == 0x1c ? 1 : -1];

#endif
