#include "engine/collision/surface_params.h"
#include "engine/path/path_cursor.h"
#include "game/stage/course_layout.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "base_types.h"

enum {
    ASSET_KOOPA3_MAP_ALL_BMD = 0x0792,
    ASSET_KOOPA3_MAP_KCL = 0x078a,
    ASSET_KOOPA3_MAP_ICG_BIN = 0x0793,
    ASSET_KOOPA3_MAP_ICL_BIN = 0x0794,
};

extern CourseObjectList s_koopa3_map_obj_table;
extern CourseObjectList s_koopa3_map_area0_obj_table;
extern u16 s_koopa3_map_minimap_tiles[6];
extern u16 s_koopa3_map_minimap_scales[6];
extern struct PathInfo s_koopa3_map_paths[2];
extern CourseArea s_koopa3_map_areas[1];
extern CourseExitEntry s_koopa3_map_exits[1];
extern CourseObjectSubList s_koopa3_map_area0_obj_sub_tables[2];
extern PathPoint s_koopa3_map_path_nodes[4];
extern CourseRecord s_koopa3_map_level_info;
extern CLPSBlock s_obj_km3_dorifu_clps1;
extern CLPSBlock s_obj_km3_dorifu_clps2;
extern CLPSBlock g_km3_kuruma_clps;
extern CLPSBlock s_km3_shiso_clps_block;
extern CLPSBlock s_km3_rift_clps_block;
extern CLPSBlock s_km3_yokoshiso_clps_block;
extern CLPSBlock s_km3_deru01_clps_block;
extern CLPSBlock g_km3_kurumajiku_clps;
extern CLPSBlock s_km3_deru02_clps_block;
extern CLPSBlock s_km3_dan3_clps_block;
extern CLPSBlock s_obj_km3_dorifu_clps0;
extern CLPSBlock s_km3_dan4_clps_block;
extern CLPSBlock g_km3_kaitendai_clps;
extern CourseViewEntry s_koopa3_map_views[4];
extern CourseObjectSubList s_koopa3_map_obj_sub_tables[7];
extern CourseObject s_koopa3_map_entrances[5];
extern CLPSBlock128 s_koopa3_map_clps;
extern CourseSimpleObject s_koopa3_map_area0_simple_objects[47];
extern CourseObject s_koopa3_map_area0_objects[56];

CourseObjectList s_koopa3_map_area0_obj_table = { 0x0002, { 0x00, 0x00 }, &s_koopa3_map_area0_obj_sub_tables[0] };

CourseObjectList s_koopa3_map_obj_table = { 0x0007, { 0x00, 0x00 }, &s_koopa3_map_obj_sub_tables[0] };

u16 s_koopa3_map_minimap_scales[6] = { 0x07d0, 0x07d0, 0x07d0, 0x07d0, 0x07d0, 0x0960 };

struct PathInfo s_koopa3_map_paths[2] = {
    { 0x0000, 0x02, 0xff, 0xff, 0x7f },
    { 0x0002, 0x02, 0xff, 0x01, 0x7f },
};

CourseArea s_koopa3_map_areas[1] = {
    { &s_koopa3_map_area0_obj_table, 0, 0x00, { 0x00, 0x60, 0x19 } },
};

u16 s_koopa3_map_minimap_tiles[6] = { 0x078b, 0x078c, 0x078d, 0x078e, 0x078f, 0x0790 };

CourseObjectSubList s_koopa3_map_area0_obj_sub_tables[2] = {
    { LVL_OBJ_STANDARD, 56, { 0, 0 }, &s_koopa3_map_area0_objects[0] },
    { LVL_OBJ_SIMPLE, 47, { 0, 0 }, &s_koopa3_map_area0_simple_objects[0] },
};

CourseExitEntry s_koopa3_map_exits[1] = {
    { 0x0157, 0x1992, (s16)0xe963, (s16)0xc000, 0x0000, { SUBLEVEL_KOOPA3_BOSS, 0x00, 0x04, 0x11 } },
};

