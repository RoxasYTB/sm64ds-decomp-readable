#ifndef OV007_SPRITE_H
#define OV007_SPRITE_H

#include "types.h"
#include "nitro/fx/fx.h"

#define SPRITE_DRAW_PLAIN         0x01
#define SPRITE_DRAW_CORNER_COLORS 0x02
#define SPRITE_DRAW_SHADOW        0x04
#define SPRITE_DRAW_TILEMAP       0x08

#define SPRITE_DEFAULT_POLYGON_ID 0x23
#define SPRITE_SHADOW_POLYGON_ID  0x24
#define SPRITE_SHADOW_ALPHA_DROP  25
#define SPRITE_TEX_REPEAT_BOTH    3
#define SPRITE_TILE_EMPTY         0xffff
#define POLYGON_ALPHA_MASK        0xff

typedef struct Ov007Sprite {
    s32 drawFlags;
    s32 screenX;
    s32 screenY;
    u16 width;
    u16 height;
    s32 depth;
    VecFx32 pos;
    s32 worldWidth;
    s32 worldHeight;
    VecFx32 posOffset;
    u16 rotX;
    u16 rotY;
    u16 rotZ;
    char pad_3a[2];
    s32 scaleX;
    s32 scaleY;
    u16 color;
    u16 cornerColors[4];
    u8 polygonId;
    char pad_4f;
    s32 alpha;
    s32 polygonAttr;
    u16 frameCount;
    u16 frame;
    void **frames;
    u16 repeatU;
    u16 repeatV;
    s32 texRepeat;
    s32 texFlip;
    s32 texColor0;
    s16 texS;
    s16 texT;
    s32 shadowScaleX;
    s32 shadowScaleY;
    u8 shadowAlphaDrop;
    u8 shadowPolygonId;
    VecFx16 shadowOffset;
    u16 *tilemap;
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
