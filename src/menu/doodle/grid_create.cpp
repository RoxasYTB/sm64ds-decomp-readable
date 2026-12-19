#include "menu/doodle/spring.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

Ov007Grid *Grid_Create(int springMode, int columns, int rows, int pointMass) {
    int i;
    int j;
    Ov007Grid *grid;
    grid = (Ov007Grid *)MenuMem_Alloc(0, sizeof(Ov007Grid));
    Grid_Clear(grid);
    grid->rowLists = (Ov007PointList **)MenuMem_Alloc(0, rows * 4);
    grid->columnLists = (Ov007PointList **)MenuMem_Alloc(0, columns * 4);
    grid->columns = columns;
    grid->rows = rows;
    for (j = 0; j < rows; j++) {
        grid->rowLists[j] = PointList_Create(springMode, columns, pointMass, POINTLIST_OWNS_POINTS);
    }
    for (i = 0; i < columns; i++) {
        grid->columnLists[i] = PointList_Create(springMode, rows, pointMass, 0);
        for (j = 0; j < rows; j++) {
            grid->columnLists[i]->items[j] = grid->rowLists[j]->items[i];
        }
    }
    return grid;
}
