#include "engine/collision/surface_params.h"
#include "engine/path/path_cursor.h"
#include "game/stage/course_layout.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "base_types.h"

enum {
    ASSET_TIBI_DEKA_T_ALL_BMD = 0x07ea,
    ASSET_TIBI_DEKA_T_KCL = 0x07e8,
    ASSET_TIBI_DEKA_T_ICG_BIN = 0x07eb,
    ASSET_TIBI_DEKA_T_ICL_BIN = 0x07ec,
};

extern const u16 s_obj_tt_water_tex_anim_rotations[2];
extern const u16 s_tibi_deka_t_area0_tex_anim_rotations[2];
extern const fx32 s_obj_tt_water_tex_anim_scales[1];
extern const fx32 s_tibi_deka_t_area0_tex_anim_scales[1];
extern const BtaMaterialRecord s_obj_tt_water_tex_anim_materials[1];
extern const BtaMaterialRecord s_tibi_deka_t_area0_tex_anim_materials[1];
extern const fx32 s_tibi_deka_t_area0_tex_anim_translations[91];
extern const fx32 s_obj_tt_water_tex_anim_translations[91];
extern u16 s_tibi_deka_t_minimap_tiles[1];
extern u16 s_tibi_deka_t_minimap_scales[1];
extern u32 s_tibi_deka_t_star_camera[1];
extern CourseObjectList s_tibi_deka_t_obj_table;
extern WarpSource s_tibi_deka_t_teleport_sources[1];
extern CourseObjectList s_tibi_deka_t_area0_obj_table;
extern WarpTarget s_tibi_deka_t_teleport_dests[1];
extern CourseSimpleObject s_tibi_deka_t_area0_star4_simple_objects[1];
extern char s_obj_tt_water_tex_anim_material_name[12];
extern CourseArea s_tibi_deka_t_areas;
extern CourseObject s_tibi_deka_t_area0_star2_objects[1];
extern CourseObject s_tibi_deka_t_area0_star4_objects[1];
extern CourseObject s_tibi_deka_t_area0_star3_objects[1];
extern CourseObject s_tibi_deka_t_area0_star5_objects[1];
extern CourseObject s_tibi_deka_t_area0_star6_objects[1];
extern CourseObject s_tibi_deka_t_area0_star7_objects[1];
extern CourseObject s_tibi_deka_t_area0_star1_objects[1];
extern struct PathInfo s_tibi_deka_t_paths[3];
extern BTAFile s_tibi_deka_t_area0_tex_anim;
extern BTAFile s_obj_tt_water_tex_anim;
extern CourseRecord s_tibi_deka_t_level_info;
extern CLPSBlock s_obj_tt_futa_clps;
extern CLPSBlock s_obj_tt_water_clps;
extern CourseExitEntry s_tibi_deka_t_exits[3];
extern CourseObjectSubList s_tibi_deka_t_area0_obj_sub_tables[10];
extern CourseObjectSubList s_tibi_deka_t_obj_sub_tables[10];
extern CourseViewEntry s_tibi_deka_t_views[7];
extern PathPoint s_tibi_deka_t_path_nodes[17];
extern CourseObject s_tibi_deka_t_entrances[7];
extern CLPSBlock160 s_tibi_deka_t_clps;
extern CourseSimpleObject s_tibi_deka_t_area0_simple_objects[23];
extern CourseObject s_tibi_deka_t_area0_objects[58];

const fx32 s_obj_tt_water_tex_anim_scales[1] = { 0x00001000 };

const u16 s_obj_tt_water_tex_anim_rotations[2] = { 0x0000, 0x0000 };

const u16 s_tibi_deka_t_area0_tex_anim_rotations[2] = { 0x0000, 0x0000 };

const fx32 s_tibi_deka_t_area0_tex_anim_scales[1] = { 0x00001000 };

const BtaMaterialRecord s_obj_tt_water_tex_anim_materials[1]
        = { { 0xffff,
              0x0000,
              (char*)&s_obj_tt_water_tex_anim_material_name,
              { 0x0001, 0x0000 },
              { 0x0001, 0x0000 },
              { 0x0001, 0x0000 },
              { 0x005b, 0x0000 },
              { 0x005b, 0x0000 } } };

