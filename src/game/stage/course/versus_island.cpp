#include "engine/collision/surface_params.h"
#include "engine/path/path_cursor.h"
#include "game/stage/course_layout.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "base_types.h"

enum {
    FILE_VS_ISLAND_ALL_BMD = 0x8c02,
    FILE_VS_ISLAND_KCL = 0x8c00,
    FILE_VS_ISLAND_ICG_BIN = 0x8c03,
    FILE_VS_ISLAND_ICL_BIN = 0x8c04,
};

extern const u16 s_vs_island_area0_tex_anim_rotations[2];
extern const fx32 s_vs_island_area0_tex_anim_scales[1];
extern const BtaMaterialRecord s_vs_island_area0_tex_anim_materials[1];
extern const fx32 s_vs_island_area0_tex_anim_translations[181];
extern s16 s_vs_island_minimap_scales[1];
extern u16 s_vs_island_minimap_tiles[1];
extern u32 s_vs_island_star_camera[1];
extern struct PathInfo s_vs_island_paths[1];
extern CourseObjectList s_vs_island_area0_obj_table;
extern CourseObjectList s_vs_island_obj_table;
extern char s_vs_island_area0_tex_anim_material_name[10];
extern CourseArea s_vs_island_areas[1];
extern BTAFile s_vs_island_area0_tex_anim;
extern PathPoint s_vs_island_path_nodes[4];
extern CourseRecord s_vs_island_level_info;
extern CourseObjectSubList s_vs_island_area0_obj_sub_tables[5];
extern CourseObjectSubList s_vs_island_obj_sub_tables[7];
extern CourseViewEntry s_vs_island_views[4];
extern CourseObject s_vs_island_entrances[4];
extern CourseObject s_vs_island_area0_objects[5];
extern CLPSBlock96 s_vs_island_clps;
extern CourseObject s_vs_island_area0_star2_objects[7];
extern CourseSimpleObject s_vs_island_area0_star1_simple_objects[15];
extern CourseSimpleObject s_vs_island_area0_star2_simple_objects[18];
extern CourseObject s_vs_island_area0_star1_objects[10];

u16 s_vs_island_minimap_tiles[1] = { 0x8c01 };

s16 s_vs_island_minimap_scales[1] = { 0x08fc };

u32 s_vs_island_star_camera[1] = { 0x00000014 };

const fx32 s_vs_island_area0_tex_anim_scales[1] = { 0x00001000 };

const u16 s_vs_island_area0_tex_anim_rotations[2] = {
    0x0000,
    0x0000,
};

struct PathInfo s_vs_island_paths[1] = { { 0x0000, 0x04, 0xff, 0xff, 0xff } };

CourseObjectList s_vs_island_area0_obj_table = { 0x0005, { 0x00, 0x00 }, &s_vs_island_area0_obj_sub_tables[0] };

CourseObjectList s_vs_island_obj_table = { 0x0007, { 0x00, 0x00 }, &s_vs_island_obj_sub_tables[0] };

char s_vs_island_area0_tex_anim_material_name[] = "water_mat";

CourseArea s_vs_island_areas[1] = { { (struct CourseObjectList*)&s_vs_island_area0_obj_table,
                                &s_vs_island_area0_tex_anim,
                                0x00,
                                { 0x00, 0x40, 0x1f } } };

PathPoint s_vs_island_path_nodes[4] = {
    { 0x0556, 0x012c, (s16)0xf558 },
    { (s16)0xfae2, 0x0640, (s16)0xf37f },
    { (s16)0xf612, 0x012c, 0x01be },
    { 0x08d2, 0x012c, 0x03b4 },
};

BTAFile s_vs_island_area0_tex_anim = { 0x00b5,
                                       0,
                                       (fx32*)&s_vs_island_area0_tex_anim_scales[0],
                                       (u16*)&s_vs_island_area0_tex_anim_rotations[0],
                                       (fx32*)&s_vs_island_area0_tex_anim_translations[0],
                                       0x0001,
                                       0,
                                       (BtaMaterialRecord*)&s_vs_island_area0_tex_anim_materials[0] };

const BtaMaterialRecord s_vs_island_area0_tex_anim_materials[1]
        = { { 0xffff,
              0x0000,
              (char*)&s_vs_island_area0_tex_anim_material_name[0],
              { 0x0001, 0x0000 },
              { 0x0001, 0x0000 },
              { 0x0001, 0x0000 },
              { 0x00b5, 0x0000 },
              { 0x00b5, 0x0000 } } };

