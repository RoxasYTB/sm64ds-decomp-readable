/* Stage data of level 20, "Snow Kama" in the debug stage select (files
 * data/stage/snow_kama/: the Snowman's Land igloo). The level record dScStage_c loads,
 * its object tables (level-wide, per area, per star) and the blocks its actors use. */
#include "CLPS.h"
#include "StageMap.h"
#include "private/BTA_File.h"
#include "types.h"

/* The level files the record names: model, collision, minimap tiles and
 * palette, named after their ROM paths. */
enum {
    ASSET_SNOW_KAMA_ALL_BMD = 0x07b5,
    ASSET_SNOW_KAMA_KCL = 0x07b3,
    ASSET_SNOW_KAMA_ICG_BIN = 0x07b6,
    ASSET_SNOW_KAMA_ICL_BIN = 0x07b7,
};

/* Definition order is what makes the compiler's size sort match address order.
 */

extern const u16 sSnowKamaArea0TexAnimRotations[2];
extern const fx32 sSnowKamaArea0TexAnimScales[1];
extern const BTAMaterialRecord sSnowKamaArea0TexAnimMaterials[1];
extern const fx32 sSnowKamaArea0TexAnimTranslations[91];
extern u16 sSnowKamaMinimapTiles[1];
extern u32 sSnowKamaStarCamera[1];
extern ObjTable sSnowKamaArea0ObjTable;
extern ObjTable sSnowKamaObjTable;
extern char sSnowKamaArea0TexAnimMaterialName[10];
extern Area sSnowKamaAreas[1];
extern ViewEntry sSnowKamaViews[1];
extern ExitEntry sSnowKamaExits[1];
extern StandardEntry sSnowKamaArea0Star7Objects[1];
extern ObjSubTable sSnowKamaArea0ObjSubTables[3];
extern BTA_File sSnowKamaArea0TexAnim;
extern LevelRec sSnowKamaLevelInfo;
extern ObjSubTable sSnowKamaObjSubTables[5];
extern CLPS_Block64 sSnowKamaClps;
extern StandardEntry sSnowKamaEntrances[4];
extern SimpleEntry sSnowKamaArea0SimpleObjects[30];
extern StandardEntry sSnowKamaArea0Objects[16];

u16 sSnowKamaMinimapTiles[1] = {0x07b4};

const fx32 sSnowKamaArea0TexAnimScales[1] = {0x00001000};

u32 sSnowKamaStarCamera[1] = {0x00101024};

const u16 sSnowKamaArea0TexAnimRotations[2] = {
    0x0000,
    0x0000,
};

ObjTable sSnowKamaArea0ObjTable = {0x0003, {0x00, 0x00}, &sSnowKamaArea0ObjSubTables[0]};

ObjTable sSnowKamaObjTable = {0x0005, {0x00, 0x00}, &sSnowKamaObjSubTables[0]};

char sSnowKamaArea0TexAnimMaterialName[] = "water_mat";

Area sSnowKamaAreas[1] = {
    {(struct ObjTable *)&sSnowKamaArea0ObjTable, &sSnowKamaArea0TexAnim, 0x00, {0x00, 0x58, 0x02}}};

ViewEntry sSnowKamaViews[1] = {
    {0x02, 0xff, 0x012c, 0x0096, 0x0834, {0x00, 0x00}, (s16)0xe889, 0x0000}};

ExitEntry sSnowKamaExits[1] = {
    {0x0000, 0x0000, 0x0bb8, 0x0000, (s16)0x8000, {SUBLEVEL_SNOW_LAND, 0x04, 0xff, 0x23}}};

StandardEntry sSnowKamaArea0Star7Objects[1] = {
    {0x0014, 0x04b0, 0x0000, 0x0802, 0x0003, (s16)0xa000, 0x0000, 0xffff}};

ObjSubTable sSnowKamaArea0ObjSubTables[3] = {
    {LVL_OBJ_STANDARD, 16, {0, 0}, &sSnowKamaArea0Objects[0]},
    {LVL_OBJ_SIMPLE, 30, {0, 0}, &sSnowKamaArea0SimpleObjects[0]},
    {LVL_OBJ_STAR(7) | LVL_OBJ_STANDARD, 1, {0, 0}, &sSnowKamaArea0Star7Objects[0]},
};

BTA_File sSnowKamaArea0TexAnim = {0x005b,
                                0,
                                (fx32 *)&sSnowKamaArea0TexAnimScales[0],
                                (u16 *)&sSnowKamaArea0TexAnimRotations[0],
                                (fx32 *)&sSnowKamaArea0TexAnimTranslations[0],
                                0x0001,
                                0,
                                (BTAMaterialRecord *)&sSnowKamaArea0TexAnimMaterials[0]};