const BtaMaterialRecord s_tibi_deka_t_area0_tex_anim_materials[1]
        = { { 0xffff,
              0x0000,
              (char*)&s_obj_tt_water_tex_anim_material_name,
              { 0x0001, 0x0000 },
              { 0x0001, 0x0000 },
              { 0x0001, 0x0000 },
              { 0x005b, 0x0000 },
              { 0x005b, 0x0000 } } };

const fx32 s_tibi_deka_t_area0_tex_anim_translations[91]
        = { 0x00000000, 0x0000002e, 0x0000005b, 0x00000089, 0x000000b6, 0x000000e4, 0x00000111, 0x0000013f,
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
            0x00000fa5, 0x00000fd2, 0x00001000 };

const fx32 s_obj_tt_water_tex_anim_translations[91]
        = { 0x00000000, 0x0000002e, 0x0000005b, 0x00000089, 0x000000b6, 0x000000e4, 0x00000111, 0x0000013f,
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
            0x00000fa5, 0x00000fd2, 0x00001000 };

u16 s_tibi_deka_t_minimap_scales[1] = {
    0x0960,
};

u16 s_tibi_deka_t_minimap_tiles[1] = {
    0x07e9,
};

u32 s_tibi_deka_t_star_camera[1] = { 0x03033334 };

WarpTarget s_tibi_deka_t_teleport_dests[1] = {
    { 0xf9c0, (s16)0xfda8, (s16)0xf830, 0x0000 },
};

CourseObjectList s_tibi_deka_t_obj_table = { 0x000a, { 0x00, 0x00 }, &s_tibi_deka_t_obj_sub_tables };

CourseSimpleObject s_tibi_deka_t_area0_star4_simple_objects[1] = {
    { 0x483f, 0x0000, (s16)0xfd44, (s16)0xeed0 },
};

WarpSource s_tibi_deka_t_teleport_sources[1] = {
    { 0x012c, (s16)0xfd12, (s16)0xeffc, 0x0000 },
};

CourseObjectList s_tibi_deka_t_area0_obj_table = { 0x000a, { 0x00, 0x00 }, &s_tibi_deka_t_area0_obj_sub_tables };

char s_obj_tt_water_tex_anim_material_name[12] = "water_mat";

CourseArea s_tibi_deka_t_areas = { (struct CourseObjectList*)&s_tibi_deka_t_area0_obj_table,
                             &s_tibi_deka_t_area0_tex_anim,
                             0x00,
                             { 0x00, 0xb0, 0x04 } };

CourseObject s_tibi_deka_t_area0_star2_objects[1] = {
    { 0x00fc, 0x012c, (s16)0xfe70, 0x076c, 0x0000, 0x0000, 0x0000, 0xf002 },
};

CourseObject s_tibi_deka_t_area0_star7_objects[1] = {
    { 0x00fc, 0x012c, (s16)0xfe70, 0x076c, 0x0000, 0x0000, 0x0000, 0xf002 },
};

CourseObject s_tibi_deka_t_area0_star4_objects[1] = {
    { 0x00fc, (s16)0xfc73, 0x0384, (s16)0xff7d, 0x0000, 0x0000, 0x0000, 0x4101 },
};

CourseObject s_tibi_deka_t_area0_star5_objects[1] = {
    { 0x00fc, 0x012c, (s16)0xfe70, 0x076c, 0x0000, 0x0000, 0x0000, 0xf002 },
};

CourseObject s_tibi_deka_t_area0_star3_objects[1] = {
    { 0x00fc, 0x012c, (s16)0xfe70, 0x076c, 0x0000, 0x0000, 0x0000, 0xf002 },
};

CourseObject s_tibi_deka_t_area0_star6_objects[1] = {
    { 0x00fc, 0x012c, (s16)0xfe70, 0x076c, 0x0000, 0x0000, 0x0000, 0xf002 },
};

CourseObject s_tibi_deka_t_area0_star1_objects[1] = {
    { 0x00fc, 0x012c, (s16)0xfe70, 0x076c, 0x0000, 0x0000, 0x0000, 0xf002 },
};

