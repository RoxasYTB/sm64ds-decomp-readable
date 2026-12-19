#include "types.h"
#include "Ov007StrokePath.h"
#include "Ov007Picker.h"
#include "Ov007Camera.h"
#include "dsmt/g3d.h"
#include "dsmt/picker.h"

int Picker_AppendPoint(Ov007Picker *picker, int x, int y, int progress) {
    int added = 0;
    Ov007StrokePath *path = picker->path;
    if (picker->totalPoints < picker->maxPoints) {
        int last = path->pointCount - 1;
        const Ov007PickerParams *params = picker->params;
        if (StrokePath_AppendPoint(path, x << 12, y << 12, params->minLen, params->maxLen,
                                params->minTurn) != 0) {
            int idx = last + 1;
            path->progressThresholds[idx] = progress;
            picker->totalPoints++;
            Camera_Unproject(picker->camera, path->xCoords[idx], path->yCoords[idx],
                                -picker->camera->distance, &picker->pathPoints[idx]);
            added = 1;
        }
    } else {
        added = PICKER_APPEND_FULL;
    }
    return added;
}
