#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void grid_integrate_z(Ov007Grid* grid, int damping, int shift)
{
    int j, i;
    for (i = 0; i < grid->rows; i++)
        for (j = 0; j < grid->columns; j++)
            follower_integrate_z(grid->row_lists[i]->items[j], damping, shift);
}
