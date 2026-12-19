#ifndef LVL_OVERLAY_H
#define LVL_OVERLAY_H
#include "base_types.h"

struct CLPS_Block;

struct LVL_Overlay {
#ifdef __cplusplus

    struct ObjTable {
        u16   count;
        u8    pad_002[2];
        void* entries;
    };

    struct ObjSubTable {
        u8 categoryAndStar;
        u8    count;
        u8    pad_002[2];
        void* entries;
    };

    struct ExitEntry {
        s16 x;
        s16 y;
        s16 z;
        s16 rotX;
        s16 rotY;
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
        void SetEntranceObjs(int count);
#endif
    };

    struct SimpleEntry {
        u16 raw;
        s16 x;
        s16 y;
        s16 z;
    };

    struct Area {
        ObjTable *objTable;
        void *bta;
        s8 minimapId;
        u8 pad_009[3];
    };

    CLPS_Block *clps;
    ObjTable *objTable;
    u16 modelFileId;
    u16 kclFileId;
    u16 minimapTilesFile;
    u16 minimapPaletteFile;
    Area *areas;
    u8 areaCount;
#endif
};

#ifdef __cplusplus

typedef char LVL_Overlay_ObjTable_size_must_be_0x8[
    sizeof(LVL_Overlay::ObjTable) == 0x8 ? 1 : -1];
typedef char LVL_Overlay_ObjSubTable_size_must_be_0x8[
    sizeof(LVL_Overlay::ObjSubTable) == 0x8 ? 1 : -1];
typedef char LVL_Overlay_ExitEntry_size_must_be_0xe[
    sizeof(LVL_Overlay::ExitEntry) == 0xe ? 1 : -1];
typedef char LVL_Overlay_DoorEntry_size_must_be_0xc[sizeof(LVL_Overlay::DoorEntry) == 0xc ? 1 : -1];
typedef char LVL_Overlay_Area_size_must_be_0xc[sizeof(LVL_Overlay::Area) == 0xc ? 1 : -1];
typedef char LVL_Overlay_TeleportSourceEntry_size_must_be_0x8[
    sizeof(LVL_Overlay::TeleportSourceEntry) == 0x8 ? 1 : -1];
typedef char LVL_Overlay_StandardEntry_size_must_be_0x10[
    sizeof(LVL_Overlay::StandardEntry) == 0x10 ? 1 : -1];
typedef char LVL_Overlay_SimpleEntry_size_must_be_0x8[
    sizeof(LVL_Overlay::SimpleEntry) == 0x8 ? 1 : -1];
#endif

#endif
