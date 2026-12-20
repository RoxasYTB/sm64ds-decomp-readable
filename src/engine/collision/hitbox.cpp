#include "engine/collision/hitbox.h"
#include "game/actor/game_actor.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_coprocessor.h"

#define DCC_NO_VERTICAL_PUSHBACK 0x10000000

dCc_c::dCc_c()
{
    prev = 0;
    next = 0;
}

dCc_c::~dCc_c()
{
    unlink();
}

void dCc_c::init(fx32 radius_, fx32 height_, u32 flags_, u32 vuln_flags_)
{
    radius = radius_;
    height = height_;
    flags = flags_;
    vuln_flags = vuln_flags_;
}

void dCc_c::clear()
{
    pushback.x = 0;
    pushback.y = 0;
    pushback.z = 0;
    other_owner = 0;
    hit_flags = 0;
}

void dCc_c::refresh_frame()
{
    if (flags & 1)
        return;
    next = s_list_head;
    if (s_list_head)
        s_list_head->prev = this;
    s_list_head = this;
}

void dCc_c::unlink()
{
    if (prev)
        prev->next = next;
    else if (s_list_head == this)
        s_list_head = next;

    if (next)
        next->prev = prev;

    prev = 0;
    next = 0;
}

#define PLAYER_ACTOR_ID 0xbf
static inline int IsPlayer(dActor_c* actor)
{
    return actor->actor_id_value == PLAYER_ACTOR_ID;
}

void dCc_c::start_player_climb(u32 id)
{
    dActor_c* actor = dActor_c::find_with_id(id);
    if (actor && IsPlayer(actor))
        static_cast<daPly_c*>(actor)->start_climb(this);
}

void d_cc_c_start_player_climb(u32 id, dCc_c* self)
{
    self->start_player_climb(id);
}

