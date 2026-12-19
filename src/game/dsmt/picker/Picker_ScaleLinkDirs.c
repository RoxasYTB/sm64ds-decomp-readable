#include "types.h"
#include "Ov007Picker.h"
#include "Ov007Fixed.h"

/* Sets each point's link direction to its rest offset from restPos, scaled
 * by scaleX on x and scaleY on y. */
void Picker_ScaleLinkDirs(struct Ov007Picker *self, int scaleX, int scaleY) {
    int i;
    int j;
    int restX, restY;
    int x, y;
    int dx, dy;
    struct Ov007Link *link;
    int *dir;
    long long scaleX64, scaleY64;

    i = 0;
    if (self->groupCount <= 0)
        return;

    scaleX64 = scaleX;
    scaleY64 = scaleY;

    do {
        j = 0;
        if (self->pointLists[i]->count > 0) {
            do {
                link = self->groupLinks[i][j];
                dir = &link->dir.x;
                restX = self->restPos.x;
                restY = self->restPos.y;
                x = self->groupPointCopies[i][j].x;
                y = self->groupPointCopies[i][j].y;
                dx = restX - x;
                dy = restY - y;

                /* Spelled out: FX_MUL's cast changes the register use. */
                dir[0] = ((scaleX64 * dx + FX_ROUND_HALF) >> 12);
                dir[1] = ((scaleY64 * dy + FX_ROUND_HALF) >> 12);
                j++;
            } while (j < self->pointLists[i]->count);
        }
        i++;
    } while (i < self->groupCount);
}
