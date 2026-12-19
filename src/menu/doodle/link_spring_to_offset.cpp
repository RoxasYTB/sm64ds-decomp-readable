#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_vector.h"
#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void Link_SpringToOffset(Ov007Link *link, int stiffness, int damping) {
    VecFx32 offsetError, scaled, offset;
    int negStiffness, negDamping;

    VEC_Subtract(link->from->target, link->to->target, &offset);
    VEC_Subtract(&offset, &link->dir, &offsetError);

    negStiffness = -stiffness;
    scaled.x = FX_MUL(negStiffness, offsetError.x);
    scaled.y = FX_MUL(negStiffness, offsetError.y);
    scaled.z = FX_MUL(negStiffness, offsetError.z);

    VEC_Add(&link->from->force, &scaled, &link->from->force);
    VEC_Subtract(&link->to->force, &scaled, &link->to->force);

    negDamping = -damping;
    VEC_MultAdd(negDamping, &link->from->velocity, &link->from->force, &link->from->force);
    VEC_MultAdd(negDamping, &link->to->velocity, &link->to->force, &link->to->force);
}
