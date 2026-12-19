#include "Ov007Spring.h"

extern void Follower_IntegrateZ(Ov007Follower *f, int damping, int shift);

void Grid_IntegrateZ(Ov007Grid *grid, int damping, int shift) {
    int j, i;
    for (i = 0; i < grid->rows; i++)
        for (j = 0; j < grid->columns; j++)
            Follower_IntegrateZ(grid->rowLists[i]->items[j], damping, shift);
}
