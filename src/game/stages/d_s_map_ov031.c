/* Stage data of level 23, "High Slider" in the debug stage select (files
 * data/stage/high_slider/: the Tall, Tall Mountain slide). The level record dScStage_c
 * loads, its object tables (level-wide, per area, per star) and the blocks its actors
 * use. */
#include "CLPS.h"
#include "PathPtr.h"
#include "StageMap.h"
#include "types.h"

/* The level files the record names: model, collision, minimap tiles and
 * palette, named after their ROM paths. */
enum {
    ASSET_HIGH_SLIDER_ALL_BMD = 0x0757,
    ASSET_HIGH_SLIDER_KCL = 0x0755,
    ASSET_HIGH_SLIDER_ICG_BIN = 0x0758,
    ASSET_HIGH_SLIDER_ICL_BIN = 0x0759,
};

/* Definition order is what makes the compiler's size sort match address order.
 */

extern u16 sHighSliderMinimapTiles[1];
extern u32 sHighSliderStarCamera[1];
extern ObjTable sHighSliderArea0ObjTable;
extern ObjTable sHighSliderObjTable;
extern FogEntry sHighSliderFog[1];
extern Area sHighSliderAreas[1];
extern ViewEntry sHighSliderViews[1];
extern ExitEntry sHighSliderExits[1];
extern ObjSubTable sHighSliderArea0ObjSubTables[2];
extern LevelRec sHighSliderLevelInfo;
extern ObjSubTable sHighSliderObjSubTables[6];
extern StandardEntry sHighSliderEntrances[4];
extern CLPS_Block128 sHighSliderClps;
extern StandardEntry sHighSliderArea0Objects[15];
extern SimpleEntry sHighSliderArea0SimpleObjects[50];

u32 sHighSliderStarCamera[1] = {0x11111114};

u16 sHighSliderMinimapTiles[1] = {0x0756};

ObjTable sHighSliderObjTable = {0x0006, {0x0, 0x0}, (void *)&sHighSliderObjSubTables[0]};

ObjTable sHighSliderArea0ObjTable = {0x0002, {0x0, 0x0}, (void *)&sHighSliderArea0ObjSubTables[0]};

ViewEntry sHighSliderViews[1] = {
    {0x02, 0xff, 0x2d67, 0x32e3, 0x31f5, {0x00, 0x00}, (s16)0xa000, 0x0000},
};

ExitEntry sHighSliderExits[1] = {
    {(s16)0xf9fb, (s16)0xcaf2, (s16)0xd2d8, (s16)0xc000, 0x0000,
     {SUBLEVEL_HIGH_MT, 0x04, 0xff, 0x11}},
};

ObjSubTable sHighSliderArea0ObjSubTables[2] = {
    {LVL_OBJ_STANDARD, 15, {0, 0}, (void *)&sHighSliderArea0Objects[0]},
    {LVL_OBJ_SIMPLE, 50, {0, 0}, (void *)&sHighSliderArea0SimpleObjects[0]},
};

FogEntry sHighSliderFog[1] = {
    {0x01, {0x00, 0x00, 0x00}, 0x6d60, 0x7530},
};

Area sHighSliderAreas[1] = {
    {(struct ObjTable *)&sHighSliderArea0ObjTable, 0, 0x00, {0x00, 0x48, 0x35}},
};

LevelRec sHighSliderLevelInfo = {(struct CLPS_Block *)&sHighSliderClps,
                                (struct ObjTable *)&sHighSliderObjTable,
                                ASSET_HIGH_SLIDER_ALL_BMD,
                                ASSET_HIGH_SLIDER_KCL,
                                ASSET_HIGH_SLIDER_ICG_BIN,
                                ASSET_HIGH_SLIDER_ICL_BIN,
                                (struct Area *)&sHighSliderAreas[0],
                                0x01,
                                0x00,
                                0x0af0,
                                0x0000000f};

