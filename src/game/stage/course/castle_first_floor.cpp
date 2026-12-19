#include "engine/collision/surface_params.h"
#include "engine/path/path_cursor.h"
#include "game/stage/course_layout.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "base_types.h"

enum {
    ASSET_CASTLE_1F_ALL_BMD = 0x06f0,
    ASSET_CASTLE_1F_KCL = 0x06e8,
    ASSET_CASTLE_1F_ICG_BIN = 0x06f1,
    ASSET_CASTLE_1F_ICL_BIN = 0x06f2,
};

extern u32 s_castle1_f_star_camera[1];
extern CourseObjectList s_castle1_f_area1_obj_table;
extern CourseObjectList s_castle1_f_area0_obj_table;
extern CourseObjectSubList s_castle1_f_area4_obj_sub_tables[1];
extern CourseObjectList s_castle1_f_area4_obj_table;
extern CourseObjectSubList s_castle1_f_area5_obj_sub_tables[1];
extern CourseObjectList s_castle1_f_obj_table;
extern CourseObjectSubList s_castle1_f_area2_obj_sub_tables[1];
extern CourseObjectList s_castle1_f_area3_obj_table;
extern CourseObjectList s_castle1_f_area5_obj_table;
extern CourseObjectList s_castle1_f_area7_obj_table;
extern CourseObjectSubList s_castle1_f_area1_obj_sub_tables[1];
extern CourseObjectList s_castle1_f_area2_obj_table;
extern CourseObjectSubList s_castle1_f_area6_obj_sub_tables[1];
extern CourseObjectList s_castle1_f_area6_obj_table;
extern CourseObjectSubList s_castle1_f_area3_obj_sub_tables[1];
extern u16 s_castle1_f_minimap_tiles[5];
extern u16 s_castle1_f_minimap_scales[7];
extern CourseObject s_castle1_f_area6_objects[1];
extern CourseObjectSubList s_castle1_f_area0_obj_sub_tables[2];
extern CourseObjectSubList s_castle1_f_area7_obj_sub_tables[2];
extern struct PathInfo s_castle1_f_paths[3];
extern CourseRecord s_castle1_f_level_info;
extern CourseObject s_castle1_f_area4_objects[2];
extern CourseObject s_castle1_f_area0_objects[2];
extern CLPSBlock s_obj_c1_trap_clps;
extern CourseSimpleObject s_castle1_f_area0_simple_objects[4];
extern CourseObject s_castle1_f_area2_objects[2];
extern CourseObject s_castle1_f_area3_objects[4];
extern CourseObject s_castle1_f_area5_objects[4];
extern CourseObjectSubList s_castle1_f_obj_sub_tables[9];
extern CourseObject s_castle1_f_area1_objects[5];
extern CourseSimpleObject s_castle1_f_area7_simple_objects[10];
extern CourseArea s_castle1_f_areas[8];
extern CourseObject s_castle1_f_area7_objects[6];
extern CourseViewEntry s_castle1_f_views[11];
extern CourseDoorEntry s_castle1_f_doors[15];
extern CLPSBlock192 s_castle1_f_clps;
extern CourseExitEntry s_castle1_f_exits[15];
extern PathPoint s_castle1_f_path_nodes[38];
extern CourseObject s_castle1_f_entrances[19];

u32 s_castle1_f_star_camera[1] = { 0x00000004 };

CourseObjectList s_castle1_f_area3_obj_table = { 0x0001, { 0x00, 0x00 }, &s_castle1_f_area3_obj_sub_tables[0] };

CourseObjectList s_castle1_f_area6_obj_table = { 0x0001, { 0x00, 0x00 }, &s_castle1_f_area6_obj_sub_tables[0] };

CourseObjectList s_castle1_f_area1_obj_table = { 0x0001, { 0x00, 0x00 }, &s_castle1_f_area1_obj_sub_tables[0] };

CourseObjectList s_castle1_f_area2_obj_table = { 0x0001, { 0x00, 0x00 }, &s_castle1_f_area2_obj_sub_tables[0] };

CourseObjectSubList s_castle1_f_area3_obj_sub_tables[1] = {
    { LVL_OBJ_STANDARD, 4, { 0, 0 }, &s_castle1_f_area3_objects[0] },
};

