/* Stage data of level 50, "Play Room" in the debug stage select (files
 * data/stage/playroom/). The level record dScStage_c loads, its object tables (level-
 * wide, per area, per star) and the blocks its actors use. */
#include "CLPS.h"
#include "PathPtr.h"
#include "StageMap.h"
#include "private/BTA_File.h"
#include "types.h"

/* The level files the record names: model, collision, minimap tiles and
 * palette, named after their ROM paths. */
enum {
    ASSET_PLAYROOM_ALL_BMD = 0x07a6,
    ASSET_PLAYROOM_KCL = 0x07a4,
    ASSET_PLAYROOM_ICG_BIN = 0x07a7,
    ASSET_PLAYROOM_ICL_BIN = 0x07a8,
};

/* Definition order is what makes the compiler's size sort match address order.
 */

extern u16 sPlayroomMinimapTiles[1];
extern struct PathDef sPlayroomPaths[1];
extern ObjTable sPlayroomObjTable;
extern ObjTable sPlayroomArea1ObjTable;
extern ObjSubTable sPlayroomArea2ObjSubTables[1];
extern ObjSubTable sPlayroomArea1ObjSubTables[1];
extern ObjSubTable sPlayroomArea0ObjSubTables[1];
extern ObjTable sPlayroomArea0ObjTable;
extern ObjTable sPlayroomArea2ObjTable;
extern StandardEntry sPlayroomArea0Objects[1];
extern PathNode sPlayroomPathNodes[3];
extern LevelRec sPlayroomLevelInfo;
extern StandardEntry sPlayroomArea2Objects[2];
extern Area sPlayroomAreas[3];
extern StandardEntry sPlayroomArea1Objects[3];
extern ObjSubTable sPlayroomObjSubTables[7];
extern ViewEntry sPlayroomViews[5];
extern ExitEntry sPlayroomExits[5];
extern StandardEntry sPlayroomEntrances[6];
extern CLPS_Block128 sPlayroomClps;
extern DoorEntry sPlayroomDoors[12];

u16 sPlayroomMinimapTiles[1] = {0x07a5};

ObjTable sPlayroomObjTable = {0x0007, {0x00, 0x00}, &sPlayroomObjSubTables[0]};

ObjTable sPlayroomArea2ObjTable = {0x0001, {0x00, 0x00}, &sPlayroomArea2ObjSubTables[0]};

ObjTable sPlayroomArea0ObjTable = {0x0001, {0x00, 0x00}, &sPlayroomArea0ObjSubTables[0]};

ObjSubTable sPlayroomArea1ObjSubTables[1] = {
    {LVL_OBJ_STANDARD, 3, {0, 0}, &sPlayroomArea1Objects[0]},
};

ObjSubTable sPlayroomArea2ObjSubTables[1] = {
    {LVL_OBJ_STANDARD, 2, {0, 0}, &sPlayroomArea2Objects[0]},
};

ObjSubTable sPlayroomArea0ObjSubTables[1] = {
    {LVL_OBJ_STANDARD, 1, {0, 0}, &sPlayroomArea0Objects[0]},
};

struct PathDef sPlayroomPaths[1] = {{0x0000, 0x03, 0xff, 0xff, 0xff}};

ObjTable sPlayroomArea1ObjTable = {0x0001, {0x00, 0x00}, &sPlayroomArea1ObjSubTables[0]};

StandardEntry sPlayroomArea0Objects[1] = {
    {0x004b, 0x0244, 0x02d5, (s16)0xf830, (s16)0xffff, 0x4e38, 0x0000, 0x070d}};

PathNode sPlayroomPathNodes[3] = {
    {0x11e9, 0x0258, (s16)0xf049},
    {0x130e, 0x0258, (s16)0xedb5},
    {0x10ca, 0x0258, (s16)0xee06},
};

LevelRec sPlayroomLevelInfo = {(struct CLPS_Block *)&sPlayroomClps,
                                (struct ObjTable *)&sPlayroomObjTable,
                                ASSET_PLAYROOM_ALL_BMD,
                                ASSET_PLAYROOM_KCL,
                                ASSET_PLAYROOM_ICG_BIN,
                                ASSET_PLAYROOM_ICL_BIN,
                                (struct Area *)&sPlayroomAreas[0],
                                0x03,
                                0x00,
                                0x0640,
                                0x0000000f};

StandardEntry sPlayroomArea2Objects[2] = {
    {0x002a, 0x1372, 0x02bc, (s16)0xf002, 0x0000, (s16)0xa000, 0x0000, 0x0e22},
    {0x00ed, 0x1324, 0x0258, (s16)0xeda4, 0x0000, (s16)0xd556, 0x0000, 0x1200},
};

Area sPlayroomAreas[3] = {
    {(struct ObjTable *)&sPlayroomArea0ObjTable, 0, 0x00, {0x01, 0x40, 0x06}},
    {(struct ObjTable *)&sPlayroomArea1ObjTable, 0, 0x00, {0x01, 0x40, 0x06}},
    {(struct ObjTable *)&sPlayroomArea2ObjTable, 0, 0x00, {0x01, 0x40, 0x06}},
};

StandardEntry sPlayroomArea1Objects[3] = {
    {0x0050, 0x0c1e, 0x0258, (s16)0xf0c4, (s16)0xffff, (s16)0xe000, 0x0000, 0x0b06},
    {0x004a, 0x0da8, 0x028a, (s16)0xef3d, 0x0000, (s16)0xe000, 0x0000, 0xffff},
    {0x002a, 0x09ee, 0x02bc, (s16)0xeea4, 0x0000, 0x2000, 0x0000, 0x1222},
};

