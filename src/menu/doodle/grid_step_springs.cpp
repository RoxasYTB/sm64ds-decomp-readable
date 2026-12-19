#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void Grid_StepSprings(Ov007Grid *grid, int stiffness, int damping) {
    int i;
    for (i = 0; i < grid->rows; i++) {
        PointList_StepSprings(grid->rowLists[i], stiffness, damping);
    }
    for (i = 0; i < grid->columns; i++) {
        PointList_StepSprings(grid->columnLists[i], stiffness, damping);
    }
}
