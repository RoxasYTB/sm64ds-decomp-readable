#include "engine/collision/surface_params.h"
#include "engine/path/path_cursor.h"
#include "game/stage/course_layout.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "base_types.h"

enum {
    ASSET_SNOW_LAND_ALL_BMD = 0x07ba,
    ASSET_SNOW_LAND_KCL = 0x07b8,
    ASSET_SNOW_LAND_ICG_BIN = 0x07bb,
    ASSET_SNOW_LAND_ICL_BIN = 0x07bc,
};

extern const u16 s_snow_land_area0_tex_anim_rotations[1];
extern const fx32 s_snow_land_area0_tex_anim_scales[1];
extern const BtaMaterialRecord s_snow_land_area0_tex_anim_materials[1];
extern const fx32 s_snow_land_area0_tex_anim_translations[91];
extern u16 s_snow_land_minimap_tiles[1];
extern u32 s_snow_land_star_camera[1];
extern struct PathInfo s_snow_land_paths[1];
extern CourseObjectList s_snow_land_area0_obj_table;
extern CourseObjectList s_snow_land_obj_table;
extern char s_snow_land_area0_tex_anim_material_name[12];
extern PathPoint s_snow_land_path_nodes[2];
extern CourseArea s_snow_land_areas[1];
extern CourseExitEntry s_snow_land_exits[1];
extern CourseObject s_snow_land_area0_star3_objects[1];
extern CourseObject s_snow_land_area0_star2_objects[1];
extern CourseObject s_snow_land_area0_star4_objects[1];
extern CourseObject s_snow_land_area0_star5_objects[1];
extern WarpSource s_snow_land_teleport_sources[2];
extern CourseObject s_snow_land_area0_star6_objects[1];
extern CourseObject s_snow_land_area0_star7_objects[1];
extern WarpTarget s_snow_land_teleport_dests[2];
extern BTAFile s_snow_land_area0_tex_anim;
extern CourseRecord s_snow_land_level_info;
extern CLPSBlock s_pg_dfdr_clps;
extern CLPSBlock s_obj_sl_ice_block_clps;
extern CourseViewEntry s_snow_land_views[3];
extern CourseSimpleObject s_snow_land_area0_star5_simple_objects[6];
extern CourseObjectSubList s_snow_land_obj_sub_tables[9];
extern CourseObjectSubList s_snow_land_area0_obj_sub_tables[9];
extern CourseObject s_snow_land_entrances[5];
extern CLPSBlock224 s_snow_land_clps;
extern CourseSimpleObject s_snow_land_area0_simple_objects[30];
extern CourseObject s_snow_land_area0_objects[57];

const u16 s_snow_land_area0_tex_anim_rotations[1] = { 0x0000 };

const fx32 s_snow_land_area0_tex_anim_scales[1] = { 0x00001000 };

const BtaMaterialRecord s_snow_land_area0_tex_anim_materials[1]
        = { { 0xffff,
              0x0000,
              &s_snow_land_area0_tex_anim_material_name[0],
              { 0x0001, 0x0000 },
              { 0x0001, 0x0000 },
              { 0x0001, 0x0000 },
              { 0x005b, 0x0000 },
              { 0x005b, 0x0000 } } };

const fx32 s_snow_land_area0_tex_anim_translations[91]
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

u32 s_snow_land_star_camera[1] = { 0x00101014 };

u16 s_snow_land_minimap_tiles[1] = { 0x07b9 };

struct PathInfo s_snow_land_paths[1] = { { 0x0000, 0x0002, 0x00ff, 0x0001, 0x007f } };

CourseObjectList s_snow_land_obj_table = { 0x0009, { 0x00, 0x00 }, &s_snow_land_obj_sub_tables[0] };

CourseObjectList s_snow_land_area0_obj_table = { 0x0009, { 0x00, 0x00 }, &s_snow_land_area0_obj_sub_tables[0] };

char s_snow_land_area0_tex_anim_material_name[12] = "mat_water";

CourseArea s_snow_land_areas[1] = {
    { &s_snow_land_area0_obj_table, &s_snow_land_area0_tex_anim, 0x0000, { 0x0000, 0x00cc, 0x0016 } }
};

PathPoint s_snow_land_path_nodes[2] = { { 0x0802, 0x03e8, (s16)0xef66 }, { 0x1518, 0x03b6, (s16)0xf894 } };

