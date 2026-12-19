#include "types.h"
#include "nitro/fx/fx.h"
#include "dExtModel_c.h"
#include "Ov007Work.h"
#include "Ov007Model.h"
#include "nitro/fx/fx_vec.h"

/* Per figure: the Q12 gain applied to bone 0's matrix entry that sets the target's y
 * offset, and the Q12 weight of the bone's own y against the offset point's in the
 * result. */
#define TITLE_ZOOM_Y_GAIN_FIGURE_0 0x8543
#define TITLE_ZOOM_Y_GAIN_FIGURE_1 0x987b
#define TITLE_ZOOM_BASE_WEIGHT_FIGURE_0 0xbb8
#define TITLE_ZOOM_BASE_WEIGHT_FIGURE_1 0x960

/* Where the camera zooms to when B leaves the title (Title_UpdateZoom):
 * the face's x, a y part way to a point below the head bone, and a shorter
 * camera distance, per figure. */
void Title_GetZoomTarget(Vector3 *out, Vector3 *distance) {
    int weight;
    struct Ov007Work *work;
    Matrix4x3 *head;
    VecFx32 *base;
    VecFx32 below;
    VecFx32 offset;

    work = gMenuWork;
    /* bone 0's transform */
    head = work->model->model->transforms;
    offset.z = 0;
    offset.y = 0;
    offset.x = 0;
    base = &head->t;
    /* figureIndex is only ever 0 or 1 here; the ROM has no default arm either, so
       any other value would read weight uninitialised. */
    switch (work->figureIndex) {
    case 0:
        offset.y = FX_MUL((-head->r.m[1][1]), TITLE_ZOOM_Y_GAIN_FIGURE_0);
        weight = TITLE_ZOOM_BASE_WEIGHT_FIGURE_0;
        distance->x = distance->x - FX32_CONST(5);
        break;
    case 1:
        offset.y = FX_MUL(head->r.m[0][1], TITLE_ZOOM_Y_GAIN_FIGURE_1);
        weight = TITLE_ZOOM_BASE_WEIGHT_FIGURE_1;
        distance->x = distance->x - FX32_CONST(10);
        break;
    }
    VEC_Add(base, &offset, &below);
    out->x = base->x;
    out->y = (((long long)(FX32_CONST(1.0) - weight) * below.y + (long long)weight * base->y) >> 12);
}
