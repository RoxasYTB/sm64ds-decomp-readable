#include "base_types.h"
#include "menu/doodle/stroke_path.h"
#include "menu/doodle/picker.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/doodle/doodle.h"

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
