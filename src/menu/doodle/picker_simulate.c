#include "game/game_common.h"
#include "nitro/fx/fx_types.h"
#include "menu/doodle/picker.h"
#include "nitro/fx/fx_vector.h"
#include "menu/doodle/doodle.h"

#define BOUNCE_BACK(velocity) FX_MUL(velocity, -1000)
#define POS_LINK_STIFFNESS 3000
#define PICKER_POS_LINK_DAMPING 2000

void picker_simulate(Ov007Picker* self, int shift)
{
    int substep_shift;
    int substep;
    int count;
    int damping;
    int group_index;
    int point_index;
    int first_group;
    int first_point;
    int no_force;
    int pos_link_damping;
    int no_damping;
    VecFx32 backup;
    VecFx32* min;
    VecFx32* max;

    substep_shift = shift;
    damping = self->params->damping;
    count = 1 << substep_shift;
    backup = self->pos;
    min = &self->bounds_min;
    max = &self->bounds_max;
    VEC_Add(&self->pos_offset, &self->pos, &self->pos);

    substep = 0;
    if (count > 0) {
        first_group = 0;
        first_point = 0;
        no_force = 0;
        pos_link_damping = PICKER_POS_LINK_DAMPING;
        no_damping = 0;
        do {
            group_index = first_group;
            if (self->group_count > 0) {
                do {
                    Ov007PointList* point_list = self->point_lists[group_index];
                    point_list_step_springs(
                            point_list,
                            self->spring_constants[PICKER_SPRING_LIST_STIFFNESS],
                            self->spring_constants[PICKER_SPRING_LIST_DAMPING]
                    );
                    if (group_index >= 1) {
                        link_spring_xy(
                                self->head_links[group_index],
                                self->spring_constants[PICKER_SPRING_ENDLINK_STIFFNESS],
                                self->spring_constants[PICKER_SPRING_ENDLINK_DAMPING]
                        );
                        link_spring_xy(
                                self->tail_links[group_index],
                                self->spring_constants[PICKER_SPRING_ENDLINK_STIFFNESS],
                                self->spring_constants[PICKER_SPRING_ENDLINK_DAMPING]
                        );
                    }
                    point_index = first_point;
                    if (point_list->count > 0) {
                        do {
                            Ov007Follower* node = point_list->items[point_index];
                            link_spring_xy(
                                    self->group_links[group_index][point_index],
                                    self->spring_constants[PICKER_SPRING_POINT_STIFFNESS],
                                    self->spring_constants[PICKER_SPRING_POINT_DAMPING]
                            );
                            follower_integrate_xy(node, damping, substep_shift);
                            {
                                VecFx32* pt = node->target;
                                if (min->x > pt->x) {
                                    pt->x = min->x;
                                    node->velocity.x = BOUNCE_BACK(node->velocity.x);
                                } else if (max->x < pt->x) {
                                    pt->x = max->x;
                                    node->velocity.x = BOUNCE_BACK(node->velocity.x);
                                }
                            }
                            {
                                VecFx32* pt = node->target;
                                if (min->y > pt->y) {
                                    pt->y = min->y;
                                    node->velocity.y = BOUNCE_BACK(node->velocity.y);
                                } else if (max->y < pt->y) {
                                    pt->y = max->y;
                                    node->velocity.y = BOUNCE_BACK(node->velocity.y);
                                }
                            }
                            point_index++;
                        } while (point_index < point_list->count);
                    }
                    group_index++;
                } while (group_index < self->group_count);
            }
            if (self->mode == PICKER_MODE_LINK) {
                self->pos_point->force.z = no_force;
                self->pos_point->force.y = self->pos_point->force.z;
                self->pos_point->force.x = self->pos_point->force.y;
                link_spring_xy(self->link, POS_LINK_STIFFNESS, pos_link_damping);
                follower_integrate_xyz(self->pos_point, no_damping, substep_shift);
            }
            substep++;
        } while (substep < count);
    }

    self->pos = backup;
}
