#include "game/actors/trigger/virtual_door.h"
#include "game/player/player_actor.h"
#include "game/actor/spawn_params.h"
#include "engine/math/calc.h"

extern "C" {
void ChangeArea(int);
}

extern u8 gLocalPlayerId;
extern daPly_c *gPlayers[];
extern Vector3 gZeroVector3;

daChRoom_c *daChRoom_c_classInit() {
    return new daChRoom_c();
}

extern "C" SpawnInfo<daChRoom_c> g_profile_CH_ROOM = {
    daChRoom_c_classInit, 0x015c, 0x015c, 0, 0, 0, 0, 0};

int daChRoom_c::InitResources() {
    mScale.x = (((param1 & 15) + 1) * FX32_CONST(100)) >> 1;
    mScale.y = (((param1 >> 4 & 15) + 1) * FX32_CONST(100));
    mAngle.y = -mAngle.y;
    return 1;
}

int daChRoom_c::Behavior() {
    dActor_c *player;
    Vector3 delta;
    Vector3 local;
    int distX;

    player = gPlayers[gLocalPlayerId];
    Vec3_Sub(&delta, &player->mPos, &mPos);
    Vec3_RotateYAndTranslate(&local, &gZeroVector3, mAngle.y, &delta);

    distX = local.x;
    if (distX < 0)
        distX = -distX;
    if (distX < mScale.x) {
        if (local.y > -FX32_CONST(150)) {
            if (local.y < mScale.y) {
                int z = local.z;
                int distZ = (z < 0) ? -z : z;
                if (distZ > FX32_CONST(100) && distZ < FX32_CONST(400)) {
                    s8 area = (z < 0) ? mAngle.x : mAngle.z;
                    player->mAreaId = area;
                    ChangeArea(area);
                }
            }
        }
    }
    return 1;
}

int daChRoom_c::Render() {
    return 1;
}

void daChRoom_c::OnPendingDestroy() {}

int daChRoom_c::CleanupResources() {
    return 1;
}