ObjSubTable sPlayroomObjSubTables[7] = {
    {LVL_OBJ_PATH_NODE, 3, {0, 0}, &sPlayroomPathNodes[0]},
    {LVL_OBJ_PATH, 1, {0, 0}, &sPlayroomPaths[0]},
    {LVL_OBJ_VIEW, 5, {0, 0}, &sPlayroomViews[0]},
    {LVL_OBJ_MINIMAP_TILE, 1, {0, 0}, &sPlayroomMinimapTiles[0]},
    {LVL_OBJ_ENTRANCE, 6, {0, 0}, &sPlayroomEntrances[0]},
    {LVL_OBJ_DOOR, 12, {0, 0}, &sPlayroomDoors[0]},
    {LVL_OBJ_EXIT, 5, {0, 0}, &sPlayroomExits[0]},
};

ViewEntry sPlayroomViews[5] = {
    {0x02, 0xff, 0x0357, 0x0320, (s16)0xf97b, {0x00, 0x00}, 0x6000, 0x0000},
    {0x04, 0x00, 0x0f19, 0x04e2, (s16)0xee82, {0x00, 0x00}, 0x4000, 0x0000},
    {0x04, 0x00, 0x0c12, 0x047e, (s16)0xf47a, {0x00, 0x00}, 0x6e38, 0x0000},
    {0x02, 0xff, 0x0d48, 0x0320, (s16)0xf1f0, {0x00, 0x00}, (s16)0x8000, 0x0000},
    {0x02, 0xff, 0x0578, 0x02ee, (s16)0xf768, {0x00, 0x00}, 0x6000, 0x0000},
};

ExitEntry sPlayroomExits[5] = {
    {0x1372, 0x02bc, (s16)0xf002, 0x0000, (s16)0xa000, {SUBLEVEL_EX_M_MAP, 0x00, 0x03, 0x22}},
    {0x08fc, 0x0302, (s16)0xfa24, 0x0000, (s16)0xa000, {SUBLEVEL_PEACH_SLIDER, 0x04, 0x00, 0x32}},
    {0x0275, 0x0258, (s16)0xfa5f, 0x0000, 0x6000, {SUBLEVEL_CASTLE_1F, 0x0f, 0xff, 0x11}},
    {0x09ee, 0x02bc, (s16)0xeea4, 0x0000, 0x2000, {SUBLEVEL_VS_ISLAND, 0x00, 0x02, 0x22}},
    {0x09ee, 0x02bc, (s16)0xeea4, 0x0000, 0x2000, {SUBLEVEL_VS_ISLAND, 0x00, 0x02, 0x22}},
};

StandardEntry sPlayroomEntrances[6] = {
    /* 0: from Castle 1F, sCastle1fExits[11]; back from Peach Slider Map, sPlayroomExits[1] */
    {0x0000, 0x03b1, 0x0258, (s16)0xf92a, 0x0000, 0x6000, 0x0000, 0x0700},
    {0x0000, 0x01ee, 0x0352, (s16)0xf76d, 0x0000, 0x4e38, 0x0000, 0x05f8},
    /* 2: back from Vs Island, sPlayroomExits[3]; back from Vs Island, sPlayroomExits[4] */
    {0x0000, 0x09ee, 0x0352, (s16)0xeea4, 0x0000, 0x2000, 0x0000, 0x05f9},
    /* 3: back from Ex Mario Map, sPlayroomExits[0];
     * after leaving Ex Mario Map (sLevelReturnTable) */
    {0x0000, 0x1372, 0x0352, (s16)0xf002, 0x0000, (s16)0xa000, 0x0000, 0x05fa},
    {0x0000, 0x0d5c, 0x0226, (s16)0xef66, 0x0000, (s16)0xe000, 0x0000, 0x0019},
    {0x0000, 0x05d2, 0x0514, (s16)0xf6fa, 0x0000, (s16)0xe000, 0x0000, 0x0220},
};

CLPS_Block128 sPlayroomClps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x000f,
    {{CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 3, 4, 1, 0, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_ONLY), CLPS_NO_PATH},
     {CLPS_W0(0, 3, 5, 1, 6, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 3, 2, 1, 6, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 2, 1, 6, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 5, 1, 6, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 0, 1, 6, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 3, 4, 2, 0, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 5, 2, 6, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 4, 2, 6, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 1, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 1, CLPS_NO_VIEW, 10, 0), CLPS_NO_PATH}},
};

DoorEntry sPlayroomDoors[12] = {
    {0x0524, 0x0258, (s16)0xf257, 0x0000, 0x0000, 0x0014},
    {0x0650, 0x0258, (s16)0xf257, (s16)0x8000, 0x0000, 0x0014},
    {0x0704, 0x0258, (s16)0xf257, 0x0000, 0x0000, 0x0013},
    {0x0830, 0x0258, (s16)0xf257, (s16)0x8000, 0x0000, 0x0013},
    {0x0a7c, 0x0258, (s16)0xf4a8, (s16)0xc000, 0x0000, 0x0015},
    {0x0a7c, 0x0258, (s16)0xf5d4, 0x4000, 0x0000, 0x0015},
    {0x0a7c, 0x0258, (s16)0xf688, (s16)0xc000, 0x0000, 0x0017},
    {0x0a7c, 0x0258, (s16)0xf7b4, 0x4000, 0x0000, 0x0017},
    {0x095c, 0x0258, (s16)0xf2a3, (s16)0xe000, 0x0100, 0x0001},
    {0x023f, 0x0258, (s16)0xfa29, (s16)0xe000, 0x0000, 0x000d},
    {0x0f90, 0x0258, (s16)0xefb7, (s16)0xe000, 0x1200, 0x0005},
    {0x0a30, 0x0258, (s16)0xf377, 0x6000, 0x1000, 0x0001},
};
