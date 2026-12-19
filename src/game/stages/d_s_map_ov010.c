/* Stage data of level 2, "Castle 1F" in the debug stage select (files
 * data/stage/castle_1f/: the castle, ground floor). The level record dScStage_c loads,
 * its object tables (level-wide, per area, per star) and the blocks its actors use. */
#include "CLPS.h"
#include "PathPtr.h"
#include "StageMap.h"
#include "private/BTA_File.h"
#include "types.h"

/* The level files the record names: model, collision, minimap tiles and
 * palette, named after their ROM paths. */
enum {
    ASSET_CASTLE_1F_ALL_BMD = 0x06f0,
    ASSET_CASTLE_1F_KCL = 0x06e8,
    ASSET_CASTLE_1F_ICG_BIN = 0x06f1,
    ASSET_CASTLE_1F_ICL_BIN = 0x06f2,
};

/* Definition order is what makes the compiler size sort match address order. */

extern u32 sCastle1fStarCamera[1];
extern ObjTable sCastle1fArea1ObjTable;
extern ObjTable sCastle1fArea0ObjTable;
extern ObjSubTable sCastle1fArea4ObjSubTables[1];
extern ObjTable sCastle1fArea4ObjTable;
extern ObjSubTable sCastle1fArea5ObjSubTables[1];
extern ObjTable sCastle1fObjTable;
extern ObjSubTable sCastle1fArea2ObjSubTables[1];
extern ObjTable sCastle1fArea3ObjTable;
extern ObjTable sCastle1fArea5ObjTable;
extern ObjTable sCastle1fArea7ObjTable;
extern ObjSubTable sCastle1fArea1ObjSubTables[1];
extern ObjTable sCastle1fArea2ObjTable;
extern ObjSubTable sCastle1fArea6ObjSubTables[1];
extern ObjTable sCastle1fArea6ObjTable;
extern ObjSubTable sCastle1fArea3ObjSubTables[1];
extern u16 sCastle1fMinimapTiles[5];
extern u16 sCastle1fMinimapScales[7];
extern StandardEntry sCastle1fArea6Objects[1];
extern ObjSubTable sCastle1fArea0ObjSubTables[2];
extern ObjSubTable sCastle1fArea7ObjSubTables[2];
extern struct PathDef sCastle1fPaths[3];
extern LevelRec sCastle1fLevelInfo;
extern StandardEntry sCastle1fArea4Objects[2];
extern StandardEntry sCastle1fArea0Objects[2];
extern CLPS_Block sObjC1TrapClps;
extern SimpleEntry sCastle1fArea0SimpleObjects[4];
extern StandardEntry sCastle1fArea2Objects[2];
extern StandardEntry sCastle1fArea3Objects[4];
extern StandardEntry sCastle1fArea5Objects[4];
extern ObjSubTable sCastle1fObjSubTables[9];
extern StandardEntry sCastle1fArea1Objects[5];
extern SimpleEntry sCastle1fArea7SimpleObjects[10];
extern Area sCastle1fAreas[8];
extern StandardEntry sCastle1fArea7Objects[6];
extern ViewEntry sCastle1fViews[11];
extern DoorEntry sCastle1fDoors[15];
extern CLPS_Block192 sCastle1fClps;
extern ExitEntry sCastle1fExits[15];
extern PathNode sCastle1fPathNodes[38];
extern StandardEntry sCastle1fEntrances[19];

u32 sCastle1fStarCamera[1] = {0x00000004};

ObjTable sCastle1fArea3ObjTable = {0x0001, {0x00, 0x00}, &sCastle1fArea3ObjSubTables[0]};

ObjTable sCastle1fArea6ObjTable = {0x0001, {0x00, 0x00}, &sCastle1fArea6ObjSubTables[0]};

ObjTable sCastle1fArea1ObjTable = {0x0001, {0x00, 0x00}, &sCastle1fArea1ObjSubTables[0]};

ObjTable sCastle1fArea2ObjTable = {0x0001, {0x00, 0x00}, &sCastle1fArea2ObjSubTables[0]};

ObjSubTable sCastle1fArea3ObjSubTables[1] = {
    {LVL_OBJ_STANDARD, 4, {0, 0}, &sCastle1fArea3Objects[0]},
};

ObjSubTable sCastle1fArea1ObjSubTables[1] = {
    {LVL_OBJ_STANDARD, 5, {0, 0}, &sCastle1fArea1Objects[0]},
};

