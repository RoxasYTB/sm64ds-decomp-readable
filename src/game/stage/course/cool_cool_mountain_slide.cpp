#include "engine/collision/surface_params.h"
#include "engine/path/path_cursor.h"
#include "game/stage/course_layout.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "base_types.h"

enum {
    ASSET_SNOW_SLIDER_ALL_BMD = 0x07c4,
    ASSET_SNOW_SLIDER_KCL = 0x07c2,
    ASSET_SNOW_SLIDER_ICG_BIN = 0x07c5,
    ASSET_SNOW_SLIDER_ICL_BIN = 0x07c6,
};

extern u16 s_snow_slider_minimap_tiles[1];
extern u32 s_snow_slider_star_camera[1];
extern struct PathInfo s_snow_slider_paths[1];
extern CourseSimpleObject s_snow_slider_area0_star3_simple_objects[1];
extern CourseSimpleObject s_snow_slider_area0_star6_simple_objects[1];
extern CourseObjectList s_snow_slider_area0_obj_table;
extern CourseObjectList s_snow_slider_obj_table;
extern CourseSimpleObject s_snow_slider_area0_star5_simple_objects[1];
extern CourseSimpleObject s_snow_slider_area0_star7_simple_objects[1];
extern CourseSimpleObject s_snow_slider_area0_star4_simple_objects[1];
extern CourseSimpleObject s_snow_slider_area0_star2_simple_objects[1];
extern CourseArea s_snow_slider_areas[1];
extern CourseDoorEntry s_snow_slider_doors[1];
extern CourseViewEntry s_snow_slider_views[1];
extern CourseExitEntry s_snow_slider_exits[1];
extern CourseObject s_snow_slider_area0_star2_objects[1];
extern CourseObject s_snow_slider_area0_star3_objects[1];
extern CourseObject s_snow_slider_area0_star4_objects[1];
extern CourseObject s_snow_slider_area0_star5_objects[1];
extern CourseObject s_snow_slider_area0_star6_objects[1];
extern CourseObject s_snow_slider_area0_star7_objects[1];
extern CourseRecord s_snow_slider_level_info;
extern CourseObjectSubList s_snow_slider_obj_sub_tables[8];
extern CourseObject s_snow_slider_entrances[4];
extern CourseObject s_snow_slider_area0_objects[5];
extern CLPSBlock96 s_snow_slider_clps;
extern CourseObjectSubList s_snow_slider_area0_obj_sub_tables[14];
extern PathPoint s_snow_slider_path_nodes[86];
extern CourseSimpleObject s_snow_slider_area0_simple_objects[73];

CourseSimpleObject s_snow_slider_area0_star3_simple_objects[1] = {
    { 0x463f, (s16)0xe412, (s16)0xea20, (s16)0xe66a },
};

struct PathInfo s_snow_slider_paths[1] = {
    { 0x0000, 0x56, 0xff, 0xff, 0x7f },
};

CourseObjectSubList s_snow_slider_area0_obj_sub_tables[14] = {
    { LVL_OBJ_STANDARD, 5, { 0, 0 }, (void*)&s_snow_slider_area0_objects },
    { LVL_OBJ_SIMPLE, 73, { 0, 0 }, (void*)&s_snow_slider_area0_simple_objects },
    { LVL_OBJ_STAR(2) | LVL_OBJ_STANDARD, 1, { 0, 0 }, (void*)&s_snow_slider_area0_star2_objects },
    { LVL_OBJ_STAR(2) | LVL_OBJ_SIMPLE, 1, { 0, 0 }, (void*)&s_snow_slider_area0_star2_simple_objects },
    { LVL_OBJ_STAR(3) | LVL_OBJ_STANDARD, 1, { 0, 0 }, (void*)&s_snow_slider_area0_star3_objects },
    { LVL_OBJ_STAR(3) | LVL_OBJ_SIMPLE, 1, { 0, 0 }, (void*)&s_snow_slider_area0_star3_simple_objects },
    { LVL_OBJ_STAR(4) | LVL_OBJ_STANDARD, 1, { 0, 0 }, (void*)&s_snow_slider_area0_star4_objects },
    { LVL_OBJ_STAR(4) | LVL_OBJ_SIMPLE, 1, { 0, 0 }, (void*)&s_snow_slider_area0_star4_simple_objects },
    { LVL_OBJ_STAR(5) | LVL_OBJ_STANDARD, 1, { 0, 0 }, (void*)&s_snow_slider_area0_star5_objects },
    { LVL_OBJ_STAR(5) | LVL_OBJ_SIMPLE, 1, { 0, 0 }, (void*)&s_snow_slider_area0_star5_simple_objects },
    { LVL_OBJ_STAR(6) | LVL_OBJ_STANDARD, 1, { 0, 0 }, (void*)&s_snow_slider_area0_star6_objects },
    { LVL_OBJ_STAR(6) | LVL_OBJ_SIMPLE, 1, { 0, 0 }, (void*)&s_snow_slider_area0_star6_simple_objects },
    { LVL_OBJ_STAR(7) | LVL_OBJ_STANDARD, 1, { 0, 0 }, (void*)&s_snow_slider_area0_star7_objects },
    { LVL_OBJ_STAR(7) | LVL_OBJ_SIMPLE, 1, { 0, 0 }, (void*)&s_snow_slider_area0_star7_simple_objects },
};

