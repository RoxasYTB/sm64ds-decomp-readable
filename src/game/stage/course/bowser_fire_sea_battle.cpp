#include "engine/collision/surface_params.h"
#include "game/stage/course_layout.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "base_types.h"

enum {
    ASSET_KOOPA2_BOSS_ALL_BMD = 0x0777,
    ASSET_KOOPA2_BOSS_KCL = 0x0775,
    ASSET_KOOPA2_BOSS_ICG_BIN = 0x0778,
    ASSET_KOOPA2_BOSS_ICL_BIN = 0x0779,
};

extern const u16 s_koopa2_boss_area0_tex_anim_rotations[2];
extern const fx32 s_koopa2_boss_area0_tex_anim_scales[1];
extern const BtaMaterialRecord s_koopa2_boss_area0_tex_anim_materials[1];
extern const fx32 s_koopa2_boss_area0_tex_anim_translations[201];
extern u16 s_koopa2_boss_minimap_tiles[1];
extern char s_koopa2_boss_area0_tex_anim_material_name[6];
extern u8 s_koopa2_boss_fog[8];
extern CourseObjectList s_koopa2_boss_obj_table;
extern CourseObjectList s_koopa2_boss_area0_obj_table;
extern CourseObjectSubList s_koopa2_boss_area0_obj_sub_tables[1];
extern CourseArea s_koopa2_boss_areas[1];
extern CourseViewEntry s_koopa2_boss_views[1];
extern BTAFile s_koopa2_boss_area0_tex_anim;
extern CourseRecord s_koopa2_boss_level_info;
extern CLPSBlock s_koopa2_boss_clps;
extern CourseObjectSubList s_koopa2_boss_obj_sub_tables[4];
extern CLPSBlock s_kpa2_bg_clps;
extern CourseObject s_koopa2_boss_entrances[4];
extern CourseObject s_koopa2_boss_area0_objects[11];

u16 s_koopa2_boss_minimap_tiles[1] = { 0x0776 };

const u16 s_koopa2_boss_area0_tex_anim_rotations[2] = {
    0x0000,
    0x0000,
};

const fx32 s_koopa2_boss_area0_tex_anim_scales[1] = { 0x00001000 };

char s_koopa2_boss_area0_tex_anim_material_name[] = "yogan";

CourseObjectList s_koopa2_boss_obj_table = { 0x0004, { 0x00, 0x00 }, &s_koopa2_boss_obj_sub_tables[0] };

CourseObjectSubList s_koopa2_boss_area0_obj_sub_tables[1] = {
    { LVL_OBJ_STANDARD, 11, { 0, 0 }, &s_koopa2_boss_area0_objects[0] },
};

CourseObjectList s_koopa2_boss_area0_obj_table = { 0x0001, { 0x00, 0x00 }, &s_koopa2_boss_area0_obj_sub_tables[0] };

u8 s_koopa2_boss_fog[8] = {
    0x01, 0xff, 0x00, 0x00, 0x4c, 0x1d, 0x40, 0x9c,
};

CourseArea s_koopa2_boss_areas[1] = { { (struct CourseObjectList*)&s_koopa2_boss_area0_obj_table,
                                  &s_koopa2_boss_area0_tex_anim,
                                  0x00,
                                  { 0x00, 0xdc, 0x05 } } };

CourseViewEntry s_koopa2_boss_views[1]
        = { { 0x07, 0xff, 0x0000, (s16)0xff06, 0x0000, { 0x00, 0x00 }, 0x0000, 0x0000 } };

BTAFile s_koopa2_boss_area0_tex_anim = { 0x00c8,
                                         0,
                                         (fx32*)&s_koopa2_boss_area0_tex_anim_scales[0],
                                         (u16*)&s_koopa2_boss_area0_tex_anim_rotations[0],
                                         (fx32*)&s_koopa2_boss_area0_tex_anim_translations[0],
                                         0x0001,
                                         0,
                                         (BtaMaterialRecord*)&s_koopa2_boss_area0_tex_anim_materials[0] };

