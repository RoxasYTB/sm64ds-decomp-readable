#include "engine/collision/surface_params.h"
#include "engine/path/path_cursor.h"
#include "game/stage/course_layout.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "base_types.h"

enum {
    ASSET_CASTLE_B1_ALL_BMD = 0x0703,
    ASSET_CASTLE_B1_KCL = 0x06fd,
    ASSET_CASTLE_B1_ICG_BIN = 0x0704,
    ASSET_CASTLE_B1_ICL_BIN = 0x0705,
};

extern const u16 s_obj_c0_water_tex_anim_rotations[1];
extern const u16 s_castle_b1_area2_tex_anim_rotations[1];
extern const fx32 s_obj_c0_water_tex_anim_scales[1];
extern const fx32 s_castle_b1_area2_tex_anim_scales[1];
extern const BtaMaterialRecord s_obj_c0_water_tex_anim_materials[1];
extern const BtaMaterialRecord s_castle_b1_area2_tex_anim_materials[1];
extern const fx32 s_castle_b1_area2_tex_anim_translations[91];
extern const fx32 s_obj_c0_water_tex_anim_translations[91];
extern u32 s_castle_b1_star_camera[1];
extern CourseObjectSubList s_castle_b1_area1_obj_sub_tables[1];
extern CourseObjectSubList s_castle_b1_area2_obj_sub_tables[1];
extern CourseObjectList s_castle_b1_area2_obj_table;
extern CourseObjectList s_castle_b1_area4_obj_table;
extern CourseObjectList s_castle_b1_obj_table;
extern CourseObjectSubList s_castle_b1_area3_obj_sub_tables[1];
extern CourseObjectList s_castle_b1_area3_obj_table;
extern CourseObjectList s_castle_b1_area1_obj_table;
extern char s_obj_c0_water_tex_anim_material_name[];
extern u16 s_castle_b1_minimap_scales[5];
extern u16 s_castle_b1_minimap_tiles[5];
extern char s_castle_b1_area2_tex_anim_material_name[];
extern CourseSimpleObject s_castle_b1_area4_simple_objects[2];
extern CourseObjectSubList s_castle_b1_area4_obj_sub_tables[2];
extern CourseObject s_castle_b1_area1_objects[1];
extern BTAFile s_obj_c0_water_tex_anim;
extern BTAFile s_castle_b1_area2_tex_anim;
extern CourseRecord s_castle_b1_level_info;
extern struct PathInfo s_castle_b1_paths[5];
extern CLPSBlock s_obj_c0_water_clps;
extern CourseObject s_castle_b1_area4_objects[2];
extern CLPSBlock s_obj_c0_switch_clps;
extern CourseArea s_castle_b1_areas[5];
extern CourseObjectSubList s_castle_b1_obj_sub_tables[9];
extern CourseObject s_castle_b1_area3_objects[5];
extern CourseViewEntry s_castle_b1_views[6];
extern CLPSBlock96 s_castle_b1_clps;
extern CourseDoorEntry s_castle_b1_doors[8];
extern CourseExitEntry s_castle_b1_exits[8];
extern CourseObject s_castle_b1_entrances[11];
extern CourseObject s_castle_b1_area2_objects[20];
extern PathPoint s_castle_b1_path_nodes[76];

const fx32 s_castle_b1_area2_tex_anim_scales[1] = { 0x00001000 };

const fx32 s_obj_c0_water_tex_anim_scales[1] = { 0x00001000 };

const u16 s_castle_b1_area2_tex_anim_rotations[1] = { 0x0000 };

const u16 s_obj_c0_water_tex_anim_rotations[1] = { 0x0000 };

const BtaMaterialRecord s_obj_c0_water_tex_anim_materials[1] = { { 0xffff,
                                                                   0x0000,
                                                                   &s_obj_c0_water_tex_anim_material_name[0],
                                                                   { 0x0001, 0x0000 },
                                                                   { 0x0001, 0x0000 },
                                                                   { 0x0001, 0x0000 },
                                                                   { 0x005b, 0x0000 },
                                                                   { 0x0001, 0x0000 } } };

