#ifndef OV007_MODEL_H
#define OV007_MODEL_H

#include "base_types.h"
#include "engine/math/matrix_types.h"

struct ModelComponents;
struct BCA_File;
struct BTA_File;
struct BTP_File;

#define ANIM_STATE_PLAYING 0
#define ANIM_STATE_HELD    1
#define ANIM_STATE_STOPPED 2
#define ANIM_LOOP_ONCE      0
#define ANIM_LOOP_WRAP      1
#define ANIM_LOOP_PING_PONG 2
#define ANIM_SPEED_NORMAL   0x1000

typedef struct Ov007AnimPlayer {
    s32 state;

    s32 loopMode;

    s32 flags;

    volatile s16 anim;

    s16 prevAnim;
    u16 frame;
    u16 frameCount;

    s32 framePos;
    s32 speed;
#ifdef __cplusplus
    static Ov007AnimPlayer *Create(void);
    void Reset();
    void Start(int anim, int loopMode, int frameCount, int startFrame, int speed);
    void Update();
#endif
} Ov007AnimPlayer;

#define OV007_MODEL_HALF_RATE_FILL 0x02
#define OV007_MODEL_CROSSFADE      0x04
#define OV007_MODEL_SKIP_TEXPAL    0x08

typedef struct Ov007Model {
    struct ModelComponents *model;

    union Matrix4x3 *transforms;

    union Matrix4x3 *nextTransforms;
    void *blendBuffer;
    s32 numBoneAnims;
    struct BCA_File **boneAnims;
    Ov007AnimPlayer *boneAnim;
    s32 numTexSrtAnims;
    struct BTA_File **texSrtAnims;
    Ov007AnimPlayer *texSrtAnim;
    s32 numTexSeqAnims;
    struct BTP_File **texSeqAnims;
    Ov007AnimPlayer *texSeqAnim;
    Vector3 pos;
    Vector3 scale;
    u16 rotX;
    u16 rotY;
    u16 rotZ;
    char pad_52[2];

    union Matrix4x3 matrix;

    s32 *materialTexParams;
    Ov007AnimPlayer *blendAnim;

    s16 blendFrames;
    s16 blendFrameCount;
    char pad_90[4];

    s32 visible;

    s32 animTick;

    s32 flags;
} Ov007Model;

typedef char Ov007AnimPlayer_size_must_be_0x1c[sizeof(Ov007AnimPlayer) == 0x1c ? 1 : -1];
typedef char Ov007Model_size_must_be_0xa0[sizeof(Ov007Model) == 0xa0 ? 1 : -1];

#endif