CourseRecord s_koopa2_boss_level_info = { (struct CLPSBlock*)&s_koopa2_boss_clps,
                                      (struct CourseObjectList*)&s_koopa2_boss_obj_table,
                                      ASSET_KOOPA2_BOSS_ALL_BMD,
                                      ASSET_KOOPA2_BOSS_KCL,
                                      ASSET_KOOPA2_BOSS_ICG_BIN,
                                      ASSET_KOOPA2_BOSS_ICL_BIN,
                                      (struct CourseArea*)&s_koopa2_boss_areas[0],
                                      0x01,
                                      0x00,
                                      0x0578,
                                      0x0000007f };

const BtaMaterialRecord s_koopa2_boss_area0_tex_anim_materials[1]
        = { { 0xffff,
              0x0000,
              (char*)&s_koopa2_boss_area0_tex_anim_material_name[0],
              { 0x0001, 0x0000 },
              { 0x0001, 0x0000 },
              { 0x0001, 0x0000 },
              { 0x0001, 0x0000 },
              { 0x00c8, 0x0001 } } };

CLPSBlock s_koopa2_boss_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0003,
    { { CLPS_W0(1, 0, 0, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 7, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 4, CLPS_NO_VIEW, 7, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH } },
};

CourseObjectSubList s_koopa2_boss_obj_sub_tables[4] = {
    { LVL_OBJ_VIEW, 1, { 0, 0 }, &s_koopa2_boss_views[0] },
    { LVL_OBJ_MINIMAP_TILE, 1, { 0, 0 }, &s_koopa2_boss_minimap_tiles[0] },
    { LVL_OBJ_ENTRANCE, 4, { 0, 0 }, &s_koopa2_boss_entrances[0] },
    { LVL_OBJ_FOG, 1, { 0, 0 }, &s_koopa2_boss_fog[0] },
};

CLPSBlock s_kpa2_bg_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CourseObject s_koopa2_boss_entrances[4] = {
    { 0x0000, 0x0000, 0x07d0, 0x0000, 0x0000, (s16)0x8000, 0x0000, 0x0278 },
    { 0x0000, 0x0000, 0x04b0, 0x01f4, 0x0000, (s16)0x8000, 0x0000, 0x0078 },
    { 0x0000, (s16)0xfe0c, 0x04b0, 0x0000, 0x0000, (s16)0x8000, 0x0000, 0x0078 },
    { 0x0000, 0x0000, 0x04b0, (s16)0xfe0c, 0x0000, (s16)0x8000, 0x0000, 0x0078 },
};

CourseObject s_koopa2_boss_area0_objects[11] = {
    { 0x0028, (s16)0xfffd, 0x04b0, (s16)0xf967, 0x0000, 0x0000, 0x0000, 0x0001 },
    { 0x0052, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00ec, 0x0000, 0x04b0, 0x0dac, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00ec, 0x0dac, 0x04b0, 0x0000, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00ec, 0x0000, 0x04b0, (s16)0xf254, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00ec, (s16)0xf254, 0x04b0, 0x0000, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x008f, 0x0000, (s16)0xfe0c, 0x0000, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00ec, (s16)0xf655, 0x04b0, (s16)0xf655, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00ec, (s16)0xf655, 0x04b0, 0x09ab, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00ec, 0x09ab, 0x04b0, 0x09ab, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00ec, 0x09ab, 0x04b0, (s16)0xf655, 0x0000, 0x0000, 0x0000, 0xffff },
};