CourseObjectSubList s_castle1_f_area1_obj_sub_tables[1] = {
    { LVL_OBJ_STANDARD, 5, { 0, 0 }, &s_castle1_f_area1_objects[0] },
};

CourseObjectList s_castle1_f_area5_obj_table = { 0x0001, { 0x00, 0x00 }, &s_castle1_f_area5_obj_sub_tables[0] };

CourseObjectSubList s_castle1_f_area4_obj_sub_tables[1] = {
    { LVL_OBJ_STANDARD, 2, { 0, 0 }, &s_castle1_f_area4_objects[0] },
};

CourseObjectList s_castle1_f_area0_obj_table = { 0x0002, { 0x00, 0x00 }, &s_castle1_f_area0_obj_sub_tables[0] };

CourseObjectList s_castle1_f_area7_obj_table = { 0x0002, { 0x00, 0x00 }, &s_castle1_f_area7_obj_sub_tables[0] };

CourseObjectSubList s_castle1_f_area6_obj_sub_tables[1] = {
    { LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_castle1_f_area6_objects[0] },
};

CourseObjectList s_castle1_f_area4_obj_table = { 0x0001, { 0x00, 0x00 }, &s_castle1_f_area4_obj_sub_tables[0] };

CourseObjectSubList s_castle1_f_area2_obj_sub_tables[1] = {
    { LVL_OBJ_STANDARD, 2, { 0, 0 }, &s_castle1_f_area2_objects[0] },
};

CourseObjectList s_castle1_f_obj_table = { 0x0009, { 0x00, 0x00 }, &s_castle1_f_obj_sub_tables[0] };

CourseObjectSubList s_castle1_f_area5_obj_sub_tables[1] = {
    { LVL_OBJ_STANDARD, 4, { 0, 0 }, &s_castle1_f_area5_objects[0] },
};

u16 s_castle1_f_minimap_tiles[5] = { 0x06e9, 0x0000, 0x06eb, 0x0000, 0x06ed };

u16 s_castle1_f_minimap_scales[7] = { 0x0898, 0x0898, 0x0898, 0x0898, 0x0898, 0x0898, 0x0898 };

CourseObjectSubList s_castle1_f_area7_obj_sub_tables[2] = {
    { LVL_OBJ_STANDARD, 6, { 0, 0 }, &s_castle1_f_area7_objects[0] },
    { LVL_OBJ_SIMPLE, 10, { 0, 0 }, &s_castle1_f_area7_simple_objects[0] },
};

CourseObject s_castle1_f_area6_objects[1]
        = { { 0x004b, 0x047f, 0x02d5, (s16)0xf6b7, (s16)0xffff, 0x4000, 0x0000, 0x070d } };

CourseObjectSubList s_castle1_f_area0_obj_sub_tables[2] = {
    { LVL_OBJ_STANDARD, 2, { 0, 0 }, &s_castle1_f_area0_objects[0] },
    { LVL_OBJ_SIMPLE, 4, { 0, 0 }, &s_castle1_f_area0_simple_objects[0] },
};

struct PathInfo s_castle1_f_paths[3] = { { 0x0000, 0x000e, 0x00ff, 0x00ff, 0x00ff },
                                        { 0x000e, 0x000c, 0x00ff, 0x00ff, 0x00ff },
                                        { 0x001a, 0x000c, 0x00ff, 0x00ff, 0x00ff } };

CourseRecord s_castle1_f_level_info = { (struct CLPSBlock*)&s_castle1_f_clps,
                                    (struct CourseObjectList*)&s_castle1_f_obj_table,
                                    ASSET_CASTLE_1F_ALL_BMD,
                                    ASSET_CASTLE_1F_KCL,
                                    ASSET_CASTLE_1F_ICG_BIN,
                                    ASSET_CASTLE_1F_ICL_BIN,
                                    (struct CourseArea*)&s_castle1_f_areas[0],
                                    0x0008,
                                    0x0000,
                                    0x0640,
                                    0x0000000f };

