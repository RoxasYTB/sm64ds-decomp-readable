#ifndef BGCHEVT_H
#define BGCHEVT_H

#include "game/actor/game_actor.h"

class daPly_c;

struct BgChEvt {
    int NotifyFloorGroundPounded(dActor_c *other);
    int NotifyWallAttacked1(dActor_c *other);
    int NotifyFrontAttacked2(dActor_c *mover);
    int NotifyFrontKicked(dActor_c *mover);
    int NotifyWallPushed(dActor_c *other);
    int NotifyWallHitByCannonBlastedChar(dActor_c *other);
    int NotifyHitByMegaChar(daPly_c *player);
    int NotifyCeilingHitFromUnderneath(dActor_c *other);
    int CheckHazardSurfaces(dActor_c *player);
};

#endif