ObjSubTable sHighSliderObjSubTables[6] = {
    {LVL_OBJ_VIEW, 1, {0, 0}, (void *)&sHighSliderViews},
    {LVL_OBJ_MINIMAP_TILE, 1, {0, 0}, (void *)&sHighSliderMinimapTiles},
    {LVL_OBJ_ENTRANCE, 4, {0, 0}, (void *)&sHighSliderEntrances[0]},
    {LVL_OBJ_FOG, 1, {0, 0}, (void *)&sHighSliderFog[0]},
    {LVL_OBJ_STAR_CAMERA, 1, {0, 0}, (void *)&sHighSliderStarCamera[0]},
    {LVL_OBJ_EXIT, 1, {0, 0}, (void *)&sHighSliderExits},
};

StandardEntry sHighSliderEntrances[4] = {
    /* 0: from Hight Mt, sHighMtExits[0] */
    {0x0000, 0x2c6d, 0x3473, 0x30fb, 0x0000, (s16)0x9c72, 0x0000, 0x0200},
    {0x0000, 0x2c09, 0x322d, 0x31c3, 0x0000, (s16)0x9c72, 0x0000, 0x0000},
    {0x0000, 0x2d67, 0x321b, 0x30c9, 0x0000, (s16)0x9c72, 0x0000, 0x0000},
    {0x0000, 0x2d03, 0x321b, 0x3191, 0x0000, (s16)0x9c72, 0x0000, 0x0000},
};

