#ifndef DWIPE_C_H
#define DWIPE_C_H

#define WIPE_STATE_IDLE    0
#define WIPE_STATE_OPENING 1
#define WIPE_STATE_OPEN    2
#define WIPE_STATE_CLOSING 3
#define WIPE_STATE_CLOSED  4
#define WIPE_TYPE_STAR   0
#define WIPE_TYPE_FADE   1
#define WIPE_TYPE_CIRCLE 2
#define WIPE_STAR_FRAMES 45
#define WIPE_FRAMES      60
#include "engine/display/fader_color.h"

#ifdef __cplusplus
struct dWipe_c : dFdColor_c {
    u8  unusedFlag;

    u8  needsCleanup;
    s32 state;
    s32 type;

    s32 pendingType;
    s32 wipeInterp;
    s32 wipeSpeed;
    s32 wipeAccel;

    u8 typePending;

    dWipe_c();

    virtual ~dWipe_c();
    virtual void AdvanceFade();

    virtual int SetBackwardTime(u32 frames, u32);
    virtual int SetForwardTime(u32 frames, u32);
    virtual int  IsAtStart();
    virtual int  IsAtEnd();
    virtual int  IsBetweenStartAndEnd();
    virtual void SetToEnd();
    virtual void SetToStart();

    int SetType(int type);
    void Reset();
    void BuildCircleTable();
    void BuildStarTable();
    void BuildTable();
    void EnableWindows();
    void DisableWindows();
};

typedef char dWipe_c_size_must_be_0x2c[sizeof(dWipe_c) == 0x2c ? 1 : -1];

extern dWipe_c gSceneWipe;
#endif

#endif
