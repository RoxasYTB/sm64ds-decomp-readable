/* Stage data of level 9, "Kaizoku Ship" in the debug stage select (files
 * data/stage/kaizoku_ship/: the Jolly Roger Bay ship). The level record dScStage_c
 * loads, its object tables (level-wide, per area, per star) and the blocks its actors
 * use. */
#include "CLPS.h"
#include "StageMap.h"
#include "private/BTA_File.h"
#include "types.h"

/* The level files the record names: model, collision, minimap tiles and
 * palette, named after their ROM paths. */
enum {
    ASSET_KAIZOKU_SHIP_ALL_BMD = 0x0766,
    ASSET_KAIZOKU_SHIP_KCL = 0x0764,
    ASSET_KAIZOKU_SHIP_ICG_BIN = 0x0767,
    ASSET_KAIZOKU_SHIP_ICL_BIN = 0x0768,
};

/* Definition order is what makes the compiler's size sort match address order.
 */

/* The fixed 0x20-byte collision-property record the water actor hands to
 * dBgW_Kc::SetFile: the 'CLPS' header (entry stride 8 at +4, live-entry count
 * at +6), two entry slots and all-ones filler to the end of the record. A
 * count-1 block carries the filler in its second slot as well. */

/* The 0xe-byte view record is followed by two zero bytes before the next
 * label. */
extern const u16 sObjKsWaterTexAnimRotations[1];
extern const fx32 sObjKsWaterTexAnimScales[1];
extern const BTAMaterialRecord sObjKsWaterTexAnimMaterials[1];
extern const fx32 sObjKsWaterTexAnimTranslations[300];
extern u16 sKaizokuShipMinimapTiles[1];
extern u32 sKaizokuShipStarCamera[1];
extern ObjTable sKaizokuShipObjTable;
extern ObjTable sKaizokuShipArea0ObjTable;
extern char sObjKsWaterTexAnimMaterialName[];
extern Area sKaizokuShipAreas[1];
extern ViewEntry sKaizokuShipViews[1];
extern FogEntry sKaizokuShipFog[2];
extern ObjSubTable sKaizokuShipArea0ObjSubTables[2];
extern BTA_File sObjKsWaterTexAnim;
extern LevelRec sKaizokuShipLevelInfo;
extern CLPS_Block sObjKsWaterClps;
extern CLPS_Block sKaizokuShipClps;
extern ObjSubTable sKaizokuShipObjSubTables[5];
extern StandardEntry sKaizokuShipArea0Objects[3];
extern StandardEntry sKaizokuShipEntrances[4];
extern SimpleEntry sKaizokuShipArea0SimpleObjects[9];

u32 sKaizokuShipStarCamera[1] = {0x00000004};

const u16 sObjKsWaterTexAnimRotations[1] = {0x0000};

const fx32 sObjKsWaterTexAnimScales[1] = {0x00001000};

u16 sKaizokuShipMinimapTiles[1] = {0x0765};

ObjTable sKaizokuShipObjTable = {0x0005, {0x00, 0x00}, &sKaizokuShipObjSubTables[0]};

ObjTable sKaizokuShipArea0ObjTable = {0x0002, {0x00, 0x00}, &sKaizokuShipArea0ObjSubTables[0]};

Area sKaizokuShipAreas[1] = {
    {&sKaizokuShipArea0ObjTable, 0, 0x00, {0x00, 0x2b, 0x0c}},
};

char sObjKsWaterTexAnimMaterialName[] = "water_mat";

ViewEntry sKaizokuShipViews[1] = {
    {0x02, 0xff, 0x0384, 0x03b6, (s16)0xfc18, {0x00, 0x00}, (s16)0x8000, 0x0000}};

FogEntry sKaizokuShipFog[2] = {
    {0x01, {0x57, 0x87, 0xba}, 0x2af8, 0xb3b0},
    {0x01, {0x00, 0x70, 0xc0}, 0x0000, 0x9470},
};

ObjSubTable sKaizokuShipArea0ObjSubTables[2] = {
    {LVL_OBJ_STANDARD, 3, {0, 0}, &sKaizokuShipArea0Objects[0]},
    {LVL_OBJ_SIMPLE, 9, {0, 0}, &sKaizokuShipArea0SimpleObjects[0]},
};

BTA_File sObjKsWaterTexAnim = {
    0x012c,
    0,
    (fx32 *)&sObjKsWaterTexAnimScales[0],
    (u16 *)&sObjKsWaterTexAnimRotations[0],
    (fx32 *)&sObjKsWaterTexAnimTranslations[0],
    0x0001,
    0,
    (BTAMaterialRecord *)&sObjKsWaterTexAnimMaterials[0],
};

