#include "game/game_common.h"
#include "nitro/fx/fx_types.h"
#include "menu/doodle/picker.h"
#include "menu/gfx3d/menu_camera.h"
#include "nitro/fx/fx_coprocessor.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/doodle/doodle.h"

void picker_build_group(Ov007Picker* self, int group_index)
{
    Ov007StrokePath* stroke;
    const Ov007PickerParams* params;
    int flags_then_offset;
    int count;
    int i;
    Ov007PointList* point_list;
    int strokeLength;
    int *xs, *ys;
    int last;
    int dx, dz, close_distance, end_gap_squared;
    const Ov007PickerParams* close_params;

    stroke = self->groups[group_index];
    params = self->params;
    count = stroke->point_count;
    flags_then_offset = POINTLIST_OWNS_POINTS;
    strokeLength = stroke_path_get_length(stroke);

    close_params = self->params;
    xs = stroke->x_coords;
    ys = stroke->y_coords;
    last = count - 1;
    close_distance = FX_MUL(strokeLength, close_params->close_factor);
    dx = xs[0] - xs[last];
    dz = ys[0] - ys[last];
    end_gap_squared = FX_MUL(dx, dx) + FX_MUL(dz, dz);
    if (FX_Sqrt(end_gap_squared) <= close_distance)
        flags_then_offset |= POINTLIST_CLOSED;

    {
        Ov007PointList* new_list = point_list_create(
                SPRING_MODE_XY, stroke->point_count, params->point_mass, flags_then_offset
        );
        flags_then_offset = count * (int)sizeof(VecFx32);
        self->point_lists[group_index] = new_list;
    }
    point_list = self->point_lists[group_index];

    self->group_points[group_index] = (VecFx32*)menu_mem_alloc(0, flags_then_offset);
    self->group_point_copies[group_index] = (VecFx32*)menu_mem_alloc(0, flags_then_offset);
    self->group_links[group_index] = (Ov007Link**)menu_mem_alloc(0, count << 2);

    i = 0;
    if (count > 0) {
        flags_then_offset = 0;
        do {
            Ov007Link* new_link = link_create();
            self->group_links[group_index][i] = new_link;
            link_connect(new_link, self->pos_point, point_list->items[i]);
            {
                int base = (int)self->group_points[group_index];
                point_list->items[i]->target = (VecFx32*)(base + flags_then_offset);
            }
            {
                Ov007Camera* camera = self->camera;
                int base = (int)self->group_points[group_index];
                VecFx32* out = (VecFx32*)(base + flags_then_offset);
                camera_unproject(camera, stroke->x_coords[i], stroke->y_coords[i], -camera->distance, out);
            }
            {
                int copy_base = (int)self->group_point_copies[group_index];
                int point_base = (int)self->group_points[group_index];
                VecFx32* copy = (VecFx32*)(copy_base + flags_then_offset);
                VecFx32* point = (VecFx32*)(point_base + flags_then_offset);
                flags_then_offset += sizeof(VecFx32);
                i++;
                *copy = *point;
            }
        } while (i < count);
    }

    self->head_links[group_index] = link_create();
    self->tail_links[group_index] = link_create();
    point_list_bind_links(point_list);
}