const BtaMaterialRecord s_castle_b1_area2_tex_anim_materials[1]
        = { { 0xffff,
              0x0000,
              &s_castle_b1_area2_tex_anim_material_name[0],
              { 0x0001, 0x0000 },
              { 0x0001, 0x0000 },
              { 0x0001, 0x0000 },
              { 0x005b, 0x0000 },
              { 0x005b, 0x0000 } } };

const fx32 s_castle_b1_area2_tex_anim_translations[91]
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

const fx32 s_obj_c0_water_tex_anim_translations[91]
        = { 0x00000000, 0xffffffff, 0x00000000, 0x00000002, 0x00000005, 0x00000009, 0x0000000e, 0x00000014,
            0x0000001b, 0x00000023, 0x0000002b, 0x00000035, 0x0000003f, 0x0000004a, 0x00000055, 0x00000061,
            0x0000006d, 0x0000007a, 0x00000087, 0x00000095, 0x000000a2, 0x000000b0, 0x000000be, 0x000000cc,
            0x000000da, 0x000000e8, 0x000000f6, 0x00000103, 0x00000111, 0x0000011e, 0x0000012b, 0x00000137,
            0x00000143, 0x0000014f, 0x00000159, 0x00000164, 0x0000016d, 0x00000176, 0x0000017e, 0x00000185,
            0x0000018b, 0x00000190, 0x00000194, 0x00000197, 0x00000199, 0x0000019a, 0x00000199, 0x00000197,
            0x00000195, 0x00000191, 0x0000018c, 0x00000187, 0x00000180, 0x00000179, 0x00000171, 0x00000168,
            0x0000015f, 0x00000155, 0x0000014a, 0x0000013f, 0x00000134, 0x00000128, 0x0000011c, 0x0000010f,
            0x00000103, 0x000000f6, 0x000000e8, 0x000000db, 0x000000ce, 0x000000c1, 0x000000b3, 0x000000a6,
            0x00000099, 0x0000008c, 0x00000080, 0x00000073, 0x00000067, 0x0000005c, 0x00000051, 0x00000046,
            0x0000003c, 0x00000033, 0x0000002a, 0x00000022, 0x0000001a, 0x00000013, 0x0000000e, 0x00000009,
            0x00000005, 0x00000002, 0x00000000 };

u32 s_castle_b1_star_camera[1] = { 0x00000004 };

CourseObjectSubList s_castle_b1_area3_obj_sub_tables[1] = {
    { LVL_OBJ_STANDARD, 5, { 0, 0 }, &s_castle_b1_area3_objects[0] },
};

CourseObjectList s_castle_b1_area4_obj_table = { 0x0002, { 0x00, 0x00 }, &s_castle_b1_area4_obj_sub_tables[0] };

CourseObjectList s_castle_b1_obj_table = { 0x0009, { 0x00, 0x00 }, &s_castle_b1_obj_sub_tables[0] };

CourseObjectList s_castle_b1_area2_obj_table = { 0x0001, { 0x00, 0x00 }, &s_castle_b1_area2_obj_sub_tables[0] };

CourseObjectList s_castle_b1_area1_obj_table = { 0x0001, { 0x00, 0x00 }, &s_castle_b1_area1_obj_sub_tables[0] };

CourseObjectSubList s_castle_b1_area1_obj_sub_tables[1] = {
    { LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_castle_b1_area1_objects[0] },
};

CourseObjectSubList s_castle_b1_area2_obj_sub_tables[1] = {
    { LVL_OBJ_STANDARD, 20, { 0, 0 }, &s_castle_b1_area2_objects[0] },
};

CourseObjectList s_castle_b1_area3_obj_table = { 0x0001, { 0x00, 0x00 }, &s_castle_b1_area3_obj_sub_tables[0] };

char s_obj_c0_water_tex_anim_material_name[] = "obj_water";

char s_castle_b1_area2_tex_anim_material_name[] = "mat_water";

u16 s_castle_b1_minimap_scales[5] = { 0x0898, 0x0898, 0x0898, 0x0898, 0x0898 };

u16 s_castle_b1_minimap_tiles[5] = { 0x06fe, 0x06ff, 0x0700, 0x0701, 0x0702 };

CourseSimpleObject s_castle_b1_area4_simple_objects[2]
        = { { 0x443f, 0x0772, (s16)0xfaec, (s16)0xf7a2 }, { 0xe43c, 0x0777, (s16)0xfb70, (s16)0xf501 } };