ObjTable sCastle1fArea5ObjTable = {0x0001, {0x00, 0x00}, &sCastle1fArea5ObjSubTables[0]};

ObjSubTable sCastle1fArea4ObjSubTables[1] = {
    {LVL_OBJ_STANDARD, 2, {0, 0}, &sCastle1fArea4Objects[0]},
};

ObjTable sCastle1fArea0ObjTable = {0x0002, {0x00, 0x00}, &sCastle1fArea0ObjSubTables[0]};

ObjTable sCastle1fArea7ObjTable = {0x0002, {0x00, 0x00}, &sCastle1fArea7ObjSubTables[0]};

ObjSubTable sCastle1fArea6ObjSubTables[1] = {
    {LVL_OBJ_STANDARD, 1, {0, 0}, &sCastle1fArea6Objects[0]},
};

ObjTable sCastle1fArea4ObjTable = {0x0001, {0x00, 0x00}, &sCastle1fArea4ObjSubTables[0]};

ObjSubTable sCastle1fArea2ObjSubTables[1] = {
    {LVL_OBJ_STANDARD, 2, {0, 0}, &sCastle1fArea2Objects[0]},
};

ObjTable sCastle1fObjTable = {0x0009, {0x00, 0x00}, &sCastle1fObjSubTables[0]};

ObjSubTable sCastle1fArea5ObjSubTables[1] = {
    {LVL_OBJ_STANDARD, 4, {0, 0}, &sCastle1fArea5Objects[0]},
};

u16 sCastle1fMinimapTiles[5] = {0x06e9, 0x0000, 0x06eb, 0x0000, 0x06ed};

u16 sCastle1fMinimapScales[7] = {0x0898, 0x0898, 0x0898, 0x0898, 0x0898, 0x0898, 0x0898};

ObjSubTable sCastle1fArea7ObjSubTables[2] = {
    {LVL_OBJ_STANDARD, 6, {0, 0}, &sCastle1fArea7Objects[0]},
    {LVL_OBJ_SIMPLE, 10, {0, 0}, &sCastle1fArea7SimpleObjects[0]},
};

StandardEntry sCastle1fArea6Objects[1] = {
    {0x004b, 0x047f, 0x02d5, (s16)0xf6b7, (s16)0xffff, 0x4000, 0x0000, 0x070d}};

ObjSubTable sCastle1fArea0ObjSubTables[2] = {
    {LVL_OBJ_STANDARD, 2, {0, 0}, &sCastle1fArea0Objects[0]},
    {LVL_OBJ_SIMPLE, 4, {0, 0}, &sCastle1fArea0SimpleObjects[0]},
};

struct PathDef sCastle1fPaths[3] = {{0x0000, 0x000e, 0x00ff, 0x00ff, 0x00ff},
                                         {0x000e, 0x000c, 0x00ff, 0x00ff, 0x00ff},
                                         {0x001a, 0x000c, 0x00ff, 0x00ff, 0x00ff}};

LevelRec sCastle1fLevelInfo = {(struct CLPS_Block *)&sCastle1fClps,
                                (struct ObjTable *)&sCastle1fObjTable,
                                ASSET_CASTLE_1F_ALL_BMD,
                                ASSET_CASTLE_1F_KCL,
                                ASSET_CASTLE_1F_ICG_BIN,
                                ASSET_CASTLE_1F_ICL_BIN,
                                (struct Area *)&sCastle1fAreas[0],
                                0x0008,
                                0x0000,
                                0x0640,
                                0x0000000f};

