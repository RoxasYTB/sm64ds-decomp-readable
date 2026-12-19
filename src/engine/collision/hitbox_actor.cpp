#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "game/actor/game_actor.h"
#include "engine/math/calc.h"

dCcAcPos_c::dCcAcPos_c() {}

dCcAcPos_c::~dCcAcPos_c() {}

Vector3 &dCcAcPos_c::GetPos()
{
    return pos;
}

u32 dCcAcPos_c::GetOwnerID() {
    return dCcAc_c::GetOwnerID();
}

dCcAc_c::dCcAc_c() : owner(0)
{
}

dCcAc_c::~dCcAc_c()
{
}

Vector3 &dCcAc_c::GetPos()
{
    return owner->mPos;
}

u32 dCcAc_c::GetOwnerID()
{
    return owner->uniqueID;
}

void dCcAc_c::Init(dActor_c *actor, fx32 radius, fx32 height, u32 flags, u32 vulnFlags) {
    owner = actor;
    dCc_c::Init(radius, height, flags, vulnFlags);
}

void dCcAcPos_c::Init(dActor_c *actor, const Vector3 &offset, fx32 radius, fx32 height, u32 flags,
                      u32 vulnFlags) {
    dCcAc_c::Init(actor, radius, height, flags, vulnFlags);
    SetPosRelativeToActor(offset);
}

void dCcAcPos_c::SetPosRelativeToActor(const Vector3 &offset)
{
    dActor_c *actor = owner;
    Vec3_RotateYAndTranslate(&pos, &actor->mPos, actor->mAngle.y, &offset);
}