CourseObjectSubList s_castle_b1_area4_obj_sub_tables[2] = {
    { LVL_OBJ_STANDARD, 2, { 0, 0 }, &s_castle_b1_area4_objects[0] },
    { LVL_OBJ_SIMPLE, 2, { 0, 0 }, &s_castle_b1_area4_simple_objects[0] },
};

CourseObject s_castle_b1_area1_objects[1]
        = { { 0x002a, 0x0d16, (s16)0xfbe6, 0x079e, 0x0000, (s16)0xc000, 0x0000, 0x2777 } };

BTAFile s_obj_c0_water_tex_anim = { 0x005b,
                                    0,
                                    (fx32*)&s_obj_c0_water_tex_anim_scales[0],
                                    (u16*)&s_obj_c0_water_tex_anim_rotations[0],
                                    (fx32*)&s_obj_c0_water_tex_anim_translations[0],
                                    0x0001,
                                    0,
                                    (BtaMaterialRecord*)&s_obj_c0_water_tex_anim_materials[0] };

BTAFile s_castle_b1_area2_tex_anim = { 0x005b,
                                       0,
                                       (fx32*)&s_castle_b1_area2_tex_anim_scales[0],
                                       (u16*)&s_castle_b1_area2_tex_anim_rotations[0],
                                       (fx32*)&s_castle_b1_area2_tex_anim_translations[0],
                                       0x0001,
                                       0,
                                       (BtaMaterialRecord*)&s_castle_b1_area2_tex_anim_materials[0] };

CourseRecord s_castle_b1_level_info = { (struct CLPSBlock*)&s_castle_b1_clps,
                                    (struct CourseObjectList*)&s_castle_b1_obj_table,
                                    ASSET_CASTLE_B1_ALL_BMD,
                                    ASSET_CASTLE_B1_KCL,
                                    ASSET_CASTLE_B1_ICG_BIN,
                                    ASSET_CASTLE_B1_ICL_BIN,
                                    (struct CourseArea*)&s_castle_b1_areas[0],
                                    0x0005,
                                    0x0000,
                                    0x0640,
                                    0x0000000f };

struct PathInfo s_castle_b1_paths[5] = { { 0x0000, 0x0010, 0x00ff, 0x00ff, 0x00ff },
                                        { 0x0010, 0x0016, 0x00ff, 0x00ff, 0x00ff },
                                        { 0x0026, 0x001a, 0x00ff, 0x00ff, 0x00ff },
                                        { 0x0040, 0x0006, 0x00ff, 0x00ff, 0x00ff },
                                        { 0x0046, 0x0006, 0x00ff, 0x00ff, 0x00ff } };

CLPSBlock s_obj_c0_water_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_WATER), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
};

CourseObject s_castle_b1_area4_objects[2]
        = { { 0x002a, 0x0974, (s16)0xfa56, (s16)0xf768, (s16)0xc000, 0x0000, 0x0000, 0x2477 },
            { 0x0050, 0x06a4, (s16)0xfaba, (s16)0xf894, (s16)0xff02, (s16)0x8000, 0x0000, 0x0af5 } };

CLPSBlock s_obj_c0_switch_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
};

CourseArea s_castle_b1_areas[5]
        = { { 0, 0, 0x0000, { 0x0002, 0x002c, 0x0001 } },
            { &s_castle_b1_area1_obj_table, 0, 0x0001, { 0x0001, 0x0006, 0x00ff } },
            { &s_castle_b1_area2_obj_table, &s_castle_b1_area2_tex_anim, 0x0002, { 0x0002, 0x003e, 0x00fe } },
            { &s_castle_b1_area3_obj_table, 0, 0x0003, { 0x0002, 0x0006, 0x00ff } },
            { &s_castle_b1_area4_obj_table, 0, 0x0004, { 0x0002, 0x00a2, 0x00fe } } };

