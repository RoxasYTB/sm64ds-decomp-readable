#include "engine/particle/particle_effects.h"
#include "engine/particle/particle_engine.h"
#include "engine/collision/view_culling.h"
#include "engine/math/matrix_types.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define PA_TRACKING_RECORDS 64

extern "C" {
extern dClipper gClipper;
extern Matrix4x3 gViewMtx;
extern Matrix4x3 gInvViewMtx;
extern s32 gWaterHeight;
void Particle_UpdateTracking(void *system, void *records, int count, u32 mask, void *callback);

void ParticleTrack_Clear(char *record);
}
void ParticleManager_Emit(Particle::Manager *manager, Particle::System *system);

void dPa_c::level_c::callback_c::SpawnParticles(Particle::System&)
{
}

int dPa_c::level_c::callback_c::OnUpdate(Particle::System&, bool)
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
    ParticleManager_Emit(gParticleControl->mManager, &system);
}

int dPa_c::level_c::simpleCallback_c::OnUpdate(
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

int dPa_c::level_c::scaleCallback_c::OnUpdate(Particle::System& system,
                                               bool active)
{
    simpleCallback_c::OnUpdate(system, active);
    return DecIfAbove0_Byte(&timer) != 0;
}

int dPa_c::level_c::splashCallback_c::OnUpdate(
    Particle::System& system, bool active)
{
    Particle::ParticleNode *particle = system.particles.head;

    while (particle != 0) {
        const s32 x = particle->offsetAsr3.x + particle->positionAsr3.x;
        const s32 y = particle->offsetAsr3.y + particle->positionAsr3.y;
        const s32 z = particle->offsetAsr3.z + particle->positionAsr3.z;

        if (particle->velocityAsr3.y < 0 && (y << 3) < gWaterHeight) {
            particle->age = particle->lifetime;
            Particle::System::NewRipple(x << 3, gWaterHeight + FX32_CONST(3), z << 3);
        }
        particle = particle->next;
    }

    return simpleCallback_c::OnUpdate(system, active);
}

int dPa_c::level_c::bubbleCallback_c::OnUpdate(
    Particle::System& system, bool active)
{
    Particle::ParticleNode *particle = system.particles.head;

    while (particle != 0) {
        const s32 y = particle->offsetAsr3.y + particle->positionAsr3.y;
        const s32 x = particle->offsetAsr3.x + particle->positionAsr3.x;
        const s32 z = particle->offsetAsr3.z + particle->positionAsr3.z;

        if ((y << 3) > gWaterHeight) {
            particle->age = particle->lifetime;
            Particle::System::NewRipple(x << 3, gWaterHeight + FX32_CONST(3), z << 3);
        }
        particle = particle->next;
    }

    return simpleCallback_c::OnUpdate(system, active);
}

int dPa_c::level_c::fitWaterSimpleCallback_c::OnUpdate(
    Particle::System& system, bool active)
{
    s32 waterY;
    Particle::ParticleNode *particle;

    particle = system.particles.head;
    waterY = gWaterHeight >> 3;

    while (particle != 0) {
        particle->offsetAsr3.y = waterY - particle->positionAsr3.y;
        particle = particle->next;
    }

    return simpleCallback_c::OnUpdate(system, active);
}

void dPa_c::level_c::checkYoganCallback_c::SpawnParticles(
    Particle::System& system)
{
    simpleCallback_c::SpawnParticles(system);

    for (Particle::ParticleNode *particle = system.particles.head;
         particle != 0; particle = particle->next) {
        int sx = particle->offsetAsr3.x + particle->positionAsr3.x;
        int sy = particle->offsetAsr3.y + particle->positionAsr3.y;
        int sz = particle->offsetAsr3.z + particle->positionAsr3.z;
        dBgCh_Gnd rg;
        int vy = (sy << 3) + FX32_CONST(300);
        Vector3 v;
        v.x = vy ? sx << 3 : sx << 3;
        v.y = vy;
        v.z = sz << 3;
        rg.SetObjAndPos(v, 0);
        if (rg.DetectClsn() == 0 || rg.surface.clps.GetSurfaceType() != 1) {
            particle->age = particle->lifetime;
        } else {
            particle->offsetAsr3.y =
                ((rg.clsnY + FX32_CONST(7)) >> 3) - particle->positionAsr3.y;
        }
    }
}

int dPa_c::level_c::checkYoganCallback_c::OnUpdate(Particle::System& system,
                                                    bool active)
{
    if (!active && system.particles.head == 0)
        return 0;

    return simpleCallback_c::OnUpdate(system, active);
}

dPa_c::level_c::edStarKiraCallback_c::edStarKiraCallback_c()
{
    trackingRecordStorage_c *record = trackingRecords;
    int i = 0;
    do {
        ParticleTrack_Clear((char *)record);
        ++i;
        ++record;
    } while (i < PA_TRACKING_RECORDS);

    mDefinitionCallbackParam = FX32_ONE;
    mSystemCallbackParam = 0x200;
}

extern "C" void ParticleTrack_ScreenProjection(int *position, short *screenX, short *screenY, int *scale) {
    *screenX = position[0] >> 9;
    *screenY = position[1] >> 9;
    *scale = 0xfff;
}

void dPa_c::level_c::edStarKiraCallback_c::SpawnParticles(
    Particle::System& system)
{
    system.mDefinition->data->callbackParam = mDefinitionCallbackParam;
    system.callbackParam = mSystemCallbackParam;
    simpleCallback_c::SpawnParticles(system);
}

int dPa_c::level_c::edStarKiraCallback_c::OnUpdate(Particle::System& system,
                                                    bool active)
{
    Particle_UpdateTracking(&system, trackingRecords, PA_TRACKING_RECORDS, 0, (void *)ParticleTrack_ScreenProjection);
    return simpleCallback_c::OnUpdate(system, active);
}

int dPa_c::level_c::checkWaterCallback_c::OnUpdate(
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
        if (((particle->offsetAsr3.y + particle->positionAsr3.y) << 3) > gWaterHeight) {
            particle->age = particle->lifetime;
        }
        particle = particle->next;
    }
    return 1;
}

