/* Stage data of level 47, "Ex Luigi Boss" in the debug stage select (files
 * data/stage/ex_luigi/). The level record dScStage_c loads, its object tables (level-
 * wide, per area, per star) and the blocks its actors use. */
#include "CLPS.h"
#include "PathPtr.h"
#include "StageMap.h"
#include "private/BTA_File.h"
#include "types.h"

/* The level files the record names: model, collision, minimap tiles and
 * palette, named after their ROM paths. */
enum {
    ASSET_EX_LUIGI_ALL_BMD = 0x0720,
    ASSET_EX_LUIGI_KCL = 0x071e,
    ASSET_EX_LUIGI_ICG_BIN = 0x0721,
    ASSET_EX_LUIGI_ICL_BIN = 0x0722,
};

/* Definition order is what makes the compiler's size sort match address order. */

extern u16 sExLuigiMinimapTiles[1];
extern u16 sExLuigiMinimapScales[1];
extern struct PathDef sExLuigiPaths[1];
extern ObjTable sExLuigiArea0ObjTable;
extern ObjTable sExLuigiObjTable;
extern Area sExLuigiAreas[1];
extern PathNode sExLuigiPathNodes[2];
extern ObjSubTable sExLuigiArea0ObjSubTables[2];
extern StandardEntry sExLuigiEntrances[1];
extern ViewEntry sExLuigiViews[2];
extern LevelRec sExLuigiLevelInfo;
extern CLPS_Block sExLuigiClps;
extern StandardEntry sExLuigiArea0Objects[3];
extern ObjSubTable sExLuigiObjSubTables[6];
extern SimpleEntry sExLuigiArea0SimpleObjects[12];

u16 sExLuigiMinimapScales[1] = {0x0a28};

u16 sExLuigiMinimapTiles[1] = {0x071f};

ObjTable sExLuigiArea0ObjTable = {0x0002, {0x00, 0x00}, &sExLuigiArea0ObjSubTables[0]};

struct PathDef sExLuigiPaths[1] = {{0x0000, 0x02, 0xff, 0x00, 0x00}};

ObjTable sExLuigiObjTable = {0x0006, {0x00, 0x00}, &sExLuigiObjSubTables[0]};

Area sExLuigiAreas[1] = {
    {&sExLuigiArea0ObjTable, 0, 0x00, {0x03, 0x08, 0x07}},
};

PathNode sExLuigiPathNodes[2] = {
    {(s16)0xf704, 0x012c, (s16)0xfc81},
    {(s16)0xf704, 0x012c, 0x037f},
};

StandardEntry sExLuigiEntrances[1] = {
    /* 0: from Ex Luigi Map, sExLMapExits[0] */
    {0x0000, (s16)0xfa24, 0x06a4, 0x0000, 0x0000, 0x4000, 0x0000, 0x0300},
};

ObjSubTable sExLuigiArea0ObjSubTables[2] = {
    {LVL_OBJ_STANDARD, 3, {0, 0}, &sExLuigiArea0Objects[0]},
    {LVL_OBJ_SIMPLE, 12, {0, 0}, &sExLuigiArea0SimpleObjects[0]},
};

ViewEntry sExLuigiViews[2] = {
    {0x02, 0xff, (s16)0xfb50, 0x060e, 0x0064, {0x00, 0x00}, (s16)0xaaaa, 0x0000},
    {0x06, 0x00, (s16)0xf704, 0x0140, (s16)0xfd44, {0x00, 0x00}, 0x4000, 0x0000},
};

LevelRec sExLuigiLevelInfo = {(struct CLPS_Block *)&sExLuigiClps,
                                &sExLuigiObjTable,
                                ASSET_EX_LUIGI_ALL_BMD,
                                ASSET_EX_LUIGI_KCL,
                                ASSET_EX_LUIGI_ICG_BIN,
                                ASSET_EX_LUIGI_ICL_BIN,
                                &sExLuigiAreas[0],
                                0x01,
                                0x00,
                                0x0226,
                                0x0000000f};

CLPS_Block sExLuigiClps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0003,
    {{CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH}, {CLPS_W0(0, 0, 4, 1, 7, 0), CLPS_NO_PATH}, {CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}},
};

StandardEntry sExLuigiArea0Objects[3] = {
    {0x0044, 0x0190, 0x0000, 0x0384, 0x0000, (s16)0xc000, 0x0000, 0xff03},
    {0x0142, 0x0254, 0x0000, 0x01a6, 0x0000, (s16)0xc000, 0x0000, 0xffff},
    {0x00f4, (s16)0xf8f8, 0x0190, 0x0000, 0x0000, 0x4000, 0x0000, 0x0000},
};

ObjSubTable sExLuigiObjSubTables[6] = {
    {LVL_OBJ_PATH_NODE, 2, {0, 0}, &sExLuigiPathNodes[0]},
    {LVL_OBJ_PATH, 1, {0, 0}, &sExLuigiPaths[0]},
    {LVL_OBJ_VIEW, 2, {0, 0}, &sExLuigiViews[0]},
    {LVL_OBJ_MINIMAP_TILE, 1, {0, 0}, &sExLuigiMinimapTiles[0]},
    {LVL_OBJ_ENTRANCE, 1, {0, 0}, &sExLuigiEntrances[0]},
    {LVL_OBJ_MINIMAP_SCALE, 1, {0, 0}, &sExLuigiMinimapScales[0]},
};

SimpleEntry sExLuigiArea0SimpleObjects[12] = {
    {0xe225, (s16)0xfaec, 0x0000, (s16)0xfaba}, {0xe225, (s16)0xfbb4, 0x0000, (s16)0xfaba},
    {0xe225, (s16)0xfaec, 0x0000, 0x0546},      {0xe225, (s16)0xfbb4, 0x0000, 0x0546},
    {0xe225, (s16)0xfc7c, 0x0000, (s16)0xfaba}, {0xe225, (s16)0xfd44, 0x0000, (s16)0xfaba},
    {0xe225, (s16)0xfe0c, 0x0000, (s16)0xfaba}, {0xe225, (s16)0xfc7c, 0x0000, 0x0546},
    {0xe225, (s16)0xfd44, 0x0000, 0x0546},      {0xe225, (s16)0xfe0c, 0x0000, 0x0546},
    {0xe225, (s16)0xfed4, 0x0000, (s16)0xfaba}, {0xe225, (s16)0xfed4, 0x0000, 0x0546},
};