CourseObjectSubList s_castle_b1_obj_sub_tables[9] = {
    { LVL_OBJ_PATH_NODE, 76, { 0, 0 }, &s_castle_b1_path_nodes[0] },
    { LVL_OBJ_PATH, 5, { 0, 0 }, &s_castle_b1_paths[0] },
    { LVL_OBJ_VIEW, 6, { 0, 0 }, &s_castle_b1_views[0] },
    { LVL_OBJ_MINIMAP_TILE, 5, { 0, 0 }, &s_castle_b1_minimap_tiles[0] },
    { LVL_OBJ_ENTRANCE, 11, { 0, 0 }, &s_castle_b1_entrances[0] },
    { LVL_OBJ_DOOR, 8, { 0, 0 }, &s_castle_b1_doors[0] },
    { LVL_OBJ_MINIMAP_SCALE, 5, { 0, 0 }, &s_castle_b1_minimap_scales[0] },
    { LVL_OBJ_STAR_CAMERA, 1, { 0, 0 }, &s_castle_b1_star_camera[0] },
    { LVL_OBJ_EXIT, 8, { 0, 0 }, &s_castle_b1_exits[0] },
};

CourseObject s_castle_b1_area3_objects[5]
        = { { 0x00e4, 0x1af4, (s16)0xfb82, (s16)0xfce0, 0x0000, (s16)0xc000, 0x0000, 0xffff },
            { 0x00e4, 0x1af4, (s16)0xfb82, (s16)0xff38, 0x0000, (s16)0xc000, 0x0000, 0xffff },
            { 0x012f, 0x1130, (s16)0xfb50, (s16)0xfe3e, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x004b, 0x186a, (s16)0xfbff, (s16)0xfb2b, (s16)0xffff, 0x0000, 0x0000, 0x070f },
            { 0x00ed, 0x0af0, (s16)0xf66e, (s16)0xfe0c, 0x0000, (s16)0xc000, 0x0000, 0x1104 } };

CourseViewEntry s_castle_b1_views[6] = {
    { 0x0002, 0x00ff, (s16)0xfc18, (s16)0xfcae, 0x03e8, { 0x0000, 0x0000 }, 0x0000, 0x0000 },
    { 0x0002, 0x00ff, 0x0708, (s16)0xfce0, 0x079e, { 0x0000, 0x0000 }, 0x4000, 0x0000 },
    { 0x0002, 0x00ff, (s16)0xf9f2, (s16)0xfc4a, (s16)0xf47a, { 0x0000, 0x0000 }, 0x7555, 0x0000 },
    { 0x0002, 0x00ff, (s16)0xf5a6, (s16)0xfc4a, (s16)0xf7fe, { 0x0000, 0x0000 }, (s16)0xf8e4, 0x0000 },
    { 0x0002, 0x00ff, 0x1db0, (s16)0xfb1e, (s16)0xfe0c, { 0x0000, 0x0000 }, (s16)0xc000, 0x0000 },
    { 0x0002, 0x00ff, 0x0ea6, (s16)0xfc4a, (s16)0xf4de, { 0x0000, 0x0000 }, (s16)0xce39, 0x0000 }
};

CLPSBlock96 s_castle_b1_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x000b,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_ONLY), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 5, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 4, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 8, CLPS_WATER), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 4, 4, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH } },
};

CourseDoorEntry s_castle_b1_doors[8] = { { 0x012d, (s16)0xfbe6, 0x079d, (s16)0xc000, 0x0100, 0x000a },
                                   { (s16)0xfb82, (s16)0xfbe6, 0x0384, 0x0000, 0x0000, 0x0006 },
                                   { (s16)0xfcae, (s16)0xfbe6, 0x0384, (s16)0x8000, 0x0000, 0x0006 },
                                   { (s16)0xf3e6, (s16)0xfb1e, 0x0577, 0x0000, 0x0200, 0x000f },
                                   { (s16)0xfe70, (s16)0xfd12, 0x00c8, 0x0000, 0x0300, 0x000f },
                                   { 0x02bc, (s16)0xfb82, (s16)0xfc63, (s16)0xc000, 0x2300, 0x000f },
                                   { 0x1e14, (s16)0xf9f2, (s16)0xfdc1, (s16)0xc000, 0x3300, 0x0010 },
                                   { 0x044c, (s16)0xfbe6, (s16)0xf58d, (s16)0xc000, 0x2400, 0x0002 } };