struct PathInfo s_tibi_deka_t_paths[3] = {
    { 0x0000, 0x09, 0xff, 0xff, 0x7f },
    { 0x0009, 0x04, 0xff, 0xff, 0xff },
    { 0x000d, 0x04, 0xff, 0xff, 0xff },
};

BTAFile s_tibi_deka_t_area0_tex_anim = { 0x005b,
                                         0,
                                         (fx32*)&s_tibi_deka_t_area0_tex_anim_scales,
                                         (u16*)&s_tibi_deka_t_area0_tex_anim_rotations,
                                         (fx32*)&s_tibi_deka_t_area0_tex_anim_translations,
                                         0x0001,
                                         0,
                                         (BtaMaterialRecord*)&s_tibi_deka_t_area0_tex_anim_materials };

BTAFile s_obj_tt_water_tex_anim = { 0x005b,
                                    0,
                                    (fx32*)&s_obj_tt_water_tex_anim_scales,
                                    (u16*)&s_obj_tt_water_tex_anim_rotations,
                                    (fx32*)&s_obj_tt_water_tex_anim_translations,
                                    0x0001,
                                    0,
                                    (BtaMaterialRecord*)&s_obj_tt_water_tex_anim_materials };

CourseRecord s_tibi_deka_t_level_info = { (struct CLPSBlock*)&s_tibi_deka_t_clps,
                                      (struct CourseObjectList*)&s_tibi_deka_t_obj_table,
                                      ASSET_TIBI_DEKA_T_ALL_BMD,
                                      ASSET_TIBI_DEKA_T_KCL,
                                      ASSET_TIBI_DEKA_T_ICG_BIN,
                                      ASSET_TIBI_DEKA_T_ICL_BIN,
                                      (struct CourseArea*)&s_tibi_deka_t_areas,
                                      0x01,
                                      0x00,
                                      0x03e8,
                                      0x0000001f };

CLPSBlock s_obj_tt_futa_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
};

CLPSBlock s_obj_tt_water_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_WATER), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
};

CourseExitEntry s_tibi_deka_t_exits[3] = {
    { (s16)0xf934,
      (s16)0xfdda,
      (s16)0xf93e,
      (s16)0xc000,
      0x0000,
      { SUBLEVEL_TIBI_DEKA_D, 0x05, 0xff, 0x00 } },
    { (s16)0xfc20, 0x00be, (s16)0xfba5, (s16)0xc000, 0x0000, { SUBLEVEL_TIBI_DEKA_D, 0x06, 0xff, 0x00 } },
    { 0x076c, (s16)0xfe70, (s16)0xf98e, (s16)0xc000, 0x0000, { SUBLEVEL_TIBI_DEKA_D, 0x07, 0xff, 0x00 } },
};

CourseObjectSubList s_tibi_deka_t_obj_sub_tables[10] = {
    { LVL_OBJ_PATH_NODE, 17, { 0, 0 }, &s_tibi_deka_t_path_nodes },
    { LVL_OBJ_PATH, 3, { 0, 0 }, &s_tibi_deka_t_paths },
    { LVL_OBJ_VIEW, 7, { 0, 0 }, &s_tibi_deka_t_views },
    { LVL_OBJ_MINIMAP_TILE, 1, { 0, 0 }, &s_tibi_deka_t_minimap_tiles },
    { LVL_OBJ_ENTRANCE, 7, { 0, 0 }, &s_tibi_deka_t_entrances },
    { LVL_OBJ_TELEPORT_SOURCE, 1, { 0, 0 }, &s_tibi_deka_t_teleport_sources },
    { LVL_OBJ_TELEPORT_DEST, 1, { 0, 0 }, &s_tibi_deka_t_teleport_dests },
    { LVL_OBJ_MINIMAP_SCALE, 1, { 0, 0 }, &s_tibi_deka_t_minimap_scales },
    { LVL_OBJ_STAR_CAMERA, 1, { 0, 0 }, &s_tibi_deka_t_star_camera },
    { LVL_OBJ_EXIT, 3, { 0, 0 }, &s_tibi_deka_t_exits },
};