void dCc_c::process()
{
    u32 ownerID;
    fx32 vertical_overlap;
    FxVec3* position;
    dCc_c* other;
    fx32 horizontal_distance;
    fx32 overlap;
    u32 shared_flags;
    FxVec3 separation;

    if (s_list_head == 0)
        return;

    do {
        position = &s_list_head->get_pos();
        ownerID = s_list_head->get_owner_id();

        for (other = s_list_head->next; other != 0; other = other->next) {
            shared_flags = (s_list_head->flags & other->vuln_flags) | (s_list_head->vuln_flags & other->flags);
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

            FxVec3& other_position = other->get_pos();
            separation.y = other_position.y - position->y;
            if (separation.y < 0)
                vertical_overlap = other->height + separation.y;
            else
                vertical_overlap = s_list_head->height - separation.y;
            if (vertical_overlap <= 0)
                continue;

            separation.x = other_position.x - position->x;
            separation.z = other_position.z - position->z;
#ifdef SM64DS_MOD_OPT
            fx32 sum_r = s_list_head->radius + other->radius;
            if (separation.x >= sum_r || separation.x <= -sum_r || separation.z >= sum_r
                || separation.z <= -sum_r)
                continue;
#endif
            horizontal_distance = vec3_horz_len(&separation);
            if (horizontal_distance == 0) {
                horizontal_distance = FX32_ONE;
                separation.x = FX32_ONE;
            }

            overlap = s_list_head->radius + other->radius - horizontal_distance;
            if (overlap <= 0)
                continue;

            s_list_head->hit_flags = other->flags;
            other->hit_flags = s_list_head->flags;
#ifdef SM64DS_MOD_OPT
            s_list_head->other_owner = other_owner_id;
            other->other_owner = ownerID;
#else
            s_list_head->other_owner = other->get_owner_id();
            other->other_owner = s_list_head->get_owner_id();
#endif

            if (shared_flags & DCC_TOUCH) {
                s_list_head->hit_flags |= DCC_TOUCHED;
                overlap -= FX32_CONST(80);
                other->hit_flags |= DCC_TOUCHED;
                if (overlap < 0)
                    continue;
            }

            {
                u32 flags = s_list_head->flags;
                if (flags & DCC_CHAR_MOVEMENT)
                    continue;
                u32 other_flags = other->flags;
                if (other_flags & DCC_CHAR_MOVEMENT)
                    continue;

                if (flags & DCC_CHAR_PROJECTILE) {
                    if (other_flags & DCC_CHAR_PROJECTILE) {
                        if (separation.y < 0) {
                            fx32 half_vertical_overlap = vertical_overlap >> 1;
                            s_list_head->pushback.y = half_vertical_overlap;
                            other->pushback.y = -half_vertical_overlap;
                        } else {
                            fx32 half_vertical_overlap = vertical_overlap >> 1;
                            s_list_head->pushback.y = -half_vertical_overlap;
                            other->pushback.y = half_vertical_overlap;
                        }
                        other->pushback.x = 0;
                        other->pushback.z = 0;
                    } else {
                        if (separation.y < 0)
                            other->pushback.y = -vertical_overlap;
                        else
                            other->pushback.y = vertical_overlap;
                        if (s_list_head->flags & DCC_CHAR_BODY) {
                            fx32 radius = s_list_head->radius;
                            fx32 adjusted_overlap = overlap - (radius - (((radius << 1) + radius) >> 3));
                            if (adjusted_overlap < 0)
                                overlap = 0;
                            else
                                overlap = FX_Div(adjusted_overlap, horizontal_distance);
                            d_cc_c_start_player_climb(s_list_head->other_owner, s_list_head);
                        } else
                            overlap = FX_Div(overlap, horizontal_distance);
                        other->pushback.x = FX_MUL(separation.x, overlap);
                        other->pushback.z = FX_MUL(separation.z, overlap);
                    }
                    s_list_head->pushback.x = 0;
                    s_list_head->pushback.z = 0;
                } else if (other_flags & DCC_CHAR_PROJECTILE) {
                    if (separation.y < 0)
                        s_list_head->pushback.y = vertical_overlap;
                    else
                        s_list_head->pushback.y = -vertical_overlap;
                    if (other->flags & DCC_CHAR_BODY) {
                        fx32 radius = s_list_head->radius;
                        fx32 adjusted_overlap = overlap - (radius - (((radius << 1) + radius) >> 3));
                        if (adjusted_overlap < 0)
                            overlap = 0;
                        else
                            overlap = FX_Div(adjusted_overlap, horizontal_distance);
                        d_cc_c_start_player_climb(other->other_owner, other);
                    } else
                        overlap = FX_Div(overlap, horizontal_distance);
                    s_list_head->pushback.x = -FX_MUL(separation.x, overlap);
                    s_list_head->pushback.z = -FX_MUL(separation.z, overlap);
                    other->pushback.x = 0;
                    other->pushback.z = 0;
                } else if (!(flags & DCC_NO_VERTICAL_PUSHBACK) && !(other_flags & DCC_NO_VERTICAL_PUSHBACK)) {
                    if (separation.y < 0) {
                        fx32 half_vertical_overlap = vertical_overlap >> 1;
                        s_list_head->pushback.y = half_vertical_overlap;
                        other->pushback.y = -half_vertical_overlap;
                    } else {
                        fx32 half_vertical_overlap = vertical_overlap >> 1;
                        s_list_head->pushback.y = -half_vertical_overlap;
                        other->pushback.y = half_vertical_overlap;
                    }
                    fx32 ratio = FX_Div(overlap, horizontal_distance) >> 1;
                    s_list_head->pushback.x = -FX_MUL(separation.x, ratio);
                    s_list_head->pushback.z = -FX_MUL(separation.z, ratio);
                    other->pushback.x = FX_MUL(separation.x, ratio);
                    other->pushback.z = FX_MUL(separation.z, ratio);
                }
            }
        }

        {
            dCc_c* next_collider = s_list_head->next;
            s_list_head->prev = 0;
            s_list_head->next = 0;
            s_list_head = next_collider;
        }
    } while (s_list_head != 0);
}
