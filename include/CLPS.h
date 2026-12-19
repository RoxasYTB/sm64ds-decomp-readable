#ifndef CLPS_H
#define CLPS_H

#include "types.h"

/* The collision-property entry a KCL triangle's attribute word indexes into.
 *
 * EIGHT BYTES, two words, pinned by the lookup CLPS_GetEntry:
 *
 *     e = *(u8 **)block;
 *     if (e == 0 || *(u16 *)(e + 4) != 8) -> the default entry at gDefaultClps
 *     *out = e + 8 + (index << 3);
 *
 * so the block is an 8-byte header carrying the entry stride at +4 (checked to
 * be exactly 8), the entries begin at +8, and the stride is 8. Every accessor
 * below reads only w0 and w1, which is the second, independent confirmation of
 * the width.
 *
 * dBgW_Kc::GetSurfaceInfo hands tri->attribute to that lookup UNMASKED --
 * in this game the KCL attribute word IS the CLPS index.
 *
 * BIT LAYOUT, decoded from the matched accessors rather than guessed. Each of
 * these is a one-line matched function in src/, named here beside what it reads:
 *
 *   w0 & 0x1f            CLPS::GetSoundType      sound-table offset: daPly_c plays
 *                                                0xe2 + it, daShl_c 0xf2 + it
 *   w0 & 0x20            SurfaceInfo_TestFlag0x20   water
 *   (w0 >> 6)  & 0x3f    CLPS::GetViewID         dCamera_c passes it to GetViewObj;
 *                                                0x3f is "no view"
 *   (w0 >> 12) & 0x7     CLPS::GetFloorClass     daPly_c.h's slipperiness class
 *   (w0 >> 15) & 0xf     CLPS::GetCameraBehavior dCamera_c::ChooseModeForAreaType picks
 *                                                its framing by it; 0 is none
 *   (w0 >> 19) & 0x1f    CLPS::GetSurfaceType    dBgCh::ShouldPassThrough
 *                                                Impl special-cases 0x11 and 0x14
 *   w0 & 0x01000000      CLPS::IsCameraPassThrough
 *   w0 & 0x02000000      CLPS_IsToxic           toxic (dBgCh::IsDetectingToxic)
 *   w0 & 0x04000000      CLPS::IsCameraOnly
 *   w1 & 0xff            CLPS::GetPathID         daPly_c's current push hands it to
 *                                                PathPtr::FromID; 0xff is "no path"
 *
 * The fields are left as the two raw words on purpose: naming them would mean
 * choosing bitfield boundaries the accessors do not evidence as a partition
 * (0x1f and 0x20 overlap the same low byte, and bits 5 and 27..31 are read by
 * nothing in src/). The accessors are the interface.
 *
 * The six the player's floor update (daPly_c::SetFloorSurfaceInfo) reads are
 * const members, each named for what its consumers do with the value (the
 * table above): dBgCh::ShouldPassThroughImpl and the player both treat
 * GetSurfaceType's value as the surface type, and include/daPly_c.h traces
 * GetFloorClass's value through five slope and slide tables. The water and
 * toxic tests still take a raw word pointer; the camera tests are const
 * members returning the original masks.
 */

struct CLPS {
    u32 w0;                 /* 0x00 */
    u32 w1;                 /* 0x04 */

#ifdef __cplusplus
    int GetPathID() const;
    int GetSoundType() const;
    int GetViewID() const;
    int GetFloorClass() const;
    int GetCameraBehavior() const;
    int GetSurfaceType() const;
    /* Inferred from camera mode in dBgCh::ShouldPassThroughImpl. */
    int IsCameraPassThrough() const;
    int IsCameraOnly() const;
    /* Store the default entry (0xfc0, 0xff), the words dBgPc's constructor
       also writes; coined name. */
    void SetDefault();
#endif
};

/* Building an entry, the same layout as the accessors above read it. The level and
 * actor collision tables are written with these, so a reader sees the fields instead
 * of two packed words:
 *
 *     {CLPS_W0(surfaceType, floorClass, soundType, viewID, cameraBehavior, flags), pathID}
 *
 * flags is 0 or an OR of the bits below; viewID is CLPS_NO_VIEW for none, pathID
 * CLPS_NO_PATH for none. An unused entry in a block is CLPS_UNUSED_ENTRY. */
#define CLPS_TAG          0x53504c43 /* "CLPS", little-endian */
#define CLPS_ENTRY_STRIDE 8          /* sizeof(struct CLPS), checked by CLPS_GetEntry */

#define CLPS_WATER               0x00000020
#define CLPS_CAMERA_PASS_THROUGH 0x01000000
#define CLPS_TOXIC               0x02000000
#define CLPS_CAMERA_ONLY         0x04000000

#define CLPS_SOUND_TYPE_MASK      0x1f
#define CLPS_VIEW_SHIFT           6
#define CLPS_VIEW_MASK            0x3f

/* CLPS::GetSurfaceType's values, named by what their readers do with them. */
#define SURFACE_TYPE_NORMAL            0
#define SURFACE_TYPE_LAVA              1
#define SURFACE_TYPE_HANG_CEILING      3    /* the player grabs it: St_CeilingGrate */
#define SURFACE_TYPE_DEATH_PIT         4
#define SURFACE_TYPE_SAFE_PIT          5    /* falling in reloads the level, no death */
#define SURFACE_TYPE_QUICKSAND_SHALLOW 6    /* 6..9 sink deeper and deeper */
#define SURFACE_TYPE_QUICKSAND_MEDIUM  7
#define SURFACE_TYPE_QUICKSAND_DEEP    8
#define SURFACE_TYPE_QUICKSAND_SINK    9
#define SURFACE_TYPE_CURRENT           0xb  /* pushes along the floor's path */
#define SURFACE_TYPE_LIGHT_BEAM        0xd  /* the castle light beam: look up to fly to SUBLEVEL_HABATAKE */
#define SURFACE_TYPE_RACE_START        0xf
#define SURFACE_TYPE_RACE_GOAL         0x10
#define SURFACE_TYPE_VANISH_WALL       0x11 /* passed through with the vanish cap */
#define SURFACE_TYPE_ENDLESS_STAIRS    0x12
#define SURFACE_TYPE_WIND              0x13 /* St_WindCarry; also a death pit */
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
/* The entry a dBgPc starts with and CLPS::SetDefault stores: no view, no path. */
#define CLPS_DEFAULT_W0 0xfc0 /* CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0) */
#define CLPS_DEFAULT_W1 CLPS_NO_PATH

typedef char CLPS_size_must_be_0x8[sizeof(struct CLPS) == 0x8 ? 1 : -1];

/* The block a level or actor hands to dBgW_Kc::SetFile: an 8-byte header
 * whose halfword at +4 is the entry stride, then a fixed-size entry storage
 * span. The count halfword says how many leading entries are valid; unused
 * entries in the retail data are all-ones words, not zero padding.
 *
 * The storage span is padded by entries out to a 0x20-byte multiple. Since
 * the header is 8 bytes, a 0x20-byte block has room for three entries even
 * when count is only one or two. Larger collision sets use the sized spellings
 * below; the suffix is the object's byte size. These are separate types rather
 * than one variable-length type because the stage-map objects have fixed ROM
 * extents and mwccarm sorts data objects by sizeof. */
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

#endif /* CLPS_H */
