#include "menu/doodle/stroke_path.h"
#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

void Picker_CommitStrokeAt(Ov007Picker *self, int idx) {
    Ov007StrokePath *src;
    Ov007StrokePath *strokePath;
    int check;

    Picker_FreeGroup(self, idx);

    src = self->path;
    self->groups[idx] = StrokePath_CopyRange(src, 0, src->pointCount - 1);

    strokePath = self->groups[idx];
    check = self->params->mergeAngle;
    if (check >= 0) {
        StrokePath_Straighten(strokePath, check);
        StrokePath_UpdateSegments(strokePath);
        StrokePath_UpdateExtrema(strokePath);
    }

    Picker_BuildGroup(self, idx);
}
