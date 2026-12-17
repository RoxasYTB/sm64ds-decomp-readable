#include "common.h"
#include "nitro/fx/fx.h"
#include "Ov007Picker.h"
#include "nitro/fx/fx_vec.h"

extern void PointList_StepSprings(Ov007PointList *list, int stiffness, int damping);
extern void Link_SpringXY(struct Ov007Link *link, int stiffness, int damping);
extern void Follower_IntegrateXY(Ov007Follower *f, int damping, int shift);
extern void Follower_IntegrateXYZ(Ov007Follower *f, int damping, int shift);

#define DIVR(x) FX_MUL(x, -1000)

/* One simulation frame of the picker, in 1 << shift substeps with pos
 * offset by posOffset: each group's chain, head/tail and radial springs,
 * then its points integrated and clamped to the bounds (a clamped axis
 * bounces back at about -0.24 of its velocity); in mode 2 also `link`
 * and posPoint. */
void Picker_Simulate(char *sb, int shift) {
    Ov007Picker *self = (Ov007Picker *)sb;
    int p;
    int oc;
    int count;
    int damping;
    int fp;
    int r8;
    int start_fp;
    int start_r8;
    int v18;
    int v1c;
    int v20;
    VecFx32 backup;
    VecFx32 *min;
    VecFx32 *max;

    p = shift;
    damping = self->params->damping;
    count = 1 << p;
    backup = self->pos;
    min = &self->boundsMin;
    max = &self->boundsMax;
    VEC_Add(&self->posOffset, &self->pos, &self->pos);

    oc = 0;
    if (count > 0) {
        start_fp = 0;
        start_r8 = 0;
        v18 = 0;
        v1c = 0x7d0;
        v20 = 0;
        do {
            fp = start_fp;
            if (self->groupCount > 0) {
                do {
                    Ov007PointList *pointList = self->pointLists[fp];
                    PointList_StepSprings(pointList, self->springConstants[0], self->springConstants[1]);
                    if (fp >= 1) {
                        Link_SpringXY(self->headLinks[fp], self->springConstants[4],
                                            self->springConstants[5]);
                        Link_SpringXY(self->tailLinks[fp], self->springConstants[4],
                                            self->springConstants[5]);
                    }
                    r8 = start_r8;
                    if (pointList->count > 0) {
                        do {
                            Ov007Follower *node = pointList->items[r8];
                            Link_SpringXY(self->groupLinks[fp][r8], self->springConstants[2],
                                                self->springConstants[3]);
                            Follower_IntegrateXY(node, damping, p);
                            {
                                VecFx32 *pt = node->target;
                                if (min->x > pt->x) {
                                    pt->x = min->x;
                                    node->velocity.x = DIVR(node->velocity.x);
                                } else if (max->x < pt->x) {
                                    pt->x = max->x;
                                    node->velocity.x = DIVR(node->velocity.x);
                                }
                            }
                            {
                                VecFx32 *pt = node->target;
                                if (min->y > pt->y) {
                                    pt->y = min->y;
                                    node->velocity.y = DIVR(node->velocity.y);
                                } else if (max->y < pt->y) {
                                    pt->y = max->y;
                                    node->velocity.y = DIVR(node->velocity.y);
                                }
                            }
                            r8++;
                        } while (r8 < pointList->count);
                    }
                    fp++;
                } while (fp < self->groupCount);
            }
            if (self->mode == 2) {
                self->posPoint->force.z = v18;
                self->posPoint->force.y = self->posPoint->force.z;
                self->posPoint->force.x = self->posPoint->force.y;
                Link_SpringXY(self->link, 0xbb8, v1c);
                Follower_IntegrateXYZ(self->posPoint, v20, p);
            }
            oc++;
        } while (oc < count);
    }

    self->pos = backup;
}