LevelRec sSnowKamaLevelInfo = {(struct CLPS_Block *)&sSnowKamaClps,
                                (struct ObjTable *)&sSnowKamaObjTable,
                                ASSET_SNOW_KAMA_ALL_BMD,
                                ASSET_SNOW_KAMA_KCL,
                                ASSET_SNOW_KAMA_ICG_BIN,
                                ASSET_SNOW_KAMA_ICL_BIN,
                                (struct Area *)&sSnowKamaAreas[0],
                                0x01,
                                0x00,
                                0x02bc,
                                0x0000000f};

const BTAMaterialRecord sSnowKamaArea0TexAnimMaterials[1] = {{0xffff,
                                                   0x0000,
                                                   (char *)&sSnowKamaArea0TexAnimMaterialName[0],
                                                   {0x0001, 0x0000},
                                                   {0x0001, 0x0000},
                                                   {0x0001, 0x0000},
                                                   {0x005b, 0x0000},
                                                   {0x005b, 0x0000}}};

ObjSubTable sSnowKamaObjSubTables[5] = {
    {LVL_OBJ_VIEW, 1, {0, 0}, &sSnowKamaViews[0]},
    {LVL_OBJ_MINIMAP_TILE, 1, {0, 0}, &sSnowKamaMinimapTiles[0]},
    {LVL_OBJ_ENTRANCE, 4, {0, 0}, &sSnowKamaEntrances[0]},
    {LVL_OBJ_STAR_CAMERA, 1, {0, 0}, &sSnowKamaStarCamera[0]},
    {LVL_OBJ_EXIT, 1, {0, 0}, &sSnowKamaExits[0]},
};

CLPS_Block64 sSnowKamaClps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0005,
    {{CLPS_W0(17, 0, 12, CLPS_NO_VIEW, 6, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 5, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 3, 6, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 2, CLPS_WATER), CLPS_NO_PATH},
     {CLPS_W0(0, 3, 6, CLPS_NO_VIEW, 2, 0), CLPS_NO_PATH},
     CLPS_UNUSED_ENTRY,
     CLPS_UNUSED_ENTRY},
};

StandardEntry sSnowKamaEntrances[4] = {
    /* 0: from Snow Land, sSnowLandExits[0] */
    {0x0000, 0x0008, 0x0000, 0x0b10, 0x0000, (s16)0x8000, 0x0000, 0x0000},
    {0x0000, (s16)0xff79, 0x0000, 0x0a8c, 0x0000, (s16)0x8000, 0x0000, 0x0000},
    {0x0000, 0x0009, 0x0000, 0x0a8c, 0x0000, (s16)0x8000, 0x0000, 0x0000},
    {0x0000, 0x0096, 0x0000, 0x0a8a, 0x0000, (s16)0x8000, 0x0000, 0x0000},
};

SimpleEntry sSnowKamaArea0SimpleObjects[30] = {
    {0x0c3d, 0x00c8, (s16)0xff06, 0x0898},
    {0xe225, 0x015e, 0x0000, 0x0258},
    {0xe225, 0x015e, 0x0000, 0x0384},
    {0xe225, (s16)0xfea2, 0x01c2, 0x0190},
    {0xee25, 0x04e2, 0x0000, (s16)0xf8c6},
    {0xee25, 0x04e2, 0x0000, (s16)0xf9c0},
    {0xee25, 0x04e2, 0x0000, (s16)0xfaba},
    {0xee25, 0x05dc, 0x0000, (s16)0xfaba},
    {0xee25, 0x06d6, 0x0000, (s16)0xfaba},
    {0xee25, 0x044c, 0x0000, (s16)0xff6a},
    {0xee25, 0x0190, 0x0000, (s16)0xff6a},
    {0xee25, 0x0000, 0x0000, (s16)0xfcae},
    {0xee25, (s16)0xfea2, 0x01c2, 0x0320},
    {0xee25, (s16)0xfb82, (s16)0xff06, (s16)0xf92a},
    {0xee25, 0x0352, (s16)0xff06, 0x03b6},
    {0xee25, 0x041a, (s16)0xff06, 0x03b6},
    {0xee25, 0x04e2, (s16)0xff06, 0x03b6},
    {0xee25, 0x05aa, (s16)0xff06, 0x03b6},
    {0xee25, 0x0672, (s16)0xff06, 0x03b6},
    {0xee25, (s16)0xfc7c, (s16)0xff06, (s16)0xf92a},
    {0xee25, (s16)0xfd76, (s16)0xff06, (s16)0xf92a},
    {0xe226, (s16)0xfa88, (s16)0xff06, (s16)0xf92a},
    {0xe226, 0x015e, (s16)0xff06, (s16)0xfe0c},
    {0xe226, (s16)0xfea2, 0x01c2, 0x0258},
    {0xe226, 0x028a, 0x0000, (s16)0xfa24},
    {0xe226, 0x0672, 0x015e, (s16)0xfd44},
    {0xe226, (s16)0xfbe6, 0x01c2, (s16)0xff38},
    {0xe226, 0x06a4, 0x01c2, (s16)0xf92a},
    {0xe226, 0x028a, 0x012c, 0x00fa},
    {0x0e3f, 0x0708, 0x0064, (s16)0xffce},
};

