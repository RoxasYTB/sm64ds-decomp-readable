#include "engine/particle/particle_effects.h"
#include "engine/particle/particle_engine.h"
#include "engine/collision/view_culling.h"
#include "engine/math/matrix_types.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define PA_TRACKING_RECORDS 64

extern "C" {
extern dClipper g_clipper;
extern Matrix4x3 g_view_mtx;
extern Matrix4x3 g_inv_view_mtx;
extern s32 g_water_height;
void Particle_UpdateTracking(void *system, void *records, int count, u32 mask, void *callback);

void ParticleTrack_Clear(char *record);
}
void particle_manager_emit(Particle::Manager *manager, Particle::System *system);

void dPa_c::level_c::callback_c::SpawnParticles(Particle::System&)
{
}

int dPa_c::level_c::callback_c::on_update(Particle::System&, bool)
{
    return 1;
}

dPa_c::level_c::simpleCallback_c::simpleCallback_c()
    : value(0)
{
}

void dPa_c::level_c::simpleCallback_c::SpawnParticles(
    Particle::System& system)
{
    system.stopGenerate = 1;
    system.callbackValue = value;
    particle_manager_emit(g_particle_control->m_manager, &system);
}

int dPa_c::level_c::simpleCallback_c::on_update(
    Particle::System& system, bool)
{
    value = system.callbackValue;
    return 1;
}

dPa_c::level_c::scaleCallback_c::scaleCallback_c()
    : scale(0x1000), velocity(0)
{
}

void dPa_c::level_c::scaleCallback_c::SpawnParticles(Particle::System& system)
{
    system.callbackScale = scale;
    system.callbackVelocity = velocity;
    simpleCallback_c::SpawnParticles(system);
    timer = 16;
}

int dPa_c::level_c::scaleCallback_c::on_update(Particle::System& system,
                                               bool active)
{
    simpleCallback_c::on_update(system, active);
    return dec_if_above0_byte(&timer) != 0;
}

int dPa_c::level_c::splashCallback_c::on_update(
    Particle::System& system, bool active)
{
    Particle::ParticleNode *particle = system.particles.head;

    while (particle != 0) {
        const s32 x = particle->offset_asr3.x + particle->position_asr3.x;
        const s32 y = particle->offset_asr3.y + particle->position_asr3.y;
        const s32 z = particle->offset_asr3.z + particle->position_asr3.z;

        if (particle->velocity_asr3.y < 0 && (y << 3) < g_water_height) {
            particle->age = particle->lifetime;
            Particle::System::new_ripple(x << 3, g_water_height + FX32_CONST(3), z << 3);
        }
        particle = particle->next;
    }

    return simpleCallback_c::on_update(system, active);
}

int dPa_c::level_c::bubbleCallback_c::on_update(
    Particle::System& system, bool active)
{
    Particle::ParticleNode *particle = system.particles.head;

    while (particle != 0) {
        const s32 y = particle->offset_asr3.y + particle->position_asr3.y;
        const s32 x = particle->offset_asr3.x + particle->position_asr3.x;
        const s32 z = particle->offset_asr3.z + particle->position_asr3.z;

        if ((y << 3) > g_water_height) {
            particle->age = particle->lifetime;
            Particle::System::new_ripple(x << 3, g_water_height + FX32_CONST(3), z << 3);
        }
        particle = particle->next;
    }

    return simpleCallback_c::on_update(system, active);
}

int dPa_c::level_c::fitWaterSimpleCallback_c::on_update(
    Particle::System& system, bool active)
{
    s32 water_y;
    Particle::ParticleNode *particle;

    particle = system.particles.head;
    water_y = g_water_height >> 3;

    while (particle != 0) {
        particle->offset_asr3.y = water_y - particle->position_asr3.y;
        particle = particle->next;
    }

    return simpleCallback_c::on_update(system, active);
}

void dPa_c::level_c::checkYoganCallback_c::SpawnParticles(
    Particle::System& system)
{
    simpleCallback_c::SpawnParticles(system);

    for (Particle::ParticleNode *particle = system.particles.head;
         particle != 0; particle = particle->next) {
        int sx = particle->offset_asr3.x + particle->position_asr3.x;
        int sy = particle->offset_asr3.y + particle->position_asr3.y;
        int sz = particle->offset_asr3.z + particle->position_asr3.z;
        dBgCh_Gnd rg;
        int vy = (sy << 3) + FX32_CONST(300);
        Vector3 v;
        v.x = vy ? sx << 3 : sx << 3;
        v.y = vy;
        v.z = sz << 3;
        rg.set_obj_and_pos(v, 0);
        if (rg.detect_clsn() == 0 || rg.surface.clps.get_surface_type() != 1) {
            particle->age = particle->lifetime;
        } else {
            particle->offset_asr3.y =
                ((rg.clsn_y + FX32_CONST(7)) >> 3) - particle->position_asr3.y;
        }
    }
}

int dPa_c::level_c::checkYoganCallback_c::on_update(Particle::System& system,
                                                    bool active)
{
    if (!active && system.particles.head == 0)
        return 0;

    return simpleCallback_c::on_update(system, active);
}

