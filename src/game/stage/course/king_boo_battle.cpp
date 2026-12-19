#include "engine/collision/surface_params.h"
#include "engine/path/path_cursor.h"
#include "game/stage/course_layout.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "base_types.h"

enum {
    ASSET_EX_LUIGI_ALL_BMD = 0x0720,
    ASSET_EX_LUIGI_KCL = 0x071e,
    ASSET_EX_LUIGI_ICG_BIN = 0x0721,
    ASSET_EX_LUIGI_ICL_BIN = 0x0722,
};

extern u16 s_ex_luigi_minimap_tiles[1];
extern u16 s_ex_luigi_minimap_scales[1];
extern struct PathInfo s_ex_luigi_paths[1];
extern CourseObjectList s_ex_luigi_area0_obj_table;
extern CourseObjectList s_ex_luigi_obj_table;
extern CourseArea s_ex_luigi_areas[1];
extern PathPoint s_ex_luigi_path_nodes[2];
extern CourseObjectSubList s_ex_luigi_area0_obj_sub_tables[2];
extern CourseObject s_ex_luigi_entrances[1];
extern CourseViewEntry s_ex_luigi_views[2];
extern CourseRecord s_ex_luigi_level_info;
extern CLPSBlock s_ex_luigi_clps;
extern CourseObject s_ex_luigi_area0_objects[3];
extern CourseObjectSubList s_ex_luigi_obj_sub_tables[6];
extern CourseSimpleObject s_ex_luigi_area0_simple_objects[12];

u16 s_ex_luigi_minimap_scales[1] = { 0x0a28 };

u16 s_ex_luigi_minimap_tiles[1] = { 0x071f };

CourseObjectList s_ex_luigi_area0_obj_table = { 0x0002, { 0x00, 0x00 }, &s_ex_luigi_area0_obj_sub_tables[0] };

struct PathInfo s_ex_luigi_paths[1] = { { 0x0000, 0x02, 0xff, 0x00, 0x00 } };

CourseObjectList s_ex_luigi_obj_table = { 0x0006, { 0x00, 0x00 }, &s_ex_luigi_obj_sub_tables[0] };

CourseArea s_ex_luigi_areas[1] = {
    { &s_ex_luigi_area0_obj_table, 0, 0x00, { 0x03, 0x08, 0x07 } },
};

PathPoint s_ex_luigi_path_nodes[2] = {
    { (s16)0xf704, 0x012c, (s16)0xfc81 },
    { (s16)0xf704, 0x012c, 0x037f },
};

CourseObject s_ex_luigi_entrances[1] = {
    { 0x0000, (s16)0xfa24, 0x06a4, 0x0000, 0x0000, 0x4000, 0x0000, 0x0300 },
};

CourseObjectSubList s_ex_luigi_area0_obj_sub_tables[2] = {
    { LVL_OBJ_STANDARD, 3, { 0, 0 }, &s_ex_luigi_area0_objects[0] },
    { LVL_OBJ_SIMPLE, 12, { 0, 0 }, &s_ex_luigi_area0_simple_objects[0] },
};

CourseViewEntry s_ex_luigi_views[2] = {
    { 0x02, 0xff, (s16)0xfb50, 0x060e, 0x0064, { 0x00, 0x00 }, (s16)0xaaaa, 0x0000 },
    { 0x06, 0x00, (s16)0xf704, 0x0140, (s16)0xfd44, { 0x00, 0x00 }, 0x4000, 0x0000 },
};

CourseRecord s_ex_luigi_level_info = { (struct CLPSBlock*)&s_ex_luigi_clps,
                                   &s_ex_luigi_obj_table,
                                   ASSET_EX_LUIGI_ALL_BMD,
                                   ASSET_EX_LUIGI_KCL,
                                   ASSET_EX_LUIGI_ICG_BIN,
                                   ASSET_EX_LUIGI_ICL_BIN,
                                   &s_ex_luigi_areas[0],
                                   0x01,
                                   0x00,
                                   0x0226,
                                   0x0000000f };

CLPSBlock s_ex_luigi_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0003,
    { { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, 1, 7, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH } },
};

CourseObject s_ex_luigi_area0_objects[3] = {
    { 0x0044, 0x0190, 0x0000, 0x0384, 0x0000, (s16)0xc000, 0x0000, 0xff03 },
    { 0x0142, 0x0254, 0x0000, 0x01a6, 0x0000, (s16)0xc000, 0x0000, 0xffff },
    { 0x00f4, (s16)0xf8f8, 0x0190, 0x0000, 0x0000, 0x4000, 0x0000, 0x0000 },
};

CourseObjectSubList s_ex_luigi_obj_sub_tables[6] = {
    { LVL_OBJ_PATH_NODE, 2, { 0, 0 }, &s_ex_luigi_path_nodes[0] },
    { LVL_OBJ_PATH, 1, { 0, 0 }, &s_ex_luigi_paths[0] },
    { LVL_OBJ_VIEW, 2, { 0, 0 }, &s_ex_luigi_views[0] },
    { LVL_OBJ_MINIMAP_TILE, 1, { 0, 0 }, &s_ex_luigi_minimap_tiles[0] },
    { LVL_OBJ_ENTRANCE, 1, { 0, 0 }, &s_ex_luigi_entrances[0] },
    { LVL_OBJ_MINIMAP_SCALE, 1, { 0, 0 }, &s_ex_luigi_minimap_scales[0] },
};

CourseSimpleObject s_ex_luigi_area0_simple_objects[12] = {
    { 0xe225, (s16)0xfaec, 0x0000, (s16)0xfaba }, { 0xe225, (s16)0xfbb4, 0x0000, (s16)0xfaba },
    { 0xe225, (s16)0xfaec, 0x0000, 0x0546 },      { 0xe225, (s16)0xfbb4, 0x0000, 0x0546 },
    { 0xe225, (s16)0xfc7c, 0x0000, (s16)0xfaba }, { 0xe225, (s16)0xfd44, 0x0000, (s16)0xfaba },
    { 0xe225, (s16)0xfe0c, 0x0000, (s16)0xfaba }, { 0xe225, (s16)0xfc7c, 0x0000, 0x0546 },
    { 0xe225, (s16)0xfd44, 0x0000, 0x0546 },      { 0xe225, (s16)0xfe0c, 0x0000, 0x0546 },
    { 0xe225, (s16)0xfed4, 0x0000, (s16)0xfaba }, { 0xe225, (s16)0xfed4, 0x0000, 0x0546 },
};
