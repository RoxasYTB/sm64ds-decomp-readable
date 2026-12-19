#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "engine/model/model_base.h"
#include "menu/core/menu_work.h"
#include "menu/gfx3d/menu_model.h"
#include "nitro/fx/fx_vector.h"
#include "menu/title/title_screen.h"

#define TITLE_ZOOM_Y_GAIN_FIGURE_0 0x8543
#define TITLE_ZOOM_Y_GAIN_FIGURE_1 0x987b
#define TITLE_ZOOM_BASE_WEIGHT_FIGURE_0 0xbb8
#define TITLE_ZOOM_BASE_WEIGHT_FIGURE_1 0x960

void title_get_zoom_target(VecFx32* out, fx32* distance)
{
    int weight;
    struct Ov007Work* work;
    Matrix4x3* head;
    VecFx32* base;
    VecFx32 below;
    VecFx32 offset;

    work = g_menu_work;
    head = work->model->model->transforms;
    offset.z = 0;
    offset.y = 0;
    offset.x = 0;
    base = &head->t;

    switch (work->figure_index) {
        case 0:
            offset.y = FX_MUL((-head->r.m[1][1]), TITLE_ZOOM_Y_GAIN_FIGURE_0);
            weight = TITLE_ZOOM_BASE_WEIGHT_FIGURE_0;
            *distance = *distance - FX32_CONST(5);
            break;
        case 1:
            offset.y = FX_MUL(head->r.m[0][1], TITLE_ZOOM_Y_GAIN_FIGURE_1);
            weight = TITLE_ZOOM_BASE_WEIGHT_FIGURE_1;
            *distance = *distance - FX32_CONST(10);
            break;
    }
    VEC_Add(base, &offset, &below);
    out->x = base->x;
    out->y = (((long long)(FX32_CONST(1.0) - weight) * below.y + (long long)weight * base->y) >> 12);
}
