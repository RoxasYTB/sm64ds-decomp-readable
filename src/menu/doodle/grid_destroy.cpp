#include "menu/doodle/spring.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

void grid_destroy(Ov007Grid* grid)
{
    int i;
    for (i = 0; i < grid->rows; i++)
        point_list_destroy(grid->row_lists[i]);
    for (i = 0; i < grid->columns; i++)
        point_list_destroy(grid->column_lists[i]);
    menu_mem_free(grid->row_lists);
    menu_mem_free(grid->column_lists);
    menu_mem_free(grid);
}
