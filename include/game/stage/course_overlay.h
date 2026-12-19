#ifndef LVL_OVERLAY_H
#define LVL_OVERLAY_H
#include "base_types.h"

struct CLPSBlock;

struct LVLOverlay {
#ifdef __cplusplus

    struct CourseObjectList {
        u16 count;
        u8 pad_002[2];
        void* entries;
    };

    struct CourseObjectSubList {
        u8 category_and_star;
        u8 count;
        u8 pad_002[2];
        void* entries;
    };

    struct CourseExitEntry {
        s16 x;
        s16 y;
        s16 z;
        s16 rot_x;
        s16 rot_y;
        u8 param[4];
    };

    struct CourseDoorEntry {
        s16 x;
        s16 y;
        s16 z;
        s16 angle;
        u16 param;
        u16 type;
    };

    struct WarpSource {
        s16 x;
        s16 y;
        s16 z;
        u16 param;
    };

    struct CourseObject {
        u16 raw;
        s16 x;
        s16 y;
        s16 z;
        ShortVec3 rot;
        u16 param;
#ifdef __cplusplus
        void set_entrance_objs(int count);
#endif
    };

    struct CourseSimpleObject {
        u16 raw;
        s16 x;
        s16 y;
        s16 z;
    };

    struct CourseArea {
        CourseObjectList* obj_table;
        void* bta;
        s8 minimap_id;
        u8 pad_009[3];
    };

    CLPSBlock* clps;
    CourseObjectList* obj_table;
    u16 model_file_id;
    u16 kcl_file_id;
    u16 minimap_tiles_file;
    u16 minimap_palette_file;
    CourseArea* areas;
    u8 area_count;
#endif
};

#ifdef __cplusplus

typedef char LVLOverlayObjTableSizeMustBe0x8[sizeof(LVLOverlay::CourseObjectList) == 0x8 ? 1 : -1];
typedef char LVLOverlayObjSubTableSizeMustBe0x8[sizeof(LVLOverlay::CourseObjectSubList) == 0x8 ? 1 : -1];
typedef char LVLOverlayExitEntrySizeMustBe0xe[sizeof(LVLOverlay::CourseExitEntry) == 0xe ? 1 : -1];
typedef char LVLOverlayDoorEntrySizeMustBe0xc[sizeof(LVLOverlay::CourseDoorEntry) == 0xc ? 1 : -1];
typedef char LVLOverlayAreaSizeMustBe0xc[sizeof(LVLOverlay::CourseArea) == 0xc ? 1 : -1];
typedef char
        LVLOverlayTeleportSourceEntrySizeMustBe0x8[sizeof(LVLOverlay::WarpSource) == 0x8 ? 1 : -1];
typedef char LVLOverlayStandardEntrySizeMustBe0x10[sizeof(LVLOverlay::CourseObject) == 0x10 ? 1 : -1];
typedef char LVLOverlaySimpleEntrySizeMustBe0x8[sizeof(LVLOverlay::CourseSimpleObject) == 0x8 ? 1 : -1];
#endif

#endif
