#include "menu/doodle/stroke_path.h"
#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

void picker_commit_stroke_at(Ov007Picker *self, int idx) {
    Ov007StrokePath *src;
    Ov007StrokePath *strokePath;
    int check;

    picker_free_group(self, idx);

    src = self->path;
    self->groups[idx] = stroke_path_copy_range(src, 0, src->point_count - 1);

    strokePath = self->groups[idx];
    check = self->params->merge_angle;
    if (check >= 0) {
        stroke_path_straighten(strokePath, check);
        stroke_path_update_segments(strokePath);
        stroke_path_update_extrema(strokePath);
    }

    picker_build_group(self, idx);
}