PathPoint s_koopa3_map_path_nodes[4] = {
    { 0x0aa7, 0x08de, (s16)0xfc8d },
    { (s16)0xf84c, 0x08de, (s16)0xfc8d },
    { 0x060e, 0x1b58, (s16)0xe8f4 },
    { 0x060e, 0x1b58, (s16)0xea52 },
};

CourseRecord s_koopa3_map_level_info = { (struct CLPSBlock*)&s_koopa3_map_clps,
                                     &s_koopa3_map_obj_table,
                                     ASSET_KOOPA3_MAP_ALL_BMD,
                                     ASSET_KOOPA3_MAP_KCL,
                                     ASSET_KOOPA3_MAP_ICG_BIN,
                                     ASSET_KOOPA3_MAP_ICL_BIN,
                                     &s_koopa3_map_areas[0],
                                     0x01,
                                     0x00,
                                     0x0640,
                                     0x000000bf };

CLPSBlock g_km3_kurumajiku_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
};

CLPSBlock s_km3_deru02_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
};

CLPSBlock s_obj_km3_dorifu_clps0 = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CLPSBlock s_km3_dan4_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 4, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CLPSBlock s_km3_shiso_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CLPSBlock g_km3_kuruma_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
};

CLPSBlock s_obj_km3_dorifu_clps2 = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 4, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CLPSBlock s_km3_rift_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
};

CLPSBlock s_km3_yokoshiso_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
};

CLPSBlock s_km3_deru01_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
};

CLPSBlock s_km3_dan3_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 4, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CLPSBlock g_km3_kaitendai_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CLPSBlock s_obj_km3_dorifu_clps1 = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 4, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CourseViewEntry s_koopa3_map_views[4] = {
    { 0x02, 0xff, (s16)0xe53e, (s16)0xef90, 0x03b6, { 0x00, 0x00 }, (s16)0x8000, 0x0000 },
    { 0x02, 0xff, 0x17a2, (s16)0xfce0, 0x0226, { 0x00, 0x00 }, (s16)0x8000, 0x0000 },
    { 0x07, 0xff, (s16)0xff38, (s16)0xe82c, (s16)0xdfc6, { 0x00, 0x00 }, 0x0000, 0x0000 },
    { 0x02, 0xff, 0x015e, 0x1900, (s16)0xf222, { 0x00, 0x00 }, (s16)0x8000, 0x0000 },
};

CourseObjectSubList s_koopa3_map_obj_sub_tables[7] = {
    { LVL_OBJ_PATH_NODE, 4, { 0, 0 }, &s_koopa3_map_path_nodes[0] },
    { LVL_OBJ_PATH, 2, { 0, 0 }, &s_koopa3_map_paths[0] },
    { LVL_OBJ_VIEW, 4, { 0, 0 }, &s_koopa3_map_views[0] },
    { LVL_OBJ_MINIMAP_TILE, 6, { 0, 0 }, &s_koopa3_map_minimap_tiles[0] },
    { LVL_OBJ_ENTRANCE, 5, { 0, 0 }, &s_koopa3_map_entrances[0] },
    { LVL_OBJ_MINIMAP_SCALE, 6, { 0, 0 }, &s_koopa3_map_minimap_scales[0] },
    { LVL_OBJ_EXIT, 1, { 0, 0 }, &s_koopa3_map_exits[0] },
};

CourseObject s_koopa3_map_entrances[5] = {
    { 0x0000, (s16)0xe5a2, (s16)0xf0c4, 0x0000, 0x0000, 0x4000, 0x0000, 0x0200 },
    { 0x0000, (s16)0xe4da, (s16)0xeda4, 0x0000, 0x0000, 0x4000, 0x0000, 0x0000 },
    { 0x0000, (s16)0xe66a, (s16)0xeda4, 0x0000, 0x0000, 0x4000, 0x0000, 0x0000 },
    { 0x0000, (s16)0xe570, (s16)0xeda4, 0x00c8, 0x0000, 0x4000, 0x0000, 0x0000 },
    { 0x0000, 0x015e, 0x1a28, (s16)0xf060, 0x0000, (s16)0x8000, 0x0000, 0x0218 },
};

