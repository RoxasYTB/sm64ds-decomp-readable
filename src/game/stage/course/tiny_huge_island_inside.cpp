#include "engine/collision/surface_params.h"
#include "game/stage/course_layout.h"
#include "base_types.h"

enum {
    ASSET_TIBI_DEKA_IN_ALL_BMD = 0x07e5,
    ASSET_TIBI_DEKA_IN_KCL = 0x07e1,
    ASSET_TIBI_DEKA_IN_ICG_BIN = 0x07e6,
    ASSET_TIBI_DEKA_IN_ICL_BIN = 0x07e7,
};

extern ObjTable s_tibi_deka_in_area0_obj_table;
extern ObjTable s_tibi_deka_in_obj_table;
extern ObjSubTable s_tibi_deka_in_area0_obj_sub_tables[3];
extern LevelRec s_tibi_deka_in_level_info;
extern ObjSubTable s_tibi_deka_in_obj_sub_tables[7];
extern StandardEntry s_tibi_deka_in_entrances[5];
extern StandardEntry s_tibi_deka_in_area0_objects[6];
extern CLPSBlock128 s_tibi_deka_in_clps;
extern SimpleEntry s_tibi_deka_in_area0_simple_objects[24];

u16 s_tibi_deka_in_minimap_tiles[2] = {0x07e2, 0x07e3};
ObjTable s_tibi_deka_in_obj_table = {7, {0, 0}, &s_tibi_deka_in_obj_sub_tables};
u32 s_tibi_deka_in_star_camera = 0x03033334;
s16 s_tibi_deka_in_minimap_scales[2] = {0x0ce4, 0x0ce4};
FogEntry s_tibi_deka_in_fog = {1, {0, 0, 0}, 0x36b0, 0x7e2c};
ObjTable s_tibi_deka_in_area0_obj_table = {3, {0, 0}, &s_tibi_deka_in_area0_obj_sub_tables};
Area s_tibi_deka_in_areas = {&s_tibi_deka_in_area0_obj_table, 0, 1, {0x01, 0x48, 0x0d}};

ViewEntry s_tibi_deka_in_views[1] = {
    {2, 0xff, 0x03e8, 0x0496, 0x06a4, {0, 0}, (s16)0xc000, 0},
};
ExitEntry s_tibi_deka_in_exits[1] = {
    {0x01f4, 0x03e8, 0x0884, 0, (s16)0x8000, {SUBLEVEL_TIBI_DEKA_D, 0x04, 0xff, 0x11}},
};

StandardEntry s_tibi_deka_in_area0_star5_objects[1] = {
    {0x0014, 0x02ee, 0x03e8, 0x053c, 3, (s16)0xc000, 0, 0xffff},
};

ObjSubTable s_tibi_deka_in_area0_obj_sub_tables[3] = {
    {LVL_OBJ_STANDARD, 6, {0, 0}, &s_tibi_deka_in_area0_objects},
    {LVL_OBJ_SIMPLE, 24, {0, 0}, &s_tibi_deka_in_area0_simple_objects},
    {LVL_OBJ_STAR(5) | LVL_OBJ_STANDARD, 1, {0, 0}, &s_tibi_deka_in_area0_star5_objects},
};

LevelRec s_tibi_deka_in_level_info = {
    (struct CLPSBlock *)&s_tibi_deka_in_clps,
    &s_tibi_deka_in_obj_table,
    ASSET_TIBI_DEKA_IN_ALL_BMD,
    ASSET_TIBI_DEKA_IN_KCL,
    ASSET_TIBI_DEKA_IN_ICG_BIN,
    ASSET_TIBI_DEKA_IN_ICL_BIN,
    &s_tibi_deka_in_areas,
    1,
    1,
    0x01f4,
    0x0000000f,
};

ObjSubTable s_tibi_deka_in_obj_sub_tables[7] = {
    {LVL_OBJ_VIEW, 1, {0, 0}, &s_tibi_deka_in_views},
    {LVL_OBJ_MINIMAP_TILE, 2, {0, 0}, &s_tibi_deka_in_minimap_tiles},
    {LVL_OBJ_ENTRANCE, 5, {0, 0}, &s_tibi_deka_in_entrances},
    {LVL_OBJ_FOG, 1, {0, 0}, &s_tibi_deka_in_fog},
    {LVL_OBJ_MINIMAP_SCALE, 2, {0, 0}, &s_tibi_deka_in_minimap_scales},
    {LVL_OBJ_STAR_CAMERA, 1, {0, 0}, &s_tibi_deka_in_star_camera},
    {LVL_OBJ_EXIT, 1, {0, 0}, &s_tibi_deka_in_exits},
};