CourseObject s_snow_slider_area0_star3_objects[1] = {
    { 0x00a0, (s16)0xeb4c, 0x1964, (s16)0xe890, 0x0000, (s16)0xc000, 0x0000, 0x0300 },
};

CourseObject s_snow_slider_entrances[4] = {
    { 0x0000, (s16)0xe9bc, 0x1e3d, (s16)0xe890, 0x0000, 0x4000, 0x0000, 0x0200 },
    { 0x0000, (s16)0xe9bc, 0x1964, (s16)0xe82c, 0x0000, 0x4000, 0x0000, 0x0000 },
    { 0x0000, (s16)0xe9bc, 0x1964, (s16)0xe8f4, 0x0000, 0x4000, 0x0000, 0x0000 },
    { 0x0000, (s16)0xe9bc, 0x1964, (s16)0xe9bc, 0x0000, 0x4000, 0x0000, 0x0000 },
};

u32 s_snow_slider_star_camera[1] = { 0x31010114 };

CourseSimpleObject s_snow_slider_area0_star5_simple_objects[1] = {
    { 0x463f, (s16)0xe412, (s16)0xea20, (s16)0xe66a },
};

CourseSimpleObject s_snow_slider_area0_star2_simple_objects[1] = {
    { 0x463f, (s16)0xe412, (s16)0xea20, (s16)0xe66a },
};

CourseObjectList s_snow_slider_obj_table = { 0x0008, { 0x00, 0x00 }, (void*)&s_snow_slider_obj_sub_tables };

