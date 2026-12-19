#include "engine/collision/hitbox.h"
#include "game/actor/game_actor.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_coprocessor.h"

#define DCC_BIT_28 0x10000000

dCc_c::dCc_c() {
    prev = 0;
    next = 0;
}

dCc_c::~dCc_c() {
    Unlink();
}

void dCc_c::Init(fx32 radius_, fx32 height_, u32 flags_, u32 vulnFlags_) {
    radius = radius_;
    height = height_;
    flags = flags_;
    vulnFlags = vulnFlags_;
}

void dCc_c::Clear() {
    pushback.x = 0;
    pushback.y = 0;
    pushback.z = 0;
    otherOwner = 0;
    hitFlags = 0;
}

void dCc_c::Update() {
    if (flags & 1)
        return;
    next = listHead;
    if (listHead)
        listHead->prev = this;
    listHead = this;
}

void dCc_c::Unlink() {
    if (prev)
        prev->next = next;
    else if (listHead == this)
        listHead = next;

    if (next)
        next->prev = prev;

    prev = 0;
    next = 0;
}

#define PLAYER_ACTOR_ID 0xbf
static inline int IsPlayer(dActor_c *actor) {
    return actor->actorID == PLAYER_ACTOR_ID;
}

void dCc_c::StartPlayerClimb(u32 id) {
    dActor_c *actor = dActor_c::FindWithID(id);
    if (actor && IsPlayer(actor))
        static_cast<daPly_c *>(actor)->StartClimb(this);
}

void dCc_c_StartPlayerClimb(u32 id, dCc_c *self) {
    self->StartPlayerClimb(id);
}

