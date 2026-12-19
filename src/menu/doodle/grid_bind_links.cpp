#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void Grid_BindLinks(Ov007Grid *grid) {
    int i;
    for (i = 0; i < grid->rows; i++) {
        PointList_BindLinks(grid->rowLists[i]);
    }
    for (i = 0; i < grid->columns; i++) {
        PointList_BindLinks(grid->columnLists[i]);
    }
}
