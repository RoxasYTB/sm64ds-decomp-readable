#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void Grid_Clear(Ov007Grid *grid) {
    grid->rows = 0;
    grid->columns = grid->rows;
    grid->columnLists = 0;
    grid->rowLists = grid->columnLists;
}
