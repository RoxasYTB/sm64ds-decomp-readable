#ifndef NNSYS_SND_PLAYER_H
#define NNSYS_SND_PLAYER_H

#include "base_types.h"
#include "nnsys/fnd/nns_foundation.h"
#include "nnsys/snd/nns_sound_fader.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct NNSSndSeqPlayer {
    struct NNSSndHandle* handle;
    void* player;
    void* heap;
    NNSFndLink playerLink;
    NNSFndLink prioLink;
    NNSSndFader fader;
    u8 status;
    u8 startFlag;
    u8 pauseFlag;
    u8 prepareFlag;
    u32 commandTag;
    u16 seqType;
    u16 pad2;
    u16 seqNo;
    u16 seq_arc_index;
    u8 player_no;
    u8 prio;
    s16 volume;
    u8 initVolume;
    u8 extVolume;
    u16 pad3_;
} NNSSndSeqPlayer;

typedef char NNSSndSeqPlayerSizeMustBe0x44[sizeof(NNSSndSeqPlayer) == 0x44 ? 1 : -1];

typedef struct NNSSndHandle {
    NNSSndSeqPlayer* player;
} NNSSndHandle;

void NNS_SndPlayerSetVolume(NNSSndHandle* handle, int volume);
void NNS_SndPlayerSetInitialVolume(NNSSndHandle* handle, int volume);
void NNS_SndPlayerMoveVolume(NNSSndHandle* handle, int targetVolume, int frames);
void NNS_SndPlayerSetChannelPriority(NNSSndHandle* handle, int priority);
void NNS_SndPlayerSetTrackMute(NNSSndHandle* handle, int track_bit_mask, int flag);
void NNS_SndPlayerSetTrackVolume(NNSSndHandle* handle, int track_bit_mask, int volume);
void NNS_SndPlayerSetTrackPitch(NNSSndHandle* handle, int track_bit_mask, int pitch);
void NNS_SndPlayerSetTrackPan(NNSSndHandle* handle, int track_bit_mask, int pan);
void NNS_SndPlayerSetTrackModDepth(NNSSndHandle* handle, int track_bit_mask, int depth);
void NNS_SndPlayerSetTrackModSpeed(NNSSndHandle* handle, int track_bit_mask, int speed);
void NNS_SndPlayerSetTempoRatio(NNSSndHandle* handle, int ratio);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void NNS_SndHandleInit(NNSSndHandle* handle);
void NNS_SndHandleReleaseSeq(NNSSndHandle* handle);
void NNS_SndPlayerStopSeq(NNSSndHandle* handle, int fade);
int NNS_SndArcPlayerStartSeqArc(void* handle, u32 seqArcNo, int index);

#ifdef __cplusplus
}
#endif

#endif
