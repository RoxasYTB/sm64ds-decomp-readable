#include "engine/collision/surface_params.h"
#include "game/stage/course_layout.h"
#include "engine/animation/material_anim_file.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "base_types.h"

enum {
    ASSET_KOOPA3_BOSS_ALL_BMD = 0x0787,
    ASSET_KOOPA3_BOSS_KCL = 0x0785,
    ASSET_KOOPA3_BOSS_ICG_BIN = 0x0788,
    ASSET_KOOPA3_BOSS_ICL_BIN = 0x0789,
};

extern const u16 s_f_ring_tex_anim_rotations[2];
extern const BtaMaterialRecord s_f_ring_tex_anim_materials[1];
extern const BmaMaterialRecord s_f_ring_mat_anim_materials[1];
extern const u8 s_f_ring_mat_anim_key_values[104];
extern const fx32 s_f_ring_tex_anim_scales[101];
extern const fx32 s_f_ring_tex_anim_translations[101];
extern u16 s_koopa3_boss_minimap_tiles[1];
extern CourseObjectSubList s_koopa3_boss_area0_obj_sub_tables[1];
extern CourseObjectList s_koopa3_boss_obj_table;
extern CourseObjectList s_koopa3_boss_area0_obj_table;
extern char s_f_ring_tex_anim_material_name[10];
extern CourseArea s_koopa3_boss_areas[1];
extern CourseViewEntry s_koopa3_boss_views[1];
extern BMAFile s_f_ring_mat_anim;
extern BTAFile s_f_ring_tex_anim;
extern CourseObjectSubList s_koopa3_boss_obj_sub_tables[3];
extern CourseRecord s_koopa3_boss_level_info;
extern CLPSBlock s_kb3_d_clps_block;
extern CLPSBlock s_kb3_j_clps_block;
extern CLPSBlock s_kb3_e_clps_block;
extern CLPSBlock s_kb3_h_clps_block;
extern CLPSBlock s_kb3_a_clps_block;
extern CLPSBlock s_kb3_f_clps_block;
extern CLPSBlock s_kb3_b_clps_block;
extern CLPSBlock s_kb3_g_clps_block;
extern CLPSBlock s_kb3_c_clps_block;
extern CLPSBlock s_kb3_i_clps_block;
extern CLPSBlock64 s_koopa3_boss_clps;
extern CourseObject s_koopa3_boss_entrances[4];
extern CourseObject s_koopa3_boss_area0_objects[16];

u16 s_koopa3_boss_minimap_tiles[1] = { 0x0786 };

const u16 s_f_ring_tex_anim_rotations[2] = {
    0x0000,
    0x0000,
};

CourseObjectList s_koopa3_boss_obj_table = { 0x0003, { 0x00, 0x00 }, &s_koopa3_boss_obj_sub_tables[0] };

CourseObjectList s_koopa3_boss_area0_obj_table = { 0x0001, { 0x00, 0x00 }, &s_koopa3_boss_area0_obj_sub_tables[0] };

CourseObjectSubList s_koopa3_boss_area0_obj_sub_tables[1] = {
    { LVL_OBJ_STANDARD, 16, { 0, 0 }, &s_koopa3_boss_area0_objects[0] },
};

char s_f_ring_tex_anim_material_name[] = "shockwave";

CourseArea s_koopa3_boss_areas[1]
        = { { (struct CourseObjectList*)&s_koopa3_boss_area0_obj_table, 0, 0x00, { 0x00, 0x20, 0x03 } } };

CourseViewEntry s_koopa3_boss_views[1]
        = { { 0x07, 0xff, 0x0000, (s16)0xfa24, 0x0000, { 0x00, 0x00 }, 0x0000, 0x0000 } };

BMAFile s_f_ring_mat_anim = { 0x0064, 0, (u8*)&s_f_ring_mat_anim_key_values[0],
                              0x0001, 0, (BmaMaterialRecord*)&s_f_ring_mat_anim_materials[0] };

BTAFile s_f_ring_tex_anim = { 0x0064,
                              0,
                              (fx32*)&s_f_ring_tex_anim_scales[0],
                              (u16*)&s_f_ring_tex_anim_rotations[0],
                              (fx32*)&s_f_ring_tex_anim_translations[0],
                              0x0001,
                              0,
                              (BtaMaterialRecord*)&s_f_ring_tex_anim_materials[0] };

