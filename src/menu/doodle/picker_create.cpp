#include "menu/doodle/picker.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

Ov007Picker* picker_create(
        int max_groups,
        int max_points,
        int path_capacity,
        struct Ov007Camera* camera,
        const Ov007PickerParams* params,
        const int* spring_constants
)
{
    Ov007Picker* picker = (Ov007Picker*)menu_mem_alloc(0, sizeof(Ov007Picker));
    int pointer_table_size = max_groups << 2;
    int index_table_size;
    int i;

    picker->max_groups = max_groups;
    picker->max_points = max_points;
    picker->spring_constants = spring_constants;
    picker->params = params;
    picker->camera = camera;

    picker->group_points = (VecFx32**)menu_mem_alloc(0, pointer_table_size);
    picker->group_point_copies = (VecFx32**)menu_mem_alloc(0, pointer_table_size);
    picker->word30 = 0;
    picker->groups = (Ov007StrokePath**)menu_mem_alloc(0, pointer_table_size);
    picker->point_lists = (Ov007PointList**)menu_mem_alloc(0, pointer_table_size);

    index_table_size = max_groups << 1;
    picker->head_link_groups = (u16*)menu_mem_alloc(0, index_table_size);
    picker->tail_link_groups = (u16*)menu_mem_alloc(0, index_table_size);
    picker->head_link_points = (u16*)menu_mem_alloc(0, index_table_size);
    picker->tail_link_points = (u16*)menu_mem_alloc(0, index_table_size);

    picker->group_links = (Ov007Link***)menu_mem_alloc(0, pointer_table_size);
    picker->head_links = (Ov007Link**)menu_mem_alloc(0, pointer_table_size);
    picker->tail_links = (Ov007Link**)menu_mem_alloc(0, pointer_table_size);

    picker_reset(picker);

    for (i = 0; i < max_groups; i++) {
        picker->groups[i] = 0;
        picker->tail_link_groups[i] = PICKER_LINK_UNSET;
        picker->head_link_groups[i] = picker->tail_link_groups[i];
        picker->tail_link_points[i] = PICKER_LINK_UNSET;
        picker->head_link_points[i] = picker->tail_link_points[i];
    }

    picker->pos_point = follower_create(&picker->pos, FX32_CONST(10));
    picker->anchor_point = follower_create(&picker->anchor_pos, FX32_ONE);
    picker->link = link_create();
    link_connect(picker->link, picker->anchor_point, picker->pos_point);

    picker->path = stroke_path_create(OV007_PATH_PLANAR, path_capacity, OV007_PATH_HAS_PROGRESS);
    picker->path_points = (VecFx32*)menu_mem_alloc(0, path_capacity * sizeof(VecFx32));

    picker_clear(picker, 1);
    return picker;
}
