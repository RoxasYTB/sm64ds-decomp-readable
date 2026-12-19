#include "menu/doodle/spring.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

void Grid_Destroy(Ov007Grid *grid) {
    int i;
    for (i = 0; i < grid->rows; i++)
        PointList_Destroy(grid->rowLists[i]);
    for (i = 0; i < grid->columns; i++)
        PointList_Destroy(grid->columnLists[i]);
    MenuMem_Free(grid->rowLists);
    MenuMem_Free(grid->columnLists);
    MenuMem_Free(grid);
}
