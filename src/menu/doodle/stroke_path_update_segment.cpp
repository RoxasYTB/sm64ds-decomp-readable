#include "nitro/fx/fx_types.h"
#include "menu/doodle/stroke_path.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/doodle/doodle.h"

void stroke_path_update_segment(Ov007StrokePath *path, int n) {
    int ang, dy, dx;
    if (n > 0) {
        dy = path->y_coords[n] - path->y_coords[n - 1];
        dx = path->x_coords[n] - path->x_coords[n - 1];
        ang = FX_Atan2(dx, dy);
    } else {
        dx = 0;
        dy = 0;
        ang = 0;
    }
    int dy_squared = FX_MUL(dy, dy);
    int dx_squared = FX_MUL(dx, dx);
    int len = FX_Sqrt(dy_squared + dx_squared);
    path->segment_lengths[n] = len;
    path->segment_angles[n] = -ang;
    if (n == 1) {
        path->segment_angles[0] = path->segment_angles[1];
    }
}
