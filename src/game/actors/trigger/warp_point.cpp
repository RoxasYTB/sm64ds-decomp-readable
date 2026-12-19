#include "game/actors/trigger/warp_point.h"
#include "game/player/player_actor.h"
#include "game/game_decls.h"
#include "engine/link/wireless_settings.h"
#define WARPKUN_SIZE_NIBBLE_MASK 15
#define WARPKUN_WARP_ID_MASK 0xff

static const u16 kPlayerActorID = 0xbf;

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == kPlayerActorID;
}

daWarpkun_c *daWarpkun_c_classInit() {
    return new daWarpkun_c();
}

s32 daWarpkun_c::InitResources() {
    u32 spawnParam = param1;
    fx32 radius = ((param1 & WARPKUN_SIZE_NIBBLE_MASK) + 1) << 18;
    SetRanges(0, radius, radius + FX32_CONST(2000), 0);
    fx32 height = (((spawnParam >> 4) & WARPKUN_SIZE_NIBBLE_MASK) + 1) << 18;
    mdCcAc_c.Init(this, radius, height, DCC_CHAR_MOVEMENT, DCC_PLAYER);
    return 1;
}

s32 daWarpkun_c::Behavior() {
    u32 hitId = mdCcAc_c.otherOwner;
    if (hitId != 0) {
        if (mAngle.y == 0) {
            dActor_c *hit = dActor_c::FindWithID(hitId);
            if (hit != 0 && IsPlayerActor(hit)) {
                daPly_c *player = static_cast<daPly_c *>(hit);
                if (IsPlayerWarping(player->mPlayerNo) != 0) {
                    mAngle.y = 1;
                } else if (player->CanWarp()) {
                    u32 warpParam = (param1 >> 12) + 1;
                    WarpPlayer(player->mPlayerNo, warpParam & WARPKUN_WARP_ID_MASK);
                }
            }
        }
    } else {
        mAngle.y = 0;
    }

    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

s32 daWarpkun_c::Render() {
    return 1;
}

void daWarpkun_c::OnPendingDestroy() {}

s32 daWarpkun_c::CleanupResources() {
    return 1;
}