const fx32 s_koopa2_boss_area0_tex_anim_translations[201] = {
    0x00000000, 0x00000000, 0x00000015, 0x00000029, 0x0000003e, 0x00000052, 0x00000067, 0x0000007b,
    0x00000090, 0x000000a5, 0x000000b9, 0x000000ce, 0x000000e2, 0x000000f7, 0x0000010c, 0x00000120,
    0x00000135, 0x00000149, 0x0000015e, 0x00000172, 0x00000187, 0x0000019c, 0x000001b0, 0x000001c5,
    0x000001d9, 0x000001ee, 0x00000203, 0x00000217, 0x0000022c, 0x00000240, 0x00000255, 0x00000269,
    0x0000027e, 0x00000293, 0x000002a7, 0x000002bc, 0x000002d0, 0x000002e5, 0x000002fa, 0x0000030e,
    0x00000323, 0x00000337, 0x0000034c, 0x00000360, 0x00000375, 0x0000038a, 0x0000039e, 0x000003b3,
    0x000003c7, 0x000003dc, 0x000003f1, 0x00000405, 0x0000041a, 0x0000042e, 0x00000443, 0x00000457,
    0x0000046c, 0x00000481, 0x00000495, 0x000004aa, 0x000004be, 0x000004d3, 0x000004e8, 0x000004fc,
    0x00000511, 0x00000525, 0x0000053a, 0x0000054e, 0x00000563, 0x00000578, 0x0000058c, 0x000005a1,
    0x000005b5, 0x000005ca, 0x000005df, 0x000005f3, 0x00000608, 0x0000061c, 0x00000631, 0x00000645,
    0x0000065a, 0x0000066f, 0x00000683, 0x00000698, 0x000006ac, 0x000006c1, 0x000006d6, 0x000006ea,
    0x000006ff, 0x00000713, 0x00000728, 0x0000073c, 0x00000751, 0x00000766, 0x0000077a, 0x0000078f,
    0x000007a3, 0x000007b8, 0x000007cd, 0x000007e1, 0x000007f6, 0x0000080a, 0x0000081f, 0x00000833,
    0x00000848, 0x0000085d, 0x00000871, 0x00000886, 0x0000089a, 0x000008af, 0x000008c4, 0x000008d8,
    0x000008ed, 0x00000901, 0x00000916, 0x0000092a, 0x0000093f, 0x00000954, 0x00000968, 0x0000097d,
    0x00000991, 0x000009a6, 0x000009bb, 0x000009cf, 0x000009e4, 0x000009f8, 0x00000a0d, 0x00000a21,
    0x00000a36, 0x00000a4b, 0x00000a5f, 0x00000a74, 0x00000a88, 0x00000a9d, 0x00000ab2, 0x00000ac6,
    0x00000adb, 0x00000aef, 0x00000b04, 0x00000b18, 0x00000b2d, 0x00000b42, 0x00000b56, 0x00000b6b,
    0x00000b7f, 0x00000b94, 0x00000ba9, 0x00000bbd, 0x00000bd2, 0x00000be6, 0x00000bfb, 0x00000c0f,
    0x00000c24, 0x00000c39, 0x00000c4d, 0x00000c62, 0x00000c76, 0x00000c8b, 0x00000ca0, 0x00000cb4,
    0x00000cc9, 0x00000cdd, 0x00000cf2, 0x00000d06, 0x00000d1b, 0x00000d30, 0x00000d44, 0x00000d59,
    0x00000d6d, 0x00000d82, 0x00000d97, 0x00000dab, 0x00000dc0, 0x00000dd4, 0x00000de9, 0x00000dfd,
    0x00000e12, 0x00000e27, 0x00000e3b, 0x00000e50, 0x00000e64, 0x00000e79, 0x00000e8e, 0x00000ea2,
    0x00000eb7, 0x00000ecb, 0x00000ee0, 0x00000ef4, 0x00000f09, 0x00000f1e, 0x00000f32, 0x00000f47,
    0x00000f5b, 0x00000f70, 0x00000f85, 0x00000f99, 0x00000fae, 0x00000fc2, 0x00000fd7, 0x00000feb,
    0x00001000,
};
