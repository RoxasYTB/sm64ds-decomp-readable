#ifndef OV007_SPRITE_H
#define OV007_SPRITE_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"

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

struct MenuCamera;

typedef struct MenuSprite {
    s32 draw_flags;
    s32 screen_x;
    s32 screen_y;
    u16 width;
    u16 height;
    s32 depth;
    VecFx32 pos;
    s32 world_width;
    s32 world_height;
    VecFx32 pos_offset;
    u16 rot_x;
    u16 rot_y;
    u16 rot_z;
    char pad_3a[2];
    s32 scale_x;
    s32 scale_y;
    u16 color;
    u16 corner_colors[4];
    u8 polygon_id;
    char pad_4f;
    s32 alpha;
    s32 polygon_attr;
    u16 frameCount;
    u16 frame;
    void** frames;
    u16 repeat_u;
    u16 repeat_v;
    s32 tex_repeat;
    s32 tex_flip;
    s32 tex_color0;
    s16 tex_s;
    s16 tex_t;
    s32 shadow_scale_x;
    s32 shadow_scale_y;
    u8 shadow_alpha_drop;
    u8 shadow_polygon_id;
    VecFx16 shadow_offset;
    u16* tilemap;
#ifdef __cplusplus
    void destroy();
    void draw_self();
    void draw_quad(u16 color, int alpha, int polygon_id, int flags, s16* offset);
    void draw_relative(MenuSprite* child, struct MenuCamera* camera);
    void load_transform();
    void place_in_world(MenuCamera* camera);
    void size_for_camera(MenuCamera* camera);
    void size_relative(MenuSprite* sprite, struct MenuCamera* camera);
#endif
} MenuSprite;

typedef char Ov007SpriteSizeMustBe0x88[sizeof(MenuSprite) == 0x88 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif

struct MenuCamera;

MenuSprite* sprite_create(int frameCount);

#ifdef __cplusplus
}
#endif

#endif