LevelRec sKaizokuShipLevelInfo = {
    (struct CLPS_Block *)&sKaizokuShipClps,
    &sKaizokuShipObjTable,
    ASSET_KAIZOKU_SHIP_ALL_BMD,
    ASSET_KAIZOKU_SHIP_KCL,
    ASSET_KAIZOKU_SHIP_ICG_BIN,
    ASSET_KAIZOKU_SHIP_ICL_BIN,
    &sKaizokuShipAreas[0],
    0x01,
    0x00,
    0x0320,
    0x0000000f,
};

CLPS_Block sKaizokuShipClps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    {{CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH}, {CLPS_W0(0, 0, 5, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY},
};

CLPS_Block sObjKsWaterClps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_WATER), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};

ObjSubTable sKaizokuShipObjSubTables[5] = {
    {LVL_OBJ_VIEW, 1, {0, 0}, &sKaizokuShipViews[0]},
    {LVL_OBJ_MINIMAP_TILE, 1, {0, 0}, &sKaizokuShipMinimapTiles[0]},
    {LVL_OBJ_ENTRANCE, 4, {0, 0}, &sKaizokuShipEntrances[0]},
    {LVL_OBJ_FOG, 2, {0, 0}, &sKaizokuShipFog[0]},
    {LVL_OBJ_STAR_CAMERA, 1, {0, 0}, &sKaizokuShipStarCamera[0]},
};

StandardEntry sKaizokuShipArea0Objects[3] = {
    {0x001f, 0x0000, 0x05c6, 0x0b54, 0x0000, 0x0000, 0x0000, 0x0101},
    {0x0124, 0x0000, (s16)0xfea9, (s16)0xf862, 0x0000, 0x0000, 0x0000, 0xff01},
    {0x00b9, 0x0000, 0x0809, 0x0000, 0x0000, 0x0000, 0x0000, 0xffff},
};

StandardEntry sKaizokuShipEntrances[4] = {
    /* 0: from Kaizoku Irie, sKaizokuIrieExits[0] */
    {0x0000, 0x0384, 0x0374, (s16)0xfa88, 0x0000, (s16)0x8000, 0x0000, 0x0080},
    {0x0000, 0x028a, 0x0374, (s16)0xfa88, 0x0000, (s16)0x8000, 0x0000, 0x0080},
    {0x0000, 0x047e, 0x0374, (s16)0xfa88, 0x0000, (s16)0x8000, 0x0000, 0x0080},
    {0x0000, 0x0546, 0x0374, (s16)0xfa88, 0x0000, (s16)0x8000, 0x0000, 0x0080},
};

SimpleEntry sKaizokuShipArea0SimpleObjects[9] = {
    {0x423f, 0x0000, 0x05c6, 0x0b54},           {0xe225, 0x012c, (s16)0xfeac, (s16)0xf574},
    {0xe225, (s16)0xff06, (s16)0xffba, 0x02bc}, {0xe225, 0x0226, (s16)0xfeac, (s16)0xf5d8},
    {0xe225, 0x02ee, 0x039d, 0x0a5a},           {0xe225, 0x0320, (s16)0xfeac, (s16)0xf63c},
    {0xe225, 0x0352, (s16)0xffdd, 0x03b6},      {0xe225, 0x00fa, 0x013b, 0x060e},
    {0xe225, (s16)0xff06, 0x02a8, 0x076c},
};

const BTAMaterialRecord sObjKsWaterTexAnimMaterials[1] = {
    {0xffff,
     0x0000,
     (char *)&sObjKsWaterTexAnimMaterialName[0],
     {0x0001, 0x0000},
     {0x0001, 0x0000},
     {0x0001, 0x0000},
     {0x012c, 0x0000},
     {0x012c, 0x0000}},
};

