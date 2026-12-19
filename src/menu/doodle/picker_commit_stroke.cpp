#include "menu/doodle/stroke_path.h"
#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

int Picker_CommitStroke(Ov007Picker *self) {
    int status = 1;
    Ov007StrokePath *strokePath = self->path;
    if (strokePath->pointCount == 0 || self->groupCount >= self->maxGroups) {
        status = 0;
    } else {
        Picker_CommitStrokeAt(self, self->groupCount);
        self->groupCount++;
        if (self->groupCount >= self->maxGroups)
            status = PICKER_COMMIT_LAST;
        StrokePath_Clear(strokePath);
    }
    return status;
}
