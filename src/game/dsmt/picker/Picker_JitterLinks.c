#include "Ov007Picker.h"

#define JITTER_CHANCE_RANGE 1000
#define JITTER_CHANCE_PER_PERCENT 10

extern int Math_Random(int n);

void Picker_JitterLinks(char *sl, int mode, int percent, int rangeX, int rangeY, int scale) {
    Ov007Picker *self = (Ov007Picker *)sl;
    int i, j;
    int threshold, minX, spanX, minY, spanY;
    VecFx32 *dir;
    int dx;
    int offset;

    i = 0;
    if (self->groupCount <= 0)
        return;

    threshold = percent * JITTER_CHANCE_PER_PERCENT - 1;
    minX = -rangeX;
    minY = -rangeY;
    spanX = rangeX - minX;
    spanY = rangeY - minY;

    do {
        j = 0;
        if (self->pointLists[i]->count > 0) {
            offset = 0;
            do {
                int dy;

                if (Math_Random(JITTER_CHANCE_RANGE) <= threshold) {
                    dir = &self->groupLinks[i][j]->dir;
                    dx = scale * (minX + Math_Random(spanX));
                    dy = scale * (minY + Math_Random(spanY));

                    switch (mode) {
                    case PICKER_JITTER_SET:
                        dir->x = dx;
                        dir->y = dy;
                        break;
                    case PICKER_JITTER_ADD:
                        dir->x += dx;
                        dir->y += dy;
                        break;
                    case PICKER_JITTER_FROM_REST:
                        dir->x =
                            dx + (self->restPos.x -
                                  ((VecFx32 *)((char *)self->groupPointCopies[i] + offset))->x);
                        dir->y =
                            dy + (self->restPos.y -
                                  ((VecFx32 *)((char *)self->groupPointCopies[i] + offset))->y);
                        break;
                    }
                }

                offset += sizeof(VecFx32);
                j++;
            } while (j < self->pointLists[i]->count);
        }
        i++;
    } while (i < self->groupCount);
}
