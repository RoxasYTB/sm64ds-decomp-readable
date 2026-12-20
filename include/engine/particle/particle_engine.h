#ifndef PARTICLE__SYSTEM_H
#define PARTICLE__SYSTEM_H

#include "engine/particle/particle_pool.h"
#include "engine/particle/particle_effects.h"

#ifndef VECTOR3_16F_DEFINED
#define VECTOR3_16F_DEFINED
struct Vector316f {
    s16 x, y, z;
};
#endif

namespace ParticleFx {
struct ParticleLink {
    ParticleLink* next;
    ParticleLink* previous;
    FxVec3 position_asr3;
    FxVec3 offset_asr3;
    FxVec3 velocity_asr3;

    u16 lifetime;
    u16 age;
};

struct SplParticleList {
    ParticleLink* head;
    s32 count;
};

struct EffectSystem {
    struct SplPolygonIds {
        u32 min : 6;
        u32 max : 6;
        u32 current : 6;
        u32 spare_bits : 14;
    };

    EffectSystem* next;
    EffectSystem* previous;
    SplParticleList particles;
    SplParticleList particles2;
    EffectSystemDef* m_definition;

    union {
        u32 callback_flags;
        struct {
            u32 terminate : 1;
            u32 stop_generate : 1;
            u32 skip_update : 1;
            u32 skip_draw : 1;
            u32 : 28;
        };
    };
    FxVec3 position;

    FxVec3 velocity;

    u16 age;
    s16 callback_value;
    Vector316f direction;
    u8 pad_042[0x02];

    s32 emit_radius;
    s32 callback_param;
    s32 callback_velocity;
    s32 callback_scale;

    u16 particle_lifetime;
    u8 pad_056[0x02];

    u8 emit_interval;

    u8 base_alpha;
    u8 pad_05a[0x02];

    Vector316f basisU;
    Vector316f basisV;
    void (*callback)(void*);
    u8 pad_06c[0x08];
    SplPolygonIds polygon_ids;

    static EffectSystem* from_unique_id(u32 unique_id);
    static void* new_simple(u32, fx32, fx32, fx32);

    static inline void* new_simple(u32, const FxVec3&);
    static int New(u32, u32, fx32, fx32, fx32, const Vector316f*, dPa_c::level_c::callback_c*);
    static u32 new_ripple(fx32, fx32, fx32);
    static void new_big_splash(fx32, fx32, fx32);

    static u32 new_check_water(u32, u32, fx32, fx32, fx32, const Vector316f*);
    static u32 new_check_water_ripple(u32, u32, fx32, fx32, fx32, const Vector316f*);
    static u32 new_fit_water(u32, u32, fx32, fx32, fx32, const Vector316f*);
    static u32 new_fit_water_raised(u32, u32, fx32, fx32, fx32, const Vector316f*);
    static u32 new_check_yogan(u32, u32, fx32, fx32, fx32, const Vector316f*);
    static u32 new_clean_particle(u32, u32, fx32, fx32, fx32, const Vector316f*);

    static u32 new_splash(fx32, fx32, fx32);
    static u32 new_bubble(fx32, fx32, fx32);

    static inline u32 new_bubble(const FxVec3&);
    static u32 new_red_flame(fx32, fx32, fx32);
    static u32 new_blue_flame(fx32, fx32, fx32);
    static void new_flamethrower_red_a(fx32, fx32, fx32, s16, s16);
    static void new_flamethrower_red_b(fx32, fx32, fx32, s16, s16);
    static void new_flamethrower_blue_a(fx32, fx32, fx32, s16, s16);
    static void new_flamethrower_blue_b(fx32, fx32, fx32, s16, s16);

    static u32 new_weather(u32, u32, fx32, fx32, fx32, const Vector316f*, u8);
};

void running_sliding_dust_at(fx32, fx32, fx32);
void mega_running_sliding_dust_at(fx32, fx32, fx32);

typedef char SystemSizeMustBe0x78[sizeof(EffectSystem) == 0x78 ? 1 : -1];
}

extern "C" dPa_c* g_particle_control;

#endif
