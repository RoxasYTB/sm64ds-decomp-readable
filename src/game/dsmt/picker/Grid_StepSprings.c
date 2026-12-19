#include "Ov007Spring.h"

extern void PointList_StepSprings(Ov007PointList *list, int stiffness, int damping);

void Grid_StepSprings(Ov007Grid *grid, int stiffness, int damping) {
    int i;
    for (i = 0; i < grid->rows; i++) {
        PointList_StepSprings(grid->rowLists[i], stiffness, damping);
    }
    for (i = 0; i < grid->columns; i++) {
        PointList_StepSprings(grid->columnLists[i], stiffness, damping);
    }
}
