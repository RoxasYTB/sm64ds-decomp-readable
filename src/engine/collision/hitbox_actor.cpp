#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "game/actor/game_actor.h"
#include "engine/math/calc.h"

dCcAcPos_c::dCcAcPos_c() {}

dCcAcPos_c::~dCcAcPos_c() {}

Vector3 &dCcAcPos_c::get_pos()
{
    return pos;
}

u32 dCcAcPos_c::get_owner_id() {
    return dCcAc_c::get_owner_id();
}

dCcAc_c::dCcAc_c() : owner(0)
{
}

dCcAc_c::~dCcAc_c()
{
}

Vector3 &dCcAc_c::get_pos()
{
    return owner->m_pos;
}

u32 dCcAc_c::get_owner_id()
{
    return owner->unique_id;
}

void dCcAc_c::Init(dActor_c *actor, fx32 radius, fx32 height, u32 flags, u32 vuln_flags) {
    owner = actor;
    dCc_c::Init(radius, height, flags, vuln_flags);
}

void dCcAcPos_c::Init(dActor_c *actor, const Vector3 &offset, fx32 radius, fx32 height, u32 flags,
                      u32 vuln_flags) {
    dCcAc_c::Init(actor, radius, height, flags, vuln_flags);
    set_pos_relative_to_actor(offset);
}

void dCcAcPos_c::set_pos_relative_to_actor(const Vector3 &offset)
{
    dActor_c *actor = owner;
    vec3_rotate_y_and_translate(&pos, &actor->m_pos, actor->m_angle.y, &offset);
}