CLPSBlock s_obj_c1_trap_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 1, CLPS_NO_VIEW, 0, CLPS_CAMERA_ONLY), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 1, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CourseSimpleObject s_castle1_f_area0_simple_objects[4] = { { 0xfe25, (s16)0xfa88, 0x0177, (s16)0xfed4 },
                                                    { 0xfe25, (s16)0xfaec, 0x0177, (s16)0xfed4 },
                                                    { 0xfe25, (s16)0xfd44, 0x0177, (s16)0xfed4 },
                                                    { 0xfe25, (s16)0xfda8, 0x0177, (s16)0xfed4 } };

CourseObject s_castle1_f_area2_objects[2]
        = { { 0x0111, (s16)0xeaf9, 0x02bc, (s16)0xef82, 0x0000, 0x2000, 0x0000, 0xffff },
            { 0x0113, (s16)0xe4a9, 0x044c, (s16)0xe932, 0x0000, 0x2000, 0x0000, 0xffff } };

CourseObject s_castle1_f_area4_objects[2]
        = { { 0x0043, (s16)0xfb82, 0x0000, (s16)0xf894, 0x0000, 0x0000, 0x0000, 0xff04 },
            { 0x0043, (s16)0xfb82, 0x0000, (s16)0xf894, 0x0000, 0x0000, 0x0000, 0xff0b } };

CourseObject s_castle1_f_area0_objects[2]
        = { { 0x0050, (s16)0xf9a6, 0x0000, 0x04de, 0x01ff, 0x6000, 0x0000, 0x0af0 },
            { 0x0112, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xffff } };

CourseObject s_castle1_f_area3_objects[4]
        = { { 0x002a, (s16)0xf736, (s16)0xfed4, (s16)0xef66, 0x0000, 0x0000, 0x0000, 0x0355 },
            { 0x002a, (s16)0xf501, (s16)0xfed4, (s16)0xf0c4, 0x0000, 0x2aaa, 0x0000, 0x4355 },
            { 0x002a, (s16)0xf966, (s16)0xfed4, (s16)0xf0c4, 0x0000, (s16)0xd556, 0x0000, 0x4355 },
            { 0x004b, (s16)0xf74f, (s16)0xfeed, (s16)0xf48c, (s16)0xffff, (s16)0x8000, 0x0000, 0x070e } };

CourseObject s_castle1_f_area5_objects[4]
        = { { 0x002a, 0x00fa, (s16)0xff38, (s16)0xeed0, 0x0000, 0x0000, 0x0000, 0x0155 },
            { 0x0050, 0x0258, (s16)0xfed4, (s16)0xf5d8, (s16)0xffff, (s16)0x8000, 0x0000, 0x0af2 },
            { 0x004b, 0x01a9, 0x007d, (s16)0xfbaa, (s16)0xffff, (s16)0x8000, 0x0000, 0x070c },
            { 0x00ed, (s16)0xfed4, (s16)0xff9c, (s16)0xf830, 0x0000, (s16)0x8000, 0x0000, 0x2102 } };

CourseObjectSubList s_castle1_f_obj_sub_tables[9] = {
    { LVL_OBJ_PATH_NODE, 38, { 0, 0 }, &s_castle1_f_path_nodes[0] },
    { LVL_OBJ_PATH, 3, { 0, 0 }, &s_castle1_f_paths[0] },
    { LVL_OBJ_VIEW, 11, { 0, 0 }, &s_castle1_f_views[0] },
    { LVL_OBJ_MINIMAP_TILE, 5, { 0, 0 }, &s_castle1_f_minimap_tiles[0] },
    { LVL_OBJ_ENTRANCE, 19, { 0, 0 }, &s_castle1_f_entrances[0] },
    { LVL_OBJ_DOOR, 15, { 0, 0 }, &s_castle1_f_doors[0] },
    { LVL_OBJ_MINIMAP_SCALE, 7, { 0, 0 }, &s_castle1_f_minimap_scales[0] },
    { LVL_OBJ_STAR_CAMERA, 1, { 0, 0 }, &s_castle1_f_star_camera[0] },
    { LVL_OBJ_EXIT, 15, { 0, 0 }, &s_castle1_f_exits[0] },
};