StandardEntry sSnowKamaArea0Objects[16] = {
    {0x0103, (s16)0xfbb4, 0x0064, 0x0096, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x0103, 0x060e, 0x0064, (s16)0xff06, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x0103, 0x0000, 0x0064, 0x012c, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x0031, 0x028a, (s16)0xff06, (s16)0xf8c6, 0x0000, 0x0000, 0x0000, 0x00f3},
    {0x001e, (s16)0xf95c, 0x00fa, (s16)0xfaba, 0x0000, 0x0000, 0x0000, 0xff06},
    {0x001f, (s16)0xff06, 0x00fa, (s16)0xfcae, 0x0000, 0x0000, 0x0000, 0xff02},
    {0x001f, (s16)0xf9c0, 0x00fa, 0x0096, 0x0000, 0x0000, 0x0000, 0x0300},
    {0x0014, (s16)0xf8f8, 0x0000, (s16)0xfd76, 0x0001, 0x2000, 0x0000, 0x0b22},
    {0x001e, (s16)0xff38, (s16)0xff06, 0x0898, 0x0000, 0x0000, 0x0000, 0xff06},
    {0x0103, (s16)0xff38, 0x0064, (s16)0xfe3e, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x0103, 0x0352, 0x0064, (s16)0xfe3e, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x0103, (s16)0xfea2, 0x0064, (s16)0xf92a, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x0103, (s16)0xf9f2, 0x0064, (s16)0xff06, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x0103, 0x05aa, 0x0064, (s16)0xf9c0, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x0103, (s16)0xfd44, 0x0064, 0x03b6, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x0103, 0x04b0, 0x0064, 0x0258, 0x0000, 0x0000, 0x0000, 0xffff},
};

const fx32 sSnowKamaArea0TexAnimTranslations[91] = {
    0x00000000, 0x0000002e, 0x0000005b, 0x00000089, 0x000000b6, 0x000000e4, 0x00000111, 0x0000013f,
    0x0000016c, 0x0000019a, 0x000001c7, 0x000001f5, 0x00000222, 0x00000250, 0x0000027d, 0x000002ab,
    0x000002d8, 0x00000306, 0x00000333, 0x00000361, 0x0000038e, 0x000003bc, 0x000003e9, 0x00000417,
    0x00000444, 0x00000472, 0x0000049f, 0x000004cd, 0x000004fa, 0x00000528, 0x00000555, 0x00000583,
    0x000005b0, 0x000005de, 0x0000060b, 0x00000639, 0x00000666, 0x00000694, 0x000006c1, 0x000006ef,
    0x0000071c, 0x0000074a, 0x00000777, 0x000007a5, 0x000007d2, 0x00000800, 0x0000082e, 0x0000085b,
    0x00000889, 0x000008b6, 0x000008e4, 0x00000911, 0x0000093f, 0x0000096c, 0x0000099a, 0x000009c7,
    0x000009f5, 0x00000a22, 0x00000a50, 0x00000a7d, 0x00000aab, 0x00000ad8, 0x00000b06, 0x00000b33,
    0x00000b61, 0x00000b8e, 0x00000bbc, 0x00000be9, 0x00000c17, 0x00000c44, 0x00000c72, 0x00000c9f,
    0x00000ccd, 0x00000cfa, 0x00000d28, 0x00000d55, 0x00000d83, 0x00000db0, 0x00000dde, 0x00000e0b,
    0x00000e39, 0x00000e66, 0x00000e94, 0x00000ec1, 0x00000eef, 0x00000f1c, 0x00000f4a, 0x00000f77,
    0x00000fa5, 0x00000fd2, 0x00001000,
};