CourseObject s_snow_land_area0_star2_objects[1]
        = { { 0x00ef, 0x0652, 0x0834, (s16)0xf23f, 0x0000, 0x0000, 0x0000, 0xffff } };

CourseObject s_snow_land_area0_star4_objects[1]
        = { { 0x00ef, 0x0652, 0x0834, (s16)0xf23f, 0x0000, 0x0000, 0x0000, 0xffff } };

WarpSource s_snow_land_teleport_sources[2]
        = { { 0x1494, 0x0405, (s16)0xeb3c, 0x0001 }, { (s16)0xf19f, 0x03e8, (s16)0xfb6f, 0x1001 } };

CourseObject s_snow_land_area0_star6_objects[1]
        = { { 0x00ef, 0x0652, 0x0834, (s16)0xf23f, 0x0000, 0x0000, 0x0000, 0xffff } };

CourseObject s_snow_land_area0_star7_objects[1]
        = { { 0x00ef, 0x0652, 0x0834, (s16)0xf23f, 0x0000, 0x0000, 0x0000, 0xffff } };

WarpTarget s_snow_land_teleport_dests[2]
        = { { (s16)0xf19f, 0x03e8, (s16)0xfb6f, 0x0080 }, { 0x1494, 0x0405, (s16)0xeb3c, 0x0080 } };

CourseObject s_snow_land_area0_star5_objects[1]
        = { { 0x00ef, 0x0652, 0x0834, (s16)0xf23f, 0x0000, 0x0000, 0x0000, 0xffff } };

CourseExitEntry s_snow_land_exits[1]
        = { { 0x01eb, 0x0834, 0x052b, 0x0000, (s16)0xcaab, { SUBLEVEL_SNOW_KAMA, 0x0000, 0x00ff, 0x0000 } } };

CourseObject s_snow_land_area0_star3_objects[1]
        = { { 0x00ef, 0x0652, 0x0834, (s16)0xf23f, 0x0000, 0x0000, 0x0000, 0xffff } };

BTAFile s_snow_land_area0_tex_anim = { 0x005b,
                                       0,
                                       (fx32*)&s_snow_land_area0_tex_anim_scales[0],
                                       (u16*)&s_snow_land_area0_tex_anim_rotations[0],
                                       (fx32*)&s_snow_land_area0_tex_anim_translations[0],
                                       0x0001,
                                       0,
                                       (BtaMaterialRecord*)&s_snow_land_area0_tex_anim_materials[0] };

CourseRecord s_snow_land_level_info = { (struct CLPSBlock*)&s_snow_land_clps,
                                    (struct CourseObjectList*)&s_snow_land_obj_table,
                                    ASSET_SNOW_LAND_ALL_BMD,
                                    ASSET_SNOW_LAND_KCL,
                                    ASSET_SNOW_LAND_ICG_BIN,
                                    ASSET_SNOW_LAND_ICL_BIN,
                                    (struct CourseArea*)&s_snow_land_areas[0],
                                    0x0001,
                                    0x0000,
                                    0x0640,
                                    0x0000004f };

CLPSBlock s_pg_dfdr_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0003,
    { { CLPS_W0(0, 2, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 1, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH } },
};

CLPSBlock s_obj_sl_ice_block_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(0, 4, 7, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 4, 7, CLPS_NO_VIEW, 0, CLPS_CAMERA_ONLY), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

CourseViewEntry s_snow_land_views[3]
        = { { 0x0002, 0x00ff, 0x1806, 0x0514, 0x0258, { 0x0000, 0x0000 }, (s16)0xc16d, 0x0000 },
            { 0x0002, 0x00ff, (s16)0xfed4, 0x0960, 0x0514, { 0x0000, 0x0000 }, 0x33e9, 0x0000 },
            { 0x0007, 0x00ff, 0x0000, 0x1356, 0x0000, { 0x0000, 0x0000 }, 0x0000, 0x0000 } };

CourseSimpleObject s_snow_land_area0_star5_simple_objects[6]
        = { { 0x0a3e, 0x10cc, 0x0541, (s16)0xecdc },      { 0x0a3e, 0x012c, 0x041a, (s16)0xee6c },
            { 0x0a3e, (s16)0xe764, 0x067e, 0x12c0 },      { 0x0a3e, (s16)0xeed0, 0x054b, (s16)0xec78 },
            { 0x0a3e, (s16)0xe5d4, 0x08fc, (s16)0xea84 }, { 0xca3d, 0x1194, 0x04e2, (s16)0xff38 } };

