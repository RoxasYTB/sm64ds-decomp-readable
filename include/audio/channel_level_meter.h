#ifndef PRIVATE_ARM9_A0F90_CHANNEL_MEASURE_H
#define PRIVATE_ARM9_A0F90_CHANNEL_MEASURE_H

typedef struct ChannelLevelReply {
    short result;
    unsigned short channel;
} ChannelLevelReply;

typedef void (*ChannelMeasureCallback)(ChannelLevelReply*);

#ifdef __cplusplus
extern "C" {
#endif

extern ChannelMeasureCallback g_channel_measure_callback;

void channel_measure_start(void*, ChannelMeasureCallback);

#ifdef __cplusplus
}
#endif

#endif
