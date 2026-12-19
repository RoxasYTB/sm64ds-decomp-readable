#include "game/actors/trigger/star_spawner.h"

enum {
    kPlayerRange = 0x64000,
    kStarActorId = 0xb2,
    kStarIndexMask = 15,
    kStarSpawnStyle = 0x40
};

daSCre_c *daSCre_c_classInit(void) {
    return new daSCre_c;
}

s32 daSCre_c::Behavior()
{
    if (DistToCPlayer() < kPlayerRange) {
        Spawn(kStarActorId, (param1 & kStarIndexMask) | kStarSpawnStyle, mPos, 0, mAreaId,
              -1);
    }
    MarkForDestruction();
    return 1;
}
