#include "nitro/gx/g3imm.h"
#include "nitro/gx/g3imm_cmd.h"
#include "dsmt/picker.h"

#define STROKE_POLYGON_ATTR 0x060000c0

void Stroke_SetPolygonStyle(int color, int alpha) {
    G3_TexImageParam(GX_TEXFMT_NONE, GX_TEXGEN_NONE, GX_TEXSIZE_S8, GX_TEXSIZE_T8,
                     GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_USE, 0);
    REG_COLOR = color;
    REG_POLYGON_ATTR = STROKE_POLYGON_ATTR | (alpha << 16);
}