CourseExitEntry s_castle_b1_exits[8] = {
    { (s16)0xfbb4, (s16)0xfbe6, 0x0320, 0x0000, 0x0000, { SUBLEVEL_CASTLE_1F, 0x000c, 0x00ff, 0x0020 } },
    { (s16)0xfaba, (s16)0xfbb4, (s16)0xf0f6, 0x0000, 0x0000, { SUBLEVEL_FIRE_LAND, 0x0000, 0x0004, 0x0055 } },
    { 0x1de2,
      (s16)0xf9f2,
      (s16)0xfe0c,
      0x0000,
      (s16)0xc000,
      { SUBLEVEL_MAIN_CASTLE, 0x0005, 0x00ff, 0x0021 } },
    { (s16)0xf4de,
      (s16)0xfbe6,
      (s16)0xfbd2,
      0x0000,
      (s16)0x8000,
      { SUBLEVEL_DESERT_LAND, 0x0000, 0x0006, 0x0043 } },
    { 0x0974, (s16)0xfa56, (s16)0xf768, (s16)0xc000, 0x0000, { SUBLEVEL_CAVE, 0x0000, 0x0007, 0x0077 } },
    { 0x0d16, (s16)0xfbe6, 0x079e, 0x0000, (s16)0xc000, { SUBLEVEL_WATER_LAND, 0x0000, 0x0008, 0x0077 } },
    { 0x0fd2, (s16)0xfb5a, 0x0802, (s16)0xc000, 0x0000, { SUBLEVEL_KOOPA2_MAP, 0x0000, 0x0009, 0x0011 } },
    { (s16)0xfc7c, (s16)0xfbe6, 0x0320, 0x0000, 0x0000, { SUBLEVEL_CASTLE_1F, 0x0012, 0x00ff, 0x0020 } }
};

CourseObject s_castle_b1_entrances[11]
        = { { 0x0000, (s16)0xfbe6, (s16)0xfbe6, 0x04e2, 0x0000, 0x0000, 0x0000, 0x0700 },
            { 0x0000, (s16)0xfcae, (s16)0xfbe6, 0x0514, 0x0000, 0x0000, 0x0000, 0x0000 },
            { 0x0000, (s16)0xfb82, (s16)0xfbe6, 0x0514, 0x0000, 0x0000, 0x0000, 0x0000 },
            { 0x0000, (s16)0xfa56, (s16)0xfbe6, 0x0514, 0x0000, 0x0000, 0x0000, 0x0000 },
            { 0x0000, (s16)0xfaba, (s16)0xfce0, (s16)0xf0f6, 0x0000, 0x0000, 0x0000, 0x0592 },
            { 0x0000, 0x1c52, (s16)0xf9f2, (s16)0xfe0c, 0x0000, (s16)0xc000, 0x0000, 0x0723 },
            { 0x0000, (s16)0xf4de, (s16)0xfce0, (s16)0xfbd2, 0x0000, (s16)0x8000, 0x0000, 0x059a },
            { 0x0000, 0x0974, (s16)0xf9ac, (s16)0xf5d8, 0x0000, 0x4000, 0x0000, 0x042c },
            { 0x0000, 0x08fc, (s16)0xfe0c, 0x079e, 0x0000, 0x4000, 0x0000, 0x0209 },
            { 0x0000, 0x0fd2, (s16)0xfb82, 0x079e, 0x0000, (s16)0xc000, 0x0000, 0x0409 },
            { 0x0000, (s16)0xfc7c, (s16)0xfbe6, 0x04e2, 0x0000, 0x0000, 0x0000, 0x0700 } };

