#ifndef SPL_PARTICLE_VIEWS_H
#define SPL_PARTICLE_VIEWS_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"

struct ScaleAnim;
struct SPLColorAnim;
struct AlphaAnim;
struct SPLTexAnim;
struct SPLTexture;

typedef struct PtclData {
    u32 emissionType : 4;
    u32 drawType : 2;
    u32 circleAxis : 2;
    u32 hasScaleAnim : 1;
    u32 hasColorAnim : 1;
    u32 hasAlphaAnim : 1;
    u32 hasTexAnim : 1;
    u32 hasRotation : 1;
    u32 randomInitAngle : 1;
    u32 : 2;
    u32 hasChildResource : 1;
    u32 polygonRotAxis : 2;
    u32 polygonReferencePlane : 1;
    u32 : 12;
    int rate;
    int emitRadius;
    u16 axis[3];
    u16 color;
    int callbackParam;
    int callbackVelocity;
    int callbackScale;
    s16 aspectRatio;
    char pad_22[2];
    s16 minRotation;
    s16 maxRotation;
    char pad_28[2];
    u16 particleLifetime;
    u8 scaleRandom;
    u8 lifetimeRandom;
    u8 velocityRandom;
    char pad_2f[1];
    u8 emitInterval;
    u8 baseAlpha;
    char pad_32[1];
    u8 texture;
    u32 loopFrames : 8;
    u32 dbbScale : 16;
    u32 textureTileCountS : 2;
    u32 textureTileCountT : 2;
    u32 : 4;
} PtclData;

typedef struct PtclChildFlags {
    u16 : 3;
    u16 rotationType : 2;
    u16 : 1;
    u16 useChildColor : 1;
    u16 drawType : 2;
    u16 polygonRotAxis : 2;
    u16 polygonReferencePlane : 1;
    u16 : 4;
} PtclChildFlags;

typedef struct PtclChild {
    PtclChildFlags flags;
    s16 spread;
    s16 endScale;
    u16 lifetime;
    u8 velocityRatio;
    u8 scaleRatio;
    u16 color;
    u8 count;
    u8 pad_0d[2];
    u8 texture;
    u32 textureTileCountS : 2;
    u32 textureTileCountT : 2;
    u32 : 28;
} PtclChild;

typedef struct PtclDef {
    PtclData *data;
    struct ScaleAnim *scaleAnim;
    struct SPLColorAnim *colorAnim;
    struct AlphaAnim *alphaAnim;
    struct SPLTexAnim *texAnim;
    PtclChild *child;
} PtclDef;

typedef struct PolygonIDs {
    u32 min : 6;
    u32 max : 6;
    u32 current : 6;
    u32 : 14;
} PolygonIDs;

typedef struct ParticleList {
    struct ParticleElement *head;
    int count;
} ParticleList;

typedef struct ParticleSystem {
    void *next;
    void *previous;
    ParticleList particles;
    ParticleList particles2;
    PtclDef *mDefinition;
    int callbackFlags;

    Vector3 position;
    VecFx32 velocity;
    u16 age;
    s16 callbackValue;
    VecFx16 direction;
    char pad_42[2];
    int emitRadius;
    int callbackParam;
    int callbackVelocity;
    int callbackScale;
    u16 particleLifetime;
    char pad_56[2];
    u8 emitInterval;
    u8 baseAlpha;
    char pad_5a[2];
    Vector3s basisU;
    Vector3s basisV;
    void *callback;
    int m6c;
    int m70;
    PolygonIDs polygonIDs;
} ParticleSystem;

typedef struct Visibility {
    u16 baseAlpha : 5;
    u16 animAlpha : 5;
    u16 : 6;
} Visibility;

typedef struct ParticleElement {
    struct ParticleElement *next;
    struct ParticleElement *previous;
    Vector3 basePosition;
    VecFx32 offset;
    VecFx32 velocity;
    u16 lifetime;
    u16 age;
    int scale;
    s16 animScale;
    u16 angle;
    s16 angularSpeed;
    u16 color;
    u16 loopTimeFactor;
    u16 lifeRateFactor;
    Visibility visibility;
    u8 texture;
} ParticleElement;

typedef struct ManagerView {
    char pad_00[0x20];
    struct SPLTexture *mTextures;
    char pad_24[0x30 - 0x24];
    u32 mPolygonAttr;
    ParticleSystem *mCurrentSystem;
    MtxFx43 *mDrawMatrix;
} ManagerView;

struct TrackingRecord;

#ifdef __cplusplus
extern "C" {
#endif

void ParticleTrack_Clear(char *self);
void Particle_UpdateTracking(void *sys, struct TrackingRecord *buf, int count, unsigned int mask, void *cb);

#ifdef __cplusplus
}
#endif

#endif
