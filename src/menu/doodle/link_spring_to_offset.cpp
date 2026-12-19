#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_vector.h"
#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void link_spring_to_offset(Ov007Link *link, int stiffness, int damping) {
    VecFx32 offset_error, scaled, offset;
    int neg_stiffness, neg_damping;

    VEC_Subtract(link->from->target, link->to->target, &offset);
    VEC_Subtract(&offset, &link->dir, &offset_error);

    neg_stiffness = -stiffness;
    scaled.x = FX_MUL(neg_stiffness, offset_error.x);
    scaled.y = FX_MUL(neg_stiffness, offset_error.y);
    scaled.z = FX_MUL(neg_stiffness, offset_error.z);

    VEC_Add(&link->from->force, &scaled, &link->from->force);
    VEC_Subtract(&link->to->force, &scaled, &link->to->force);

    neg_damping = -damping;
    VEC_MultAdd(neg_damping, &link->from->velocity, &link->from->force, &link->from->force);
    VEC_MultAdd(neg_damping, &link->to->velocity, &link->to->force, &link->to->force);
}