CourseObjectSubList s_koopa3_boss_obj_sub_tables[3] = {
    { LVL_OBJ_VIEW, 1, { 0, 0 }, &s_koopa3_boss_views[0] },
    { LVL_OBJ_MINIMAP_TILE, 1, { 0, 0 }, &s_koopa3_boss_minimap_tiles[0] },
    { LVL_OBJ_ENTRANCE, 4, { 0, 0 }, &s_koopa3_boss_entrances[0] },
};

const BtaMaterialRecord s_f_ring_tex_anim_materials[1] = { { 0xffff,
                                                             0x0000,
                                                             (char*)&s_f_ring_tex_anim_material_name[0],
                                                             { 0x0001, 0x0000 },
                                                             { 0x0064, 0x0001 },
                                                             { 0x0001, 0x0000 },
                                                             { 0x0001, 0x0000 },
                                                             { 0x0064, 0x0001 } } };

CourseRecord s_koopa3_boss_level_info = { (struct CLPSBlock*)&s_koopa3_boss_clps,
                                      (struct CourseObjectList*)&s_koopa3_boss_obj_table,
                                      ASSET_KOOPA3_BOSS_ALL_BMD,
                                      ASSET_KOOPA3_BOSS_KCL,
                                      ASSET_KOOPA3_BOSS_ICG_BIN,
                                      ASSET_KOOPA3_BOSS_ICL_BIN,
                                      (struct CourseArea*)&s_koopa3_boss_areas[0],
                                      0x01,
                                      0x00,
                                      0x0320,
                                      0x000000bf };

CLPSBlock s_kb3_g_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CLPSBlock s_kb3_c_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CLPSBlock s_kb3_d_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CLPSBlock s_kb3_j_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CLPSBlock s_kb3_e_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CLPSBlock s_kb3_h_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CLPSBlock s_kb3_a_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CLPSBlock s_kb3_f_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CLPSBlock s_kb3_b_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CLPSBlock s_kb3_i_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

const BmaMaterialRecord s_f_ring_mat_anim_materials[1] = { { 0xffff,
                                                             0x0000,
                                                             (char*)&s_f_ring_tex_anim_material_name[0],
                                                             { { 0x01, 0x00, 0x0000 },
                                                               { 0x01, 0x00, 0x0000 },
                                                               { 0x01, 0x00, 0x0000 },
                                                               { 0x01, 0x00, 0x0001 },
                                                               { 0x01, 0x00, 0x0001 },
                                                               { 0x01, 0x00, 0x0001 },
                                                               { 0x01, 0x00, 0x0001 },
                                                               { 0x01, 0x00, 0x0001 },
                                                               { 0x01, 0x00, 0x0001 },
                                                               { 0x01, 0x00, 0x0001 },
                                                               { 0x01, 0x00, 0x0001 },
                                                               { 0x01, 0x00, 0x0001 },
                                                               { 0x01, 0x01, 0x0002 } } } };

