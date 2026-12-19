#ifndef CLPS_H
#define CLPS_H

#include "base_types.h"

struct SurfaceParams {
    u32 w0;
    u32 w1;

#ifdef __cplusplus
    int get_path_id() const;
    int get_sound_type() const;
    int get_view_id() const;
    int get_floor_class() const;
    int get_camera_behavior() const;
    int get_surface_type() const;
    int is_camera_pass_through() const;
    int is_camera_only() const;

    void set_default();
#endif
};

#define CLPS_TAG          0x53504c43
#define CLPS_ENTRY_STRIDE 8

#define CLPS_WATER               0x00000020
#define CLPS_CAMERA_PASS_THROUGH 0x01000000
#define CLPS_TOXIC               0x02000000
#define CLPS_CAMERA_ONLY         0x04000000

#define CLPS_SOUND_TYPE_MASK      0x1f
#define CLPS_VIEW_SHIFT           6
#define CLPS_VIEW_MASK            0x3f

#define SURFACE_TYPE_NORMAL            0
#define SURFACE_TYPE_LAVA              1
#define SURFACE_TYPE_HANG_CEILING      3
#define SURFACE_TYPE_DEATH_PIT         4
#define SURFACE_TYPE_SAFE_PIT          5
#define SURFACE_TYPE_QUICKSAND_SHALLOW 6
#define SURFACE_TYPE_QUICKSAND_MEDIUM  7
#define SURFACE_TYPE_QUICKSAND_DEEP    8
#define SURFACE_TYPE_QUICKSAND_SINK    9
#define SURFACE_TYPE_CURRENT           0xb
#define SURFACE_TYPE_LIGHT_BEAM        0xd
#define SURFACE_TYPE_RACE_START        0xf
#define SURFACE_TYPE_RACE_GOAL         0x10
#define SURFACE_TYPE_VANISH_WALL       0x11
#define SURFACE_TYPE_ENDLESS_STAIRS    0x12
#define SURFACE_TYPE_WIND              0x13
#define CLPS_FLOOR_CLASS_SHIFT    12
#define CLPS_FLOOR_CLASS_MASK     0x7
#define CLPS_CAMERA_BEHAVIOR_SHIFT 15
#define CLPS_CAMERA_BEHAVIOR_MASK 0xf
#define CLPS_SURFACE_TYPE_SHIFT   19
#define CLPS_SURFACE_TYPE_MASK    0x1f
#define CLPS_PATH_MASK            0xff

#define CLPS_NO_VIEW 0x3f
#define CLPS_NO_PATH 0xff

#define CLPS_W0(surface_type, floorClass, sound_type, viewID, camera_behavior, flags)               \
    ((u32)(sound_type) | ((u32)(viewID) << 6) | ((u32)(floorClass) << 12) |                      \
     ((u32)(camera_behavior) << 15) | ((u32)(surface_type) << 19) | (u32)(flags))
#define CLPS_UNUSED_ENTRY {0xffffffff, 0xffffffff}
#define CLPS_DEFAULT_W0 0xfc0
#define CLPS_DEFAULT_W1 CLPS_NO_PATH

typedef char CLPSSizeMustBe0x8[sizeof(struct SurfaceParams) == 0x8 ? 1 : -1];

typedef struct CLPSBlock {
    u32 tag;
    u16 stride;
    u16 count;
    struct SurfaceParams entries[3];
} CLPSBlock;

typedef struct CLPSBlock64 {
    u32 tag;
    u16 stride;
    u16 count;
    struct SurfaceParams entries[7];
} CLPSBlock64;

typedef struct CLPSBlock96 {
    u32 tag;
    u16 stride;
    u16 count;
    struct SurfaceParams entries[11];
} CLPSBlock96;

typedef struct CLPSBlock128 {
    u32 tag;
    u16 stride;
    u16 count;
    struct SurfaceParams entries[15];
} CLPSBlock128;

typedef struct CLPSBlock160 {
    u32 tag;
    u16 stride;
    u16 count;
    struct SurfaceParams entries[19];
} CLPSBlock160;

typedef struct CLPSBlock192 {
    u32 tag;
    u16 stride;
    u16 count;
    struct SurfaceParams entries[23];
} CLPSBlock192;

typedef struct CLPSBlock224 {
    u32 tag;
    u16 stride;
    u16 count;
    struct SurfaceParams entries[27];
} CLPSBlock224;

typedef struct CLPSBlock256 {
    u32 tag;
    u16 stride;
    u16 count;
    struct SurfaceParams entries[31];
} CLPSBlock256;

typedef struct CLPSBlock288 {
    u32 tag;
    u16 stride;
    u16 count;
    struct SurfaceParams entries[35];
} CLPSBlock288;

typedef struct CLPSBlock320 {
    u32 tag;
    u16 stride;
    u16 count;
    struct SurfaceParams entries[39];
} CLPSBlock320;

typedef struct CLPSBlock448 {
    u32 tag;
    u16 stride;
    u16 count;
    struct SurfaceParams entries[55];
} CLPSBlock448;

typedef struct CLPSBlock800 {
    u32 tag;
    u16 stride;
    u16 count;
    struct SurfaceParams entries[99];
} CLPSBlock800;

typedef struct CLPSBlock1376 {
    u32 tag;
    u16 stride;
    u16 count;
    struct SurfaceParams entries[171];
} CLPSBlock1376;

typedef char CLPSBlockSizeMustBe0x20[sizeof(CLPSBlock) == 0x20 ? 1 : -1];
typedef char CLPSBlock64SizeMustBe0x40[sizeof(CLPSBlock64) == 0x40 ? 1 : -1];
typedef char CLPSBlock96SizeMustBe0x60[sizeof(CLPSBlock96) == 0x60 ? 1 : -1];
typedef char CLPSBlock128SizeMustBe0x80[sizeof(CLPSBlock128) == 0x80 ? 1 : -1];
typedef char CLPSBlock160SizeMustBe0xa0[sizeof(CLPSBlock160) == 0xa0 ? 1 : -1];
typedef char CLPSBlock192SizeMustBe0xc0[sizeof(CLPSBlock192) == 0xc0 ? 1 : -1];
typedef char CLPSBlock224SizeMustBe0xe0[sizeof(CLPSBlock224) == 0xe0 ? 1 : -1];
typedef char CLPSBlock256SizeMustBe0x100[sizeof(CLPSBlock256) == 0x100 ? 1 : -1];
typedef char CLPSBlock288SizeMustBe0x120[sizeof(CLPSBlock288) == 0x120 ? 1 : -1];
typedef char CLPSBlock320SizeMustBe0x140[sizeof(CLPSBlock320) == 0x140 ? 1 : -1];
typedef char CLPSBlock448SizeMustBe0x1c0[sizeof(CLPSBlock448) == 0x1c0 ? 1 : -1];
typedef char CLPSBlock800SizeMustBe0x320[sizeof(CLPSBlock800) == 0x320 ? 1 : -1];
typedef char CLPSBlock1376SizeMustBe0x560[sizeof(CLPSBlock1376) == 0x560 ? 1 : -1];

#endif
