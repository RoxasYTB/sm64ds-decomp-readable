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
    unlink();
}

void dCc_c::Init(fx32 radius_, fx32 height_, u32 flags_, u32 vuln_flags_) {
    radius = radius_;
    height = height_;
    flags = flags_;
    vuln_flags = vuln_flags_;
}

void dCc_c::clear() {
    pushback.x = 0;
    pushback.y = 0;
    pushback.z = 0;
    other_owner = 0;
    hit_flags = 0;
}

void dCc_c::Update() {
    if (flags & 1)
        return;
    next = listHead;
    if (listHead)
        listHead->prev = this;
    listHead = this;
}

void dCc_c::unlink() {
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

void dCc_c::start_player_climb(u32 id) {
    dActor_c *actor = dActor_c::find_with_id(id);
    if (actor && IsPlayer(actor))
        static_cast<daPly_c *>(actor)->start_climb(this);
}

void d_cc_c_start_player_climb(u32 id, dCc_c *self) {
    self->start_player_climb(id);
}

void dCc_c::process() {
    u32 ownerID;
    fx32 vertical_overlap;
    Vector3 *position;
    dCc_c *other;
    fx32 horizontal_distance;
    fx32 overlap;
    u32 shared_flags;
    Vector3 separation;

    if (listHead == 0)
        return;

    do {
        position = &listHead->get_pos();
        ownerID = listHead->get_owner_id();

        for (other = listHead->next; other != 0; other = other->next) {
            shared_flags =
                (listHead->flags & other->vuln_flags) | (listHead->vuln_flags & other->flags);
            if (shared_flags == 0)
                continue;
#ifdef SM64DS_MOD_OPT
            u32 other_owner_id = other->get_owner_id();
            if (ownerID != 0 && ownerID == other_owner_id)
                continue;
#else
            if (ownerID != 0 && ownerID == other->get_owner_id())
                continue;
#endif

            Vector3 &other_position = other->get_pos();
            separation.y = other_position.y - position->y;
            if (separation.y < 0)
                vertical_overlap = other->height + separation.y;
            else
                vertical_overlap = listHead->height - separation.y;
            if (vertical_overlap <= 0)
                continue;

            separation.x = other_position.x - position->x;
            separation.z = other_position.z - position->z;
#ifdef SM64DS_MOD_OPT
            fx32 sum_r = listHead->radius + other->radius;
            if (separation.x >= sum_r || separation.x <= -sum_r ||
                separation.z >= sum_r || separation.z <= -sum_r)
                continue;
#endif
            horizontal_distance = vec3_horz_len(&separation);
            if (horizontal_distance == 0) {
                horizontal_distance = FX32_ONE;
                separation.x = FX32_ONE;
            }

            overlap = listHead->radius + other->radius - horizontal_distance;
            if (overlap <= 0)
                continue;

            listHead->hit_flags = other->flags;
            other->hit_flags = listHead->flags;
#ifdef SM64DS_MOD_OPT
            listHead->other_owner = other_owner_id;
            other->other_owner = ownerID;
#else
            listHead->other_owner = other->get_owner_id();
            other->other_owner = listHead->get_owner_id();
#endif

            if (shared_flags & DCC_TOUCH) {
                listHead->hit_flags |= DCC_TOUCHED;
                overlap -= FX32_CONST(80);
                other->hit_flags |= DCC_TOUCHED;
                if (overlap < 0)
                    continue;
            }

            {
                u32 flags = listHead->flags;
                if (flags & DCC_CHAR_MOVEMENT)
                    continue;
                u32 other_flags = other->flags;
                if (other_flags & DCC_CHAR_MOVEMENT)
                    continue;

                if (flags & DCC_CHAR_PROJECTILE) {
                    if (other_flags & DCC_CHAR_PROJECTILE) {
                        if (separation.y < 0) {
                            fx32 half_vertical_overlap = vertical_overlap >> 1;
                            listHead->pushback.y = half_vertical_overlap;
                            other->pushback.y = -half_vertical_overlap;
                        } else {
                            fx32 half_vertical_overlap = vertical_overlap >> 1;
                            listHead->pushback.y = -half_vertical_overlap;
                            other->pushback.y = half_vertical_overlap;
                        }
                        other->pushback.x = 0;
                        other->pushback.z = 0;
                    } else {
                        if (separation.y < 0)
                            other->pushback.y = -vertical_overlap;
                        else
                            other->pushback.y = vertical_overlap;
                        if (listHead->flags & DCC_CHAR_BODY) {
                            fx32 radius = listHead->radius;
                            fx32 adjusted_overlap =
                                overlap - (radius - (((radius << 1) + radius) >> 3));
                            if (adjusted_overlap < 0)
                                overlap = 0;
                            else
                                overlap = FX_Div(adjusted_overlap, horizontal_distance);
                            d_cc_c_start_player_climb(listHead->other_owner, listHead);
                        } else
                            overlap = FX_Div(overlap, horizontal_distance);
                        other->pushback.x = FX_MUL(separation.x, overlap);
                        other->pushback.z = FX_MUL(separation.z, overlap);
                    }
                    listHead->pushback.x = 0;
                    listHead->pushback.z = 0;
                } else if (other_flags & DCC_CHAR_PROJECTILE) {
                    if (separation.y < 0)
                        listHead->pushback.y = vertical_overlap;
                    else
                        listHead->pushback.y = -vertical_overlap;
                    if (other->flags & DCC_CHAR_BODY) {
                        fx32 radius = listHead->radius;
                        fx32 adjusted_overlap = overlap - (radius - (((radius << 1) + radius) >> 3));
                        if (adjusted_overlap < 0)
                            overlap = 0;
                        else
                            overlap = FX_Div(adjusted_overlap, horizontal_distance);
                        d_cc_c_start_player_climb(other->other_owner, other);
                    } else
                        overlap = FX_Div(overlap, horizontal_distance);
                    listHead->pushback.x = -FX_MUL(separation.x, overlap);
                    listHead->pushback.z = -FX_MUL(separation.z, overlap);
                    other->pushback.x = 0;
                    other->pushback.z = 0;
                } else if (!(flags & DCC_BIT_28) && !(other_flags & DCC_BIT_28)) {
                    if (separation.y < 0) {
                        fx32 half_vertical_overlap = vertical_overlap >> 1;
                        listHead->pushback.y = half_vertical_overlap;
                        other->pushback.y = -half_vertical_overlap;
                    } else {
                        fx32 half_vertical_overlap = vertical_overlap >> 1;
                        listHead->pushback.y = -half_vertical_overlap;
                        other->pushback.y = half_vertical_overlap;
                    }
                    fx32 ratio = FX_Div(overlap, horizontal_distance) >> 1;
                    listHead->pushback.x = -FX_MUL(separation.x, ratio);
                    listHead->pushback.z = -FX_MUL(separation.z, ratio);
                    other->pushback.x = FX_MUL(separation.x, ratio);
                    other->pushback.z = FX_MUL(separation.z, ratio);
                }
            }
        }

        {
            dCc_c *next_collider = listHead->next;
            listHead->prev = 0;
            listHead->next = 0;
            listHead = next_collider;
        }
    } while (listHead != 0);
}
