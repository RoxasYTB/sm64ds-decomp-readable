#ifndef STAGE_MAP_H
#define STAGE_MAP_H

#include "base_types.h"
#include "game/stage/area_ids.h"

struct CLPSBlock;

typedef struct CourseObjectList {
    u16 count;
    u8 pad[2];
    void* entries;
} CourseObjectList;

typedef struct CourseObjectSubList {
    u8 category_and_star;
    u8 count;
    u8 pad[2];
    void* entries;
} CourseObjectSubList;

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

typedef struct CourseSimpleObject {
    u16 raw;
    s16 x;
    s16 y;
    s16 z;
} CourseSimpleObject;

typedef struct CourseObject {
    u16 raw;
    s16 x;
    s16 y;
    s16 z;
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    u16 param;
} CourseObject;

typedef struct PathPoint {
    s16 x;
    s16 y;
    s16 z;
} PathPoint;

typedef struct CourseDoorEntry {
    s16 x;
    s16 y;
    s16 z;
    s16 angle;
    u16 param;
    u16 type;
} CourseDoorEntry;

typedef struct CourseExitEntry {
    s16 x;
    s16 y;
    s16 z;
    s16 rot_x;
    s16 rot_y;

    u8 param[4];
} CourseExitEntry;

typedef struct WarpSource {
    s16 x;
    s16 y;
    s16 z;
    u16 param;
} WarpSource;

typedef struct WarpTarget {
    s16 x;
    s16 y;
    s16 z;
    u16 param;
} WarpTarget;

typedef struct CourseFogEntry {
    u8 enabled;
    u8 color[3];
    u16 near;
    u16 far;
} CourseFogEntry;

typedef struct CourseViewEntry {
    u8 type;
    u8 p1;
    s16 x;
    s16 y;
    s16 z;
    u8 pad[2];
    s16 angle_y;
    u16 pad_c;
} CourseViewEntry;

typedef struct CourseArea {
    struct CourseObjectList* obj_table;
    void* bta;
    s8 minimap_id;
    u8 pad[3];
} CourseArea;

typedef struct CourseRecord {
    struct CLPSBlock* clps;
    struct CourseObjectList* obj_table;
    u16 model_file_id;
    u16 kcl_file_id;
    u16 minimap_tiles_file;
    u16 minimap_palette_file;
    struct CourseArea* areas;
    u8 area_count;
    u8 camera_flags;
    s16 minimap_scale;
    u32 skybox;
} CourseRecord;

typedef char ObjTableSizeMustBe8[sizeof(CourseObjectList) == 8 ? 1 : -1];
typedef char ObjSubTableSizeMustBe8[sizeof(CourseObjectSubList) == 8 ? 1 : -1];
typedef char SimpleEntrySizeMustBe8[sizeof(CourseSimpleObject) == 8 ? 1 : -1];
typedef char StandardEntrySizeMustBe0x10[sizeof(CourseObject) == 0x10 ? 1 : -1];
typedef char DoorEntrySizeMustBe0xc[sizeof(CourseDoorEntry) == 0xc ? 1 : -1];
typedef char ExitEntrySizeMustBe0xe[sizeof(CourseExitEntry) == 0xe ? 1 : -1];
typedef char TeleportSourceEntrySizeMustBe8[sizeof(WarpSource) == 8 ? 1 : -1];
typedef char TeleportDestSizeMustBe8[sizeof(WarpTarget) == 8 ? 1 : -1];
typedef char FogEntrySizeMustBe8[sizeof(CourseFogEntry) == 8 ? 1 : -1];
typedef char PathNodeSizeMustBe6[sizeof(PathPoint) == 6 ? 1 : -1];
typedef char ViewEntrySizeMustBe0xe[sizeof(CourseViewEntry) == 0xe ? 1 : -1];
typedef char AreaSizeMustBe0xc[sizeof(CourseArea) == 0xc ? 1 : -1];
typedef char LevelRecSizeMustBe0x1c[sizeof(CourseRecord) == 0x1c ? 1 : -1];

#endif