CourseObjectSubList s_tibi_deka_t_area0_obj_sub_tables[10] = {
    { LVL_OBJ_STANDARD, 58, { 0, 0 }, &s_tibi_deka_t_area0_objects },
    { LVL_OBJ_SIMPLE, 23, { 0, 0 }, &s_tibi_deka_t_area0_simple_objects },
    { LVL_OBJ_STAR(1) | LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_tibi_deka_t_area0_star1_objects },
    { LVL_OBJ_STAR(2) | LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_tibi_deka_t_area0_star2_objects },
    { LVL_OBJ_STAR(3) | LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_tibi_deka_t_area0_star3_objects },
    { LVL_OBJ_STAR(4) | LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_tibi_deka_t_area0_star4_objects },
    { LVL_OBJ_STAR(4) | LVL_OBJ_SIMPLE, 1, { 0, 0 }, &s_tibi_deka_t_area0_star4_simple_objects },
    { LVL_OBJ_STAR(5) | LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_tibi_deka_t_area0_star5_objects },
    { LVL_OBJ_STAR(6) | LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_tibi_deka_t_area0_star6_objects },
    { LVL_OBJ_STAR(7) | LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_tibi_deka_t_area0_star7_objects },
};

CourseViewEntry s_tibi_deka_t_views[7] = {
    { 0x00, 0xff, 0x0000, 0x0514, (s16)0xffce, { 0x00, 0x00 }, 0x0000, 0x0000 },
    { 0x02, 0xff, (s16)0xf510, (s16)0xfdd9, 0x0898, { 0x00, 0x00 }, 0x4000, 0x0000 },
    { 0x07, 0xff, 0x0000, (s16)0xfbe6, (s16)0xffce, { 0x00, 0x00 }, 0x0000, 0x0000 },
    { 0x02, 0xff, (s16)0xf768, (s16)0xfe70, (s16)0xf8f8, { 0x00, 0x00 }, 0x2aaa, 0x0000 },
    { 0x02, 0xff, 0x09c4, (s16)0xff6a, (s16)0xf8f8, { 0x00, 0x00 }, (s16)0xd1c8, 0x0000 },
    { 0x02, 0xff, (s16)0xfa24, 0x012c, (s16)0xfa88, { 0x00, 0x00 }, 0x238e, 0x0000 },
    { 0x02, 0xff, (s16)0xfc18, (s16)0xfed4, (s16)0xf63c, { 0x00, 0x00 }, (s16)0xeaab, 0x0000 },
};

PathPoint s_tibi_deka_t_path_nodes[17] = {
    { (s16)0xfab5, 0x0050, (s16)0xfd87 },
    { (s16)0xfa79, 0x001c, (s16)0xfd52 },
    { (s16)0xf9c0, 0x0034, (s16)0xfa88 },
    { (s16)0xfa88, 0x0003, (s16)0xfa24 },
    { (s16)0xfbd9, (s16)0xff9a, (s16)0xfa6a },
    { (s16)0xfe12, (s16)0xfe94, (s16)0xfa6a },
    { 0x00d1, (s16)0xfe20, (s16)0xfa6a },
    { 0x032d, (s16)0xfda8, (s16)0xfa6a },
    { 0x03b3, (s16)0xfd99, (s16)0xfa6a },
    { 0x0000, 0x0384, 0x0384 },
    { (s16)0xfc68, 0x0384, (s16)0xff6a },
    { 0x0000, (s16)0xfe5c, (s16)0xee6c },
    { 0x0514, 0x04b0, (s16)0xfe0c },
    { (s16)0xfc18, 0x00c8, 0x02bc },
    { (s16)0xfc18, 0x00c8, 0x05dc },
    { 0x0000, 0x00c8, 0x0640 },
    { 0x0190, 0x00c8, 0x02bc },
};

