#include "engine/collision/surface_params.h"
#include "engine/path/path_cursor.h"
#include "game/stage/course_layout.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "base_types.h"

enum {
    ASSET_PLAYROOM_ALL_BMD = 0x07a6,
    ASSET_PLAYROOM_KCL = 0x07a4,
    ASSET_PLAYROOM_ICG_BIN = 0x07a7,
    ASSET_PLAYROOM_ICL_BIN = 0x07a8,
};

extern u16 s_playroom_minimap_tiles[1];
extern struct PathInfo s_playroom_paths[1];
extern CourseObjectList s_playroom_obj_table;
extern CourseObjectList s_playroom_area1_obj_table;
extern CourseObjectSubList s_playroom_area2_obj_sub_tables[1];
extern CourseObjectSubList s_playroom_area1_obj_sub_tables[1];
extern CourseObjectSubList s_playroom_area0_obj_sub_tables[1];
extern CourseObjectList s_playroom_area0_obj_table;
extern CourseObjectList s_playroom_area2_obj_table;
extern CourseObject s_playroom_area0_objects[1];
extern PathPoint s_playroom_path_nodes[3];
extern CourseRecord s_playroom_level_info;
extern CourseObject s_playroom_area2_objects[2];
extern CourseArea s_playroom_areas[3];
extern CourseObject s_playroom_area1_objects[3];
extern CourseObjectSubList s_playroom_obj_sub_tables[7];
extern CourseViewEntry s_playroom_views[5];
extern CourseExitEntry s_playroom_exits[5];
extern CourseObject s_playroom_entrances[6];
extern CLPSBlock128 s_playroom_clps;
extern CourseDoorEntry s_playroom_doors[12];

u16 s_playroom_minimap_tiles[1] = { 0x07a5 };

CourseObjectList s_playroom_obj_table = { 0x0007, { 0x00, 0x00 }, &s_playroom_obj_sub_tables[0] };

CourseObjectList s_playroom_area2_obj_table = { 0x0001, { 0x00, 0x00 }, &s_playroom_area2_obj_sub_tables[0] };

CourseObjectList s_playroom_area0_obj_table = { 0x0001, { 0x00, 0x00 }, &s_playroom_area0_obj_sub_tables[0] };

CourseObjectSubList s_playroom_area1_obj_sub_tables[1] = {
    { LVL_OBJ_STANDARD, 3, { 0, 0 }, &s_playroom_area1_objects[0] },
};

CourseObjectSubList s_playroom_area2_obj_sub_tables[1] = {
    { LVL_OBJ_STANDARD, 2, { 0, 0 }, &s_playroom_area2_objects[0] },
};

CourseObjectSubList s_playroom_area0_obj_sub_tables[1] = {
    { LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_playroom_area0_objects[0] },
};

struct PathInfo s_playroom_paths[1] = { { 0x0000, 0x03, 0xff, 0xff, 0xff } };

CourseObjectList s_playroom_area1_obj_table = { 0x0001, { 0x00, 0x00 }, &s_playroom_area1_obj_sub_tables[0] };

CourseObject s_playroom_area0_objects[1]
        = { { 0x004b, 0x0244, 0x02d5, (s16)0xf830, (s16)0xffff, 0x4e38, 0x0000, 0x070d } };

PathPoint s_playroom_path_nodes[3] = {
    { 0x11e9, 0x0258, (s16)0xf049 },
    { 0x130e, 0x0258, (s16)0xedb5 },
    { 0x10ca, 0x0258, (s16)0xee06 },
};

CourseRecord s_playroom_level_info = { (struct CLPSBlock*)&s_playroom_clps,
                                   (struct CourseObjectList*)&s_playroom_obj_table,
                                   ASSET_PLAYROOM_ALL_BMD,
                                   ASSET_PLAYROOM_KCL,
                                   ASSET_PLAYROOM_ICG_BIN,
                                   ASSET_PLAYROOM_ICL_BIN,
                                   (struct CourseArea*)&s_playroom_areas[0],
                                   0x03,
                                   0x00,
                                   0x0640,
                                   0x0000000f };

CourseObject s_playroom_area2_objects[2] = {
    { 0x002a, 0x1372, 0x02bc, (s16)0xf002, 0x0000, (s16)0xa000, 0x0000, 0x0e22 },
    { 0x00ed, 0x1324, 0x0258, (s16)0xeda4, 0x0000, (s16)0xd556, 0x0000, 0x1200 },
};

CourseArea s_playroom_areas[3] = {
    { (struct CourseObjectList*)&s_playroom_area0_obj_table, 0, 0x00, { 0x01, 0x40, 0x06 } },
    { (struct CourseObjectList*)&s_playroom_area1_obj_table, 0, 0x00, { 0x01, 0x40, 0x06 } },
    { (struct CourseObjectList*)&s_playroom_area2_obj_table, 0, 0x00, { 0x01, 0x40, 0x06 } },
};

CourseObject s_playroom_area1_objects[3] = {
    { 0x0050, 0x0c1e, 0x0258, (s16)0xf0c4, (s16)0xffff, (s16)0xe000, 0x0000, 0x0b06 },
    { 0x004a, 0x0da8, 0x028a, (s16)0xef3d, 0x0000, (s16)0xe000, 0x0000, 0xffff },
    { 0x002a, 0x09ee, 0x02bc, (s16)0xeea4, 0x0000, 0x2000, 0x0000, 0x1222 },
};