CourseSimpleObject s_snow_slider_area0_simple_objects[73] = {
    { 0xe225, (s16)0xfc18, 0x16d7, (s16)0xe890 },      { 0xe225, 0x0834, 0x1478, (s16)0xe890 },
    { 0xe225, 0x1770, 0x1101, (s16)0xec78 },           { 0xe225, 0x0e74, 0x1045, (s16)0xfb1e },
    { 0xe225, 0x0dac, 0x1036, (s16)0xfb82 },           { 0xe225, 0x0ce4, 0x1028, (s16)0xfbe6 },
    { 0xe225, 0x0c1c, 0x1019, (s16)0xfc4a },           { 0xe225, 0x0b54, 0x100a, (s16)0xfcae },
    { 0xe225, 0x08ca, 0x0fa0, (s16)0xfdee },           { 0xe225, 0x07a9, 0x1090, (s16)0xfe3e },
    { 0xe225, 0x06e1, 0x111a, (s16)0xfe70 },           { 0xe225, 0x0619, 0x1156, (s16)0xfe84 },
    { 0xe225, 0x0551, 0x1124, (s16)0xfeac },           { 0xe225, (s16)0xfc7c, 0x0cf4, (s16)0xfd44 },
    { 0xe225, (s16)0xfb50, 0x0c99, (s16)0xfbb4 },      { 0xe225, (s16)0xfa56, 0x0b6c, (s16)0xf380 },
    { 0xe225, (s16)0xf9c0, 0x0b33, (s16)0xf18c },      { 0xe225, (s16)0xf574, 0x0a42, (s16)0xee08 },
    { 0xe225, (s16)0xed40, 0x08be, (s16)0xf18c },      { 0xe225, (s16)0xecdc, 0x07dc, (s16)0xf704 },
    { 0xe225, (s16)0xecdc, 0x07ca, (s16)0xf7cc },      { 0xe225, (s16)0xecdc, 0x07b7, (s16)0xf894 },
    { 0xe225, (s16)0xecdc, 0x079f, (s16)0xf95c },      { 0xe225, (s16)0xecdc, 0x079a, (s16)0xfa24 },
    { 0xe225, 0x0a28, 0x01d0, (s16)0xf2b8 },           { 0xe225, 0x0a5a, 0x01b1, (s16)0xf1f0 },
    { 0xe225, 0x0ce4, 0x012b, (s16)0xec14 },           { 0xe225, 0x0e10, 0x010c, (s16)0xeb4c },
    { 0xe225, 0x1770, (s16)0xff86, (s16)0xea84 },      { 0xe225, 0x189c, (s16)0xff39, (s16)0xebb0 },
    { 0xe225, 0x1964, (s16)0xfc29, (s16)0xfa88 },      { 0xe225, 0x1964, (s16)0xfbff, (s16)0xfb50 },
    { 0xe225, 0x1964, (s16)0xfbd6, (s16)0xfc18 },      { 0xe225, 0x1964, (s16)0xfbb5, (s16)0xfce0 },
    { 0xe225, 0x1964, (s16)0xfbb0, (s16)0xfda8 },      { 0xe225, 0x1964, (s16)0xfa4d, 0x00c8 },
    { 0xe225, 0x1964, (s16)0xf9cd, 0x0190 },           { 0xe225, 0x1964, (s16)0xf94e, 0x0258 },
    { 0xe225, 0x1964, (s16)0xf8cf, 0x0320 },           { 0xe225, 0x1964, (s16)0xf84f, 0x03e8 },
    { 0xe225, 0x1964, (s16)0xf751, 0x0578 },           { 0xe225, 0x1964, (s16)0xf6fb, 0x0640 },
    { 0xe225, 0x1964, (s16)0xf6df, 0x0708 },           { 0xe225, 0x1964, (s16)0xf6ca, 0x07d0 },
    { 0xe225, 0x1964, (s16)0xf6b5, 0x0898 },           { 0xe225, 0x1964, (s16)0xf695, 0x09c4 },
    { 0xe225, 0x1964, (s16)0xf680, 0x0a8c },           { 0xe225, 0x1964, (s16)0xf66b, 0x0b54 },
    { 0xe225, 0x1964, (s16)0xf656, 0x0c1c },           { 0xe225, 0x1964, (s16)0xf641, 0x0ce4 },
    { 0xe225, 0x0e74, (s16)0xf35c, 0x189c },           { 0xe225, 0x05dc, (s16)0xf27b, 0x16a8 },
    { 0xe225, (s16)0xfed4, (s16)0xf18b, 0x12c0 },      { 0xe225, (s16)0xfda8, (s16)0xf121, 0x1068 },
    { 0xe225, (s16)0xfd44, (s16)0xf0ba, 0x0dac },      { 0xe225, (s16)0xfce0, (s16)0xf060, 0x0a8c },
    { 0xe225, (s16)0xfce0, (s16)0xf060, 0x0834 },      { 0xe225, (s16)0xe764, (s16)0xeb71, (s16)0xf5d8 },
    { 0xe225, (s16)0xe764, (s16)0xeb49, (s16)0xf510 }, { 0xe225, (s16)0xe764, (s16)0xeb21, (s16)0xf448 },
    { 0xe225, (s16)0xe764, (s16)0xeaf8, (s16)0xf380 }, { 0xe225, (s16)0xe764, (s16)0xeadd, (s16)0xf2b8 },
    { 0xe225, (s16)0xe764, (s16)0xeabc, (s16)0xf18c }, { 0xe225, (s16)0xe764, (s16)0xeaab, (s16)0xf0f6 },
    { 0xe225, (s16)0xe764, (s16)0xea9b, (s16)0xf060 }, { 0xe225, (s16)0xe764, (s16)0xea8a, (s16)0xefca },
    { 0xe225, (s16)0xe764, (s16)0xea79, (s16)0xef34 }, { 0xe225, (s16)0xe764, (s16)0xea4d, (s16)0xeda4 },
    { 0xe225, (s16)0xe764, (s16)0xea3c, (s16)0xed0e }, { 0xe225, (s16)0xe764, (s16)0xea2c, (s16)0xec78 },
    { 0xe225, (s16)0xe764, (s16)0xea1b, (s16)0xebe2 }, { 0xe225, (s16)0xe764, (s16)0xea20, (s16)0xeb4c },
    { 0x8a27, (s16)0xf0c4, 0x186c, (s16)0xe890 },
};