const fx32 sObjKsWaterTexAnimTranslations[300] = {
    0x00000000, 0x0000000e, 0x0000001b, 0x00000029, 0x00000037, 0x00000044, 0x00000052, 0x00000060,
    0x0000006e, 0x0000007b, 0x00000089, 0x00000097, 0x000000a4, 0x000000b2, 0x000000c0, 0x000000cd,
    0x000000db, 0x000000e9, 0x000000f7, 0x00000104, 0x00000112, 0x00000120, 0x0000012d, 0x0000013b,
    0x00000149, 0x00000156, 0x00000164, 0x00000172, 0x00000180, 0x0000018d, 0x0000019b, 0x000001a9,
    0x000001b6, 0x000001c4, 0x000001d2, 0x000001df, 0x000001ed, 0x000001fb, 0x00000209, 0x00000216,
    0x00000224, 0x00000232, 0x0000023f, 0x0000024d, 0x0000025b, 0x00000268, 0x00000276, 0x00000284,
    0x00000292, 0x0000029f, 0x000002ad, 0x000002bb, 0x000002c8, 0x000002d6, 0x000002e4, 0x000002f1,
    0x000002ff, 0x0000030d, 0x0000031b, 0x00000328, 0x00000336, 0x00000344, 0x00000351, 0x0000035f,
    0x0000036d, 0x0000037a, 0x00000388, 0x00000396, 0x000003a4, 0x000003b1, 0x000003bf, 0x000003cd,
    0x000003da, 0x000003e8, 0x000003f6, 0x00000403, 0x00000411, 0x0000041f, 0x0000042d, 0x0000043a,
    0x00000448, 0x00000456, 0x00000463, 0x00000471, 0x0000047f, 0x0000048c, 0x0000049a, 0x000004a8,
    0x000004b6, 0x000004c3, 0x000004d1, 0x000004df, 0x000004ec, 0x000004fa, 0x00000508, 0x00000515,
    0x00000523, 0x00000531, 0x0000053f, 0x0000054c, 0x0000055a, 0x00000568, 0x00000575, 0x00000583,
    0x00000591, 0x0000059e, 0x000005ac, 0x000005ba, 0x000005c7, 0x000005d5, 0x000005e3, 0x000005f1,
    0x000005fe, 0x0000060c, 0x0000061a, 0x00000627, 0x00000635, 0x00000643, 0x00000650, 0x0000065e,
    0x0000066c, 0x0000067a, 0x00000687, 0x00000695, 0x000006a3, 0x000006b0, 0x000006be, 0x000006cc,
    0x000006d9, 0x000006e7, 0x000006f5, 0x00000703, 0x00000710, 0x0000071e, 0x0000072c, 0x00000739,
    0x00000747, 0x00000755, 0x00000762, 0x00000770, 0x0000077e, 0x0000078c, 0x00000799, 0x000007a7,
    0x000007b5, 0x000007c2, 0x000007d0, 0x000007de, 0x000007eb, 0x000007f9, 0x00000807, 0x00000815,
    0x00000822, 0x00000830, 0x0000083e, 0x0000084b, 0x00000859, 0x00000867, 0x00000874, 0x00000882,
    0x00000890, 0x0000089e, 0x000008ab, 0x000008b9, 0x000008c7, 0x000008d4, 0x000008e2, 0x000008f0,
    0x000008fd, 0x0000090b, 0x00000919, 0x00000927, 0x00000934, 0x00000942, 0x00000950, 0x0000095d,
    0x0000096b, 0x00000979, 0x00000986, 0x00000994, 0x000009a2, 0x000009b0, 0x000009bd, 0x000009cb,
    0x000009d9, 0x000009e6, 0x000009f4, 0x00000a02, 0x00000a0f, 0x00000a1d, 0x00000a2b, 0x00000a39,
    0x00000a46, 0x00000a54, 0x00000a62, 0x00000a6f, 0x00000a7d, 0x00000a8b, 0x00000a98, 0x00000aa6,
    0x00000ab4, 0x00000ac1, 0x00000acf, 0x00000add, 0x00000aeb, 0x00000af8, 0x00000b06, 0x00000b14,
    0x00000b21, 0x00000b2f, 0x00000b3d, 0x00000b4a, 0x00000b58, 0x00000b66, 0x00000b74, 0x00000b81,
    0x00000b8f, 0x00000b9d, 0x00000baa, 0x00000bb8, 0x00000bc6, 0x00000bd3, 0x00000be1, 0x00000bef,
    0x00000bfd, 0x00000c0a, 0x00000c18, 0x00000c26, 0x00000c33, 0x00000c41, 0x00000c4f, 0x00000c5c,
    0x00000c6a, 0x00000c78, 0x00000c86, 0x00000c93, 0x00000ca1, 0x00000caf, 0x00000cbc, 0x00000cca,
    0x00000cd8, 0x00000ce5, 0x00000cf3, 0x00000d01, 0x00000d0f, 0x00000d1c, 0x00000d2a, 0x00000d38,
    0x00000d45, 0x00000d53, 0x00000d61, 0x00000d6e, 0x00000d7c, 0x00000d8a, 0x00000d98, 0x00000da5,
    0x00000db3, 0x00000dc1, 0x00000dce, 0x00000ddc, 0x00000dea, 0x00000df7, 0x00000e05, 0x00000e13,
    0x00000e21, 0x00000e2e, 0x00000e3c, 0x00000e4a, 0x00000e57, 0x00000e65, 0x00000e73, 0x00000e80,
    0x00000e8e, 0x00000e9c, 0x00000eaa, 0x00000eb7, 0x00000ec5, 0x00000ed3, 0x00000ee0, 0x00000eee,
    0x00000efc, 0x00000f09, 0x00000f17, 0x00000f25, 0x00000f33, 0x00000f40, 0x00000f4e, 0x00000f5c,
    0x00000f69, 0x00000f77, 0x00000f85, 0x00000f92, 0x00000fa0, 0x00000fae, 0x00000fbc, 0x00000fc9,
    0x00000fd7, 0x00000fe5, 0x00000ff2, 0x00001000,
};