int dPa_c::level_c::checkWaterRippleCallback_c::OnUpdate(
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
        s32 x = particle->offsetAsr3.x + particle->positionAsr3.x;
        s32 y = particle->offsetAsr3.y + particle->positionAsr3.y;
        s32 z = particle->offsetAsr3.z + particle->positionAsr3.z;

        if (particle->velocityAsr3.y < 0 && (y << 3) < gWaterHeight) {
            particle->age = particle->lifetime;
            Particle::System::NewRipple(x << 3, gWaterHeight + FX32_CONST(3), z << 3);
        }
        particle = particle->next;
    }
    return 1;
}

int dPa_c::level_c::fitWaterCallback_c::OnUpdate(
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

    const s32 waterY = (waterOffset + gWaterHeight) >> 3;
    while (particle != 0) {
        particle->offsetAsr3.y = waterY - particle->positionAsr3.y;
        particle = particle->next;
    }
    return 1;
}

int dPa_c::level_c::clipCallback_c::OnUpdate(
    Particle::System& system, bool active)
{
    Particle::ParticleNode *particle;
    Vector3 worldPos;
    Vector3 clipPos;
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
        worldPos.x = particle->offsetAsr3.x + particle->positionAsr3.x;
        worldPos.y = particle->offsetAsr3.y + particle->positionAsr3.y;
        worldPos.z = particle->offsetAsr3.z + particle->positionAsr3.z;

        result = gClipper.TransformAndClip(gViewMtx, worldPos, FX32_CONST(8), clipPos);
        if (result > FX32_CONST(256)) {
            if (clipPos.y < -FX32_CONST(64)) {
                particle->age = particle->lifetime;
            } else {
                if (clipPos.y > FX32_CONST(64)) {
                    clipPos.y -= FX32_CONST(80);
                } else if (clipPos.z > 0) {
                    clipPos.z -= FX32_CONST(128);
                } else {
                    clipPos.x = clipPos.x < 0 ? FX32_CONST(32) : -FX32_CONST(32);
                }

                MTX_MultVec43(&clipPos, &gInvViewMtx, &adjustment);
                particle->offsetAsr3.x += adjustment.x - worldPos.x;
                particle->offsetAsr3.y += adjustment.y - worldPos.y;
                particle->offsetAsr3.z += adjustment.z - worldPos.z;
            }
        }
        particle = particle->next;
    }
    return 1;
}

int dPa_c::level_c::cleanParticleCallback_c::OnUpdate(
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
