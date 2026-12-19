#ifndef NITRO_GX_G2_H
#define NITRO_GX_G2_H

#include "base_types.h"
#include "nitro/hw/io_registers.h"

struct Mat2x2;

#ifdef __cplusplus
extern "C" {
#endif
void G2x_SetBGyAffine_(volatile unsigned short*, struct Mat2x2*, int, int, int, int);
void G2x_SetBlendAlpha_(volatile unsigned short*, int, int, int, int);
void G2x_SetBlendBrightness_(volatile unsigned short*, int, int);
void G2x_ChangeBlendBrightness_(volatile unsigned short*, int);
#ifdef __cplusplus
}
#endif

#define G2_SetBG2Affine(mtx, center_x, center_y, x1, y1)     G2x_SetBGyAffine_(&REG_BG2PA, (mtx), (center_x), (center_y), (x1), (y1))
#define G2_SetBG3Affine(mtx, center_x, center_y, x1, y1)     G2x_SetBGyAffine_(&REG_BG3PA, (mtx), (center_x), (center_y), (x1), (y1))
#define G2S_SetBG2Affine(mtx, center_x, center_y, x1, y1)     G2x_SetBGyAffine_(&REG_DB_BG2PA, (mtx), (center_x), (center_y), (x1), (y1))
#define G2S_SetBG3Affine(mtx, center_x, center_y, x1, y1)     G2x_SetBGyAffine_(&REG_DB_BG3PA, (mtx), (center_x), (center_y), (x1), (y1))

#define G2_SetBlendAlpha(plane1, dst_planes, ev1, ev2)     G2x_SetBlendAlpha_(&REG_BLDCNT, (plane1), (dst_planes), (ev1), (ev2))
#define G2S_SetBlendAlpha(plane1, dst_planes, ev1, ev2)     G2x_SetBlendAlpha_(&REG_DB_BLDCNT, (plane1), (dst_planes), (ev1), (ev2))
#define G2_SetBlendBrightness(plane, blend_fade)     G2x_SetBlendBrightness_(&REG_BLDCNT, (plane), (blend_fade))
#define G2S_SetBlendBrightness(plane, blend_fade)     G2x_SetBlendBrightness_(&REG_DB_BLDCNT, (plane), (blend_fade))
#define G2_ChangeBlendBrightness(blend_fade)     G2x_ChangeBlendBrightness_(&REG_BLDCNT, (blend_fade))
#define G2S_ChangeBlendBrightness(blend_fade)     G2x_ChangeBlendBrightness_(&REG_DB_BLDCNT, (blend_fade))

#define G2_BlendNone() (REG_BLDCNT = 0)
#define G2S_BlendNone() (REG_DB_BLDCNT = 0)

#define G2_SetBG0Offset(h_offset, v_offset) (REG_BG0OFS = (u32)(((h_offset) & 0x1ff) | (((v_offset) << 16) & 0x1ff0000)))
#define G2_SetBG1Offset(h_offset, v_offset) (REG_BG1OFS = (u32)(((h_offset) & 0x1ff) | (((v_offset) << 16) & 0x1ff0000)))
#define G2_SetBG2Offset(h_offset, v_offset) (REG_BG2OFS = (u32)(((h_offset) & 0x1ff) | (((v_offset) << 16) & 0x1ff0000)))
#define G2_SetBG3Offset(h_offset, v_offset) (REG_BG3OFS = (u32)(((h_offset) & 0x1ff) | (((v_offset) << 16) & 0x1ff0000)))
#define G2S_SetBG0Offset(h_offset, v_offset) (REG_DB_BG0OFS = (u32)(((h_offset) & 0x1ff) | (((v_offset) << 16) & 0x1ff0000)))
#define G2S_SetBG1Offset(h_offset, v_offset) (REG_DB_BG1OFS = (u32)(((h_offset) & 0x1ff) | (((v_offset) << 16) & 0x1ff0000)))
#define G2S_SetBG2Offset(h_offset, v_offset) (REG_DB_BG2OFS = (u32)(((h_offset) & 0x1ff) | (((v_offset) << 16) & 0x1ff0000)))
#define G2S_SetBG3Offset(h_offset, v_offset) (REG_DB_BG3OFS = (u32)(((h_offset) & 0x1ff) | (((v_offset) << 16) & 0x1ff0000)))

#define GX_WND_PLANEMASK_NONE 0x00
#define GX_WND_PLANEMASK_BG0  0x01
#define GX_WND_PLANEMASK_BG1  0x02
#define GX_WND_PLANEMASK_BG2  0x04
#define GX_WND_PLANEMASK_BG3  0x08
#define GX_WND_PLANEMASK_OBJ  0x10
#define GX_BLEND_PLANEMASK_BD 0x20

#define G2x_SetWndPlane_(reg, mask, shift, window_mask, effect) \
    do { \
        u32 wnd_tmp = (u32)(((reg) & ~(mask)) | ((u32)(window_mask) << (shift))); \
        if (effect) \
            wnd_tmp |= 0x20 << (shift); \
        (reg) = (u16)wnd_tmp; \
    } while (0)
#define G2_SetWnd0InsidePlane(window_mask, effect)    G2x_SetWndPlane_(REG_WININ, 0x3f, 0, (window_mask), (effect))
#define G2_SetWnd1InsidePlane(window_mask, effect)    G2x_SetWndPlane_(REG_WININ, 0x3f00, 8, (window_mask), (effect))
#define G2_SetWndOutsidePlane(window_mask, effect)    G2x_SetWndPlane_(REG_WINOUT, 0x3f, 0, (window_mask), (effect))
#define G2_SetWndOBJInsidePlane(window_mask, effect)  G2x_SetWndPlane_(REG_WINOUT, 0x3f00, 8, (window_mask), (effect))
#define G2S_SetWnd0InsidePlane(window_mask, effect)   G2x_SetWndPlane_(REG_DB_WININ, 0x3f, 0, (window_mask), (effect))
#define G2S_SetWnd1InsidePlane(window_mask, effect)   G2x_SetWndPlane_(REG_DB_WININ, 0x3f00, 8, (window_mask), (effect))
#define G2S_SetWndOutsidePlane(window_mask, effect)   G2x_SetWndPlane_(REG_DB_WINOUT, 0x3f, 0, (window_mask), (effect))
#define G2S_SetWndOBJInsidePlane(window_mask, effect) G2x_SetWndPlane_(REG_DB_WINOUT, 0x3f00, 8, (window_mask), (effect))

#define G2x_SetWndPosition_(reg_h, reg_v, x1, y1, x2, y2) \
    ((reg_h) = (u16)((((x1) << 8) & 0xff00) | ((x2) & 0xff)), \
     (reg_v) = (u16)((((y1) << 8) & 0xff00) | ((y2) & 0xff)))
#define G2_SetWnd0Position(x1, y1, x2, y2)  G2x_SetWndPosition_(REG_WIN0H, REG_WIN0V, (x1), (y1), (x2), (y2))
#define G2_SetWnd1Position(x1, y1, x2, y2)  G2x_SetWndPosition_(REG_WIN1H, REG_WIN1V, (x1), (y1), (x2), (y2))
#define G2S_SetWnd0Position(x1, y1, x2, y2) G2x_SetWndPosition_(REG_DB_WIN0H, REG_DB_WIN0V, (x1), (y1), (x2), (y2))
#define G2S_SetWnd1Position(x1, y1, x2, y2) G2x_SetWndPosition_(REG_DB_WIN1H, REG_DB_WIN1V, (x1), (y1), (x2), (y2))

#endif