CLPSBlock128 s_koopa3_map_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x000c,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 9, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 0, CLPS_NO_VIEW, 9, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 1, 0, CLPS_NO_VIEW, 9, 0), CLPS_NO_PATH },
      { CLPS_W0(11, 0, 0, CLPS_NO_VIEW, 9, 0), 1 },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 9, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(4, 0, 0, CLPS_NO_VIEW, 9, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 12, CLPS_NO_VIEW, 9, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 12, CLPS_NO_VIEW, 9, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 4, CLPS_NO_VIEW, 9, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 5, CLPS_NO_VIEW, 9, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 9, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, CLPS_NO_VIEW, 9, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY },
};

CourseSimpleObject s_koopa3_map_area0_simple_objects[47] = {
    { 0x2226, (s16)0xf4ac, (s16)0xf2b8, 0x0000 },      { 0xe225, (s16)0xfaba, (s16)0xf0c4, 0x0000 },
    { 0xe225, (s16)0xfed4, (s16)0xf0c4, 0x0000 },      { 0xe225, 0x02ee, (s16)0xf0c4, 0x0000 },
    { 0x2226, 0x060e, (s16)0xfb78, (s16)0xf7fe },      { 0x2226, (s16)0xfed4, (s16)0xf60a, (s16)0xf9f2 },
    { 0xe225, (s16)0xfed4, (s16)0xf6a0, (s16)0xfe0c }, { 0xe225, (s16)0xfed4, (s16)0xf6a0, (s16)0xfd76 },
    { 0xe225, (s16)0xfed4, (s16)0xf6a0, (s16)0xfce0 }, { 0xe225, (s16)0xfed4, (s16)0xf6a0, (s16)0xfc4a },
    { 0xe225, (s16)0xfed4, (s16)0xf6a0, (s16)0xfbb4 }, { 0xe225, (s16)0xecaa, (s16)0xf6a0, (s16)0xfbb4 },
    { 0xe225, (s16)0xecaa, (s16)0xf6a0, (s16)0xfc4a }, { 0xe225, (s16)0xecaa, (s16)0xf6a0, (s16)0xfce0 },
    { 0xe225, (s16)0xecaa, (s16)0xf6a0, (s16)0xfd76 }, { 0xe225, (s16)0xecaa, (s16)0xf6a0, (s16)0xfe0c },
    { 0xe225, 0x0244, (s16)0xff1b, (s16)0xfc7c },      { 0xe225, 0x036b, 0x0019, (s16)0xfc7c },
    { 0xe225, 0x0497, 0x0113, (s16)0xfc7c },           { 0xe225, 0x05c3, 0x020d, (s16)0xfc7c },
    { 0xe225, 0x06ef, 0x0307, (s16)0xfc7c },           { 0xe225, 0x081b, 0x0401, (s16)0xfc7c },
    { 0xe225, 0x1bee, 0x10c2, (s16)0xf9c0 },           { 0xe225, 0x1bee, 0x10c8, (s16)0xf92a },
    { 0xe225, 0x1bee, 0x10cd, (s16)0xf894 },           { 0xe225, 0x1bee, 0x10d3, (s16)0xf7fe },
    { 0xe225, 0x1bee, 0x10d8, (s16)0xf768 },           { 0x2226, 0x1d1a, 0x125c, (s16)0xf894 },
    { 0x2226, (s16)0xff6a, 0x0bb8, (s16)0xfc8d },      { 0x2226, (s16)0xeda4, 0x07f8, (s16)0xfc4a },
    { 0xe225, (s16)0xe4da, 0x0802, (s16)0xfc7c },      { 0xe225, (s16)0xe69c, 0x0802, (s16)0xf9f2 },
    { 0xe225, (s16)0xe69c, 0x0802, (s16)0xff38 },      { 0x2226, (s16)0xf351, 0x0f6e, (s16)0xfc8d },
    { 0xe225, 0x0708, 0x113a, (s16)0xf8c6 },           { 0xe225, 0x0708, 0x113a, (s16)0xf95c },
    { 0xe225, 0x0708, 0x113a, (s16)0xf9f2 },           { 0xe225, 0x0708, 0x113a, (s16)0xfa88 },
    { 0xe225, 0x0708, 0x113a, (s16)0xfb1e },           { 0x2226, 0x015e, 0x1672, (s16)0xee3a },
    { 0x423f, 0x015e, 0x1964, (s16)0xe606 },           { 0xe3ff, (s16)0xf830, (s16)0xf63c, (s16)0xfce0 },
    { 0xe5ff, (s16)0xea84, (s16)0xfcf9, (s16)0xfce0 }, { 0xe7ff, (s16)0xea84, 0x076c, (s16)0xfce0 },
    { 0xe9ff, (s16)0xe890, 0x0ce4, (s16)0xfce0 },      { 0xebff, 0x0708, 0x113a, (s16)0xfce0 },
    { 0xc43f, 0x0fc9, (s16)0xfb83, (s16)0xf903 },
};

