#include "menu/doodle/stroke_path.h"
#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

int picker_commit_stroke(Ov007Picker *self) {
    int status = 1;
    Ov007StrokePath *strokePath = self->path;
    if (strokePath->point_count == 0 || self->group_count >= self->max_groups) {
        status = 0;
    } else {
        picker_commit_stroke_at(self, self->group_count);
        self->group_count++;
        if (self->group_count >= self->max_groups)
            status = PICKER_COMMIT_LAST;
        stroke_path_clear(strokePath);
    }
    return status;
}