CourseRecord s_vs_island_level_info = { (struct CLPSBlock*)&s_vs_island_clps,
                                    (struct CourseObjectList*)&s_vs_island_obj_table,
                                    FILE_VS_ISLAND_ALL_BMD,
                                    FILE_VS_ISLAND_KCL,
                                    FILE_VS_ISLAND_ICG_BIN,
                                    FILE_VS_ISLAND_ICL_BIN,
                                    (struct CourseArea*)&s_vs_island_areas[0],
                                    0x01,
                                    0x00,
                                    0x0640,
                                    0x0000001f };

CourseObjectSubList s_vs_island_area0_obj_sub_tables[5] = {
    { LVL_OBJ_STANDARD, 5, { 0, 0 }, &s_vs_island_area0_objects[0] },
    { LVL_OBJ_STAR(1) | LVL_OBJ_STANDARD, 10, { 0, 0 }, &s_vs_island_area0_star1_objects[0] },
    { LVL_OBJ_STAR(1) | LVL_OBJ_SIMPLE, 15, { 0, 0 }, &s_vs_island_area0_star1_simple_objects[0] },
    { LVL_OBJ_STAR(2) | LVL_OBJ_STANDARD, 7, { 0, 0 }, &s_vs_island_area0_star2_objects[0] },
    { LVL_OBJ_STAR(2) | LVL_OBJ_SIMPLE, 18, { 0, 0 }, &s_vs_island_area0_star2_simple_objects[0] },
};

CourseObjectSubList s_vs_island_obj_sub_tables[7] = {
    { LVL_OBJ_PATH_NODE, 4, { 0, 0 }, &s_vs_island_path_nodes[0] },
    { LVL_OBJ_PATH, 1, { 0, 0 }, &s_vs_island_paths[0] },
    { LVL_OBJ_VIEW, 4, { 0, 0 }, &s_vs_island_views[0] },
    { LVL_OBJ_MINIMAP_TILE, 1, { 0, 0 }, &s_vs_island_minimap_tiles[0] },
    { LVL_OBJ_ENTRANCE, 4, { 0, 0 }, &s_vs_island_entrances[0] },
    { LVL_OBJ_MINIMAP_SCALE, 1, { 0, 0 }, &s_vs_island_minimap_scales[0] },
    { LVL_OBJ_STAR_CAMERA, 1, { 0, 0 }, &s_vs_island_star_camera[0] },
};

CourseViewEntry s_vs_island_views[4] = {
    { 0x02, 0xff, 0x0ed8, 0x0190, 0x0514, { 0x00, 0x00 }, (s16)0xa000, 0x0000 },
    { 0x02, 0xff, 0x0fa0, 0x0190, 0x0190, { 0x00, 0x00 }, (s16)0xc000, 0x0000 },
    { 0x02, 0xff, 0x0fa0, 0x0190, (s16)0xff9c, { 0x00, 0x00 }, (s16)0xc000, 0x0000 },
    { 0x02, 0xff, 0x0e74, 0x0190, (s16)0xfce0, { 0x00, 0x00 }, (s16)0xd8e4, 0x0000 },
};

CourseObject s_vs_island_entrances[4] = {
    { 0x0000, 0x0c80, 0x0064, 0x0320, 0x0000, (s16)0xa38f, 0x0000, 0x0000 },
    { 0x0000, 0x0ce4, 0x0064, 0x01a4, 0x0000, (s16)0xc000, 0x0000, 0x0008 },
    { 0x0000, 0x0ce4, 0x0052, (s16)0xffce, 0x0000, (s16)0xc000, 0x0000, 0x0010 },
    { 0x0000, 0x0c80, 0x0046, (s16)0xfe0c, 0x0000, (s16)0xd556, 0x0000, 0x0018 },
};

CourseObject s_vs_island_area0_objects[5] = {
    { 0x00f3, (s16)0xfcc5, 0x045a, (s16)0xf787, 0x0000, 0x0000, 0x0000, 0x0154 },
    { 0x00f3, (s16)0xf664, 0x019a, (s16)0xf4f2, 0x0000, 0x0000, 0x0000, 0x0149 },
    { 0x00f3, 0x00f0, 0x0064, 0x0d5c, 0x0000, 0x0000, 0x0000, 0x0145 },
    { 0x00f3, 0x0deb, 0x0064, 0x0269, 0x0000, 0x0000, 0x0000, 0x0161 },
    { 0x00f3, 0x0d98, 0x0064, (s16)0xfee8, 0x0000, 0x0000, 0x0000, 0x0154 },
};

CLPSBlock96 s_vs_island_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0009,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 6, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 3, CLPS_NO_VIEW, 6, CLPS_WATER), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 8, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 8, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 4, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 2, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 2, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY },
};

