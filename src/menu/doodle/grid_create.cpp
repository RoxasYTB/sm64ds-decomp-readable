#include "menu/doodle/spring.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

Ov007Grid *grid_create(int spring_mode, int columns, int rows, int point_mass) {
    int i;
    int j;
    Ov007Grid *grid;
    grid = (Ov007Grid *)menu_mem_alloc(0, sizeof(Ov007Grid));
    grid_clear(grid);
    grid->row_lists = (Ov007PointList **)menu_mem_alloc(0, rows * 4);
    grid->column_lists = (Ov007PointList **)menu_mem_alloc(0, columns * 4);
    grid->columns = columns;
    grid->rows = rows;
    for (j = 0; j < rows; j++) {
        grid->row_lists[j] = point_list_create(spring_mode, columns, point_mass, POINTLIST_OWNS_POINTS);
    }
    for (i = 0; i < columns; i++) {
        grid->column_lists[i] = point_list_create(spring_mode, rows, point_mass, 0);
        for (j = 0; j < rows; j++) {
            grid->column_lists[i]->items[j] = grid->row_lists[j]->items[i];
        }
    }
    return grid;
}
