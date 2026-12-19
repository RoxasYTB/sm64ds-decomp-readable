#include "engine/collision/surface_params.h"
#include "game/stage/course_layout.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "base_types.h"

enum {
    ASSET_SNOW_KAMA_ALL_BMD = 0x07b5,
    ASSET_SNOW_KAMA_KCL = 0x07b3,
    ASSET_SNOW_KAMA_ICG_BIN = 0x07b6,
    ASSET_SNOW_KAMA_ICL_BIN = 0x07b7,
};

extern const u16 s_snow_kama_area0_tex_anim_rotations[2];
extern const fx32 s_snow_kama_area0_tex_anim_scales[1];
extern const BtaMaterialRecord s_snow_kama_area0_tex_anim_materials[1];
extern const fx32 s_snow_kama_area0_tex_anim_translations[91];
extern u16 s_snow_kama_minimap_tiles[1];
extern u32 s_snow_kama_star_camera[1];
extern CourseObjectList s_snow_kama_area0_obj_table;
extern CourseObjectList s_snow_kama_obj_table;
extern char s_snow_kama_area0_tex_anim_material_name[10];
extern CourseArea s_snow_kama_areas[1];
extern CourseViewEntry s_snow_kama_views[1];
extern CourseExitEntry s_snow_kama_exits[1];
extern CourseObject s_snow_kama_area0_star7_objects[1];
extern CourseObjectSubList s_snow_kama_area0_obj_sub_tables[3];
extern BTAFile s_snow_kama_area0_tex_anim;
extern CourseRecord s_snow_kama_level_info;
extern CourseObjectSubList s_snow_kama_obj_sub_tables[5];
extern CLPSBlock64 s_snow_kama_clps;
extern CourseObject s_snow_kama_entrances[4];
extern CourseSimpleObject s_snow_kama_area0_simple_objects[30];
extern CourseObject s_snow_kama_area0_objects[16];

u16 s_snow_kama_minimap_tiles[1] = { 0x07b4 };

const fx32 s_snow_kama_area0_tex_anim_scales[1] = { 0x00001000 };

u32 s_snow_kama_star_camera[1] = { 0x00101024 };

const u16 s_snow_kama_area0_tex_anim_rotations[2] = {
    0x0000,
    0x0000,
};

CourseObjectList s_snow_kama_area0_obj_table = { 0x0003, { 0x00, 0x00 }, &s_snow_kama_area0_obj_sub_tables[0] };

CourseObjectList s_snow_kama_obj_table = { 0x0005, { 0x00, 0x00 }, &s_snow_kama_obj_sub_tables[0] };

char s_snow_kama_area0_tex_anim_material_name[] = "water_mat";

CourseArea s_snow_kama_areas[1] = { { (struct CourseObjectList*)&s_snow_kama_area0_obj_table,
                                &s_snow_kama_area0_tex_anim,
                                0x00,
                                { 0x00, 0x58, 0x02 } } };

CourseViewEntry s_snow_kama_views[1]
        = { { 0x02, 0xff, 0x012c, 0x0096, 0x0834, { 0x00, 0x00 }, (s16)0xe889, 0x0000 } };

CourseExitEntry s_snow_kama_exits[1]
        = { { 0x0000, 0x0000, 0x0bb8, 0x0000, (s16)0x8000, { SUBLEVEL_SNOW_LAND, 0x04, 0xff, 0x23 } } };

CourseObject s_snow_kama_area0_star7_objects[1]
        = { { 0x0014, 0x04b0, 0x0000, 0x0802, 0x0003, (s16)0xa000, 0x0000, 0xffff } };

CourseObjectSubList s_snow_kama_area0_obj_sub_tables[3] = {
    { LVL_OBJ_STANDARD, 16, { 0, 0 }, &s_snow_kama_area0_objects[0] },
    { LVL_OBJ_SIMPLE, 30, { 0, 0 }, &s_snow_kama_area0_simple_objects[0] },
    { LVL_OBJ_STAR(7) | LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_snow_kama_area0_star7_objects[0] },
};

