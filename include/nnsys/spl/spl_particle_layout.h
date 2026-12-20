#ifndef SPL_PARTICLE_VIEWS_H
#define SPL_PARTICLE_VIEWS_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"

struct ScaleAnim;
struct SplColorAnim;
struct AlphaAnim;
struct SplTexAnim;
struct SplTexture;

typedef struct SplParticleData {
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
    int emit_radius;
    u16 axis[3];
    u16 color;
    int callback_param;
    int callback_velocity;
    int callback_scale;
    s16 aspect_ratio;
    char pad_22[2];
    s16 minRotation;
    s16 maxRotation;
    char pad_28[2];
    u16 particle_lifetime;
    u8 scaleRandom;
    u8 lifetimeRandom;
    u8 velocityRandom;
    char pad_2f[1];
    u8 emit_interval;
    u8 base_alpha;
    char pad_32[1];
    u8 texture;
    u32 loopFrames : 8;
    u32 dbbScale : 16;
    u32 textureTileCountS : 2;
    u32 textureTileCountT : 2;
    u32 : 4;
} SplParticleData;

typedef struct SplChildFlags {
    u16 : 3;
    u16 rotationType : 2;
    u16 : 1;
    u16 useChildColor : 1;
    u16 drawType : 2;
    u16 polygonRotAxis : 2;
    u16 polygonReferencePlane : 1;
    u16 : 4;
} SplChildFlags;

typedef struct SplChildDef {
    SplChildFlags flags;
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
} SplChildDef;

typedef struct SplParticleDef {
    SplParticleData* data;
    struct ScaleAnim* scaleAnim;
    struct SplColorAnim* colorAnim;
    struct AlphaAnim* alphaAnim;
    struct SplTexAnim* texAnim;
    SplChildDef* child;
} SplParticleDef;

typedef struct SplPolygonIds {
    u32 min : 6;
    u32 max : 6;
    u32 current : 6;
    u32 : 14;
} SplPolygonIds;

typedef struct SplParticleList {
    struct SplElement* head;
    int count;
} SplParticleList;

typedef struct SplSystem {
    void* next;
    void* previous;
    SplParticleList particles;
    SplParticleList particles2;
    SplParticleDef* m_definition;
    int callback_flags;

    FxVec3 position;
    VecFx32 velocity;
    u16 age;
    s16 callback_value;
    VecFx16 direction;
    char pad_42[2];
    int emit_radius;
    int callback_param;
    int callback_velocity;
    int callback_scale;
    u16 particle_lifetime;
    char pad_56[2];
    u8 emit_interval;
    u8 base_alpha;
    char pad_5a[2];
    ShortVec3 basisU;
    ShortVec3 basisV;
    void* callback;
    int spare_a;
    int spare_b;
    SplPolygonIds polygon_ids;
} SplSystem;

typedef struct SplVisibility {
    u16 base_alpha : 5;
    u16 animAlpha : 5;
    u16 : 6;
} SplVisibility;

typedef struct SplElement {
    struct SplElement* next;
    struct SplElement* previous;
    FxVec3 base_position;
    VecFx32 offset;
    VecFx32 velocity;
    u16 lifetime;
    u16 age;
    int scale;
    s16 anim_scale;
    u16 angle;
    s16 angular_speed;
    u16 color;
    u16 loopTimeFactor;
    u16 lifeRateFactor;
    SplVisibility visibility;
    u8 texture;
} SplElement;

typedef struct SplManagerView {
    char pad_00[0x20];
    struct SplTexture* mTextures;
    char pad_24[0x30 - 0x24];
    u32 mPolygonAttr;
    SplSystem* mCurrentSystem;
    MtxFx43* mDrawMatrix;
} SplManagerView;

struct TrackingRecord;

#ifdef __cplusplus
extern "C" {
#endif

void ParticleTrack_Clear(char* self);
void Particle_UpdateTracking(void* sys, struct TrackingRecord* buf, int count, unsigned int mask, void* cb);

#ifdef __cplusplus
}
#endif

#endif