CourseObjectSubList s_snow_land_obj_sub_tables[9] = {
    { LVL_OBJ_PATH_NODE, 2, { 0, 0 }, &s_snow_land_path_nodes[0] },
    { LVL_OBJ_PATH, 1, { 0, 0 }, &s_snow_land_paths[0] },
    { LVL_OBJ_VIEW, 3, { 0, 0 }, &s_snow_land_views[0] },
    { LVL_OBJ_MINIMAP_TILE, 1, { 0, 0 }, &s_snow_land_minimap_tiles[0] },
    { LVL_OBJ_ENTRANCE, 5, { 0, 0 }, &s_snow_land_entrances[0] },
    { LVL_OBJ_TELEPORT_SOURCE, 2, { 0, 0 }, &s_snow_land_teleport_sources[0] },
    { LVL_OBJ_TELEPORT_DEST, 2, { 0, 0 }, &s_snow_land_teleport_dests[0] },
    { LVL_OBJ_STAR_CAMERA, 1, { 0, 0 }, &s_snow_land_star_camera[0] },
    { LVL_OBJ_EXIT, 1, { 0, 0 }, &s_snow_land_exits[0] },
};

CourseObjectSubList s_snow_land_area0_obj_sub_tables[9] = {
    { LVL_OBJ_STANDARD, 57, { 0, 0 }, &s_snow_land_area0_objects[0] },
    { LVL_OBJ_SIMPLE, 30, { 0, 0 }, &s_snow_land_area0_simple_objects[0] },
    { LVL_OBJ_STAR(2) | LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_snow_land_area0_star2_objects[0] },
    { LVL_OBJ_STAR(3) | LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_snow_land_area0_star3_objects[0] },
    { LVL_OBJ_STAR(4) | LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_snow_land_area0_star4_objects[0] },
    { LVL_OBJ_STAR(5) | LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_snow_land_area0_star5_objects[0] },
    { LVL_OBJ_STAR(5) | LVL_OBJ_SIMPLE, 6, { 0, 0 }, &s_snow_land_area0_star5_simple_objects[0] },
    { LVL_OBJ_STAR(6) | LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_snow_land_area0_star6_objects[0] },
    { LVL_OBJ_STAR(7) | LVL_OBJ_STANDARD, 1, { 0, 0 }, &s_snow_land_area0_star7_objects[0] },
};

CourseObject s_snow_land_entrances[5]
        = { { 0x0000, 0x1518, 0x0a8c, 0x0258, 0x0000, (s16)0xc000, 0x0000, 0x0500 },
            { 0x0000, 0x1518, 0x03e8, 0x0064, 0x0000, (s16)0xc000, 0x0000, 0x0000 },
            { 0x0000, 0x1518, 0x03e8, (s16)0xfe70, 0x0000, (s16)0xc000, 0x0000, 0x0000 },
            { 0x0000, 0x1518, 0x03e8, (s16)0xfc7c, 0x0000, (s16)0xc000, 0x0000, 0x0000 },
            { 0x0000, 0x00c8, 0x0834, 0x0578, 0x0000, (s16)0xcaab, 0x0000, 0x0008 } };

