#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void grid_clear(MenuGrid* grid)
{
    grid->rows = 0;
    grid->columns = grid->rows;
    grid->column_lists = 0;
    grid->row_lists = grid->column_lists;
}
