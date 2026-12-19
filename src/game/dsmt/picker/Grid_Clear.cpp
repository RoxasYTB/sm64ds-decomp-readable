#include "Ov007Spring.h"
#include "dsmt/picker.h"

void Grid_Clear(Ov007Grid *grid) {
    grid->rows = 0;
    grid->columns = grid->rows;
    grid->columnLists = 0;
    grid->rowLists = grid->columnLists;
}