CourseObjectSubList s_playroom_obj_sub_tables[7] = {
    { LVL_OBJ_PATH_NODE, 3, { 0, 0 }, &s_playroom_path_nodes[0] },
    { LVL_OBJ_PATH, 1, { 0, 0 }, &s_playroom_paths[0] },
    { LVL_OBJ_VIEW, 5, { 0, 0 }, &s_playroom_views[0] },
    { LVL_OBJ_MINIMAP_TILE, 1, { 0, 0 }, &s_playroom_minimap_tiles[0] },
    { LVL_OBJ_ENTRANCE, 6, { 0, 0 }, &s_playroom_entrances[0] },
    { LVL_OBJ_DOOR, 12, { 0, 0 }, &s_playroom_doors[0] },
    { LVL_OBJ_EXIT, 5, { 0, 0 }, &s_playroom_exits[0] },
};

CourseViewEntry s_playroom_views[5] = {
    { 0x02, 0xff, 0x0357, 0x0320, (s16)0xf97b, { 0x00, 0x00 }, 0x6000, 0x0000 },
    { 0x04, 0x00, 0x0f19, 0x04e2, (s16)0xee82, { 0x00, 0x00 }, 0x4000, 0x0000 },
    { 0x04, 0x00, 0x0c12, 0x047e, (s16)0xf47a, { 0x00, 0x00 }, 0x6e38, 0x0000 },
    { 0x02, 0xff, 0x0d48, 0x0320, (s16)0xf1f0, { 0x00, 0x00 }, (s16)0x8000, 0x0000 },
    { 0x02, 0xff, 0x0578, 0x02ee, (s16)0xf768, { 0x00, 0x00 }, 0x6000, 0x0000 },
};

CourseExitEntry s_playroom_exits[5] = {
    { 0x1372, 0x02bc, (s16)0xf002, 0x0000, (s16)0xa000, { SUBLEVEL_EX_M_MAP, 0x00, 0x03, 0x22 } },
    { 0x08fc, 0x0302, (s16)0xfa24, 0x0000, (s16)0xa000, { SUBLEVEL_PEACH_SLIDER, 0x04, 0x00, 0x32 } },
    { 0x0275, 0x0258, (s16)0xfa5f, 0x0000, 0x6000, { SUBLEVEL_CASTLE_1F, 0x0f, 0xff, 0x11 } },
    { 0x09ee, 0x02bc, (s16)0xeea4, 0x0000, 0x2000, { SUBLEVEL_VS_ISLAND, 0x00, 0x02, 0x22 } },
    { 0x09ee, 0x02bc, (s16)0xeea4, 0x0000, 0x2000, { SUBLEVEL_VS_ISLAND, 0x00, 0x02, 0x22 } },
};

CourseObject s_playroom_entrances[6] = {
    { 0x0000, 0x03b1, 0x0258, (s16)0xf92a, 0x0000, 0x6000, 0x0000, 0x0700 },
    { 0x0000, 0x01ee, 0x0352, (s16)0xf76d, 0x0000, 0x4e38, 0x0000, 0x05f8 },
    { 0x0000, 0x09ee, 0x0352, (s16)0xeea4, 0x0000, 0x2000, 0x0000, 0x05f9 },

    { 0x0000, 0x1372, 0x0352, (s16)0xf002, 0x0000, (s16)0xa000, 0x0000, 0x05fa },
    { 0x0000, 0x0d5c, 0x0226, (s16)0xef66, 0x0000, (s16)0xe000, 0x0000, 0x0019 },
    { 0x0000, 0x05d2, 0x0514, (s16)0xf6fa, 0x0000, (s16)0xe000, 0x0000, 0x0220 },
};

CLPSBlock128 s_playroom_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x000f,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 4, 1, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_ONLY), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 5, 1, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 2, 1, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 2, 1, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 1, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, 1, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 4, 2, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 2, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, 2, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 1, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 1, CLPS_NO_VIEW, 10, 0), CLPS_NO_PATH } },
};

CourseDoorEntry s_playroom_doors[12] = {
    { 0x0524, 0x0258, (s16)0xf257, 0x0000, 0x0000, 0x0014 },
    { 0x0650, 0x0258, (s16)0xf257, (s16)0x8000, 0x0000, 0x0014 },
    { 0x0704, 0x0258, (s16)0xf257, 0x0000, 0x0000, 0x0013 },
    { 0x0830, 0x0258, (s16)0xf257, (s16)0x8000, 0x0000, 0x0013 },
    { 0x0a7c, 0x0258, (s16)0xf4a8, (s16)0xc000, 0x0000, 0x0015 },
    { 0x0a7c, 0x0258, (s16)0xf5d4, 0x4000, 0x0000, 0x0015 },
    { 0x0a7c, 0x0258, (s16)0xf688, (s16)0xc000, 0x0000, 0x0017 },
    { 0x0a7c, 0x0258, (s16)0xf7b4, 0x4000, 0x0000, 0x0017 },
    { 0x095c, 0x0258, (s16)0xf2a3, (s16)0xe000, 0x0100, 0x0001 },
    { 0x023f, 0x0258, (s16)0xfa29, (s16)0xe000, 0x0000, 0x000d },
    { 0x0f90, 0x0258, (s16)0xefb7, (s16)0xe000, 0x1200, 0x0005 },
    { 0x0a30, 0x0258, (s16)0xf377, 0x6000, 0x1000, 0x0001 },
};