CourseObject s_vs_island_area0_star2_objects[7] = {
    { 0x00fe, (s16)0xff9c, 0x034d, (s16)0xf894, 0x0000, 0x2000, 0x0000, 0x1204 },
    { 0x00fe, (s16)0xfc7c, 0x0246, (s16)0xfaec, 0x0000, (s16)0xa000, 0x0000, 0x1104 },
    { 0x00fe, 0x0155, 0x0164, (s16)0xfbae, 0x0000, (s16)0xc000, 0x0000, 0x1004 },
    { 0x00fe, (s16)0xf5ca, 0x009e, 0x08a0, 0x0000, 0x58e3, 0x0000, 0x0004 },
    { 0x00fe, 0x0129, 0x0064, 0x0e16, 0x0000, 0x4000, 0x0000, 0x0104 },
    { 0x00fe, 0x0e74, 0x005e, 0x012c, 0x0000, (s16)0xc0b7, 0x0000, 0x0204 },
    { 0x0020, 0x050f, 0x0226, (s16)0xf25b, 0x0000, 0x0000, 0x0000, 0xffff },
};

CourseSimpleObject s_vs_island_area0_star1_simple_objects[15] = {
    { 0x1e3e, (s16)0xfcae, 0x0064, (s16)0xf704 }, { 0xc23d, 0x0dd5, 0x015e, 0x00c9 },
    { 0x1e3e, (s16)0xf574, 0x0190, 0x0834 },      { 0x1e3e, (s16)0xf664, 0x0546, (s16)0xf4f2 },
    { 0x1e3e, (s16)0xfd8e, 0x04b0, (s16)0xf860 }, { 0xe225, 0x0e2d, 0x0073, 0x0019 },
    { 0xe225, 0x08f6, 0x00d2, (s16)0xf2e3 },      { 0xe225, (s16)0xfb50, 0x0064, (s16)0xf5d8 },
    { 0xe225, (s16)0xfc18, 0x0064, (s16)0xf574 }, { 0xe225, (s16)0xfce0, 0x0064, (s16)0xf510 },
    { 0xe225, 0x0e34, 0x0073, 0x0180 },           { 0xe225, 0x0d65, 0x0073, 0x0170 },
    { 0xe225, 0x0d6b, 0x0073, 0x002a },           { 0xe225, 0x0e96, 0x0073, 0x00db },
    { 0xe225, 0x0d0e, 0x0073, 0x00d5 },
};

CourseSimpleObject s_vs_island_area0_star2_simple_objects[18] = {
    { 0x623d, 0x02c1, 0x015e, 0x0cf1 },           { 0x643d, (s16)0xf574, 0x01c1, 0x0834 },
    { 0x663d, (s16)0xf510, 0x028a, (s16)0xf574 }, { 0x603d, 0x0000, 0x0253, (s16)0xfd44 },
    { 0x683d, (s16)0xfda8, 0x0554, (s16)0xf894 }, { 0x223f, 0x02c1, 0x015e, 0x0cf1 },
    { 0x243f, (s16)0xf574, 0x01c1, 0x0834 },      { 0x263f, (s16)0xf510, 0x028a, (s16)0xf574 },
    { 0x203f, 0x0000, 0x0253, (s16)0xfd44 },      { 0x283f, (s16)0xfda8, 0x0554, (s16)0xf894 },
    { 0xe225, (s16)0xfd51, 0x0064, (s16)0xf784 }, { 0xe225, (s16)0xfcee, 0x0064, (s16)0xf7ab },
    { 0xe225, (s16)0xfc83, 0x0064, (s16)0xf7da }, { 0xe225, 0x08f0, 0x00e1, (s16)0xf2f1 },
    { 0xe225, (s16)0xf6dc, 0x01b5, (s16)0xf34a }, { 0xe225, 0x0170, 0x008f, 0x0cb4 },
    { 0xe225, (s16)0xf4dd, 0x0120, 0x079c },      { 0xe225, 0x0e6a, 0x0068, (s16)0xfee6 },
};

