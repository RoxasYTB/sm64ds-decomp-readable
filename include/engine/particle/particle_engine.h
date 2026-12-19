#ifndef PARTICLE__SYSTEM_H
#define PARTICLE__SYSTEM_H

#include "engine/particle/particle_pool.h"
#include "engine/particle/particle_effects.h"

#ifndef VECTOR3_16F_DEFINED
#define VECTOR3_16F_DEFINED
struct Vector3_16f { s16 x, y, z; };
#endif

namespace Particle {
struct ParticleNode {
    ParticleNode *next;
    ParticleNode *previous;
    Vector3 positionAsr3;
    Vector3 offsetAsr3;
    Vector3 velocityAsr3;

    u16 lifetime;
    u16 age;
};

struct ParticleList {
    ParticleNode *head;
    s32 count;
};

struct System {
    struct PolygonIDs {
        u32 min : 6;
        u32 max : 6;
        u32 current : 6;
        u32 unused : 14;
    };

    System *next;
    System *previous;
    ParticleList particles;
    ParticleList particles2;
    SystemDefinition *mDefinition;

    union {
        u32 callbackFlags;
        struct {
            u32 terminate : 1;
            u32 stopGenerate : 1;
            u32 skipUpdate : 1;
            u32 skipDraw : 1;
            u32 : 28;
        };
    };
    Vector3 position;

    Vector3 velocity;

    u16 age;
    s16 callbackValue;
    Vector3_16f direction;
    u8 pad_042[0x02];

    s32 emitRadius;
    s32 callbackParam;
    s32 callbackVelocity;
    s32 callbackScale;

    u16 particleLifetime;
    u8 pad_056[0x02];

    u8 emitInterval;

    u8 baseAlpha;
    u8 pad_05a[0x02];

    Vector3_16f basisU;
    Vector3_16f basisV;
    void (*callback)(void *);
    u8 pad_06c[0x08];
    PolygonIDs polygonIDs;

    static System *FromUniqueID(u32 uniqueID);
    static void *NewSimple(u32, fx32, fx32, fx32);

    static inline void *NewSimple(u32, const Vector3 &);
    static int New(u32, u32, fx32, fx32, fx32, const Vector3_16f *, dPa_c::level_c::callback_c *);
    static u32 NewRipple(fx32, fx32, fx32);
    static void NewBigSplash(fx32, fx32, fx32);

    static u32 NewCheckWater(u32, u32, fx32, fx32, fx32, const Vector3_16f *);
    static u32 NewCheckWaterRipple(u32, u32, fx32, fx32, fx32, const Vector3_16f *);
    static u32 NewFitWater(u32, u32, fx32, fx32, fx32, const Vector3_16f *);
    static u32 NewFitWaterRaised(u32, u32, fx32, fx32, fx32, const Vector3_16f *);
    static u32 NewCheckYogan(u32, u32, fx32, fx32, fx32, const Vector3_16f *);
    static u32 NewCleanParticle(u32, u32, fx32, fx32, fx32, const Vector3_16f *);

    static u32 NewSplash(fx32, fx32, fx32);
    static u32 NewBubble(fx32, fx32, fx32);

    static inline u32 NewBubble(const Vector3 &);
    static u32 NewRedFlame(fx32, fx32, fx32);
    static u32 NewBlueFlame(fx32, fx32, fx32);
    static void NewFlamethrowerRedA(fx32, fx32, fx32, s16, s16);
    static void NewFlamethrowerRedB(fx32, fx32, fx32, s16, s16);
    static void NewFlamethrowerBlueA(fx32, fx32, fx32, s16, s16);
    static void NewFlamethrowerBlueB(fx32, fx32, fx32, s16, s16);

    static u32 NewWeather(u32, u32, fx32, fx32, fx32, const Vector3_16f *, u8);
};

void RunningSlidingDustAt(fx32, fx32, fx32);
void MegaRunningSlidingDustAt(fx32, fx32, fx32);

typedef char System_size_must_be_0x78[sizeof(System) == 0x78 ? 1 : -1];
}

extern "C" dPa_c *gParticleControl;

#endif
