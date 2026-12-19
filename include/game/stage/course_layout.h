#ifndef STAGE_MAP_H
#define STAGE_MAP_H

#include "base_types.h"
#include "game/stage/area_ids.h"

struct CLPSBlock;

typedef struct ObjTable {
    u16 count;
    u8 pad[2];
    void* entries;
} ObjTable;

typedef struct ObjSubTable {
    u8 category_and_star;
    u8 count;
    u8 pad[2];
    void* entries;
} ObjSubTable;

enum LevelObjCategory {
    LVL_OBJ_STANDARD = 0,
    LVL_OBJ_ENTRANCE,
    LVL_OBJ_PATH_NODE,
    LVL_OBJ_PATH,
    LVL_OBJ_VIEW,
    LVL_OBJ_SIMPLE,
    LVL_OBJ_TELEPORT_SOURCE,
    LVL_OBJ_TELEPORT_DEST,
    LVL_OBJ_FOG,
    LVL_OBJ_DOOR,
    LVL_OBJ_EXIT,
    LVL_OBJ_MINIMAP_TILE,
    LVL_OBJ_MINIMAP_SCALE,
    LVL_OBJ_UNUSED_13,
    LVL_OBJ_STAR_CAMERA
};

#define LVL_OBJ_STAR(star) ((star) << 5)

typedef struct SimpleEntry {
    u16 raw;
    s16 x;
    s16 y;
    s16 z;
} SimpleEntry;

typedef struct StandardEntry {
    u16 raw;
    s16 x;
    s16 y;
    s16 z;
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    u16 param;
} StandardEntry;

typedef struct PathNode {
    s16 x;
    s16 y;
    s16 z;
} PathNode;

typedef struct DoorEntry {
    s16 x;
    s16 y;
    s16 z;
    s16 angle;
    u16 param;
    u16 type;
} DoorEntry;

typedef struct ExitEntry {
    s16 x;
    s16 y;
    s16 z;
    s16 rot_x;
    s16 rot_y;

    u8 param[4];
} ExitEntry;

typedef struct TeleportSourceEntry {
    s16 x;
    s16 y;
    s16 z;
    u16 param;
} TeleportSourceEntry;

typedef struct TeleportDest {
    s16 x;
    s16 y;
    s16 z;
    u16 param;
} TeleportDest;

typedef struct FogEntry {
    u8 enabled;
    u8 color[3];
    u16 near;
    u16 far;
} FogEntry;

typedef struct ViewEntry {
    u8 type;
    u8 p1;
    s16 x;
    s16 y;
    s16 z;
    u8 pad[2];
    s16 angle_y;
    u16 pad_c;
} ViewEntry;

typedef struct Area {
    struct ObjTable* obj_table;
    void* bta;
    s8 minimap_id;
    u8 pad[3];
} Area;

typedef struct LevelRec {
    struct CLPSBlock* clps;
    struct ObjTable* obj_table;
    u16 model_file_id;
    u16 kcl_file_id;
    u16 minimap_tiles_file;
    u16 minimap_palette_file;
    struct Area* areas;
    u8 area_count;
    u8 camera_flags;
    s16 minimap_scale;
    u32 skybox;
} LevelRec;

typedef char ObjTableSizeMustBe8[sizeof(ObjTable) == 8 ? 1 : -1];
typedef char ObjSubTableSizeMustBe8[sizeof(ObjSubTable) == 8 ? 1 : -1];
typedef char SimpleEntrySizeMustBe8[sizeof(SimpleEntry) == 8 ? 1 : -1];
typedef char StandardEntrySizeMustBe0x10[sizeof(StandardEntry) == 0x10 ? 1 : -1];
typedef char DoorEntrySizeMustBe0xc[sizeof(DoorEntry) == 0xc ? 1 : -1];
typedef char ExitEntrySizeMustBe0xe[sizeof(ExitEntry) == 0xe ? 1 : -1];
typedef char TeleportSourceEntrySizeMustBe8[sizeof(TeleportSourceEntry) == 8 ? 1 : -1];
typedef char TeleportDestSizeMustBe8[sizeof(TeleportDest) == 8 ? 1 : -1];
typedef char FogEntrySizeMustBe8[sizeof(FogEntry) == 8 ? 1 : -1];
typedef char PathNodeSizeMustBe6[sizeof(PathNode) == 6 ? 1 : -1];
typedef char ViewEntrySizeMustBe0xe[sizeof(ViewEntry) == 0xe ? 1 : -1];
typedef char AreaSizeMustBe0xc[sizeof(Area) == 0xc ? 1 : -1];
typedef char LevelRecSizeMustBe0x1c[sizeof(LevelRec) == 0x1c ? 1 : -1];

#endif