CourseObject s_tibi_deka_t_entrances[7] = {
    { 0x0000, (s16)0xf7cc, 0x033e, 0x076c, 0x0000, 0x5c71, 0x0000, 0x0508 },
    { 0x0000, (s16)0xf8f8, 0x033e, 0x076c, 0x0000, 0x5c71, 0x0000, 0x0508 },
    { 0x0000, (s16)0xf7cc, 0x033e, 0x0898, 0x0000, 0x5c71, 0x0000, 0x0508 },
    { 0x0000, (s16)0xf8f8, 0x033e, 0x0898, 0x0000, 0x5c71, 0x0000, 0x0508 },
    { 0x0000, (s16)0xf934, (s16)0xfda8, (s16)0xf90c, 0x0000, 0x0000, 0x0000, 0x0698 },
    { 0x0000, (s16)0xfc20, 0x00a0, (s16)0xfb73, 0x0000, (s16)0xe38f, 0x0000, 0x06a8 },
    { 0x0000, 0x076c, (s16)0xfe0c, (s16)0xf95c, 0x0000, 0x238e, 0x0000, 0x06a0 },
};

CLPSBlock160 s_tibi_deka_t_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0010,
    { { CLPS_W0(4, 0, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 3, CLPS_NO_VIEW, 0, CLPS_WATER), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 8, 0, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(14, 4, 4, 0, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(14, 0, 4, 0, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, 0, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 4, 0, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(14, 0, 2, 0, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(14, 4, 2, 0, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 2, 0, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 2, 0, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 0, 10, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 0, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 0, 0, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY },
};

CourseSimpleObject s_tibi_deka_t_area0_simple_objects[23] = {
    { 0xe225, (s16)0xfe88, (s16)0xfe1b, 0x017c },
    { 0xe225, (s16)0xffc0, (s16)0xfe1d, 0x017c },
    { 0xe225, (s16)0xfa79, (s16)0xff6a, (s16)0xffb4 },
    { 0xe225, (s16)0xfc18, (s16)0xff6a, 0x0384 },
    { 0xe225, (s16)0xff78, (s16)0xfe20, (s16)0xfa4e },
    { 0xe225, 0x003c, (s16)0xfe20, (s16)0xfa4e },
    { 0xe225, 0x067c, (s16)0xfe13, (s16)0xfc18 },
    { 0xe225, 0x067c, (s16)0xfe00, (s16)0xfcae },
    { 0xe225, 0x067c, (s16)0xfded, (s16)0xfd44 },
    { 0xe225, 0x067c, (s16)0xfdda, (s16)0xfdda },
    { 0xe225, 0x067c, (s16)0xfdc8, (s16)0xfe70 },
    { 0xe225, 0x012c, (s16)0xfd12, (s16)0xf02e },
    { 0xfe29, 0x058c, (s16)0xff6a, 0x0294 },
    { 0x5e37, (s16)0xf92a, (s16)0xfcae, 0x073a },
    { 0x0a36, 0x00c8, (s16)0xfbfa, 0x0834 },
    { 0xe225, 0x00de, (s16)0xff74, 0x031d },
    { 0xe225, (s16)0xfef2, 0x0285, 0x0082 },
    { 0xe225, (s16)0xff88, 0x0285, 0x0082 },
    { 0xe225, 0x001e, 0x0285, 0x0082 },
    { 0xe225, 0x00b4, 0x0285, 0x0082 },
    { 0xe225, 0x014a, 0x0285, 0x0082 },
    { 0xfe29, (s16)0xf84e, (s16)0xfcaa, 0x0118 },
    { 0xe225, (s16)0xf84e, (s16)0xff06, 0x0118 },
};

CourseObject s_tibi_deka_t_area0_objects[58] = {
    { 0x001f, 0x06e0, (s16)0xfea2, (s16)0xff07, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00ba, (s16)0xf934, (s16)0xfda8, (s16)0xf90c, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00ba, (s16)0xfc20, 0x007d, (s16)0xfb73, 0x0000, 0x1000, 0x0000, 0xffff },
    { 0x00ba, 0x076c, (s16)0xfe3e, (s16)0xf95c, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0014, 0x0712, (s16)0xfd12, 0x0514, 0x0001, 0x0000, 0x0000, 0x0b22 },
    { 0x000d, (s16)0xfab5, 0x0050, (s16)0xfd87, 0x0000, (s16)0xc000, 0x0000, 0x0020 },
    { 0x0016, (s16)0xfda8, (s16)0xff6a, 0x044c, 0x0000, 0x0000, 0x0000, 0x0000 },
    { 0x002b, (s16)0xfa9c, (s16)0xfd12, (s16)0xf95c, 0x0000, (s16)0xc000, 0x0000, 0xff02 },
    { 0x0076, 0x0000, 0x0483, (s16)0xfe40, 0x0000, 0x4000, 0x0000, 0xffff },
    { 0x0077, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0019, (s16)0xfbb4, (s16)0xfc4a, (s16)0xf95c, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xfbb4, (s16)0xfc4a, (s16)0xf894, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xfc7c, (s16)0xfc4a, (s16)0xf894, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xfc7c, (s16)0xfc4a, (s16)0xf95c, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xfd44, (s16)0xfc4a, (s16)0xf894, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xfd44, (s16)0xfc4a, (s16)0xf95c, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xfe0c, (s16)0xfc4a, (s16)0xf95c, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xfe0c, (s16)0xfc4a, (s16)0xf894, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xfed4, (s16)0xfc4a, (s16)0xf894, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xfe0c, (s16)0xfc4a, (s16)0xf7cc, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xfed4, (s16)0xfc4a, (s16)0xf7cc, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xff9c, (s16)0xfc4a, (s16)0xf7cc, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xff9c, (s16)0xfc4a, (s16)0xf704, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xff9c, (s16)0xfc4a, (s16)0xf63c, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xff9c, (s16)0xfc4a, (s16)0xf574, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xff9c, (s16)0xfc4a, (s16)0xf4ac, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xff9c, (s16)0xfc4a, (s16)0xf3e4, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xff9c, (s16)0xfc4a, (s16)0xf31c, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xff9c, (s16)0xfc4a, (s16)0xf254, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, 0x0064, (s16)0xfc4a, (s16)0xf7cc, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, 0x0064, (s16)0xfc4a, (s16)0xf704, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, 0x0064, (s16)0xfc4a, (s16)0xf63c, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, 0x0064, (s16)0xfc4a, (s16)0xf574, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, 0x0064, (s16)0xfc4a, (s16)0xf4ac, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, 0x0064, (s16)0xfc4a, (s16)0xf3e4, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, 0x0064, (s16)0xfc4a, (s16)0xf31c, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, 0x0064, (s16)0xfc4a, (s16)0xf254, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, 0x0000, (s16)0xfc4a, (s16)0xf18c, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, 0x0000, (s16)0xfc4a, (s16)0xf0c4, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0019, (s16)0xfed4, (s16)0xfc4a, (s16)0xf704, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x00a1, (s16)0xff9c, (s16)0xfdab, 0x0384, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0010, (s16)0xf8f8, (s16)0xfc9a, 0x06a4, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0010, (s16)0xfb50, (s16)0xff6a, 0x02bc, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0010, (s16)0xfc7c, 0x0100, (s16)0xfce0, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0010, (s16)0xfe0c, 0x0285, (s16)0xff9c, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0010, 0x0834, (s16)0xfe3e, (s16)0xfa88, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0010, 0x0834, (s16)0xfe3e, (s16)0xfbb4, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0010, 0x0834, (s16)0xfd12, 0x012c, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0010, 0x076c, (s16)0xfd12, 0x0640, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0010, 0x044c, (s16)0xff6a, 0x0320, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0010, 0x05dc, (s16)0xfe3e, 0x044c, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0139, (s16)0xf8f8, (s16)0xfda8, (s16)0xfaec, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00fe, (s16)0xf8f8, (s16)0xfcaa, 0x0190, 0x0000, 0x0000, 0x0000, 0x1004 },
    { 0x00fe, 0x06ce, (s16)0xfe3e, (s16)0xf8be, 0x0000, 0x0000, 0x0000, 0x1204 },
    { 0x00fe, (s16)0xfaec, 0x00d2, (s16)0xfd76, 0x0000, 0x0000, 0x0000, 0x1104 },
    { 0x00fe, (s16)0xf8f8, (s16)0xfcaa, 0x0190, 0x0000, 0x0000, 0x0000, 0x0004 },
    { 0x00fe, 0x06ce, (s16)0xfe3e, (s16)0xf8bf, 0x0000, 0x0000, 0x0000, 0x0204 },
    { 0x00fe, (s16)0xfaec, 0x00d2, (s16)0xfd76, 0x0000, 0x0000, 0x0000, 0x0104 },
};