StandardEntry s_tibi_deka_in_entrances[5] = {
    {0, 0x01f4, 0x03e8, 0x076c, 0, (s16)0x8000, 0, 0},
    {0, 0x01f4, 0x03e8, 0x06a4, 0, (s16)0x8000, 0, 0},
    {0, 0x01f4, 0x03e8, 0x05dc, 0, (s16)0x8000, 0, 0},
    {0, 0x01f4, 0x03e8, 0x0514, 0, (s16)0x8000, 0, 0},
    {0, 0, 0x0b86, 0, 0, 0, 0, 0x0278},
};

StandardEntry s_tibi_deka_in_area0_objects[6] = {
    {0x0031, (s16)0xf934, 0x076c, (s16)0xfe70, 0, 0, 0, 0x00f3},
    {0x0118, 0x018c, 0x0708, 0, 0, 0, 0, 0xff06},
    {0x0131, (s16)0xfbb4, 0x0514, 0x0546, 0, 0, 0, 0xff00},
    {0x00a1, (s16)0xfe70, 0x0578, 0x0352, 0, 0, 0, 0xffff},
    {0x001e, (s16)0xf8f8, 0x060e, 0x0708, 0, 0, 0, 0xff06},
    {0x002c, (s16)0xf9f2, 0x0514, 0x0708, 0, 0, 0, 0x3c07},
};

CLPSBlock128 s_tibi_deka_in_clps = {CLPS_TAG,
                                     CLPS_ENTRY_STRIDE,
                                     15,
                                     {{CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH},
                                      {CLPS_W0(4, 0, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH},
                                      {CLPS_W0(3, 0, 12, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH},
                                      {CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH},
                                      {CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH},
                                      {CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 6, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH},
                                      {CLPS_W0(0, 2, 4, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH},
                                      {CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH},
                                      {CLPS_W0(0, 0, 2, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH},
                                      {CLPS_W0(0, 0, 12, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH},
                                      {CLPS_W0(0, 2, 2, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH},
                                      {CLPS_W0(0, 2, 12, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH},
                                      {CLPS_W0(0, 0, 12, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH},
                                      {CLPS_W0(0, 2, 2, CLPS_NO_VIEW, 10, 0), CLPS_NO_PATH},
                                      {CLPS_W0(0, 2, 4, CLPS_NO_VIEW, 10, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}}};

SimpleEntry s_tibi_deka_in_area0_simple_objects[24] = {
    {0xa226, 0x0384, 0x03e8, 0x03e8},
    {0xa226, 0x05e3, 0x03e8, 0x00b0},
    {0xa226, 0x0334, 0x03e8, (s16)0xfc8e},
    {0xa226, (s16)0xfdef, 0x02ee, (s16)0xfdef},
    {0xa226, (s16)0xff30, 0x03e8, (s16)0xfabd},
    {0xa226, (s16)0xf8d0, 0x05dc, (s16)0xfbb4},
    {0xa226, (s16)0xf90c, 0x03e8, 0x0110},
    {0xa226, (s16)0xfe84, 0x0514, 0x044c},
    {0x4c3f, 0, 0x073a, 0},
    {0xe225, (s16)0xfc7c, 0x074f, (s16)0xfc7c},
    {0xe225, (s16)0xfc18, 0x0766, (s16)0xfc18},
    {0xe225, (s16)0xfbb4, 0x077d, (s16)0xfbb4},
    {0xe225, (s16)0xfb50, 0x0794, (s16)0xfb50},
    {0xe225, (s16)0xfaec, 0x07ab, (s16)0xfaec},
    {0xe225, 0x0384, 0x074f, 0x0384},
    {0xe225, 0x03e8, 0x0766, 0x03e8},
    {0xe225, 0x044c, 0x077d, 0x044c},
    {0xe225, 0x04b0, 0x0794, 0x04b0},
    {0xe225, 0x0514, 0x07ab, 0x0514},
    {0x0a3f, (s16)0xf8f8, 0x0226, (s16)0xfa56},
    {0xe1ff, 0, 0x06f2, 0},
    {0x0227, (s16)0xfcae, 0x0514, 0x04ce},
    {0x0227, (s16)0xfcae, 0x0514, 0x05fa},
    {0xce3f, (s16)0xf8b7, 0x062c, (s16)0xf8d0},
};