CourseObject s_snow_slider_area0_star5_objects[1] = {
    { 0x00a0, (s16)0xeb4c, 0x1964, (s16)0xe890, 0x0000, (s16)0xc000, 0x0000, 0x0300 },
};

CourseDoorEntry s_snow_slider_doors[1] = {
    { (s16)0xe2e7, (s16)0xe9bc, (s16)0xe5a2, 0x4000, 0x0000, 0x0008 },
};

CourseObject s_snow_slider_area0_star6_objects[1] = {
    { 0x00a0, (s16)0xeb4c, 0x1964, (s16)0xe890, 0x0000, (s16)0xc000, 0x0000, 0x0300 },
};

CLPSBlock96 s_snow_slider_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0008,
    { { CLPS_W0(0, 4, 7, CLPS_NO_VIEW, 11, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(4, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 4, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 4, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 5, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 5, 7, CLPS_NO_VIEW, 1, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY },
};

CourseViewEntry s_snow_slider_views[1] = {
    { 0x02, 0xff, (s16)0xeb4c, 0x19c8, (s16)0xeab6, { 0x00, 0x00 }, (s16)0xa000, 0x0000 },
};

CourseExitEntry s_snow_slider_exits[1] = {
    { (s16)0xe2e6, (s16)0xe9bc, (s16)0xe55c, 0x0000, 0x4000, { SUBLEVEL_SNOW_MT, 0x04, 0xff, 0x21 } },
};

CourseObjectSubList s_snow_slider_obj_sub_tables[8] = {
    { LVL_OBJ_PATH_NODE, 86, { 0, 0 }, (void*)&s_snow_slider_path_nodes },
    { LVL_OBJ_PATH, 1, { 0, 0 }, (void*)&s_snow_slider_paths },
    { LVL_OBJ_VIEW, 1, { 0, 0 }, (void*)&s_snow_slider_views },
    { LVL_OBJ_MINIMAP_TILE, 1, { 0, 0 }, (void*)&s_snow_slider_minimap_tiles },
    { LVL_OBJ_ENTRANCE, 4, { 0, 0 }, (void*)&s_snow_slider_entrances },
    { LVL_OBJ_DOOR, 1, { 0, 0 }, (void*)&s_snow_slider_doors },
    { LVL_OBJ_STAR_CAMERA, 1, { 0, 0 }, (void*)&s_snow_slider_star_camera },
    { LVL_OBJ_EXIT, 1, { 0, 0 }, (void*)&s_snow_slider_exits },
};

PathPoint s_snow_slider_path_nodes[86] = {
    { (s16)0xeda4, 0x1964, (s16)0xe890 },      { (s16)0xf338, 0x1842, (s16)0xe890 },
    { (s16)0xf894, 0x172b, (s16)0xe890 },      { (s16)0xfe7f, 0x1620, (s16)0xe890 },
    { 0x03d0, 0x1530, (s16)0xe890 },           { 0x09c4, 0x1423, (s16)0xe890 },
    { 0x0f18, 0x130f, (s16)0xe8f6 },           { 0x1450, 0x1200, (s16)0xe958 },
    { 0x1770, 0x1179, (s16)0xea20 },           { 0x1964, 0x1122, (s16)0xec78 },
    { 0x1900, 0x10d9, (s16)0xf060 },           { 0x18f8, 0x10d9, (s16)0xf06e },
    { 0x170c, 0x10c8, (s16)0xf3e4 },           { 0x14e6, 0x109e, (s16)0xf638 },
    { 0x125c, 0x1055, (s16)0xf8f8 },           { 0x0f41, 0x1015, (s16)0xfaf7 },
    { 0x0bf8, 0x0fd6, (s16)0xfc98 },           { 0x0898, 0x0f98, (s16)0xfe0c },
    { 0x04ee, 0x0e67, (s16)0xfeb2 },           { 0x01f4, 0x0e10, (s16)0xff38 },
    { (s16)0xfe31, 0x0d78, (s16)0xff02 },      { (s16)0xfb7e, 0x0cfc, (s16)0xfdcd },
    { (s16)0xfa4b, 0x0ca8, (s16)0xfb8d },      { (s16)0xfa80, 0x0c51, (s16)0xf892 },
    { (s16)0xfb50, 0x0bb4, (s16)0xf550 },      { (s16)0xfaec, 0x0b56, (s16)0xf1f0 },
    { (s16)0xf8f8, 0x0ae0, (s16)0xef34 },      { (s16)0xf693, 0x0a71, (s16)0xed7d },
    { (s16)0xf368, 0x09fe, (s16)0xecfc },      { (s16)0xf079, 0x098d, (s16)0xedb3 },
    { (s16)0xee02, 0x0925, (s16)0xef22 },      { (s16)0xec59, 0x08a8, (s16)0xf1ea },
    { (s16)0xebfc, 0x0837, (s16)0xf510 },      { (s16)0xec78, 0x07e0, (s16)0xf768 },
    { (s16)0xee16, 0x076c, (s16)0xf9a4 },      { (s16)0xf054, 0x0710, (s16)0xfb8f },
    { (s16)0xf3bf, 0x06a2, (s16)0xfc7c },      { (s16)0xf72d, 0x05ce, (s16)0xfc5b },
    { (s16)0xfaeb, 0x04e9, (s16)0xfc15 },      { (s16)0xfed4, 0x03fd, (s16)0xfbb4 },
    { 0x0211, 0x036a, (s16)0xfaf6 },           { 0x04fb, 0x02ff, (s16)0xf9ff },
    { 0x07aa, 0x028a, (s16)0xf7eb },           { 0x098b, 0x0238, (s16)0xf58d },
    { 0x0b01, 0x01bc, (s16)0xf288 },           { 0x0b73, 0x0156, (s16)0xef5a },
    { 0x0bb8, 0x0165, (s16)0xec0e },           { 0x0d48, 0x015c, (s16)0xea84 },
    { 0x125c, 0x0086, (s16)0xea20 },           { 0x189c, (s16)0xff6f, (s16)0xea84 },
    { 0x1964, (s16)0xfef8, (s16)0xecdc },      { 0x1964, (s16)0xfe3a, (s16)0xf081 },
    { 0x1964, (s16)0xfd76, (s16)0xf448 },      { 0x1964, (s16)0xfcaa, (s16)0xf8a4 },
    { 0x1964, (s16)0xfbad, (s16)0xfe0c },      { 0x1964, (s16)0xf962, 0x01f2 },
    { 0x1964, (s16)0xf751, 0x0578 },           { 0x1964, (s16)0xf6b7, 0x0a3d },
    { 0x1964, (s16)0xf617, 0x0f2b },           { 0x1964, (s16)0xf57e, 0x13ec },
    { 0x1900, (s16)0xf53b, 0x1644 },           { 0x17d4, (s16)0xf4d8, 0x17d4 },
    { 0x16a8, (s16)0xf48d, 0x189c },           { 0x1388, (s16)0xf406, 0x1964 },
    { 0x1004, (s16)0xf387, 0x1900 },           { 0x0b22, (s16)0xf306, 0x17df },
    { 0x05f9, (s16)0xf27d, 0x16ae },           { 0x00c8, (s16)0xf1f4, 0x157c },
    { (s16)0xfe0c, (s16)0xf19b, 0x1388 },      { (s16)0xfc7c, (s16)0xf133, 0x10cc },
    { (s16)0xfce0, (s16)0xf0bc, 0x0dac },      { (s16)0xfda8, (s16)0xf060, 0x0a8c },
    { (s16)0xfda8, (s16)0xf057, 0x076c },      { (s16)0xfb50, (s16)0xeff4, 0x044c },
    { (s16)0xf830, (s16)0xef9b, 0x02bc },      { (s16)0xf3e7, (s16)0xeeed, 0x01a9 },
    { (s16)0xeed0, (s16)0xee1f, 0x0064 },      { (s16)0xea20, (s16)0xeda4, 0x0064 },
    { (s16)0xe764, (s16)0xed29, (s16)0xfe70 }, { (s16)0xe764, (s16)0xec71, (s16)0xfad5 },
    { (s16)0xe764, (s16)0xebd6, (s16)0xf7cc }, { (s16)0xe764, (s16)0xead2, (s16)0xf254 },
    { (s16)0xe764, (s16)0xea79, (s16)0xef34 }, { (s16)0xe764, (s16)0xe9de, (s16)0xe9bc },
    { (s16)0xe764, (s16)0xe9bc, (s16)0xe638 }, { (s16)0xe50b, (s16)0xe9bc, (s16)0xe56a },
};

CourseSimpleObject s_snow_slider_area0_star4_simple_objects[1] = {
    { 0x463f, (s16)0xe412, (s16)0xea20, (s16)0xe66a },
};

CourseObject s_snow_slider_area0_star4_objects[1] = {
    { 0x00a0, (s16)0xeb4c, 0x1964, (s16)0xe890, 0x0000, (s16)0xc000, 0x0000, 0x0300 },
};

CourseRecord s_snow_slider_level_info = { (struct CLPSBlock*)&s_snow_slider_clps,
                                      (struct CourseObjectList*)&s_snow_slider_obj_table,
                                      ASSET_SNOW_SLIDER_ALL_BMD,
                                      ASSET_SNOW_SLIDER_KCL,
                                      ASSET_SNOW_SLIDER_ICG_BIN,
                                      ASSET_SNOW_SLIDER_ICL_BIN,
                                      (struct CourseArea*)&s_snow_slider_areas,
                                      0x01,
                                      0x00,
                                      0x0640,
                                      0x0000000f };

CourseObjectList s_snow_slider_area0_obj_table
        = { 0x000e, { 0x00, 0x00 }, (void*)&s_snow_slider_area0_obj_sub_tables };

CourseObject s_snow_slider_area0_star2_objects[1] = {
    { 0x00a0, (s16)0xeb4c, 0x1964, (s16)0xe890, 0x0000, (s16)0xc000, 0x0000, 0x0300 },
};

u16 s_snow_slider_minimap_tiles[1] = { 0x07c3 };

CourseObject s_snow_slider_area0_objects[5] = {
    { 0x004c, (s16)0xeb4c, 0x1964, (s16)0xe700, (s16)0xffff, 0x0000, 0x0000, 0x0741 },
    { 0x0031, (s16)0xed40, 0x00ed, 0x0d48, 0x0000, 0x0000, 0x0000, 0x00f2 },
    { 0x001f, (s16)0xeab6, (s16)0xee9e, (s16)0xe69c, 0x0000, 0x0000, 0x0000, 0xff02 },
    { 0x0031, (s16)0xe412, (s16)0xfab3, 0x1356, 0x0000, 0x6000, 0x0000, 0x00f2 },
    { 0x0135, (s16)0xed6d, 0x06e4, (s16)0xfda1, 0x0000, 0x0000, 0x0000, 0xffff },
};

CourseObject s_snow_slider_area0_star7_objects[1] = {
    { 0x00a0, (s16)0xeb4c, 0x1964, (s16)0xe890, 0x0000, (s16)0xc000, 0x0000, 0x0300 },
};

CourseSimpleObject s_snow_slider_area0_star7_simple_objects[1] = {
    { 0x463f, (s16)0xe412, (s16)0xea20, (s16)0xe66a },
};

CourseSimpleObject s_snow_slider_area0_star6_simple_objects[1] = {
    { 0x463f, (s16)0xe412, (s16)0xea20, (s16)0xe66a },
};

CourseArea s_snow_slider_areas[1]
        = { { (struct CourseObjectList*)&s_snow_slider_area0_obj_table, (void*)0, 0, { 0x00, 0x40, 0x1f } } };