CourseObject s_vs_island_area0_star1_objects[10] = {
    { 0x000f, (s16)0xff9c, 0x034d, (s16)0xf830, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x000f, (s16)0xf4ac, 0x019a, (s16)0xf5d8, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x004c, 0x0ce4, 0x0064, 0x01f4, (s16)0xffff, (s16)0xeaab, 0x0000, 0x074a },
    { 0x003b, 0x00a9, 0x0168, (s16)0xfb7f, 0x0000, 0x2000, 0x0000, 0xffff },
    { 0x0094, (s16)0xf894, 0x0258, (s16)0xf18c, 0x0000, 0x0000, 0x0000, 0x0000 },
    { 0x0094, 0x0190, 0x0258, 0x0834, 0x0000, 0x0000, 0x0000, 0x0000 },
    { 0x00fc, 0x044c, 0x012c, 0x04b0, 0x0000, 0x0000, 0x0000, 0xf200 },
    { 0x000f, (s16)0xfcaf, 0x0246, (s16)0xfaa6, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x001f, 0x0514, 0x0226, (s16)0xf254, 0x0000, 0x0000, 0x0000, 0xff03 },
    { 0x0031, 0x0d98, 0x044c, (s16)0xfee8, 0x0000, 0x0000, 0x0000, 0x00f3 },
};

const fx32 s_vs_island_area0_tex_anim_translations[181] = {
    0x00000000, 0x00000002, 0x00000006, 0x0000000d, 0x00000018, 0x00000025, 0x00000034, 0x00000046,
    0x0000005b, 0x00000073, 0x0000008c, 0x000000a9, 0x000000c7, 0x000000e8, 0x0000010b, 0x0000012f,
    0x00000156, 0x0000017f, 0x000001aa, 0x000001d7, 0x00000205, 0x00000235, 0x00000267, 0x0000029a,
    0x000002ce, 0x00000305, 0x0000033c, 0x00000375, 0x000003af, 0x000003ea, 0x00000426, 0x00000463,
    0x000004a1, 0x000004e0, 0x00000520, 0x00000561, 0x000005a2, 0x000005e4, 0x00000626, 0x00000669,
    0x000006ac, 0x000006f0, 0x00000734, 0x00000778, 0x000007bc, 0x00000800, 0x00000844, 0x00000888,
    0x000008cc, 0x00000910, 0x00000954, 0x00000997, 0x000009da, 0x00000a1c, 0x00000a5e, 0x00000a9f,
    0x00000ae0, 0x00000b20, 0x00000b5f, 0x00000b9d, 0x00000bda, 0x00000c16, 0x00000c51, 0x00000c8b,
    0x00000cc4, 0x00000cfb, 0x00000d32, 0x00000d66, 0x00000d99, 0x00000dcb, 0x00000dfb, 0x00000e29,
    0x00000e56, 0x00000e81, 0x00000eaa, 0x00000ed1, 0x00000ef5, 0x00000f18, 0x00000f39, 0x00000f57,
    0x00000f74, 0x00000f8d, 0x00000fa5, 0x00000fba, 0x00000fcc, 0x00000fdb, 0x00000fe8, 0x00000ff3,
    0x00000ffa, 0x00000ffe, 0x00001000, 0x00000ffe, 0x00000ffa, 0x00000ff3, 0x00000fe8, 0x00000fdb,
    0x00000fcc, 0x00000fba, 0x00000fa5, 0x00000f8d, 0x00000f74, 0x00000f57, 0x00000f39, 0x00000f18,
    0x00000ef5, 0x00000ed1, 0x00000eaa, 0x00000e81, 0x00000e56, 0x00000e29, 0x00000dfb, 0x00000dcb,
    0x00000d99, 0x00000d66, 0x00000d32, 0x00000cfb, 0x00000cc4, 0x00000c8b, 0x00000c51, 0x00000c16,
    0x00000bda, 0x00000b9d, 0x00000b5f, 0x00000b20, 0x00000ae0, 0x00000a9f, 0x00000a5e, 0x00000a1c,
    0x000009da, 0x00000997, 0x00000954, 0x00000910, 0x000008cc, 0x00000888, 0x00000844, 0x00000800,
    0x000007bc, 0x00000778, 0x00000734, 0x000006f0, 0x000006ac, 0x00000669, 0x00000626, 0x000005e4,
    0x000005a2, 0x00000561, 0x00000520, 0x000004e0, 0x000004a1, 0x00000463, 0x00000426, 0x000003ea,
    0x000003af, 0x00000375, 0x0000033c, 0x00000305, 0x000002ce, 0x0000029a, 0x00000267, 0x00000235,
    0x00000205, 0x000001d7, 0x000001aa, 0x0000017f, 0x00000156, 0x0000012f, 0x0000010b, 0x000000e8,
    0x000000c7, 0x000000a9, 0x0000008c, 0x00000073, 0x0000005b, 0x00000046, 0x00000034, 0x00000025,
    0x00000018, 0x0000000d, 0x00000006, 0x00000002, 0x00000000,
};
