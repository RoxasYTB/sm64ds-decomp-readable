#ifndef NNSYS_SND_FADER_H
#define NNSYS_SND_FADER_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct NNSSndFader {
    int origin;
    int target;
    int counter;
    int frame;
} NNSSndFader;

#ifdef __cplusplus
}
#endif

#endif