void dCc_c::Process() {
    u32 ownerID;
    fx32 verticalOverlap;
    Vector3 *position;
    dCc_c *other;
    fx32 horizontalDistance;
    fx32 overlap;
    u32 sharedFlags;
    Vector3 separation;

    if (listHead == 0)
        return;

    do {
        position = &listHead->GetPos();
        ownerID = listHead->GetOwnerID();

        for (other = listHead->next; other != 0; other = other->next) {
            sharedFlags =
                (listHead->flags & other->vulnFlags) | (listHead->vulnFlags & other->flags);
            if (sharedFlags == 0)
                continue;
#ifdef SM64DS_MOD_OPT
            u32 otherOwnerID = other->GetOwnerID();
            if (ownerID != 0 && ownerID == otherOwnerID)
                continue;
#else
            if (ownerID != 0 && ownerID == other->GetOwnerID())
                continue;
#endif

            Vector3 &otherPosition = other->GetPos();
            separation.y = otherPosition.y - position->y;
            if (separation.y < 0)
                verticalOverlap = other->height + separation.y;
            else
                verticalOverlap = listHead->height - separation.y;
            if (verticalOverlap <= 0)
                continue;

            separation.x = otherPosition.x - position->x;
            separation.z = otherPosition.z - position->z;
#ifdef SM64DS_MOD_OPT
            fx32 sumR = listHead->radius + other->radius;
            if (separation.x >= sumR || separation.x <= -sumR ||
                separation.z >= sumR || separation.z <= -sumR)
                continue;
#endif
            horizontalDistance = Vec3_HorzLen(&separation);
            if (horizontalDistance == 0) {
                horizontalDistance = FX32_ONE;
                separation.x = FX32_ONE;
            }

            overlap = listHead->radius + other->radius - horizontalDistance;
            if (overlap <= 0)
                continue;

            listHead->hitFlags = other->flags;
            other->hitFlags = listHead->flags;
#ifdef SM64DS_MOD_OPT
            listHead->otherOwner = otherOwnerID;
            other->otherOwner = ownerID;
#else
            listHead->otherOwner = other->GetOwnerID();
            other->otherOwner = listHead->GetOwnerID();
#endif

            if (sharedFlags & DCC_TOUCH) {
                listHead->hitFlags |= DCC_TOUCHED;
                overlap -= FX32_CONST(80);
                other->hitFlags |= DCC_TOUCHED;
                if (overlap < 0)
                    continue;
            }

            {
                u32 flags = listHead->flags;
                if (flags & DCC_CHAR_MOVEMENT)
                    continue;
                u32 otherFlags = other->flags;
                if (otherFlags & DCC_CHAR_MOVEMENT)
                    continue;

                if (flags & DCC_CHAR_PROJECTILE) {
                    if (otherFlags & DCC_CHAR_PROJECTILE) {
                        if (separation.y < 0) {
                            fx32 halfVerticalOverlap = verticalOverlap >> 1;
                            listHead->pushback.y = halfVerticalOverlap;
                            other->pushback.y = -halfVerticalOverlap;
                        } else {
                            fx32 halfVerticalOverlap = verticalOverlap >> 1;
                            listHead->pushback.y = -halfVerticalOverlap;
                            other->pushback.y = halfVerticalOverlap;
                        }
                        other->pushback.x = 0;
                        other->pushback.z = 0;
                    } else {
                        if (separation.y < 0)
                            other->pushback.y = -verticalOverlap;
                        else
                            other->pushback.y = verticalOverlap;
                        if (listHead->flags & DCC_CHAR_BODY) {
                            fx32 radius = listHead->radius;
                            fx32 adjustedOverlap =
                                overlap - (radius - (((radius << 1) + radius) >> 3));
                            if (adjustedOverlap < 0)
                                overlap = 0;
                            else
                                overlap = FX_Div(adjustedOverlap, horizontalDistance);
                            dCc_c_StartPlayerClimb(listHead->otherOwner, listHead);
                        } else
                            overlap = FX_Div(overlap, horizontalDistance);
                        other->pushback.x = FX_MUL(separation.x, overlap);
                        other->pushback.z = FX_MUL(separation.z, overlap);
                    }
                    listHead->pushback.x = 0;
                    listHead->pushback.z = 0;
                } else if (otherFlags & DCC_CHAR_PROJECTILE) {
                    if (separation.y < 0)
                        listHead->pushback.y = verticalOverlap;
                    else
                        listHead->pushback.y = -verticalOverlap;
                    if (other->flags & DCC_CHAR_BODY) {
                        fx32 radius = listHead->radius;
                        fx32 adjustedOverlap = overlap - (radius - (((radius << 1) + radius) >> 3));
                        if (adjustedOverlap < 0)
                            overlap = 0;
                        else
                            overlap = FX_Div(adjustedOverlap, horizontalDistance);
                        dCc_c_StartPlayerClimb(other->otherOwner, other);
                    } else
                        overlap = FX_Div(overlap, horizontalDistance);
                    listHead->pushback.x = -FX_MUL(separation.x, overlap);
                    listHead->pushback.z = -FX_MUL(separation.z, overlap);
                    other->pushback.x = 0;
                    other->pushback.z = 0;
                } else if (!(flags & DCC_BIT_28) && !(otherFlags & DCC_BIT_28)) {
                    if (separation.y < 0) {
                        fx32 halfVerticalOverlap = verticalOverlap >> 1;
                        listHead->pushback.y = halfVerticalOverlap;
                        other->pushback.y = -halfVerticalOverlap;
                    } else {
                        fx32 halfVerticalOverlap = verticalOverlap >> 1;
                        listHead->pushback.y = -halfVerticalOverlap;
                        other->pushback.y = halfVerticalOverlap;
                    }
                    fx32 ratio = FX_Div(overlap, horizontalDistance) >> 1;
                    listHead->pushback.x = -FX_MUL(separation.x, ratio);
                    listHead->pushback.z = -FX_MUL(separation.z, ratio);
                    other->pushback.x = FX_MUL(separation.x, ratio);
                    other->pushback.z = FX_MUL(separation.z, ratio);
                }
            }
        }

        {
            dCc_c *nextCollider = listHead->next;
            listHead->prev = 0;
            listHead->next = 0;
            listHead = nextCollider;
        }
    } while (listHead != 0);
}
