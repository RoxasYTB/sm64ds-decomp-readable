#include "Ov007Spring.h"
#include "Ov007MenuMem.h"
#include "dsmt/picker.h"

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