CourseObject s_castle1_f_area1_objects[5]
        = { { 0x002a, (s16)0xec14, 0x0190, (s16)0xfe3e, 0x0000, 0x4000, 0x0000, 0x0055 },
            { 0x004b, (s16)0xf3da, 0x0145, (s16)0xfe70, (s16)0xffff, (s16)0xc000, 0x0000, 0x070a },
            { 0x004b, (s16)0xf3da, 0x0145, (s16)0xfffb, (s16)0xffff, (s16)0xc000, 0x0000, 0x070b },
            { 0x0050, (s16)0xf376, 0x00c8, (s16)0xfc02, (s16)0xffff, (s16)0xc000, 0x0000, 0x0b12 },
            { 0x00ed, (s16)0xf254, 0x00c8, 0x0190, 0x0000, (s16)0x8000, 0x0000, 0x1301 } };

CourseSimpleObject s_castle1_f_area7_simple_objects[10]
        = { { 0x6a36, 0x09f6, 0x0226, (s16)0xf7cc }, { 0xaa36, 0x0f3c, 0x0226, (s16)0xf9f2 },
            { 0x8a36, 0x10cc, 0x0226, 0x02ee },      { 0x6a36, 0x09c4, 0x0226, 0x0672 },
            { 0x6a36, 0x0bea, 0x0226, (s16)0xf7cc }, { 0xaa36, 0x0dde, 0x0226, (s16)0xf894 },
            { 0xaa36, 0x109a, 0x0226, (s16)0xfb50 }, { 0x8a36, 0x0f3c, 0x0226, 0x044c },
            { 0x8a36, 0x0dde, 0x0226, 0x05aa },      { 0x6a36, 0x0bea, 0x0226, 0x0672 } };

CourseObject s_castle1_f_area7_objects[6]
        = { { 0x0031, 0x07d0, 0x0320, (s16)0xf9c0, 0x0000, 0x2000, 0x0000, 0x0017 },
            { 0x002a, 0x1068, 0x0190, (s16)0xff1f, 0x0000, (s16)0xc000, 0x0000, 0x0255 },
            { 0x0050, 0x0640, 0x012c, 0x01f4, (s16)0xffff, 0x6000, 0x0000, 0x0af1 },
            { 0x004b, 0x065f, 0x01a9, (s16)0xfba3, (s16)0xffff, 0x2000, 0x0000, 0x0711 },
            { 0x0031, 0x07d0, 0x0320, (s16)0xf9c0, 0x0000, 0x2000, 0x0000, 0x00f8 },
            { 0x00ed, 0x0640, 0x012c, (s16)0xfce0, 0x0000, 0x2000, 0x0000, 0x0100 } };

CourseArea s_castle1_f_areas[8] = { { &s_castle1_f_area0_obj_table, 0, 0x0000, { 0x0003, 0x00a4, 0x0006 } },
                              { &s_castle1_f_area1_obj_table, 0, 0x0000, { 0x0002, 0x0078, 0x0005 } },
                              { &s_castle1_f_area2_obj_table, 0, 0x0002, { 0x0001, 0x00dc, 0x0005 } },
                              { &s_castle1_f_area3_obj_table, 0, 0x0000, { 0x0002, 0x0090, 0x0001 } },
                              { &s_castle1_f_area4_obj_table, 0, 0x0004, { 0x0001, 0x0090, 0x0001 } },
                              { &s_castle1_f_area5_obj_table, 0, 0x0000, { 0x0002, 0x008a, 0x0002 } },
                              { &s_castle1_f_area6_obj_table, 0, 0x0000, { 0x0003, 0x00b0, 0x0004 } },
                              { &s_castle1_f_area7_obj_table, 0, 0x0000, { 0x0003, 0x00b0, 0x0004 } } };