CLPSBlock64 s_koopa3_boss_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0004,
    { { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      { CLPS_W0(4, 0, 0, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 7, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY },
};

CourseObject s_koopa3_boss_entrances[4] = {
    { 0x0000, 0x0000, 0x044c, 0x0000, 0x0000, (s16)0x8000, 0x0000, 0x0278 },
    { 0x0000, 0x0000, 0x012c, 0x012c, 0x0000, (s16)0x8000, 0x0000, 0x0078 },
    { 0x0000, (s16)0xfed4, 0x012c, 0x0000, 0x0000, (s16)0x8000, 0x0000, 0x0078 },
    { 0x0000, 0x0000, 0x012c, (s16)0xfed4, 0x0000, (s16)0x8000, 0x0000, 0x0078 },
};

const u8 s_f_ring_mat_anim_key_values[104] = {
    0x1f, 0x00, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1e, 0x1c, 0x1b, 0x19, 0x18, 0x16, 0x15, 0x13,
    0x12, 0x10, 0x0f, 0x0d, 0x0c, 0x0a, 0x09, 0x07, 0x06, 0x04, 0x03, 0x02, 0x00, 0x00,
};

CourseObject s_koopa3_boss_area0_objects[16] = {
    { 0x0028, (s16)0xfffb, 0x012c, (s16)0xfc86, 0x0000, 0x0000, 0x0000, 0x0002 },
    { 0x0053, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xff00 },
    { 0x0053, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xff01 },
    { 0x0053, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xff02 },
    { 0x0053, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xff03 },
    { 0x0053, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xff04 },
    { 0x0053, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xff05 },
    { 0x0053, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xff06 },
    { 0x0053, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xff07 },
    { 0x0053, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xff08 },
    { 0x0053, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xff09 },
    { 0x00ec, (s16)0xf32c, 0x01f4, 0x0446, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00ec, 0x0000, 0x01f4, 0x0dac, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00ec, 0x0cd4, 0x01f4, 0x0446, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00ec, 0x0819, 0x01f4, (s16)0xf4e4, 0x0000, 0x0000, 0x0000, 0xffff },
    { 0x00ec, (s16)0xf7e7, 0x01f4, (s16)0xf4e4, 0x0000, 0x0000, 0x0000, 0xffff },
};

const fx32 s_f_ring_tex_anim_scales[101] = {
    0x0000f000, 0x00001000, 0x00001000, 0x00001000, 0x00001000, 0x00001000, 0x00001000, 0x00001000,
    0x00001000, 0x00001000, 0x00001000, 0x00001000, 0x00001000, 0x00001000, 0x00001000, 0x00001000,
    0x00001000, 0x00001000, 0x00001000, 0x00001000, 0x00001000, 0x00001066, 0x000010cd, 0x00001133,
    0x0000119a, 0x00001200, 0x00001266, 0x000012cd, 0x00001333, 0x0000139a, 0x00001400, 0x00001466,
    0x000014cd, 0x00001533, 0x0000159a, 0x00001600, 0x00001666, 0x000016cd, 0x00001733, 0x0000179a,
    0x00001800, 0x00001866, 0x000018cd, 0x00001933, 0x0000199a, 0x00001a00, 0x00001a66, 0x00001acd,
    0x00001b33, 0x00001b9a, 0x00001c00, 0x00001c66, 0x00001ccd, 0x00001d33, 0x00001d9a, 0x00001e00,
    0x00001e66, 0x00001ecd, 0x00001f33, 0x00001f9a, 0x00002000, 0x00002066, 0x000020cd, 0x00002133,
    0x0000219a, 0x00002200, 0x00002266, 0x000022cd, 0x00002333, 0x0000239a, 0x00002400, 0x00002466,
    0x000024cd, 0x00002533, 0x0000259a, 0x00002600, 0x00002666, 0x000026cd, 0x00002733, 0x0000279a,
    0x00002800, 0x00002866, 0x000028cd, 0x00002933, 0x0000299a, 0x00002a00, 0x00002a66, 0x00002acd,
    0x00002b33, 0x00002b9a, 0x00002c00, 0x00002c66, 0x00002ccd, 0x00002d33, 0x00002d9a, 0x00002e00,
    0x00002e66, 0x00002ecd, 0x00002f33, 0x00002f9a, 0x00003000,
};

const fx32 s_f_ring_tex_anim_translations[101] = {
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0000004a, 0x00000093, 0x000000dd,
    0x00000127, 0x00000171, 0x000001ba, 0x00000204, 0x0000024e, 0x00000298, 0x000002e1, 0x0000032b,
    0x00000375, 0x000003be, 0x00000408, 0x00000452, 0x0000049c, 0x000004e5, 0x0000052f, 0x00000579,
    0x000005c3, 0x0000060c, 0x00000656, 0x000006a0, 0x000006e9, 0x00000733, 0x0000074a, 0x00000760,
    0x00000776, 0x0000078d, 0x000007a3, 0x000007b9, 0x000007d0, 0x000007e6, 0x000007fc, 0x00000813,
    0x00000829, 0x0000083f, 0x00000856, 0x0000086c, 0x00000882, 0x00000899, 0x000008af, 0x000008c5,
    0x000008dc, 0x000008f2, 0x00000908, 0x0000091f, 0x00000935, 0x0000094b, 0x00000962, 0x00000978,
    0x0000098e, 0x000009a5, 0x000009bb, 0x000009d1, 0x000009e8, 0x000009fe, 0x00000a14, 0x00000a2b,
    0x00000a41, 0x00000a58, 0x00000a6e, 0x00000a84, 0x00000a9b, 0x00000ab1, 0x00000ac7, 0x00000ade,
    0x00000af4, 0x00000b0a, 0x00000b21, 0x00000b37, 0x00000b4d, 0x00000b64, 0x00000b7a, 0x00000b90,
    0x00000ba7, 0x00000bbd, 0x00000bd3, 0x00000bea, 0x00000c00,
};
