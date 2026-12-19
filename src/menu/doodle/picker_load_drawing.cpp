#include "menu/doodle/stroke_path.h"
#include "menu/doodle/picker.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

void picker_load_drawing(
        Ov007Picker* self,
        int count,
        const int* point_counts,
        const void* x_coords,
        const void* y_coords,
        const int* const* progress_thresholds,
        int mode
)
{
    int i;
    menu_mem_get_max_alloc_size();
    picker_clear(self, 1);
    for (i = 0; i < count; i++) {
        switch (mode) {
            case 0:
                self->groups[i] = stroke_path_create_from_ints(
                        point_counts[i],
                        ((const int* const*)x_coords)[i],
                        ((const int* const*)y_coords)[i],
                        progress_thresholds[i]
                );
                break;
            case 1:
                self->groups[i] = stroke_path_create_from_bytes(
                        point_counts[i],
                        ((const unsigned char* const*)x_coords)[i],
                        ((const unsigned char* const*)y_coords)[i],
                        progress_thresholds[i]
                );
                break;
        }
        picker_build_group(self, i);
    }
    self->group_count = count;
    self->total_points = picker_count_points(self);
    menu_mem_get_max_alloc_size();
}