BTAFile s_snow_kama_area0_tex_anim = { 0x005b,
                                       0,
                                       (fx32*)&s_snow_kama_area0_tex_anim_scales[0],
                                       (u16*)&s_snow_kama_area0_tex_anim_rotations[0],
                                       (fx32*)&s_snow_kama_area0_tex_anim_translations[0],
                                       0x0001,
                                       0,
                                       (BtaMaterialRecord*)&s_snow_kama_area0_tex_anim_materials[0] };

CourseRecord s_snow_kama_level_info = { (struct CLPSBlock*)&s_snow_kama_clps,
                                    (struct CourseObjectList*)&s_snow_kama_obj_table,
                                    ASSET_SNOW_KAMA_ALL_BMD,
                                    ASSET_SNOW_KAMA_KCL,
                                    ASSET_SNOW_KAMA_ICG_BIN,
                                    ASSET_SNOW_KAMA_ICL_BIN,
                                    (struct CourseArea*)&s_snow_kama_areas[0],
                                    0x01,
                                    0x00,
                                    0x02bc,
                                    0x0000000f };

const BtaMaterialRecord s_snow_kama_area0_tex_anim_materials[1]
        = { { 0xffff,
              0x0000,
              (char*)&s_snow_kama_area0_tex_anim_material_name[0],
              { 0x0001, 0x0000 },
              { 0x0001, 0x0000 },
              { 0x0001, 0x0000 },
              { 0x005b, 0x0000 },
              { 0x005b, 0x0000 } } };

CourseObjectSubList s_snow_kama_obj_sub_tables[5] = {
    { LVL_OBJ_VIEW, 1, { 0, 0 }, &s_snow_kama_views[0] },
    { LVL_OBJ_MINIMAP_TILE, 1, { 0, 0 }, &s_snow_kama_minimap_tiles[0] },
    { LVL_OBJ_ENTRANCE, 4, { 0, 0 }, &s_snow_kama_entrances[0] },
    { LVL_OBJ_STAR_CAMERA, 1, { 0, 0 }, &s_snow_kama_star_camera[0] },
    { LVL_OBJ_EXIT, 1, { 0, 0 }, &s_snow_kama_exits[0] },
};

CLPSBlock64 s_snow_kama_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0005,
    { { CLPS_W0(17, 0, 12, CLPS_NO_VIEW, 6, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 6, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 2, CLPS_WATER), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 6, CLPS_NO_VIEW, 2, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY },
};

CourseObject s_snow_kama_entrances[4] = {
    { 0x0000, 0x0008, 0x0000, 0x0b10, 0x0000, (s16)0x8000, 0x0000, 0x0000 },
    { 0x0000, (s16)0xff79, 0x0000, 0x0a8c, 0x0000, (s16)0x8000, 0x0000, 0x0000 },
    { 0x0000, 0x0009, 0x0000, 0x0a8c, 0x0000, (s16)0x8000, 0x0000, 0x0000 },
    { 0x0000, 0x0096, 0x0000, 0x0a8a, 0x0000, (s16)0x8000, 0x0000, 0x0000 },
};

