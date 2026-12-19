#include "common.h"
#include "nitro/fx/fx.h"
#include "Ov007Picker.h"
#include "nitro/fx/fx_vec.h"

extern void PointList_StepSprings(Ov007PointList *list, int stiffness, int damping);
extern void Link_SpringXY(struct Ov007Link *link, int stiffness, int damping);
extern void Follower_IntegrateXY(Ov007Follower *follower, int damping, int shift);
extern void Follower_IntegrateXYZ(Ov007Follower *follower, int damping, int shift);

/* A point clamped to the bounds keeps about -0.24 of its speed on that axis. */
#define BOUNCE_BACK(velocity) FX_MUL(velocity, -1000)
#define POS_LINK_STIFFNESS 3000
#define PICKER_POS_LINK_DAMPING 2000 /* Q12 (0x7d0) */

/* One simulation frame of the picker, in 1 << shift substeps with pos
 * offset by posOffset: each group's chain, head/tail and radial springs,
 * then its points integrated and clamped to the bounds (a clamped axis
 * bounces back at about -0.24 of its velocity); in mode 2 also `link`
 * and posPoint. */
void Picker_Simulate(char *picker, int shift) {
    Ov007Picker *self = (Ov007Picker *)picker;
    int substepShift;
    int substep;
    int count;
    int damping;
    int groupIndex;
    int pointIndex;
    int firstGroup;
    int firstPoint;
    int noForce;
    int posLinkDamping;
    int noDamping;
    VecFx32 backup;
    VecFx32 *min;
    VecFx32 *max;

    substepShift = shift;
    damping = self->params->damping;
    count = 1 << substepShift;
    backup = self->pos;
    min = &self->boundsMin;
    max = &self->boundsMax;
    VEC_Add(&self->posOffset, &self->pos, &self->pos);

    substep = 0;
    if (count > 0) {
        firstGroup = 0;
        firstPoint = 0;
        noForce = 0;
        posLinkDamping = PICKER_POS_LINK_DAMPING;
        noDamping = 0;
        do {
            groupIndex = firstGroup;
            if (self->groupCount > 0) {
                do {
                    Ov007PointList *pointList = self->pointLists[groupIndex];
                    PointList_StepSprings(pointList, self->springConstants[PICKER_SPRING_LIST_STIFFNESS], self->springConstants[PICKER_SPRING_LIST_DAMPING]);
                    if (groupIndex >= 1) {
                        Link_SpringXY(self->headLinks[groupIndex], self->springConstants[PICKER_SPRING_ENDLINK_STIFFNESS],
                                            self->springConstants[PICKER_SPRING_ENDLINK_DAMPING]);
                        Link_SpringXY(self->tailLinks[groupIndex], self->springConstants[PICKER_SPRING_ENDLINK_STIFFNESS],
                                            self->springConstants[PICKER_SPRING_ENDLINK_DAMPING]);
                    }
                    pointIndex = firstPoint;
                    if (pointList->count > 0) {
                        do {
                            Ov007Follower *node = pointList->items[pointIndex];
                            Link_SpringXY(self->groupLinks[groupIndex][pointIndex], self->springConstants[PICKER_SPRING_POINT_STIFFNESS],
                                                self->springConstants[PICKER_SPRING_POINT_DAMPING]);
                            Follower_IntegrateXY(node, damping, substepShift);
                            {
                                VecFx32 *pt = node->target;
                                if (min->x > pt->x) {
                                    pt->x = min->x;
                                    node->velocity.x = BOUNCE_BACK(node->velocity.x);
                                } else if (max->x < pt->x) {
                                    pt->x = max->x;
                                    node->velocity.x = BOUNCE_BACK(node->velocity.x);
                                }
                            }
                            {
                                VecFx32 *pt = node->target;
                                if (min->y > pt->y) {
                                    pt->y = min->y;
                                    node->velocity.y = BOUNCE_BACK(node->velocity.y);
                                } else if (max->y < pt->y) {
                                    pt->y = max->y;
                                    node->velocity.y = BOUNCE_BACK(node->velocity.y);
                                }
                            }
                            pointIndex++;
                        } while (pointIndex < pointList->count);
                    }
                    groupIndex++;
                } while (groupIndex < self->groupCount);
            }
            if (self->mode == PICKER_MODE_LINK) {
                self->posPoint->force.z = noForce;
                self->posPoint->force.y = self->posPoint->force.z;
                self->posPoint->force.x = self->posPoint->force.y;
                Link_SpringXY(self->link, POS_LINK_STIFFNESS, posLinkDamping);
                Follower_IntegrateXYZ(self->posPoint, noDamping, substepShift);
            }
            substep++;
        } while (substep < count);
    }

    self->pos = backup;
}
