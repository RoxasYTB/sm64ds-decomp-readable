#ifndef PRIVATE_ARM9_A0F90_CHANNEL_MEASURE_H
#define PRIVATE_ARM9_A0F90_CHANNEL_MEASURE_H

typedef struct ChannelMeasureReply {
    short result;
    unsigned short channel;
} ChannelMeasureReply;

typedef void (*ChannelMeasureCallback)(ChannelMeasureReply *);

#ifdef __cplusplus
extern "C" {
#endif

extern ChannelMeasureCallback gChannelMeasureCallback;

void ChannelMeasure_Start(void *, ChannelMeasureCallback);

#ifdef __cplusplus
}
#endif

#endif