CourseSimpleObject s_snow_kama_area0_simple_objects[30] = {
    { 0x0c3d, 0x00c8, (s16)0xff06, 0x0898 },
    { 0xe225, 0x015e, 0x0000, 0x0258 },
    { 0xe225, 0x015e, 0x0000, 0x0384 },
    { 0xe225, (s16)0xfea2, 0x01c2, 0x0190 },
    { 0xee25, 0x04e2, 0x0000, (s16)0xf8c6 },
    { 0xee25, 0x04e2, 0x0000, (s16)0xf9c0 },
    { 0xee25, 0x04e2, 0x0000, (s16)0xfaba },
    { 0xee25, 0x05dc, 0x0000, (s16)0xfaba },
    { 0xee25, 0x06d6, 0x0000, (s16)0xfaba },
    { 0xee25, 0x044c, 0x0000, (s16)0xff6a },
    { 0xee25, 0x0190, 0x0000, (s16)0xff6a },
    { 0xee25, 0x0000, 0x0000, (s16)0xfcae },
    { 0xee25, (s16)0xfea2, 0x01c2, 0x0320 },
    { 0xee25, (s16)0xfb82, (s16)0xff06, (s16)0xf92a },
    { 0xee25, 0x0352, (s16)0xff06, 0x03b6 },
    { 0xee25, 0x041a, (s16)0xff06, 0x03b6 },
    { 0xee25, 0x04e2, (s16)0xff06, 0x03b6 },
    { 0xee25, 0x05aa, (s16)0xff06, 0x03b6 },
    { 0xee25, 0x0672, (s16)0xff06, 0x03b6 },
    { 0xee25, (s16)0xfc7c, (s16)0xff06, (s16)0xf92a },
    { 0xee25, (s16)0xfd76, (s16)0xff06, (s16)0xf92a },
    { 0xe226, (s16)0xfa88, (s16)0xff06, (s16)0xf92a },
    { 0xe226, 0x015e, (s16)0xff06, (s16)0xfe0c },
    { 0xe226, (s16)0xfea2, 0x01c2, 0x0258 },
    { 0xe226, 0x028a, 0x0000, (s16)0xfa24 },
    { 0xe226, 0x0672, 0x015e, (s16)0xfd44 },
    { 0xe226, (s16)0xfbe6, 0x01c2, (s16)0xff38 },
    { 0xe226, 0x06a4, 0x01c2, (s16)0xf92a },
    { 0xe226, 0x028a, 0x012c, 0x00fa },
    { 0x0e3f, 0x0708, 0x0064, (s16)0xffce },
};

CourseObject s_snow_kama_area0_objects[16] = {
    { 0x0103, (s16)0xfbb4, 0x0064, 0x0096, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0103, 0x060e, 0x0064, (s16)0xff06, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0103, 0x0000, 0x0064, 0x012c, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0031, 0x028a, (s16)0xff06, (s16)0xf8c6, 0x0000, 0x0000, 0x0000, 0x00f3 },
    { 0x001e, (s16)0xf95c, 0x00fa, (s16)0xfaba, 0x0000, 0x0000, 0x0000, 0xff06 },
    { 0x001f, (s16)0xff06, 0x00fa, (s16)0xfcae, 0x0000, 0x0000, 0x0000, 0xff02 },
    { 0x001f, (s16)0xf9c0, 0x00fa, 0x0096, 0x0000, 0x0000, 0x0000, 0x0300 },
    { 0x0014, (s16)0xf8f8, 0x0000, (s16)0xfd76, 0x0001, 0x2000, 0x0000, 0x0b22 },
    { 0x001e, (s16)0xff38, (s16)0xff06, 0x0898, 0x0000, 0x0000, 0x0000, 0xff06 },
    { 0x0103, (s16)0xff38, 0x0064, (s16)0xfe3e, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0103, 0x0352, 0x0064, (s16)0xfe3e, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0103, (s16)0xfea2, 0x0064, (s16)0xf92a, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0103, (s16)0xf9f2, 0x0064, (s16)0xff06, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0103, 0x05aa, 0x0064, (s16)0xf9c0, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0103, (s16)0xfd44, 0x0064, 0x03b6, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x0103, 0x04b0, 0x0064, 0x0258, 0x0000, 0x0000, 0x0000, 0xffff },
};

const fx32 s_snow_kama_area0_tex_anim_translations[91] = {
    0x00000000, 0x0000002e, 0x0000005b, 0x00000089, 0x000000b6, 0x000000e4, 0x00000111, 0x0000013f,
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
    0x00000fa5, 0x00000fd2, 0x00001000,
};