CourseViewEntry s_castle1_f_views[11]
        = { { 0x0004, 0x00ff, (s16)0xfdda, 0x0190, 0x05dc, { 0x0000, 0x0000 }, (s16)0x8000, 0x0000 },
            { 0x0002, 0x00ff, (s16)0xfc18, 0x0064, (s16)0xecaa, { 0x0000, 0x0000 }, 0x0000, 0x0000 },
            { 0x0002, 0x00ff, (s16)0xfc18, (s16)0xfcae, 0x0320, { 0x0000, 0x0000 }, (s16)0x8000, 0x0000 },
            { 0x0002, 0x00ff, (s16)0xf092, 0x0226, (s16)0xff6a, { 0x0000, 0x0000 }, (s16)0xb1c8, 0x0000 },
            { 0x0002, 0x00ff, (s16)0xfd76, 0x0320, 0x012c, { 0x0000, 0x0000 }, (s16)0x8e39, 0x0000 },
            { 0x0002, 0x00ff, 0x0c1c, 0x0258, (s16)0xfe0c, { 0x0000, 0x0000 }, 0x3555, 0x0000 },
            { 0x0002, 0x00ff, 0x0d48, 0x0258, (s16)0xff38, { 0x0000, 0x0000 }, (s16)0xc000, 0x0000 },
            { 0x0002, 0x00ff, (s16)0xf5d8, (s16)0xff9c, (s16)0xf3b2, { 0x0000, 0x0000 }, 0x71c7, 0x0000 },
            { 0x0002, 0x00ff, (s16)0xff6a, 0x0000, (s16)0xf34e, { 0x0000, 0x0000 }, 0x71c7, 0x0000 },
            { 0x0002, 0x00ff, (s16)0xee3a, 0x0384, (s16)0xf3e4, { 0x0000, 0x0000 }, (s16)0x9556, 0x0000 },
            { 0x0004, 0x00ff, (s16)0xfd44, 0x012c, 0x04b0, { 0x0000, 0x0000 }, 0x0000, 0x0000 } };

CourseDoorEntry s_castle1_f_doors[15] = { { 0x00af, 0x0000, (s16)0xfbe6, 0x0000, 0x0500, 0x0003 },
                                    { 0x023f, 0x0258, (s16)0xfa2a, (s16)0xe000, 0x0000, 0x000d },
                                    { (s16)0xf6eb, 0x0000, (s16)0xfbe6, 0x0000, 0x0300, 0x000e },
                                    { 0x041a, 0x00c8, (s16)0xfed4, (s16)0xc000, 0x0700, 0x0004 },
                                    { (s16)0xf5e2, 0x01f4, (s16)0xfa6a, 0x2000, 0x0200, 0x0009 },
                                    { (s16)0xf416, 0x00c8, (s16)0xfd44, 0x4000, 0x0100, 0x0002 },
                                    { (s16)0xf905, 0x0000, (s16)0xfca6, (s16)0xe000, 0x0400, 0x000f },
                                    { (s16)0xfec2, 0x0000, (s16)0xfd10, 0x2000, 0x0400, 0x000f },
                                    { (s16)0xfbcd, (s16)0xff9c, (s16)0xec46, 0x0000, 0x4400, 0x000f },
                                    { (s16)0xfb82, 0x0000, 0x0866, 0x0000, 0x0000, 0x0001 },
                                    { (s16)0xfcae, 0x0000, 0x0866, (s16)0x8000, 0x0000, 0x0001 },
                                    { (s16)0xfcae, (s16)0xfbe6, 0x0384, (s16)0x8000, 0x4400, 0x0006 },
                                    { (s16)0xfb82, (s16)0xfbe6, 0x0384, 0x0000, 0x4400, 0x0006 },
                                    { (s16)0xfb82, 0x01f4, (s16)0xfbe6, 0x0000, 0x0000, 0x0007 },
                                    { (s16)0xfcae, 0x01f4, (s16)0xfbe6, (s16)0x8000, 0x0000, 0x0007 } };

CLPSBlock192 s_castle1_f_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0015,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_ONLY), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, 0, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 1, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 1, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 1, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 5, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 4, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 0, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(13, 0, 4, 0, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 1, 0, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, 0, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 1, 0, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 4, 0, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 5, 0, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, 10, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 1, 10, 8, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY },
};