CLPSBlock224 s_snow_land_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0018,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(1, 0, 7, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 8, CLPS_WATER), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 4, 6, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 4, 0, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 1, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 5, CLPS_NO_VIEW, 10, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 7, CLPS_NO_VIEW, 10, 0), CLPS_NO_PATH },
      { CLPS_W0(11, 0, 6, CLPS_NO_VIEW, 8, 0), 0 },
      { CLPS_W0(14, 4, 7, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(14, 4, 5, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(14, 4, 7, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(14, 4, 1, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(14, 4, 4, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(14, 2, 8, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(14, 2, 5, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(14, 2, 4, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 4, 1, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 4, 4, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 4, 5, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 4, 7, CLPS_NO_VIEW, 7, 0), CLPS_NO_PATH },
      { CLPS_W0(20, 3, 6, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 6, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY },
};

CourseSimpleObject s_snow_land_area0_simple_objects[30]
        = { { 0xe225, 0x09c4, 0x03e8, 0x11f8 },           { 0xe225, 0x0b54, 0x03e8, 0x0e74 },
            { 0x063d, 0x0e74, 0x079e, 0x125c },           { 0xe225, (s16)0xfa88, 0x0436, 0x0384 },
            { 0xe225, (s16)0xfb50, 0x0550, 0x03e8 },      { 0xe225, (s16)0xfc18, 0x066a, 0x044c },
            { 0xe225, (s16)0xfc7c, 0x06fd, 0x04b0 },      { 0xe225, (s16)0xfd12, 0x073d, 0x04e2 },
            { 0xe225, (s16)0xfda8, 0x077d, 0x0514 },      { 0xe225, (s16)0xfe3e, 0x07b0, 0x0546 },
            { 0xe225, (s16)0xfed4, 0x07e0, 0x0578 },      { 0xe225, 0x04e2, 0x086e, 0x017c },
            { 0xe225, 0x06a4, 0x09c4, (s16)0xfd76 },      { 0xe225, 0x06d6, 0x0c1c, 0x0032 },
            { 0xe225, 0x0000, 0x0cb2, 0x0708 },           { 0xe225, (s16)0xfed4, 0x0d5b, 0x0640 },
            { 0x5e29, 0x159d, 0x03e8, (s16)0xf341 },      { 0x5e29, 0x1494, 0x0405, (s16)0xeb3c },
            { 0x5e29, 0x0de7, 0x03e8, (s16)0xe989 },      { 0x5e29, 0x0751, 0x03e8, (s16)0xedd8 },
            { 0x5e29, 0x0652, 0x05dc, (s16)0xf23f },      { 0x5e29, (s16)0xf19f, 0x03e8, (s16)0xfb6f },
            { 0x5e29, (s16)0xf587, 0x03e8, (s16)0xfdc7 }, { 0x5e29, 0x0000, 0x128e, 0x0000 },
            { 0x5e29, 0x06bc, 0x0abe, (s16)0xfc68 },      { 0x443f, 0x00fa, 0x058c, (s16)0xee9e },
            { 0x483f, (s16)0xee08, 0x044c, 0x16a3 },      { 0x023d, 0x02bc, 0x10fe, 0x028a },
            { 0xec3d, 0x01ba, 0x0924, 0x0534 },           { 0xe225, 0x0651, 0x0898, (s16)0xf23f } };

CourseObject s_snow_land_area0_objects[57]
        = { { 0x009f, 0x06a4, 0x0cb2, 0x01c2, 0x0000, (s16)0xdc72, 0x0000, 0xffff },
            { 0x0074, 0x03ba, 0x03e8, 0x07e9, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x0095, 0x0834, 0x03e8, 0x15e0, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x0103, 0x05dc, 0x03e8, 0x0ce4, 0x0000, 0x4000, 0x0000, 0xffff },
            { 0x0103, 0x01f4, 0x03e8, 0x1518, 0x0000, 0x4000, 0x0000, 0xffff },
            { 0x0103, 0x03e8, 0x03e8, 0x1130, 0x0000, 0x4000, 0x0000, 0xffff },
            { 0x004c, 0x0dac, 0x03c4, 0x01f4, (s16)0xffff, 0x4000, 0x0000, 0x0742 },
            { 0x0039, 0x0c66, 0x0353, 0x04f5, 0x0000, 0x0000, 0x0000, 0x02ff },
            { 0x0039, 0x14db, 0x03e8, (s16)0xfc09, 0x0000, 0x0000, 0x0000, 0x01ff },
            { 0x0032, 0x1117, 0x0320, 0x0471, 0x0000, (s16)0x8000, (s16)0xc000, 0x0002 },
            { 0x0103, 0x0ce4, 0x0639, (s16)0xf510, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x00bd, 0x0f3c, 0x02f9, (s16)0xf448, 0x0000, 0x0000, 0x0000, 0x00ff },
            { 0x0099, 0x0f8c, 0x0347, (s16)0xf4de, 0x0000, 0x0000, 0x0000, 0x0003 },
            { 0x0122, 0x00c8, 0x0528, (s16)0xee6c, 0x0000, 0x0000, 0x0000, 0xff02 },
            { 0x0103, 0x0dac, 0x0400, (s16)0xec14, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x004c, (s16)0xfda8, 0x0432, (s16)0xf1f0, (s16)0xffff, (s16)0xc000, 0x0000, 0x05aa },
            { 0x001f, (s16)0xf1f0, 0x053e, (s16)0xef34, 0x0000, 0x0000, 0x0000, 0xff02 },
            { 0x0103, (s16)0xf1f0, 0x044e, (s16)0xebb0, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x0103, (s16)0xee6c, 0x040e, (s16)0xf060, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x0039, (s16)0xf18c, 0x0434, (s16)0xf31c, 0x0000, 0x0000, 0x0000, 0x01ff },
            { 0x0103, (s16)0xf31c, 0x03e8, (s16)0xff38, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x0103, (s16)0xf128, 0x03e8, 0x04b0, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x004c, (s16)0xf18c, 0x03e8, (s16)0xfd44, (s16)0xffff, 0x5c71, 0x0000, 0x05ab },
            { 0x001f, (s16)0xee08, 0x04e2, 0x16a8, 0x0000, 0x0000, 0x0000, 0x0401 },
            { 0x001f, (s16)0xeae8, 0x04e2, 0x16a8, 0x0000, 0x0000, 0x0000, 0xff03 },
            { 0x004c, (s16)0xec78, 0x03e8, 0x170c, (s16)0xffff, (s16)0x8000, 0x0000, 0x073b },
            { 0x0039, (s16)0xe7a7, 0x07d0, (s16)0xf3e4, 0x0000, 0x0000, 0x0000, 0x01ff },
            { 0x0095, (s16)0xf6a0, 0x0476, (s16)0xf060, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x0103, (s16)0xeffc, 0x03b5, 0x0b54, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x0103, (s16)0xeffc, 0x03b5, 0x0ed8, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x0031, 0x0000, 0x14e6, 0x0000, 0x0000, 0x0000, 0x0000, 0x0017 },
            { 0x0031, 0x0000, 0x14e6, 0x0000, 0x0000, 0x0000, 0x0000, 0x00f8 },
            { 0x001d, 0x1117, 0x0320, 0x0471, 0x0000, 0x0000, 0x0000, 0xff01 },
            { 0x00a5, 0x041a, 0x0e42, 0x041a, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x001e, 0x00c8, 0x1388, 0x00c8, 0x0000, 0x2000, 0x0000, 0xff05 },
            { 0x00fe, 0x0ba9, 0x03e8, 0x14b9, 0x0000, (s16)0x8000, 0x0000, 0x0004 },
            { 0x00fe, (s16)0xf94d, 0x047c, (s16)0xf060, 0x0000, 0x4000, 0x0000, 0x0204 },
            { 0x00fe, 0x11a3, 0x0454, (s16)0xfbf0, 0x0000, 0x2000, 0x0000, 0x0104 },
            { 0x000f, 0x1023, 0x03ee, (s16)0xea93, 0x0000, (s16)0x8000, 0x0000, 0xf1f0 },
            { 0x000f, 0x0f4c, 0x03e8, (s16)0xe885, 0x0000, 0x0000, 0x0000, 0xf1f1 },
            { 0x000f, 0x1107, 0x03e8, (s16)0xe891, 0x0000, 0x0000, 0x0000, 0xf1f2 },
            { 0x0108, 0x1004, 0x041a, (s16)0xe95b, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x011d, 0x0e74, 0x04b0, 0x1004, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x011d, 0x10cc, 0x05dc, 0x1004, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x001e, 0x0967, 0x06d6, (s16)0xf846, 0x0000, 0x0000, 0x0000, 0xff07 },
            { 0x004c, 0x0a3c, 0x05ba, (s16)0xf96e, (s16)0xffff, 0x0000, 0x0000, 0x0752 },
            { 0x011d, 0x10cc, 0x04b0, 0x1004, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x011d, 0x0e74, 0x0708, 0x125c, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x011d, 0x0e74, 0x05dc, 0x125c, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x011d, 0x0e74, 0x04b0, 0x125c, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x011d, 0x10cc, 0x0708, 0x125c, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x011d, 0x10cc, 0x05dc, 0x125c, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x011d, 0x10cc, 0x04b0, 0x125c, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x001c, 0x126d, 0x03e8, 0x0d68, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x001c, (s16)0xec19, 0x03e8, (s16)0xe6ce, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x00bb, (s16)0xee39, 0x03fc, (s16)0xf5d2, 0x0000, 0x4000, 0x0000, 0xffff },
            { 0x00bc, 0x0bab, 0x03e8, 0x00eb, 0x0000, 0x4000, 0x0000, 0xffff } };
