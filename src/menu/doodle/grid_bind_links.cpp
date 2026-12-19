#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void grid_bind_links(Ov007Grid *grid) {
    int i;
    for (i = 0; i < grid->rows; i++) {
        point_list_bind_links(grid->row_lists[i]);
    }
    for (i = 0; i < grid->columns; i++) {
        point_list_bind_links(grid->column_lists[i]);
    }
}
