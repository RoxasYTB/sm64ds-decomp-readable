#ifndef CLPS_H
#define CLPS_H

#include "base_types.h"

struct CLPS {
    u32 w0;
    u32 w1;

#ifdef __cplusplus
    int GetPathID() const;
    int GetSoundType() const;
    int GetViewID() const;
    int GetFloorClass() const;
    int GetCameraBehavior() const;
    int GetSurfaceType() const;
    int IsCameraPassThrough() const;
    int IsCameraOnly() const;

    void SetDefault();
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

#define CLPS_W0(surfaceType, floorClass, soundType, viewID, cameraBehavior, flags)               \
    ((u32)(soundType) | ((u32)(viewID) << 6) | ((u32)(floorClass) << 12) |                      \
     ((u32)(cameraBehavior) << 15) | ((u32)(surfaceType) << 19) | (u32)(flags))
#define CLPS_UNUSED_ENTRY {0xffffffff, 0xffffffff}
#define CLPS_DEFAULT_W0 0xfc0
#define CLPS_DEFAULT_W1 CLPS_NO_PATH

typedef char CLPS_size_must_be_0x8[sizeof(struct CLPS) == 0x8 ? 1 : -1];

typedef struct CLPS_Block {
    u32 tag;
    u16 stride;
    u16 count;
    struct CLPS entries[3];
} CLPS_Block;

typedef struct CLPS_Block64 {
    u32 tag;
    u16 stride;
    u16 count;
    struct CLPS entries[7];
} CLPS_Block64;

typedef struct CLPS_Block96 {
    u32 tag;
    u16 stride;
    u16 count;
    struct CLPS entries[11];
} CLPS_Block96;

typedef struct CLPS_Block128 {
    u32 tag;
    u16 stride;
    u16 count;
    struct CLPS entries[15];
} CLPS_Block128;

typedef struct CLPS_Block160 {
    u32 tag;
    u16 stride;
    u16 count;
    struct CLPS entries[19];
} CLPS_Block160;

typedef struct CLPS_Block192 {
    u32 tag;
    u16 stride;
    u16 count;
    struct CLPS entries[23];
} CLPS_Block192;

typedef struct CLPS_Block224 {
    u32 tag;
    u16 stride;
    u16 count;
    struct CLPS entries[27];
} CLPS_Block224;

typedef struct CLPS_Block256 {
    u32 tag;
    u16 stride;
    u16 count;
    struct CLPS entries[31];
} CLPS_Block256;

typedef struct CLPS_Block288 {
    u32 tag;
    u16 stride;
    u16 count;
    struct CLPS entries[35];
} CLPS_Block288;

typedef struct CLPS_Block320 {
    u32 tag;
    u16 stride;
    u16 count;
    struct CLPS entries[39];
} CLPS_Block320;

typedef struct CLPS_Block448 {
    u32 tag;
    u16 stride;
    u16 count;
    struct CLPS entries[55];
} CLPS_Block448;

typedef struct CLPS_Block800 {
    u32 tag;
    u16 stride;
    u16 count;
    struct CLPS entries[99];
} CLPS_Block800;

typedef struct CLPS_Block1376 {
    u32 tag;
    u16 stride;
    u16 count;
    struct CLPS entries[171];
} CLPS_Block1376;

typedef char CLPS_Block_size_must_be_0x20[sizeof(CLPS_Block) == 0x20 ? 1 : -1];
typedef char CLPS_Block64_size_must_be_0x40[sizeof(CLPS_Block64) == 0x40 ? 1 : -1];
typedef char CLPS_Block96_size_must_be_0x60[sizeof(CLPS_Block96) == 0x60 ? 1 : -1];
typedef char CLPS_Block128_size_must_be_0x80[sizeof(CLPS_Block128) == 0x80 ? 1 : -1];
typedef char CLPS_Block160_size_must_be_0xa0[sizeof(CLPS_Block160) == 0xa0 ? 1 : -1];
typedef char CLPS_Block192_size_must_be_0xc0[sizeof(CLPS_Block192) == 0xc0 ? 1 : -1];
typedef char CLPS_Block224_size_must_be_0xe0[sizeof(CLPS_Block224) == 0xe0 ? 1 : -1];
typedef char CLPS_Block256_size_must_be_0x100[sizeof(CLPS_Block256) == 0x100 ? 1 : -1];
typedef char CLPS_Block288_size_must_be_0x120[sizeof(CLPS_Block288) == 0x120 ? 1 : -1];
typedef char CLPS_Block320_size_must_be_0x140[sizeof(CLPS_Block320) == 0x140 ? 1 : -1];
typedef char CLPS_Block448_size_must_be_0x1c0[sizeof(CLPS_Block448) == 0x1c0 ? 1 : -1];
typedef char CLPS_Block800_size_must_be_0x320[sizeof(CLPS_Block800) == 0x320 ? 1 : -1];
typedef char CLPS_Block1376_size_must_be_0x560[sizeof(CLPS_Block1376) == 0x560 ? 1 : -1];

#endif