dPa_c::level_c::edStarKiraCallback_c::edStarKiraCallback_c()
{
    TrackingRecordStorageC *record = tracking_records;
    int i = 0;
    do {
        ParticleTrack_Clear((char *)record);
        ++i;
        ++record;
    } while (i < PA_TRACKING_RECORDS);

    m_definition_callback_param = FX32_ONE;
    m_system_callback_param = 0x200;
}

extern "C" void particle_track_screen_projection(int *position, short *screen_x, short *screen_y, int *scale) {
    *screen_x = position[0] >> 9;
    *screen_y = position[1] >> 9;
    *scale = 0xfff;
}

void dPa_c::level_c::edStarKiraCallback_c::SpawnParticles(
    Particle::System& system)
{
    system.mDefinition->data->callbackParam = m_definition_callback_param;
    system.callbackParam = m_system_callback_param;
    simpleCallback_c::SpawnParticles(system);
}

int dPa_c::level_c::edStarKiraCallback_c::on_update(Particle::System& system,
                                                    bool active)
{
    Particle_UpdateTracking(&system, tracking_records, PA_TRACKING_RECORDS, 0, (void *)particle_track_screen_projection);
    return simpleCallback_c::on_update(system, active);
}

int dPa_c::level_c::checkWaterCallback_c::on_update(
    Particle::System& system, bool active)
{
    Particle::ParticleNode *particle = system.particles.head;

    if (active) {
        system.stopGenerate = 0;
    } else {
        system.stopGenerate = 1;
        if (particle == 0)
            return 0;
    }

    while (particle != 0) {
        if (((particle->offset_asr3.y + particle->position_asr3.y) << 3) > g_water_height) {
            particle->age = particle->lifetime;
        }
        particle = particle->next;
    }
    return 1;
}

int dPa_c::level_c::checkWaterRippleCallback_c::on_update(
    Particle::System& system, bool active)
{
    Particle::ParticleNode *particle = system.particles.head;

    if (active) {
        system.stopGenerate = 0;
    } else {
        system.stopGenerate = 1;
        if (particle == 0)
            return 0;
    }

    while (particle != 0) {
        s32 x = particle->offset_asr3.x + particle->position_asr3.x;
        s32 y = particle->offset_asr3.y + particle->position_asr3.y;
        s32 z = particle->offset_asr3.z + particle->position_asr3.z;

        if (particle->velocity_asr3.y < 0 && (y << 3) < g_water_height) {
            particle->age = particle->lifetime;
            Particle::System::new_ripple(x << 3, g_water_height + FX32_CONST(3), z << 3);
        }
        particle = particle->next;
    }
    return 1;
}

int dPa_c::level_c::fitWaterCallback_c::on_update(
    Particle::System& system, bool active)
{
    Particle::ParticleNode *particle = system.particles.head;

    if (active) {
        system.stopGenerate = 0;
    } else {
        system.stopGenerate = 1;
        if (particle == 0)
            return 0;
    }

    const s32 water_y = (water_offset + g_water_height) >> 3;
    while (particle != 0) {
        particle->offset_asr3.y = water_y - particle->position_asr3.y;
        particle = particle->next;
    }
    return 1;
}

int dPa_c::level_c::clipCallback_c::on_update(
    Particle::System& system, bool active)
{
    Particle::ParticleNode *particle;
    Vector3 world_pos;
    Vector3 clip_pos;
    Vector3 adjustment;
    int result;

    if (enabled == 0) {
        system.stopGenerate = 1;
        particle = system.particles.head;
        while (particle != 0) {
            particle->age = particle->lifetime;
            particle = particle->next;
        }
        return 1;
    }

    system.stopGenerate = 0;
    particle = system.particles.head;
    while (particle != 0) {
        world_pos.x = particle->offset_asr3.x + particle->position_asr3.x;
        world_pos.y = particle->offset_asr3.y + particle->position_asr3.y;
        world_pos.z = particle->offset_asr3.z + particle->position_asr3.z;

        result = g_clipper.transform_and_clip(g_view_mtx, world_pos, FX32_CONST(8), clip_pos);
        if (result > FX32_CONST(256)) {
            if (clip_pos.y < -FX32_CONST(64)) {
                particle->age = particle->lifetime;
            } else {
                if (clip_pos.y > FX32_CONST(64)) {
                    clip_pos.y -= FX32_CONST(80);
                } else if (clip_pos.z > 0) {
                    clip_pos.z -= FX32_CONST(128);
                } else {
                    clip_pos.x = clip_pos.x < 0 ? FX32_CONST(32) : -FX32_CONST(32);
                }

                MTX_MultVec43(&clip_pos, &g_inv_view_mtx, &adjustment);
                particle->offset_asr3.x += adjustment.x - world_pos.x;
                particle->offset_asr3.y += adjustment.y - world_pos.y;
                particle->offset_asr3.z += adjustment.z - world_pos.z;
            }
        }
        particle = particle->next;
    }
    return 1;
}

int dPa_c::level_c::cleanParticleCallback_c::on_update(
    Particle::System& system, bool done)
{
    Particle::ParticleNode *particle;

    if (!done) {
        particle = system.particles.head;
        while (particle != 0) {
            particle->age = particle->lifetime;
            return 0;
        }
    }
    return 1;
}
