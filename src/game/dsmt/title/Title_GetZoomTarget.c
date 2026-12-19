#include "types.h"
#include "nitro/fx/fx.h"
#include "dExtModel_c.h"
#include "Ov007Work.h"
#include "Ov007Model.h"
#include "nitro/fx/fx_vec.h"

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
        offset.y = FX_MUL((-head->r.m[1][1]), 0x8543);
        weight = 0xbb8;
        distance->x = distance->x - FX32_CONST(5);
        break;
    case 1:
        offset.y = FX_MUL(head->r.m[0][1], 0x987b);
        weight = 0x960;
        distance->x = distance->x - FX32_CONST(10);
        break;
    }
    VEC_Add(base, &offset, &below);
    out->x = base->x;
    out->y = (((long long)(0x1000 - weight) * below.y + (long long)weight * base->y) >> 12);
}
