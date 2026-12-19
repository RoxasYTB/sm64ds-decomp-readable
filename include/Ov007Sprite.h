#ifndef OV007_SPRITE_H
#define OV007_SPRITE_H

#include "types.h"
#include "nitro/fx/fx.h"

/* Ov007Sprite::drawFlags. */
#define SPRITE_DRAW_PLAIN         0x01 /* plain quad */
#define SPRITE_DRAW_CORNER_COLORS 0x02 /* per-vertex corner colours */
#define SPRITE_DRAW_SHADOW        0x04 /* Sprite_Draw adds a black shadow pass */
#define SPRITE_DRAW_TILEMAP       0x08 /* draws the tile map */

/* Sprite_Create's defaults and the POLYGON_ATTR fields Sprite_Draw fills. */
#define SPRITE_DEFAULT_POLYGON_ID 0x23
#define SPRITE_SHADOW_POLYGON_ID  0x24
#define SPRITE_SHADOW_ALPHA_DROP  25   /* subtracted from the 0..31 alpha for the shadow pass */
#define SPRITE_TEX_REPEAT_BOTH    3    /* BindTexImageParam `repeat`: repeat in S and T */
#define SPRITE_TILE_EMPTY         0xffff /* a tile map entry that draws no cell */
#define POLYGON_ALPHA_MASK        0xff

/* Reconstructed layout and name, not recovered class identity (no RTTI, no
 * vtable; plain C helpers). The 0x88-byte screen-space textured quad that
 * Sprite_Create allocates and initialises and Sprite_Destroy frees.
 * Field roles come from its readers: Sprite_PlaceInWorld (screen -> world),
 * Sprite_SizeForCamera (world size), Sprite_LoadTransform (transform),
 * Sprite_Draw (draw + drop shadow) and Sprite_DrawQuad (quad). */
typedef struct Ov007Sprite {
    s32 drawFlags;   /* 0x00: Sprite_DrawQuad: 1|2 plain quad, 2 corner colours; Sprite_Draw: 4 shadow; 8 tilemap */
    s32 screenX;     /* 0x04: Sprite_PlaceInWorld -> Camera_Unproject centres it on 0x80000 (128 px) */
    s32 screenY;     /* 0x08: Sprite_PlaceInWorld -> Camera_Unproject centres it on 0x60000 (96 px) */
    u16 width;       /* 0x0c: pixels; Sprite_SizeForCamera scales it, Sprite_DrawQuad uses it as the texel width */
    u16 height;      /* 0x0e */
    s32 depth;       /* 0x10: Sprite_PlaceInWorld view z; Sprite_SizeForCamera scales width/height by |depth| */
    VecFx32 pos;     /* 0x14: Sprite_PlaceInWorld writes the world position, Sprite_LoadTransform translates by it */
    s32 worldWidth;  /* 0x20: Sprite_SizeForCamera result; Sprite_DrawQuad quad width */
    s32 worldHeight; /* 0x24 */
    VecFx32 posOffset;   /* 0x28: Sprite_LoadTransform adds it to pos */
    u16 rotX;            /* 0x34: Sprite_LoadTransform rotation angles */
    u16 rotY;            /* 0x36 */
    u16 rotZ;            /* 0x38 */
    char pad_3a[2];      /* 0x3a */
    s32 scaleX;          /* 0x3c: Sprite_LoadTransform MTX_SCALE */
    s32 scaleY;          /* 0x40 */
    u16 color;           /* 0x44: Sprite_Draw -> Sprite_DrawQuad COLOR */
    u16 cornerColors[4]; /* 0x46: Sprite_DrawQuad per-vertex COLOR when drawFlags & 2 */
    u8 polygonId;        /* 0x4e: Sprite_Draw -> Sprite_DrawQuad POLYGON_ATTR bits 24-29 */
    char pad_4f;         /* 0x4f */
    s32 alpha;           /* 0x50: Q12; Sprite_Draw passes (alpha >> 12) & 0xff as POLYGON_ATTR alpha */
    s32 polygonAttr;     /* 0x54: Sprite_DrawQuad ORs it into POLYGON_ATTR */
    u16 frameCount;      /* 0x58: Sprite_Create sizes frames[] by it */
    u16 frame;           /* 0x5a: Sprite_DrawQuad draws frames[frame] */
    void **frames;       /* 0x5c: texture records (mgr textures[] entries) */
    u16 repeatU;         /* 0x60: Sprite_DrawQuad texture repeat count; 1 means use width */
    u16 repeatV;         /* 0x62: 1 means use height */
    s32 texRepeat;       /* 0x64: BindTexImageParam `repeat` */
    s32 texFlip;         /* 0x68: BindTexImageParam `flip` */
    s32 texColor0;       /* 0x6c: BindTexImageParam `color0` */
    s16 texS;            /* 0x70: Sprite_DrawQuad texel origin */
    s16 texT;            /* 0x72 */
    s32 shadowScaleX;    /* 0x74: Sprite_Draw second, black, offset pass: medium-confidence "shadow" */
    s32 shadowScaleY;    /* 0x78 */
    u8 shadowAlphaDrop;  /* 0x7c: subtracted from the alpha for the shadow pass */
    u8 shadowPolygonId;  /* 0x7d */
    VecFx16 shadowOffset; /* 0x7e: Sprite_Draw passes it as the shadow pass's vector */
    u16 *tilemap;        /* 0x84: Sprite_DrawQuad tile map when drawFlags & 8 */
} Ov007Sprite;

typedef char Ov007Sprite_size_must_be_0x88[sizeof(Ov007Sprite) == 0x88 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif

struct Ov007Camera;

Ov007Sprite *Sprite_Create(int frameCount);
void Sprite_PlaceInWorld(Ov007Sprite *sprite, struct Ov007Camera *camera);
void Sprite_SizeForCamera(Ov007Sprite *sprite, struct Ov007Camera *camera);
void Sprite_LoadTransform(Ov007Sprite *sprite);
void Sprite_Draw(Ov007Sprite *sprite);
void Sprite_SizeRelative(Ov007Sprite *base, Ov007Sprite *sprite, struct Ov007Camera *camera);
void Sprite_DrawRelative(Ov007Sprite *parent, Ov007Sprite *child, struct Ov007Camera *camera);
void Sprite_DrawQuad(Ov007Sprite *sprite, u16 color, int alpha, int polygonId, int flags,
                         s16 *vec);

#ifdef __cplusplus
}
void Sprite_Destroy(Ov007Sprite *sprite);
#endif

#endif
