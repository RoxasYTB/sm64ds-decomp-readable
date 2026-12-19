#ifndef LVL_OVERLAY_H
#define LVL_OVERLAY_H
#include "base_types.h"

struct CLPSBlock;

struct LVLOverlay {
#ifdef __cplusplus

    struct ObjTable {
        u16   count;
        u8    pad_002[2];
        void* entries;
    };

    struct ObjSubTable {
        u8 category_and_star;
        u8    count;
        u8    pad_002[2];
        void* entries;
    };

    struct ExitEntry {
        s16 x;
        s16 y;
        s16 z;
        s16 rot_x;
        s16 rot_y;
        u8  param[4];           
    };

    struct DoorEntry {
        s16 x;
        s16 y;
        s16 z;
        s16 angle;
        u16 param;
        u16 type;
    };

    struct TeleportSourceEntry {
        s16 x;
        s16 y;
        s16 z;
        u16 param;
    };

    struct StandardEntry {
        u16      raw;
        s16      x;
        s16      y;
        s16      z;
        Vector3s rot;
        u16      param;
#ifdef __cplusplus
        void set_entrance_objs(int count);
#endif
    };

    struct SimpleEntry {
        u16 raw;
        s16 x;
        s16 y;
        s16 z;
    };

    struct Area {
        ObjTable *obj_table;
        void *bta;
        s8 minimap_id;
        u8 pad_009[3];
    };

    CLPSBlock *clps;
    ObjTable *obj_table;
    u16 model_file_id;
    u16 kcl_file_id;
    u16 minimap_tiles_file;
    u16 minimap_palette_file;
    Area *areas;
    u8 area_count;
#endif
};

#ifdef __cplusplus

typedef char LVLOverlayObjTableSizeMustBe0x8[
    sizeof(LVLOverlay::ObjTable) == 0x8 ? 1 : -1];
typedef char LVLOverlayObjSubTableSizeMustBe0x8[
    sizeof(LVLOverlay::ObjSubTable) == 0x8 ? 1 : -1];
typedef char LVLOverlayExitEntrySizeMustBe0xe[
    sizeof(LVLOverlay::ExitEntry) == 0xe ? 1 : -1];
typedef char LVLOverlayDoorEntrySizeMustBe0xc[sizeof(LVLOverlay::DoorEntry) == 0xc ? 1 : -1];
typedef char LVLOverlayAreaSizeMustBe0xc[sizeof(LVLOverlay::Area) == 0xc ? 1 : -1];
typedef char LVLOverlayTeleportSourceEntrySizeMustBe0x8[
    sizeof(LVLOverlay::TeleportSourceEntry) == 0x8 ? 1 : -1];
typedef char LVLOverlayStandardEntrySizeMustBe0x10[
    sizeof(LVLOverlay::StandardEntry) == 0x10 ? 1 : -1];
typedef char LVLOverlaySimpleEntrySizeMustBe0x8[
    sizeof(LVLOverlay::SimpleEntry) == 0x8 ? 1 : -1];
#endif

#endif