CourseObject s_castle_b1_area2_objects[20]
        = { { 0x00ed, (s16)0xfa8f, (s16)0xfb82, (s16)0xf9c2, 0x0000, 0x0000, 0x0000, 0x3500 },
            { 0x002a, (s16)0xfaba, (s16)0xfbb4, (s16)0xf0f6, 0x0000, 0x0000, 0x0000, 0x0555 },
            { 0x002a, (s16)0xf4de, (s16)0xfb82, (s16)0xfbd2, 0x0000, (s16)0x8000, 0x0000, 0x0655 },
            { 0x0050, (s16)0xf0c4, (s16)0xfaba, (s16)0xfaec, (s16)0xffff, 0x2000, 0x0000, 0x0af3 },
            { 0x0108, (s16)0xf15a, (s16)0xfc4a, (s16)0xfa92, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x0108, (s16)0xf4ac, (s16)0xfcae, 0x019a, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x0108, (s16)0xf83a, (s16)0xfd12, (s16)0xff9c, 0x0000, 0x4000, 0x0000, 0xffff },
            { 0x0108, (s16)0xf83a, (s16)0xfd12, (s16)0xfd44, 0x0000, 0x4000, 0x0000, 0xffff },
            { 0x0108, (s16)0xf83a, (s16)0xfd12, (s16)0xfaec, 0x0000, 0x4000, 0x0000, 0xffff },
            { 0x0108, (s16)0xf9b6, (s16)0xfd12, 0x01f4, 0x0000, (s16)0xc000, 0x0000, 0xffff },
            { 0x0108, (s16)0xf9b6, (s16)0xfd12, (s16)0xff9c, 0x0000, (s16)0xc000, 0x0000, 0xffff },
            { 0x0108, (s16)0xf9b6, (s16)0xfd12, (s16)0xfd44, 0x0000, (s16)0xc000, 0x0000, 0xffff },
            { 0x0108, (s16)0xf8a4, (s16)0xfd12, (s16)0xf236, 0x0000, 0x2000, 0x0000, 0xffff },
            { 0x0108, (s16)0xfcd1, (s16)0xfd12, (s16)0xf236, 0x0000, (s16)0xe000, 0x0000, 0xffff },
            { 0x0109, (s16)0xf358, (s16)0xfcae, 0x04b0, 0x0000, 0x4000, 0x0000, 0xffff },
            { 0x0109, (s16)0xf506, (s16)0xfcae, 0x04b0, 0x0000, (s16)0xc000, 0x0000, 0xffff },
            { 0x0109, (s16)0xff38, (s16)0xfcae, (s16)0xfd9e, 0x0000, (s16)0x8000, 0x0000, 0xffff },
            { 0x00ed, (s16)0xfa24, (s16)0xfb82, (s16)0xf4ac, 0x0000, 0x0000, 0x0000, 0x0401 },
            { 0x00ed, (s16)0xfaec, (s16)0xfb82, (s16)0xf4ac, 0x0000, 0x0000, 0x0000, 0x0302 },
            { 0x00ed, (s16)0xf1f0, (s16)0xfaba, (s16)0xfaec, 0x0000, (s16)0xe000, 0x0000, 0x2203 } };