CourseObject s_koopa3_map_area0_objects[56] = {
    { 0x00e1, (s16)0xf3da, (s16)0xeebc, 0x0000, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00e2, (s16)0xf10a, 0x0d84, (s16)0xfc8d, 0x4000, (s16)0x8000, 0x0000, 0xffff },
    { 0x00e2, (s16)0xf8e4, 0x0d84, (s16)0xfc8d, (s16)0xc000, 0x0000, 0x0000, 0xffff },
    { 0x00e3, (s16)0xe75c, 0x069a, (s16)0xfc8d, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00e3, (s16)0xedce, 0x069a, (s16)0xfc8d, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00e3, 0x0fc9, (s16)0xf95c, (s16)0xf903, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00df, 0x08ad, 0x1578, (s16)0xfafb, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00df, 0x0be1, 0x11ee, (s16)0xfaf6, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00df, (s16)0xf954, (s16)0xfaec, (s16)0xfbd3, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00dd, 0x0019, (s16)0xfa10, (s16)0xfd48, 0x0000, 0x4000, 0x0000, 0xffff },
    { 0x00de, (s16)0xfed4, (s16)0xef98, 0x0000, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00e0, 0x06bf, (s16)0xff1b, (s16)0xfc92, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x00ba, 0x0157, 0x1960, (s16)0xe8ff, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x002b, (s16)0xff38, (s16)0xff1b, (s16)0xfc7c, 0x0000, 0x0000, 0x0000, 0x3c02 },
    { 0x00eb, 0x0aa7, 0x08de, (s16)0xfc8d, 0x0000, 0x0000, 0x0000, 0x0000 },
    { 0x00f5, (s16)0xf704, (s16)0xf05b, 0x0000, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0031, 0x0514, (s16)0xf92a, (s16)0xfd76, 0x0000, 0x0000, 0x0000, 0x00f3 },
    { 0x0031, (s16)0xf95c, (s16)0xfaec, (s16)0xfc7c, 0x0000, 0x0000, 0x0000, 0x00f3 },
    { 0x0031, (s16)0xfad3, 0x0a6e, (s16)0xfbb4, 0x0000, 0x0000, 0x0000, 0x00f3 },
    { 0x00f3, (s16)0xf351, 0x0c4e, (s16)0xfc8d, 0x0000, 0x0000, 0x0000, 0x014a },
    { 0x00f3, (s16)0xe75b, 0x07d0, (s16)0xfc8d, 0x0000, 0x0000, 0x0000, 0x01c7 },
    { 0x0031, (s16)0xff06, 0x1708, (s16)0xf1be, 0x0000, 0x0000, 0x0000, 0x00f3 },
    { 0x000f, 0x1770, (s16)0xf92a, (s16)0xff38, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x000f, 0x1770, (s16)0xfa74, (s16)0xf95c, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0099, 0x0fc9, (s16)0xfaba, (s16)0xf903, 0x0000, 0x0000, 0x0000, 0x0001 },
    { 0x0139, 0x076c, (s16)0xfb78, (s16)0xf8f8, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0139, 0x0df7, 0x0942, (s16)0xf8c6, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0013, (s16)0xf510, 0x07da, (s16)0xfc4a, 0x0000, 0x0000, 0x0000, 0x0005 },
    { 0x0013, (s16)0xf2b8, 0x07da, (s16)0xfce0, 0x0000, 0x0000, 0x0000, 0x0005 },
    { 0x0099, (s16)0xe75b, 0x0960, (s16)0xfc8d, 0x0000, 0x0000, 0x0000, 0x0003 },
    { 0x0099, (s16)0xe75b, 0x0834, (s16)0xfc8d, 0x0000, 0x0000, 0x0000, 0x0001 },
    { 0x000f, (s16)0xeae8, 0x0e7e, (s16)0xfd12, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x000f, (s16)0xed40, 0x0e7e, (s16)0xfc18, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0013, (s16)0xf98e, 0x0e7e, (s16)0xfc18, 0x0000, 0x0000, 0x0000, 0x0005 },
    { 0x0013, (s16)0xfc4a, 0x0e7e, (s16)0xfce0, 0x0000, 0x0000, 0x0000, 0x0005 },
    { 0x000f, 0x0032, 0x1708, (s16)0xf60a, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x000f, 0x0320, 0x1708, (s16)0xf542, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x000f, 0x0064, 0x1708, (s16)0xf31c, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0040, (s16)0xf006, (s16)0xfaec, (s16)0xfcff, 0x0000, 0x4000, 0x0000, 0xffff },
    { 0x004f, 0x0505, 0x09a6, (s16)0xfc8b, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x004f, 0x0157, 0x1708, (s16)0xf3e4, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x012d, (s16)0xf14c, (s16)0xfe70, (s16)0xfc16, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00a1, (s16)0xf5d8, (s16)0xf704, (s16)0xfce0, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00a1, (s16)0xf254, (s16)0xf704, (s16)0xfce0, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00a1, (s16)0xe66a, (s16)0xfce0, (s16)0xfcf9, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00a1, (s16)0xedce, 0x0957, (s16)0xfc8d, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00a1, 0x0190, 0x100e, (s16)0xf830, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x010a, 0x150d, 0x0c04, (s16)0xf0e4, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x010a, 0x18a9, 0x0eca, (s16)0xf91d, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x010a, 0x1690, 0x0e0e, (s16)0xf0e4, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x002c, (s16)0xee9e, (s16)0xf6a0, (s16)0xfce0, 0x0000, 0x0000, 0x0000, 0x3c02 },
    { 0x0014, 0x0dac, 0x04f6, (s16)0xfbe6, 0x0003, (s16)0xf556, 0x0000, 0xffff },
    { 0x0031, (s16)0xe69c, 0x0802, (s16)0xf9f2, 0x0000, 0x0000, 0x0000, 0x00f6 },
    { 0x0031, (s16)0xe4da, 0x0802, (s16)0xfc7c, 0x0000, 0x0000, 0x0000, 0x00f6 },
    { 0x0031, (s16)0xe69c, 0x0802, (s16)0xff38, 0x0000, 0x0000, 0x0000, 0x00f6 },
    { 0x0031, (s16)0xe700, 0x0802, (s16)0xfc7c, 0x0000, 0x0000, 0x0000, 0x0035 },
};