CLPS_Block128 sHighSliderClps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x000e,
    {{CLPS_W0(0, 3, 4, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 3, 4, CLPS_NO_VIEW, 11, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_ONLY), CLPS_NO_PATH},
     {CLPS_W0(4, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH},
     {CLPS_W0(0, 3, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 3, 4, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 1, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH},
     {CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 1, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH},
     {CLPS_W0(0, 5, 0, CLPS_NO_VIEW, 1, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 5, 5, CLPS_NO_VIEW, 1, 0), CLPS_NO_PATH},
     {CLPS_W0(0, 5, 4, CLPS_NO_VIEW, 1, 0), CLPS_NO_PATH},
     CLPS_UNUSED_ENTRY},
};

StandardEntry sHighSliderArea0Objects[15] = {
    {0x0031, 0x2b73, 0x322d, 0x2e3f, 0x0000, 0x0000, 0x0000, 0x00f3},
    {0x0031, 0x1917, 0x2b77, 0x1da5, 0x0000, (s16)0xa000, 0x0000, 0x00f2},
    {0x0031, (s16)0xcfda, 0x0ad9, (s16)0xf696, 0x0000, (s16)0x8000, 0x0000, 0x00f2},
    {0x00c0, 0x109f, 0x23b7, 0x07f7, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x00c0, 0x0b4d, (s16)0xf19a, 0x114d, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x00c0, (s16)0xc813, 0x08b0, (s16)0xcd67, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x00c1, 0x0825, 0x2526, 0x159b, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x00c1, (s16)0xbfde, 0x17fe, 0x0965, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x00c1, 0x405c, (s16)0xe082, (s16)0xeaba, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x00c2, 0x0d17, 0x2973, 0x2012, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x00c2, (s16)0xe71c, (s16)0xf039, 0x20c9, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x00c2, 0x2979, (s16)0xddbe, (s16)0xc2a1, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x00c3, 0x229b, 0x2dc0, 0x19f8, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x00c3, (s16)0xdabc, 0x1cc4, 0x1334, 0x0000, 0x0000, 0x0000, 0xffff},
    {0x00c3, 0x0d02, 0x01b9, (s16)0xe25f, 0x0000, 0x0000, 0x0000, 0xffff},
};

SimpleEntry sHighSliderArea0SimpleObjects[50] = {
    {0xe225, 0x29b1, 0x322d, 0x3001},
    {0xe225, 0x1f25, 0x2e65, 0x23b3},
    {0xe225, 0x1e8f, 0x2e65, 0x231d},
    {0xe225, 0x1df9, 0x2e33, 0x2287},
    {0xe225, 0x1d63, 0x2de4, 0x21f1},
    {0xe225, 0x1ccd, 0x2d46, 0x215b},
    {0xe225, 0x12d7, 0x2819, 0x1797},
    {0xe225, 0x1241, 0x27d8, 0x1701},
    {0xe225, 0x11ab, 0x273b, 0x166b},
    {0xe225, 0x1147, 0x2620, 0x1607},
    {0xe225, 0x10e3, 0x2505, 0x15a3},
    {0xe225, 0x06ed, 0x1f8d, 0x0b7b},
    {0x9a27, (s16)0xe4c0, 0x180d, 0x0b49},
    {0xe225, (s16)0xd4ee, 0x12a9, 0x08bf},
    {0xe225, (s16)0xd232, 0x1119, 0x0603},
    {0xe225, (s16)0xd070, 0x0ec1, 0x01e9},
    {0x1a27, (s16)0xcfa8, 0x0e0d, (s16)0xfff6},
    {0x1a27, (s16)0xcfda, 0x08a5, (s16)0xee62},
    {0xe225, (s16)0xdcbe, 0x02cb, (s16)0xd65c},
    {0xe225, (s16)0xdf7a, 0x024c, (s16)0xd65c},
    {0xe225, (s16)0xe236, 0x0241, (s16)0xd756},
    {0xe225, (s16)0xe3f8, 0x0197, (s16)0xd8e6},
    {0xe225, (s16)0xe556, 0x00ed, (s16)0xda76},
    {0xe225, (s16)0xe61e, (s16)0xfe87, (s16)0xe14c},
    {0xe225, (s16)0xe5ec, (s16)0xfa72, (s16)0xea7a},
    {0xe225, (s16)0xe524, (s16)0xf569, (s16)0xf470},
    {0xe225, (s16)0xe524, (s16)0xf52c, (s16)0xf506},
    {0xe225, (s16)0xe524, (s16)0xf4ef, (s16)0xf59c},
    {0xe225, (s16)0xe524, (s16)0xf4b2, (s16)0xf632},
    {0xe225, (s16)0xe524, (s16)0xf0b0, (s16)0xf6c8},
    {0xe225, (s16)0xe6b4, (s16)0xeec8, 0x0379},
    {0xe225, (s16)0xe844, (s16)0xee62, 0x0667},
    {0xe225, (s16)0xea6a, (s16)0xedfe, 0x088d},
    {0xe225, (s16)0xf87a, (s16)0xeba9, 0x0a4f},
    {0xe225, (s16)0xfad2, (s16)0xeadf, 0x08bf},
    {0xe225, (s16)0xfbcc, (s16)0xea33, 0x0667},
    {0xe225, (s16)0xfc94, (s16)0xe953, (s16)0xfd08},
    {0xe225, 0x0f21, (s16)0xe2d8, (s16)0xeef8},
    {0xe225, 0x1a43, (s16)0xdf08, (s16)0xef2a},
    {0xe225, 0x2371, (s16)0xdcf4, (s16)0xefc0},
    {0xe225, 0x2d03, (s16)0xdb85, (s16)0xedfe},
    {0xe225, 0x2f5b, (s16)0xdada, (s16)0xeb74},
    {0xe225, 0x2f5b, (s16)0xd93e, (s16)0xe1b0},
    {0xe225, 0x2e2f, (s16)0xd7e0, (s16)0xd882},
    {0xe225, 0x2a79, (s16)0xd718, (s16)0xd4cc},
    {0xe225, 0x1f57, (s16)0xd566, (s16)0xd274},
    {0xe225, 0x1ec1, (s16)0xd546, (s16)0xd274},
    {0xe225, 0x1e2b, (s16)0xd525, (s16)0xd274},
    {0xe225, 0x1d95, (s16)0xd505, (s16)0xd274},
    {0xe225, 0x1cff, (s16)0xd4e4, (s16)0xd274},
};