PathPoint s_castle_b1_path_nodes[76]
        = { { (s16)0xf894, (s16)0xfb82, (s16)0xf9c0 }, { (s16)0xfa88, (s16)0xfb7e, (s16)0xf9c0 },
            { (s16)0xfa88, (s16)0xfb50, (s16)0xf448 }, { (s16)0xf510, (s16)0xfb50, (s16)0xf448 },
            { (s16)0xf510, (s16)0xfb82, (s16)0xfaec }, { (s16)0xf4ac, (s16)0xfb82, (s16)0xfaec },
            { (s16)0xf4ac, (s16)0xfb50, (s16)0xf3e4 }, { (s16)0xfed4, (s16)0xfb50, (s16)0xf3e4 },
            { (s16)0xfed4, (s16)0xfb50, (s16)0xfa88 }, { (s16)0xf8f8, (s16)0xfb82, (s16)0xfa88 },
            { (s16)0xf8f8, (s16)0xfb82, 0x02bc },      { (s16)0xf128, (s16)0xfb1e, 0x02bc },
            { (s16)0xf128, (s16)0xfaba, (s16)0xfaec }, { (s16)0xf18c, (s16)0xfaba, (s16)0xfaec },
            { (s16)0xf18c, (s16)0xfb1e, 0x0258 },      { (s16)0xf894, (s16)0xfb82, 0x0258 },
            { (s16)0xf574, (s16)0xfb50, (s16)0xf4ac }, { (s16)0xfa24, (s16)0xfb50, (s16)0xf4ac },
            { (s16)0xfa24, (s16)0xfb82, (s16)0xf9c0 }, { (s16)0xf894, (s16)0xfb82, (s16)0xf9c0 },
            { (s16)0xf894, (s16)0xfb82, 0x01f4 },      { (s16)0xf1f0, (s16)0xfb1e, 0x01f4 },
            { (s16)0xf1f0, (s16)0xfaba, (s16)0xfaec }, { (s16)0xf0c4, (s16)0xfaba, (s16)0xfaec },
            { (s16)0xf0c4, (s16)0xfb1e, 0x0320 },      { (s16)0xf95c, (s16)0xfb82, 0x0320 },
            { (s16)0xf95c, (s16)0xfb82, (s16)0xfaec }, { (s16)0xfe70, (s16)0xfb50, (s16)0xfaec },
            { (s16)0xfe70, (s16)0xfb50, (s16)0xfd44 }, { 0x0064, (s16)0xfb50, (s16)0xfce0 },
            { (s16)0xff9c, (s16)0xfb50, (s16)0xfa24 }, { (s16)0xff9c, (s16)0xfb50, (s16)0xf830 },
            { 0x01f4, (s16)0xfb50, (s16)0xf5d8 },      { (s16)0xff9c, (s16)0xfb50, (s16)0xf3e4 },
            { (s16)0xfaec, (s16)0xfb50, (s16)0xf3e4 }, { (s16)0xf448, (s16)0xfb50, (s16)0xf3e4 },
            { (s16)0xf448, (s16)0xfb82, (s16)0xfb50 }, { (s16)0xf574, (s16)0xfb82, (s16)0xfb50 },
            { (s16)0xfed4, (s16)0xfb50, (s16)0xf4ac }, { (s16)0xfaec, (s16)0xfb50, (s16)0xf4ac },
            { (s16)0xfaec, (s16)0xfb82, (s16)0xf9c0 }, { (s16)0xfe0c, (s16)0xfb50, (s16)0xf9c0 },
            { (s16)0xff38, (s16)0xfb50, (s16)0xf894 }, { (s16)0xff9c, (s16)0xfb50, (s16)0xfc7c },
            { (s16)0xfe0c, (s16)0xfb50, (s16)0xfa88 }, { (s16)0xf9c0, (s16)0xfb82, (s16)0xfa88 },
            { (s16)0xf8f8, (s16)0xfb82, 0x0258 },      { (s16)0xf18c, (s16)0xfb1e, 0x0320 },
            { (s16)0xf0c4, (s16)0xfaec, (s16)0xfda8 }, { (s16)0xf18c, (s16)0xfac2, (s16)0xfc7c },
            { (s16)0xf254, (s16)0xfb1e, 0x02bc },      { (s16)0xf8f8, (s16)0xfb82, 0x0190 },
            { (s16)0xf8f8, (s16)0xfb82, (s16)0xfa88 }, { (s16)0xfa88, (s16)0xfb82, (s16)0xf95c },
            { (s16)0xfa88, (s16)0xfb50, (s16)0xf510 }, { (s16)0xf95c, (s16)0xfb50, (s16)0xf4ac },
            { (s16)0xf5d8, (s16)0xfb50, (s16)0xf510 }, { (s16)0xf510, (s16)0xfb82, (s16)0xfa24 },
            { (s16)0xf448, (s16)0xfb5c, (s16)0xf830 }, { (s16)0xf510, (s16)0xfb50, (s16)0xf380 },
            { (s16)0xfa88, (s16)0xfb50, (s16)0xf448 }, { (s16)0xfe70, (s16)0xfb50, (s16)0xf380 },
            { 0x00c8, (s16)0xfb50, (s16)0xf5d8 },      { (s16)0xfed4, (s16)0xfb50, (s16)0xf768 },
            { (s16)0xf0c4, (s16)0xfb1e, 0x02bc },      { (s16)0xf1f0, (s16)0xfaba, (s16)0xfaec },
            { (s16)0xf1f0, (s16)0xfb1e, 0x01f4 },      { (s16)0xf5d8, (s16)0xfb34, 0x02bc },
            { (s16)0xf448, (s16)0xfb1e, 0x04b0 },      { (s16)0xf2b8, (s16)0xfb1e, 0x02bc },
            { 0x0d48, (s16)0xf66e, (s16)0xfd44 },      { 0x0af0, (s16)0xf66e, (s16)0xfe0c },
            { 0x0898, (s16)0xf66e, (s16)0xfce0 },      { 0x0898, (s16)0xf66e, (s16)0xfed4 },
            { 0x0b54, (s16)0xf66e, (s16)0xff38 },      { 0x0d48, (s16)0xf66e, (s16)0xfed4 } };
