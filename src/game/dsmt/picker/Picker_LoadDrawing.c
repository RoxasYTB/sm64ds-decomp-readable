#include "Ov007StrokePath.h"
#include "Ov007Picker.h"
#include "Ov007MenuMem.h"

extern int Picker_CountPoints(void *picker);

void Picker_LoadDrawing(Ov007Picker *self, int count, const int *pointCounts, const void *xCoords,
                         const void *yCoords, const int *const *progressThresholds, int mode) {
    int i;
    MenuMem_GetMaxAllocSize();
    Picker_Clear(self, 1);
    for (i = 0; i < count; i++) {
        switch (mode) {
        case 0:
            self->groups[i] =
                StrokePath_CreateFromInts(pointCounts[i], ((const int *const *)xCoords)[i],
                                    ((const int *const *)yCoords)[i], progressThresholds[i]);
            break;
        case 1:
            self->groups[i] = StrokePath_CreateFromBytes(
                pointCounts[i], ((const unsigned char *const *)xCoords)[i],
                ((const unsigned char *const *)yCoords)[i], progressThresholds[i]);
            break;
        }
        Picker_BuildGroup(self, i);
    }
    self->groupCount = count;
    self->totalPoints = Picker_CountPoints(self);
    MenuMem_GetMaxAllocSize();
}
