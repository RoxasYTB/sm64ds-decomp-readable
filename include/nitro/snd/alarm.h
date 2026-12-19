#ifndef NITRO_SND_ALARM_H
#define NITRO_SND_ALARM_H

typedef void (*SNDAlarmCallback)(void *);

#ifdef __cplusplus
extern "C" {
#endif

void SND_AlarmInit(void);

#ifdef __cplusplus
}
#endif

#endif