CourseExitEntry s_castle1_f_exits[15] = {
    { (s16)0xec14, 0x0190, (s16)0xfe3e, 0x0000, 0x4000, { SUBLEVEL_BOMBHEI_MAP, 0x0000, 0x0008, 0x0055 } },
    { 0x1068, 0x0190, (s16)0xff1f, 0x0000, (s16)0xc000, { SUBLEVEL_KAIZOKU_IRIE, 0x0000, 0x0009, 0x0055 } },
    { (s16)0xf736, (s16)0xfed4, (s16)0xef66, 0x0000, 0x0000, { SUBLEVEL_SNOW_MT, 0x0000, 0x0006, 0x0055 } },
    { 0x00fa,
      (s16)0xff38,
      (s16)0xeed0,
      0x0000,
      0x0000,
      { SUBLEVEL_BATTAN_KING_MAP, 0x0000, 0x0007, 0x0055 } },
    { (s16)0xfbb4, 0x0000, 0x08ca, 0x0000, (s16)0x8000, { SUBLEVEL_MAIN_CASTLE, 0x0004, 0x00ff, 0x0020 } },
    { (s16)0xfc18,
      (s16)0xff9c,
      (s16)0xec46,
      0x0000,
      0x0000,
      { SUBLEVEL_MAIN_GARDEN, 0x0005, 0x00ff, 0x0022 } },
    { (s16)0xfbb4, (s16)0xfbe6, 0x03e8, 0x0000, (s16)0x8000, { SUBLEVEL_CASTLE_B1, 0x0000, 0x00ff, 0x0020 } },
    { (s16)0xfbb4, 0x01f4, (s16)0xfb82, 0x0000, 0x0000, { SUBLEVEL_CASTLE_2F, 0x0000, 0x00ff, 0x0010 } },
    { (s16)0xec5a,
      0x0190,
      (s16)0xf0e3,
      (s16)0xc000,
      0x2000,
      { SUBLEVEL_KOOPA1_MAP, 0x0000, 0x000a, 0x009b } },
    { 0x0744, 0x02ee, (s16)0xf7ea, 0x0000, (s16)0xa000, { SUBLEVEL_PEACH_SLIDER, 0x0000, 0x000e, 0x0021 } },
    { 0x07c6, 0x0320, 0x049c, 0x0000, 0x6000, { SUBLEVEL_SUISOU, 0x0000, 0x000d, 0x0011 } },
    { 0x0275, 0x0258, (s16)0xfa5e, 0x0000, (s16)0xe000, { SUBLEVEL_PLAYROOM, 0x0000, 0x00ff, 0x0011 } },
    { (s16)0xfc7c, 0x01f4, (s16)0xfb82, 0x0000, 0x0000, { SUBLEVEL_CASTLE_2F, 0x000d, 0x00ff, 0x0010 } },
    { (s16)0xfc7c, 0x0000, 0x08ca, 0x0000, (s16)0x8000, { SUBLEVEL_MAIN_CASTLE, 0x000c, 0x00ff, 0x0020 } },
    { (s16)0xfc7c, (s16)0xfbe6, 0x03e8, 0x0000, (s16)0x8000, { SUBLEVEL_CASTLE_B1, 0x000a, 0x00ff, 0x0020 } }
};

PathPoint s_castle1_f_path_nodes[38] = { { 0x08fc, 0x012c, (s16)0xfa24 },
                                        { 0x0640, 0x012c, (s16)0xfce0 },
                                        { 0x0960, 0x012c, (s16)0xfda8 },
                                        { 0x0960, 0x012c, 0x0064 },
                                        { 0x05dc, 0x012c, 0x012c },
                                        { 0x0898, 0x012c, 0x03e8 },
                                        { 0x0a8c, 0x012c, (s16)0xff38 },
                                        { 0x0c1c, 0x012c, 0x03e8 },
                                        { 0x08fc, 0x012c, 0x03e8 },
                                        { 0x0f3c, 0x012c, 0x00c8 },
                                        { 0x0f3c, 0x012c, (s16)0xfd44 },
                                        { 0x0960, 0x012c, (s16)0xfa88 },
                                        { 0x0c1c, 0x012c, (s16)0xfa88 },
                                        { 0x0a8c, 0x012c, (s16)0xfed4 },
                                        { (s16)0xed40, 0x00c8, 0x0190 },
                                        { (s16)0xf254, 0x00c8, 0x0190 },
                                        { (s16)0xf254, 0x00c8, (s16)0xfaec },
                                        { (s16)0xed40, 0x00c8, (s16)0xfaec },
                                        { (s16)0xed40, 0x00c8, (s16)0xfc18 },
                                        { (s16)0xf18c, 0x00c8, (s16)0xfc18 },
                                        { (s16)0xf18c, 0x00c8, (s16)0xfe0c },
                                        { (s16)0xecdc, 0x012c, (s16)0xfe0c },
                                        { (s16)0xecdc, 0x012c, (s16)0xfe70 },
                                        { (s16)0xf18c, 0x00c8, (s16)0xfe70 },
                                        { (s16)0xf18c, 0x00c8, 0x0064 },
                                        { (s16)0xed40, 0x00c8, 0x0064 },
                                        { (s16)0xfed4, (s16)0xff9c, (s16)0xf830 },
                                        { (s16)0xfe70, (s16)0xfed4, (s16)0xeffc },
                                        { (s16)0xff9c, (s16)0xfed4, (s16)0xeffc },
                                        { 0x0064, (s16)0xfed4, (s16)0xf510 },
                                        { 0x012c, (s16)0xfed4, (s16)0xf510 },
                                        { 0x01f4, (s16)0xfed4, (s16)0xf060 },
                                        { 0x0064, (s16)0xfed4, (s16)0xf0c4 },
                                        { 0x00c8, (s16)0xfed5, (s16)0xf4ac },
                                        { 0x0190, (s16)0xfed5, (s16)0xf448 },
                                        { 0x0258, (s16)0xfed4, (s16)0xeffc },
                                        { 0x0384, (s16)0xfed4, (s16)0xeffc },
                                        { 0x0320, (s16)0xff9c, (s16)0xf830 } };

