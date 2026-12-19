#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void grid_step_springs(Ov007Grid* grid, int stiffness, int damping)
{
    int i;
    for (i = 0; i < grid->rows; i++) {
        point_list_step_springs(grid->row_lists[i], stiffness, damping);
    }
    for (i = 0; i < grid->columns; i++) {
        point_list_step_springs(grid->column_lists[i], stiffness, damping);
    }
}