CLPS_Block sObjC1TrapClps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    {{CLPS_W0(0, 0, 1, CLPS_NO_VIEW, 0, CLPS_CAMERA_ONLY), CLPS_NO_PATH}, {CLPS_W0(0, 0, 1, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY},
};

SimpleEntry sCastle1fArea0SimpleObjects[4] = {{0xfe25, (s16)0xfa88, 0x0177, (s16)0xfed4},
                                      {0xfe25, (s16)0xfaec, 0x0177, (s16)0xfed4},
                                      {0xfe25, (s16)0xfd44, 0x0177, (s16)0xfed4},
                                      {0xfe25, (s16)0xfda8, 0x0177, (s16)0xfed4}};

StandardEntry sCastle1fArea2Objects[2] = {
    {0x0111, (s16)0xeaf9, 0x02bc, (s16)0xef82, 0x0000, 0x2000, 0x0000, 0xffff},
    {0x0113, (s16)0xe4a9, 0x044c, (s16)0xe932, 0x0000, 0x2000, 0x0000, 0xffff}};

StandardEntry sCastle1fArea4Objects[2] = {
    {0x0043, (s16)0xfb82, 0x0000, (s16)0xf894, 0x0000, 0x0000, 0x0000, 0xff04},
    {0x0043, (s16)0xfb82, 0x0000, (s16)0xf894, 0x0000, 0x0000, 0x0000, 0xff0b}};

StandardEntry sCastle1fArea0Objects[2] = {
    {0x0050, (s16)0xf9a6, 0x0000, 0x04de, 0x01ff, 0x6000, 0x0000, 0x0af0},
    {0x0112, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xffff}};

StandardEntry sCastle1fArea3Objects[4] = {
    {0x002a, (s16)0xf736, (s16)0xfed4, (s16)0xef66, 0x0000, 0x0000, 0x0000, 0x0355},
    {0x002a, (s16)0xf501, (s16)0xfed4, (s16)0xf0c4, 0x0000, 0x2aaa, 0x0000, 0x4355},
    {0x002a, (s16)0xf966, (s16)0xfed4, (s16)0xf0c4, 0x0000, (s16)0xd556, 0x0000, 0x4355},
    {0x004b, (s16)0xf74f, (s16)0xfeed, (s16)0xf48c, (s16)0xffff, (s16)0x8000, 0x0000, 0x070e}};

StandardEntry sCastle1fArea5Objects[4] = {
    {0x002a, 0x00fa, (s16)0xff38, (s16)0xeed0, 0x0000, 0x0000, 0x0000, 0x0155},
    {0x0050, 0x0258, (s16)0xfed4, (s16)0xf5d8, (s16)0xffff, (s16)0x8000, 0x0000, 0x0af2},
    {0x004b, 0x01a9, 0x007d, (s16)0xfbaa, (s16)0xffff, (s16)0x8000, 0x0000, 0x070c},
    {0x00ed, (s16)0xfed4, (s16)0xff9c, (s16)0xf830, 0x0000, (s16)0x8000, 0x0000, 0x2102}};

ObjSubTable sCastle1fObjSubTables[9] = {
    {LVL_OBJ_PATH_NODE, 38, {0, 0}, &sCastle1fPathNodes[0]},
    {LVL_OBJ_PATH, 3, {0, 0}, &sCastle1fPaths[0]},
    {LVL_OBJ_VIEW, 11, {0, 0}, &sCastle1fViews[0]},
    {LVL_OBJ_MINIMAP_TILE, 5, {0, 0}, &sCastle1fMinimapTiles[0]},
    {LVL_OBJ_ENTRANCE, 19, {0, 0}, &sCastle1fEntrances[0]},
    {LVL_OBJ_DOOR, 15, {0, 0}, &sCastle1fDoors[0]},
    {LVL_OBJ_MINIMAP_SCALE, 7, {0, 0}, &sCastle1fMinimapScales[0]},
    {LVL_OBJ_STAR_CAMERA, 1, {0, 0}, &sCastle1fStarCamera[0]},
    {LVL_OBJ_EXIT, 15, {0, 0}, &sCastle1fExits[0]},
};

StandardEntry sCastle1fArea1Objects[5] = {
    {0x002a, (s16)0xec14, 0x0190, (s16)0xfe3e, 0x0000, 0x4000, 0x0000, 0x0055},
    {0x004b, (s16)0xf3da, 0x0145, (s16)0xfe70, (s16)0xffff, (s16)0xc000, 0x0000, 0x070a},
    {0x004b, (s16)0xf3da, 0x0145, (s16)0xfffb, (s16)0xffff, (s16)0xc000, 0x0000, 0x070b},
    {0x0050, (s16)0xf376, 0x00c8, (s16)0xfc02, (s16)0xffff, (s16)0xc000, 0x0000, 0x0b12},
    {0x00ed, (s16)0xf254, 0x00c8, 0x0190, 0x0000, (s16)0x8000, 0x0000, 0x1301}};

SimpleEntry sCastle1fArea7SimpleObjects[10] = {
    {0x6a36, 0x09f6, 0x0226, (s16)0xf7cc}, {0xaa36, 0x0f3c, 0x0226, (s16)0xf9f2},
    {0x8a36, 0x10cc, 0x0226, 0x02ee},      {0x6a36, 0x09c4, 0x0226, 0x0672},
    {0x6a36, 0x0bea, 0x0226, (s16)0xf7cc}, {0xaa36, 0x0dde, 0x0226, (s16)0xf894},
    {0xaa36, 0x109a, 0x0226, (s16)0xfb50}, {0x8a36, 0x0f3c, 0x0226, 0x044c},
    {0x8a36, 0x0dde, 0x0226, 0x05aa},      {0x6a36, 0x0bea, 0x0226, 0x0672}};

StandardEntry sCastle1fArea7Objects[6] = {
    {0x0031, 0x07d0, 0x0320, (s16)0xf9c0, 0x0000, 0x2000, 0x0000, 0x0017},
    {0x002a, 0x1068, 0x0190, (s16)0xff1f, 0x0000, (s16)0xc000, 0x0000, 0x0255},
    {0x0050, 0x0640, 0x012c, 0x01f4, (s16)0xffff, 0x6000, 0x0000, 0x0af1},
    {0x004b, 0x065f, 0x01a9, (s16)0xfba3, (s16)0xffff, 0x2000, 0x0000, 0x0711},
    {0x0031, 0x07d0, 0x0320, (s16)0xf9c0, 0x0000, 0x2000, 0x0000, 0x00f8},
    {0x00ed, 0x0640, 0x012c, (s16)0xfce0, 0x0000, 0x2000, 0x0000, 0x0100}};

Area sCastle1fAreas[8] = {{&sCastle1fArea0ObjTable, 0, 0x0000, {0x0003, 0x00a4, 0x0006}},
                               {&sCastle1fArea1ObjTable, 0, 0x0000, {0x0002, 0x0078, 0x0005}},
                               {&sCastle1fArea2ObjTable, 0, 0x0002, {0x0001, 0x00dc, 0x0005}},
                               {&sCastle1fArea3ObjTable, 0, 0x0000, {0x0002, 0x0090, 0x0001}},
                               {&sCastle1fArea4ObjTable, 0, 0x0004, {0x0001, 0x0090, 0x0001}},
                               {&sCastle1fArea5ObjTable, 0, 0x0000, {0x0002, 0x008a, 0x0002}},
                               {&sCastle1fArea6ObjTable, 0, 0x0000, {0x0003, 0x00b0, 0x0004}},
                               {&sCastle1fArea7ObjTable, 0, 0x0000, {0x0003, 0x00b0, 0x0004}}};

ViewEntry sCastle1fViews[11] = {
    {0x0004, 0x00ff, (s16)0xfdda, 0x0190, 0x05dc, {0x0000, 0x0000}, (s16)0x8000, 0x0000},
    {0x0002, 0x00ff, (s16)0xfc18, 0x0064, (s16)0xecaa, {0x0000, 0x0000}, 0x0000, 0x0000},
    {0x0002, 0x00ff, (s16)0xfc18, (s16)0xfcae, 0x0320, {0x0000, 0x0000}, (s16)0x8000, 0x0000},
    {0x0002, 0x00ff, (s16)0xf092, 0x0226, (s16)0xff6a, {0x0000, 0x0000}, (s16)0xb1c8, 0x0000},
    {0x0002, 0x00ff, (s16)0xfd76, 0x0320, 0x012c, {0x0000, 0x0000}, (s16)0x8e39, 0x0000},
    {0x0002, 0x00ff, 0x0c1c, 0x0258, (s16)0xfe0c, {0x0000, 0x0000}, 0x3555, 0x0000},
    {0x0002, 0x00ff, 0x0d48, 0x0258, (s16)0xff38, {0x0000, 0x0000}, (s16)0xc000, 0x0000},
    {0x0002, 0x00ff, (s16)0xf5d8, (s16)0xff9c, (s16)0xf3b2, {0x0000, 0x0000}, 0x71c7, 0x0000},
    {0x0002, 0x00ff, (s16)0xff6a, 0x0000, (s16)0xf34e, {0x0000, 0x0000}, 0x71c7, 0x0000},
    {0x0002, 0x00ff, (s16)0xee3a, 0x0384, (s16)0xf3e4, {0x0000, 0x0000}, (s16)0x9556, 0x0000},
    {0x0004, 0x00ff, (s16)0xfd44, 0x012c, 0x04b0, {0x0000, 0x0000}, 0x0000, 0x0000}};

DoorEntry sCastle1fDoors[15] = {
    {0x00af, 0x0000, (s16)0xfbe6, 0x0000, 0x0500, 0x0003},
    {0x023f, 0x0258, (s16)0xfa2a, (s16)0xe000, 0x0000, 0x000d},
    {(s16)0xf6eb, 0x0000, (s16)0xfbe6, 0x0000, 0x0300, 0x000e},
    {0x041a, 0x00c8, (s16)0xfed4, (s16)0xc000, 0x0700, 0x0004},
    {(s16)0xf5e2, 0x01f4, (s16)0xfa6a, 0x2000, 0x0200, 0x0009},
    {(s16)0xf416, 0x00c8, (s16)0xfd44, 0x4000, 0x0100, 0x0002},
    {(s16)0xf905, 0x0000, (s16)0xfca6, (s16)0xe000, 0x0400, 0x000f},
    {(s16)0xfec2, 0x0000, (s16)0xfd10, 0x2000, 0x0400, 0x000f},
    {(s16)0xfbcd, (s16)0xff9c, (s16)0xec46, 0x0000, 0x4400, 0x000f},
    {(s16)0xfb82, 0x0000, 0x0866, 0x0000, 0x0000, 0x0001},
    {(s16)0xfcae, 0x0000, 0x0866, (s16)0x8000, 0x0000, 0x0001},
    {(s16)0xfcae, (s16)0xfbe6, 0x0384, (s16)0x8000, 0x4400, 0x0006},
    {(s16)0xfb82, (s16)0xfbe6, 0x0384, 0x0000, 0x4400, 0x0006},
    {(s16)0xfb82, 0x01f4, (s16)0xfbe6, 0x0000, 0x0000, 0x0007},
    {(s16)0xfcae, 0x01f4, (s16)0xfbe6, (s16)0x8000, 0x0000, 0x0007}};

CLPS_Block192 sCastle1fClps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0015,
    {{CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_ONLY), CLPS_NO_PATH}, {CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, {CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 0, 0, 8, 0), CLPS_NO_PATH}, {CLPS_W0(0, 0, 1, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH}, {CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 2, 1, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH}, {CLPS_W0(0, 2, 1, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, {CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 5, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, {CLPS_W0(0, 3, 5, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, {CLPS_W0(0, 2, 4, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 5, 0, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, {CLPS_W0(13, 0, 4, 0, 8, 0), CLPS_NO_PATH}, {CLPS_W0(0, 0, 1, 0, 8, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 4, 0, 8, 0), CLPS_NO_PATH}, {CLPS_W0(0, 2, 1, 0, 8, 0), CLPS_NO_PATH}, {CLPS_W0(0, 3, 4, 0, 8, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 3, 5, 0, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, {CLPS_W0(0, 0, 4, 10, 8, 0), CLPS_NO_PATH}, {CLPS_W0(0, 0, 1, 10, 8, 0), CLPS_NO_PATH},
     CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};

ExitEntry sCastle1fExits[15] = {
    {(s16)0xec14, 0x0190, (s16)0xfe3e, 0x0000, 0x4000,
     {SUBLEVEL_BOMBHEI_MAP, 0x0000, 0x0008, 0x0055}},
    {0x1068, 0x0190, (s16)0xff1f, 0x0000, (s16)0xc000,
     {SUBLEVEL_KAIZOKU_IRIE, 0x0000, 0x0009, 0x0055}},
    {(s16)0xf736, (s16)0xfed4, (s16)0xef66, 0x0000, 0x0000,
     {SUBLEVEL_SNOW_MT, 0x0000, 0x0006, 0x0055}},
    {0x00fa, (s16)0xff38, (s16)0xeed0, 0x0000, 0x0000,
     {SUBLEVEL_BATTAN_KING_MAP, 0x0000, 0x0007, 0x0055}},
    {(s16)0xfbb4, 0x0000, 0x08ca, 0x0000, (s16)0x8000,
     {SUBLEVEL_MAIN_CASTLE, 0x0004, 0x00ff, 0x0020}},
    {(s16)0xfc18, (s16)0xff9c, (s16)0xec46, 0x0000, 0x0000,
     {SUBLEVEL_MAIN_GARDEN, 0x0005, 0x00ff, 0x0022}},
    {(s16)0xfbb4, (s16)0xfbe6, 0x03e8, 0x0000, (s16)0x8000,
     {SUBLEVEL_CASTLE_B1, 0x0000, 0x00ff, 0x0020}},
    {(s16)0xfbb4, 0x01f4, (s16)0xfb82, 0x0000, 0x0000,
     {SUBLEVEL_CASTLE_2F, 0x0000, 0x00ff, 0x0010}},
    {(s16)0xec5a, 0x0190, (s16)0xf0e3, (s16)0xc000, 0x2000,
     {SUBLEVEL_KOOPA1_MAP, 0x0000, 0x000a, 0x009b}},
    {0x0744, 0x02ee, (s16)0xf7ea, 0x0000, (s16)0xa000,
     {SUBLEVEL_PEACH_SLIDER, 0x0000, 0x000e, 0x0021}},
    {0x07c6, 0x0320, 0x049c, 0x0000, 0x6000, {SUBLEVEL_SUISOU, 0x0000, 0x000d, 0x0011}},
    {0x0275, 0x0258, (s16)0xfa5e, 0x0000, (s16)0xe000, {SUBLEVEL_PLAYROOM, 0x0000, 0x00ff, 0x0011}},
    {(s16)0xfc7c, 0x01f4, (s16)0xfb82, 0x0000, 0x0000,
     {SUBLEVEL_CASTLE_2F, 0x000d, 0x00ff, 0x0010}},
    {(s16)0xfc7c, 0x0000, 0x08ca, 0x0000, (s16)0x8000,
     {SUBLEVEL_MAIN_CASTLE, 0x000c, 0x00ff, 0x0020}},
    {(s16)0xfc7c, (s16)0xfbe6, 0x03e8, 0x0000, (s16)0x8000,
     {SUBLEVEL_CASTLE_B1, 0x000a, 0x00ff, 0x0020}}};

PathNode sCastle1fPathNodes[38] = {{0x08fc, 0x012c, (s16)0xfa24},
                                    {0x0640, 0x012c, (s16)0xfce0},
                                    {0x0960, 0x012c, (s16)0xfda8},
                                    {0x0960, 0x012c, 0x0064},
                                    {0x05dc, 0x012c, 0x012c},
                                    {0x0898, 0x012c, 0x03e8},
                                    {0x0a8c, 0x012c, (s16)0xff38},
                                    {0x0c1c, 0x012c, 0x03e8},
                                    {0x08fc, 0x012c, 0x03e8},
                                    {0x0f3c, 0x012c, 0x00c8},
                                    {0x0f3c, 0x012c, (s16)0xfd44},
                                    {0x0960, 0x012c, (s16)0xfa88},
                                    {0x0c1c, 0x012c, (s16)0xfa88},
                                    {0x0a8c, 0x012c, (s16)0xfed4},
                                    {(s16)0xed40, 0x00c8, 0x0190},
                                    {(s16)0xf254, 0x00c8, 0x0190},
                                    {(s16)0xf254, 0x00c8, (s16)0xfaec},
                                    {(s16)0xed40, 0x00c8, (s16)0xfaec},
                                    {(s16)0xed40, 0x00c8, (s16)0xfc18},
                                    {(s16)0xf18c, 0x00c8, (s16)0xfc18},
                                    {(s16)0xf18c, 0x00c8, (s16)0xfe0c},
                                    {(s16)0xecdc, 0x012c, (s16)0xfe0c},
                                    {(s16)0xecdc, 0x012c, (s16)0xfe70},
                                    {(s16)0xf18c, 0x00c8, (s16)0xfe70},
                                    {(s16)0xf18c, 0x00c8, 0x0064},
                                    {(s16)0xed40, 0x00c8, 0x0064},
                                    {(s16)0xfed4, (s16)0xff9c, (s16)0xf830},
                                    {(s16)0xfe70, (s16)0xfed4, (s16)0xeffc},
                                    {(s16)0xff9c, (s16)0xfed4, (s16)0xeffc},
                                    {0x0064, (s16)0xfed4, (s16)0xf510},
                                    {0x012c, (s16)0xfed4, (s16)0xf510},
                                    {0x01f4, (s16)0xfed4, (s16)0xf060},
                                    {0x0064, (s16)0xfed4, (s16)0xf0c4},
                                    {0x00c8, (s16)0xfed5, (s16)0xf4ac},
                                    {0x0190, (s16)0xfed5, (s16)0xf448},
                                    {0x0258, (s16)0xfed4, (s16)0xeffc},
                                    {0x0384, (s16)0xfed4, (s16)0xeffc},
                                    {0x0320, (s16)0xff9c, (s16)0xf830}};

StandardEntry sCastle1fEntrances[19] = {
    {0x0000, (s16)0xfc18, (s16)0xfff9, 0x02b4, 0x0000, (s16)0x8000, 0x0000, 0x0000},
    {0x0000, (s16)0xfb50, (s16)0xffce, 0x02bc, 0x0000, (s16)0x8000, 0x0000, 0x0000},
    {0x0000, (s16)0xfd12, (s16)0xffce, 0x02bc, 0x0000, (s16)0x8000, 0x0000, 0x0000},
    {0x0000, (s16)0xfe70, 0x0000, 0x01f4, 0x0000, (s16)0x8000, 0x0000, 0x0000},
    /* 4: from Main Castle Map, sMainCastleStar1Exits[0] */
    {0x0000, (s16)0xfbb4, 0x0000, 0x076c, 0x0000, (s16)0x8000, 0x0000, 0x0700},
    /* 5: from Main Garden Map, sMainGardenExits[0] */
    {0x0000, (s16)0xfc18, (s16)0xff9c, (s16)0xedd6, 0x0000, 0x0000, 0x0000, 0x070c},
    /* 6: back from Snow Mt, sCastle1fExits[2] */
    {0x0000, (s16)0xf736, 0x0000, (s16)0xef66, 0x0000, 0x0000, 0x0000, 0x05bb},
    /* 7: back from Battan King Map, sCastle1fExits[3] */
    {0x0000, 0x00fa, 0x0064, (s16)0xeed0, 0x0000, 0x0000, 0x0000, 0x05c5},
    /* 8: back from BombHei Map, sCastle1fExits[0] */
    {0x0000, (s16)0xec14, 0x02bc, (s16)0xfe3e, 0x0000, 0x4000, 0x0000, 0x0599},
    /* 9: back from Kaizoku Irie, sCastle1fExits[1] */
    {0x0000, 0x1068, 0x02bc, (s16)0xff38, 0x0000, (s16)0xc000, 0x0000, 0x05af},
    /* 10: back from Koopa1 Map, sCastle1fExits[8]; after leaving Koopa1 Map (sLevelReturnTable) */
    {0x0000, (s16)0xeaf9, 0x01f4, (s16)0xef82, 0x0000, 0x2000, 0x0000, 0x044a},
    /* 11: from Castle 2F, sCastle2fExits[7] */
    {0x0000, (s16)0xfbe6, 0x01f4, (s16)0xfc7c, 0x0000, 0x0000, 0x0000, 0x0720},
    /* 12: from Castle B1, sCastleB1Exits[0] */
    {0x0000, (s16)0xfbb4, (s16)0xfbe6, 0x01f4, 0x0000, (s16)0x8000, 0x0000, 0x0714},
    /* 13: back from Suisou, sCastle1fExits[10] */
    {0x0000, 0x0a8c, 0x0514, (s16)0xff38, 0x0000, (s16)0xc000, 0x0000, 0x0237},
    /* 14: back from Peach Slider Map, sCastle1fExits[9] */
    {0x0000, (s16)0xfc18, 0x03e8, 0x02bc, 0x0000, 0x0000, 0x0000, 0x0200},
    /* 15: from Play Room, sPlayroomExits[2] */
    {0x0000, 0x01f4, 0x0258, (s16)0xfaba, 0x0000, (s16)0xe000, 0x0000, 0x0720},
    /* 16: from Castle 2F, sCastle2fExits[11] */
    {0x0000, (s16)0xfc4a, 0x01f4, (s16)0xfc7c, 0x0000, 0x0000, 0x0000, 0x0720},
    /* 17: from Main Castle Map, sMainCastleStar1Exits[3] */
    {0x0000, (s16)0xfc7c, 0x0000, 0x076c, 0x0000, (s16)0x8000, 0x0000, 0x0700},
    /* 18: from Castle B1, sCastleB1Exits[7] */
    {0x0000, (s16)0xfc7c, (s16)0xfbe6, 0x01f4, 0x0000, (s16)0x8000, 0x0000, 0x0714}};