CourseObject s_castle1_f_entrances[19]
        = { { 0x0000, (s16)0xfc18, (s16)0xfff9, 0x02b4, 0x0000, (s16)0x8000, 0x0000, 0x0000 },
            { 0x0000, (s16)0xfb50, (s16)0xffce, 0x02bc, 0x0000, (s16)0x8000, 0x0000, 0x0000 },
            { 0x0000, (s16)0xfd12, (s16)0xffce, 0x02bc, 0x0000, (s16)0x8000, 0x0000, 0x0000 },
            { 0x0000, (s16)0xfe70, 0x0000, 0x01f4, 0x0000, (s16)0x8000, 0x0000, 0x0000 },
            { 0x0000, (s16)0xfbb4, 0x0000, 0x076c, 0x0000, (s16)0x8000, 0x0000, 0x0700 },
            { 0x0000, (s16)0xfc18, (s16)0xff9c, (s16)0xedd6, 0x0000, 0x0000, 0x0000, 0x070c },
            { 0x0000, (s16)0xf736, 0x0000, (s16)0xef66, 0x0000, 0x0000, 0x0000, 0x05bb },
            { 0x0000, 0x00fa, 0x0064, (s16)0xeed0, 0x0000, 0x0000, 0x0000, 0x05c5 },
            { 0x0000, (s16)0xec14, 0x02bc, (s16)0xfe3e, 0x0000, 0x4000, 0x0000, 0x0599 },
            { 0x0000, 0x1068, 0x02bc, (s16)0xff38, 0x0000, (s16)0xc000, 0x0000, 0x05af },
            { 0x0000, (s16)0xeaf9, 0x01f4, (s16)0xef82, 0x0000, 0x2000, 0x0000, 0x044a },
            { 0x0000, (s16)0xfbe6, 0x01f4, (s16)0xfc7c, 0x0000, 0x0000, 0x0000, 0x0720 },
            { 0x0000, (s16)0xfbb4, (s16)0xfbe6, 0x01f4, 0x0000, (s16)0x8000, 0x0000, 0x0714 },
            { 0x0000, 0x0a8c, 0x0514, (s16)0xff38, 0x0000, (s16)0xc000, 0x0000, 0x0237 },
            { 0x0000, (s16)0xfc18, 0x03e8, 0x02bc, 0x0000, 0x0000, 0x0000, 0x0200 },
            { 0x0000, 0x01f4, 0x0258, (s16)0xfaba, 0x0000, (s16)0xe000, 0x0000, 0x0720 },
            { 0x0000, (s16)0xfc4a, 0x01f4, (s16)0xfc7c, 0x0000, 0x0000, 0x0000, 0x0720 },
            { 0x0000, (s16)0xfc7c, 0x0000, 0x076c, 0x0000, (s16)0x8000, 0x0000, 0x0700 },
            { 0x0000, (s16)0xfc7c, (s16)0xfbe6, 0x01f4, 0x0000, (s16)0x8000, 0x0000, 0x0714 } };
