#include "engine/collision/surface_params.h"
#include "engine/path/path_cursor.h"
#include "game/stage/course_layout.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "base_types.h"

enum {
    ASSET_TERESA_HOUSE_ALL_BMD = 0x07d2,
    ASSET_TERESA_HOUSE_KCL = 0x07cc,
    ASSET_TERESA_HOUSE_ICG_BIN = 0x07d3,
    ASSET_TERESA_HOUSE_ICL_BIN = 0x07d4,
};

extern const u16 s_teresa_house_area2_tex_anim_rotations[1];
extern const fx32 s_teresa_house_area2_tex_anim_scales[1];
extern const BtaMaterialRecord s_teresa_house_area2_tex_anim_materials[1];
extern const fx32 s_teresa_house_area2_tex_anim_translations[91];
extern u32 s_teresa_house_star_camera;
extern struct PathInfo s_teresa_house_paths[1];
extern CourseObjectList s_teresa_house_area0_obj_table;
extern CourseObjectList s_teresa_house_area6_obj_table;
extern CourseObjectList s_teresa_house_area1_obj_table;
extern CourseObjectList s_teresa_house_area3_obj_table;
extern CourseObjectList s_teresa_house_area5_obj_table;
extern CourseObjectList s_teresa_house_obj_table;
extern CourseObjectList s_teresa_house_area2_obj_table;
extern CourseObjectList s_teresa_house_area4_obj_table;
extern char s_teresa_house_area2_tex_anim_material_name[];
extern s16 s_teresa_house_minimap_scales[5];
extern u16 s_teresa_house_minimap_tiles[5];
extern PathPoint s_teresa_house_path_nodes[2];
extern CourseExitEntry s_teresa_house_exits[1];
extern CourseObject s_teresa_house_area5_star5_objects;
extern CourseObject s_teresa_house_area5_star6_objects;
extern CourseObject s_teresa_house_area5_star7_objects;
extern CourseSimpleObject s_teresa_house_area5_simple_objects[2];
extern CourseObject s_teresa_house_area5_star3_objects;
extern CourseSimpleObject s_teresa_house_area6_simple_objects[2];
extern CourseObjectSubList s_teresa_house_area3_obj_sub_tables[2];
extern CourseObjectSubList s_teresa_house_area4_obj_sub_tables[2];
extern CourseObjectSubList s_teresa_house_area0_obj_sub_tables[2];
extern CourseObject s_teresa_house_area5_star4_objects;
extern CourseObject s_teresa_house_area5_star1_objects;
extern CourseObject s_teresa_house_area5_star2_objects;
extern BTAFile s_teresa_house_area2_tex_anim;
extern CourseSimpleObject s_teresa_house_area3_simple_objects[3];
extern CourseRecord s_teresa_house_level_info;
extern CourseObject s_teresa_house_area1_star2_objects[2];
extern CourseObject s_teresa_house_area1_star4_objects[2];
extern CourseObject s_teresa_house_area1_star6_objects[2];
extern CourseObject s_teresa_house_area1_star7_objects[2];
extern CourseObject s_teresa_house_area2_star1_objects[2];
extern CourseObject s_teresa_house_area1_star3_objects[2];
extern CourseObject s_teresa_house_area1_star1_objects[2];
extern CourseObject s_teresa_house_area1_star5_objects[2];
extern CourseObject s_teresa_house_area6_star1_objects[2];
extern CourseObject s_teresa_house_area6_star2_objects[2];
extern CourseObject s_teresa_house_area6_star3_objects[2];
extern CourseObject s_teresa_house_area6_star4_objects[2];
extern CourseObject s_teresa_house_area5_objects[2];
extern CourseObject s_teresa_house_area6_star5_objects[2];
extern CourseObject s_teresa_house_area6_star6_objects[2];
extern CourseObject s_teresa_house_area6_star7_objects[2];
extern CourseSimpleObject s_teresa_house_area0_simple_objects[5];
extern CourseSimpleObject s_teresa_house_area1_simple_objects[5];
extern CourseSimpleObject s_teresa_house_area4_simple_objects[6];
extern CourseSimpleObject s_teresa_house_area2_simple_objects[8];
extern CourseObject s_teresa_house_area6_objects[4];
extern CourseObjectSubList s_teresa_house_area6_obj_sub_tables[9];
extern CourseObjectSubList s_teresa_house_area1_obj_sub_tables[9];
extern CourseObjectSubList s_teresa_house_area5_obj_sub_tables[9];
extern CourseObjectSubList s_teresa_house_obj_sub_tables[9];
extern CourseObjectSubList s_teresa_house_area2_obj_sub_tables[9];
extern CourseObject s_teresa_house_area2_star2_objects[5];
extern CourseObject s_teresa_house_area2_star3_objects[5];
extern CourseObject s_teresa_house_area2_star5_objects[5];
extern CourseObject s_teresa_house_area2_star6_objects[5];
extern CourseObject s_teresa_house_area2_star7_objects[5];
extern CourseObject s_teresa_house_area4_objects[5];
extern CourseObject s_teresa_house_entrances[5];
extern CourseArea s_teresa_house_areas[7];
extern CourseObject s_teresa_house_area2_star4_objects[6];
extern CourseObject s_teresa_house_area3_objects[7];
extern CourseObject s_teresa_house_area1_objects[11];
extern CourseViewEntry s_teresa_house_views[21];
extern CourseDoorEntry s_teresa_house_doors[25];
extern CourseObject s_teresa_house_area0_objects[19];
extern CourseObject s_teresa_house_area2_objects[22];
extern CLPSBlock448 s_teresa_house_clps;

const u16 s_teresa_house_area2_tex_anim_rotations[1] = { 0 };

const fx32 s_teresa_house_area2_tex_anim_scales[1] = { 0x00001000 };

u32 s_teresa_house_star_camera = 0x00000004;

CourseObjectList s_teresa_house_area1_obj_table = { 9, { 0, 0 }, (void*)&s_teresa_house_area1_obj_sub_tables[0] };

CourseObjectList s_teresa_house_area3_obj_table = { 2, { 0, 0 }, (void*)&s_teresa_house_area3_obj_sub_tables[0] };

CourseObjectList s_teresa_house_area2_obj_table = { 9, { 0, 0 }, (void*)&s_teresa_house_area2_obj_sub_tables[0] };

CourseObjectList s_teresa_house_obj_table = { 9, { 0, 0 }, (void*)&s_teresa_house_obj_sub_tables[0] };

CourseObjectList s_teresa_house_area0_obj_table = { 2, { 0, 0 }, (void*)&s_teresa_house_area0_obj_sub_tables[0] };

CourseObjectList s_teresa_house_area5_obj_table = { 9, { 0, 0 }, (void*)&s_teresa_house_area5_obj_sub_tables[0] };

CourseObjectList s_teresa_house_area6_obj_table = { 9, { 0, 0 }, (void*)&s_teresa_house_area6_obj_sub_tables[0] };

struct PathInfo s_teresa_house_paths[1] = {
    { 0x0000, 0x02, 0xff, 0x32, 0x48 },
};

CourseObjectList s_teresa_house_area4_obj_table = { 2, { 0, 0 }, (void*)&s_teresa_house_area4_obj_sub_tables[0] };

u16 s_teresa_house_minimap_tiles[5] = { 0x07cd, 0x07ce, 0x07cf, 0x07d0, 0x07d1 };

PathPoint s_teresa_house_path_nodes[2]
        = { { (s16)0xfbb4, 0x062c, (s16)0xfa29 }, { (s16)0xf7fe, 0x062c, (s16)0xfa29 } };

s16 s_teresa_house_minimap_scales[5] = { 0x0af0, 0x07d0, 0x07d0, 0x0500, 0x07d0 };

char s_teresa_house_area2_tex_anim_material_name[] = "th_water";

CourseExitEntry s_teresa_house_exits[1] = {
    { 0x07d0, 0x0708, 0x03b6, 0x0000, (s16)0xc000, { SUBLEVEL_EX_L_MAP, 0x00, 0x04, 0x22 } },
};

CourseObjectSubList s_teresa_house_area3_obj_sub_tables[2] = {
    { LVL_OBJ_STANDARD, 7, { 0, 0 }, (void*)&s_teresa_house_area3_objects[0] },
    { LVL_OBJ_SIMPLE, 3, { 0, 0 }, (void*)&s_teresa_house_area3_simple_objects },
};

CourseObject s_teresa_house_area5_star1_objects
        = { 0x0043, (s16)0xff9c, 0x0032, (s16)0xfe0c, 0x0000, 0x0000, 0x0000, 0x0102 };

CourseObject s_teresa_house_area5_star4_objects
        = { 0x0043, (s16)0xff9c, 0x0032, (s16)0xfe0c, 0x0000, 0x0000, 0x0000, 0x0100 };

CourseObject s_teresa_house_area5_star5_objects
        = { 0x0043, (s16)0xff9c, 0x0032, (s16)0xfe0c, 0x0000, 0x0000, 0x0000, 0x0100 };

CourseObject s_teresa_house_area5_star2_objects
        = { 0x0043, (s16)0xff9c, 0x0032, (s16)0xfe0c, 0x0000, 0x0000, 0x0000, 0x0100 };

CourseObjectSubList s_teresa_house_area0_obj_sub_tables[2] = {
    { LVL_OBJ_STANDARD, 19, { 0, 0 }, (void*)&s_teresa_house_area0_objects[0] },
    { LVL_OBJ_SIMPLE, 5, { 0, 0 }, (void*)&s_teresa_house_area0_simple_objects[0] },
};

CourseObject s_teresa_house_area5_star7_objects
        = { 0x0043, (s16)0xff9c, 0x0032, (s16)0xfe0c, 0x0000, 0x0000, 0x0000, 0x0100 };

CourseObjectSubList s_teresa_house_area4_obj_sub_tables[2] = {
    { LVL_OBJ_STANDARD, 5, { 0, 0 }, (void*)&s_teresa_house_area4_objects[0] },
    { LVL_OBJ_SIMPLE, 6, { 0, 0 }, (void*)&s_teresa_house_area4_simple_objects[0] },
};

CourseObject s_teresa_house_area5_star6_objects
        = { 0x0043, (s16)0xff9c, 0x0032, (s16)0xfe0c, 0x0000, 0x0000, 0x0000, 0x0100 };

CourseSimpleObject s_teresa_house_area5_simple_objects[2]
        = { { 0x8226, 0x00c8, 0x0320, (s16)0xfa88 }, { 0xe5ff, (s16)0xfe0c, 0x0258, (s16)0xfc7c } };

CourseObject s_teresa_house_area5_star3_objects
        = { 0x0043, (s16)0xff9c, 0x0032, (s16)0xfe0c, 0x0000, 0x0000, 0x0000, 0x0100 };

CourseSimpleObject s_teresa_house_area6_simple_objects[2]
        = { { 0x8226, (s16)0xfe70, 0x01f4, 0x0032 }, { 0x8226, (s16)0xfa88, 0x01f4, 0x03b6 } };

CourseSimpleObject s_teresa_house_area3_simple_objects[3] = { { 0x8226, (s16)0xfb50, 0x0000, 0x08fc },
                                                       { 0x063d, (s16)0xf830, 0x04b0, 0x076c },
                                                       { 0xe5ff, (s16)0xf830, 0x0258, 0x0578 } };

BTAFile s_teresa_house_area2_tex_anim = { 91,
                                          0,
                                          (fx32*)&s_teresa_house_area2_tex_anim_scales[0],
                                          (u16*)&s_teresa_house_area2_tex_anim_rotations,
                                          (fx32*)&s_teresa_house_area2_tex_anim_translations[0],
                                          1,
                                          0,
                                          (BtaMaterialRecord*)&s_teresa_house_area2_tex_anim_materials[0] };

const BtaMaterialRecord s_teresa_house_area2_tex_anim_materials[1]
        = { { 0xffff,
              0,
              (char*)&s_teresa_house_area2_tex_anim_material_name[0],
              { 1, 0 },
              { 1, 0 },
              { 1, 0 },
              { 91, 0 },
              { 91, 0 } } };

CourseRecord s_teresa_house_level_info = { (struct CLPSBlock*)&s_teresa_house_clps,
                                       (CourseObjectList*)&s_teresa_house_obj_table,
                                       ASSET_TERESA_HOUSE_ALL_BMD,
                                       ASSET_TERESA_HOUSE_KCL,
                                       ASSET_TERESA_HOUSE_ICG_BIN,
                                       ASSET_TERESA_HOUSE_ICL_BIN,
                                       (CourseArea*)&s_teresa_house_areas[0],
                                       0x07,
                                       0x00,
                                       0x0582,
                                       0x0000005f };

CourseObject s_teresa_house_area6_star1_objects[2]
        = { { 0x0043, (s16)0xf8f8, 0x0032, (s16)0xfce0, 0x0000, 0x0000, 0x0000, 0x2f02 },
            { 0x0043, (s16)0xfa10, 0x0032, (s16)0xfb50, 0x0000, 0x0000, 0x0000, 0x0102 } };

CourseObject s_teresa_house_area2_star1_objects[2]
        = { { 0x0043, 0x0bb8, 0x0032, 0x0190, 0x0000, 0x0000, 0x0000, 0x0102 },
            { 0x0043, 0x0abe, 0x003c, 0x0866, 0x0000, (s16)0x9555, 0x0000, 0x0102 } };

CourseObject s_teresa_house_area1_star3_objects[2]
        = { { 0x0046, 0x03b6, 0x0000, 0x0384, 0x0000, 0x0000, 0x0000, 0x0000 },
            { 0x0014, 0x060e, 0x0000, 0x06a4, 0x00ff, (s16)0xc000, 0x0000, 0x0b27 } };

CourseObject s_teresa_house_area1_star1_objects[2]
        = { { 0x0046, 0x03b6, 0x0000, 0x0384, 0x0000, 0x0000, 0x0000, 0x0001 },
            { 0x0044, 0x03b6, 0x0096, 0x0384, 0x0000, 0x0000, 0x0000, 0x0102 } };

CourseObject s_teresa_house_area1_star5_objects[2]
        = { { 0x0046, 0x03b6, 0x0000, 0x0384, 0x0000, 0x0000, 0x0000, 0x0000 },
            { 0x0014, 0x060e, 0x0000, 0x06a4, 0x00ff, (s16)0xc000, 0x0000, 0x0b27 } };

CourseObject s_teresa_house_area6_star2_objects[2]
        = { { 0x0043, (s16)0xf8f8, 0x0032, (s16)0xfce0, 0x0000, 0x0000, 0x0000, 0x2100 },
            { 0x0043, (s16)0xfa10, 0x0032, (s16)0xfb50, 0x0000, 0x0000, 0x0000, 0x0100 } };

CourseObject s_teresa_house_area6_star3_objects[2]
        = { { 0x0043, (s16)0xf8f8, 0x0032, (s16)0xfce0, 0x0000, 0x0000, 0x0000, 0x2100 },
            { 0x0043, (s16)0xfa10, 0x0032, (s16)0xfb50, 0x0000, 0x0000, 0x0000, 0x0100 } };

CourseObject s_teresa_house_area6_star4_objects[2]
        = { { 0x0043, (s16)0xf8f8, 0x0032, (s16)0xfce0, 0x0000, 0x0000, 0x0000, 0x2100 },
            { 0x0043, (s16)0xfa10, 0x0032, (s16)0xfb50, 0x0000, 0x0000, 0x0000, 0x0100 } };

CourseObject s_teresa_house_area5_objects[2]
        = { { 0x0096, 0x012c, 0x0078, (s16)0xfce0, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x0108, (s16)0xfe0c, 0x0112, (s16)0xfaec, 0x0000, 0x2000, 0x0000, 0xffff } };

CourseObject s_teresa_house_area6_star5_objects[2]
        = { { 0x0043, (s16)0xf8f8, 0x0032, (s16)0xfce0, 0x0000, 0x0000, 0x0000, 0x2100 },
            { 0x0043, (s16)0xfa10, 0x0032, (s16)0xfb50, 0x0000, 0x0000, 0x0000, 0x0100 } };

CourseObject s_teresa_house_area6_star6_objects[2]
        = { { 0x0043, (s16)0xf8f8, 0x0032, (s16)0xfce0, 0x0000, 0x0000, 0x0000, 0x2100 },
            { 0x0043, (s16)0xfa10, 0x0032, (s16)0xfb50, 0x0000, 0x0000, 0x0000, 0x0100 } };

CourseObject s_teresa_house_area6_star7_objects[2]
        = { { 0x0043, (s16)0xf8f8, 0x0032, (s16)0xfce0, 0x0000, 0x0000, 0x0000, 0x2100 },
            { 0x0043, (s16)0xfa10, 0x0032, (s16)0xfb50, 0x0000, 0x0000, 0x0000, 0x0100 } };

CourseObject s_teresa_house_area1_star2_objects[2]
        = { { 0x0014, 0x060e, 0x0000, 0x06a4, 0x00ff, (s16)0xc000, 0x0000, 0x0b27 },
            { 0x0046, 0x03b6, 0x0000, 0x0384, 0x0000, 0x0000, 0x0000, 0x0000 } };

CourseObject s_teresa_house_area1_star4_objects[2]
        = { { 0x0046, 0x03b6, 0x0000, 0x0384, 0x0000, 0x0000, 0x0000, 0x0000 },
            { 0x0014, 0x060e, 0x0000, 0x06a4, 0x00ff, (s16)0xc000, 0x0000, 0x0b27 } };

CourseObject s_teresa_house_area1_star6_objects[2]
        = { { 0x0046, 0x03b6, 0x0000, 0x0384, 0x0000, 0x0000, 0x0000, 0x0000 },
            { 0x0014, 0x060e, 0x0000, 0x06a4, 0x00ff, (s16)0xc000, 0x0000, 0x0b27 } };

CourseObject s_teresa_house_area1_star7_objects[2]
        = { { 0x0046, 0x03b6, 0x0000, 0x0384, 0x0000, 0x0000, 0x0000, 0x0000 },
            { 0x0014, 0x060e, 0x0000, 0x06a4, 0x00ff, (s16)0xc000, 0x0000, 0x0b27 } };

CourseSimpleObject s_teresa_house_area0_simple_objects[5] = { { 0x4a3f, 0x028a, 0x0b21, 0x076c },
                                                       { 0xe225, 0x015e, 0x0c80, 0x012c },
                                                       { 0xe225, 0x0226, 0x0c80, 0x012c },
                                                       { 0xe225, 0x02ee, 0x0c80, 0x012c },
                                                       { 0xe225, 0x03b6, 0x0c80, 0x012c } };

CourseSimpleObject s_teresa_house_area1_simple_objects[5] = { { 0x8226, 0x03e8, 0x0514, 0x044c },
                                                       { 0x8e26, 0x0a28, 0x0320, (s16)0xfe0c },
                                                       { 0x423f, 0x03b1, 0x0352, 0x00fa },
                                                       { 0x083f, (s16)0xffb0, 0x0352, 0x0640 },
                                                       { 0xe5ff, 0x0320, 0x0258, 0x00c8 } };

CourseSimpleObject s_teresa_house_area4_simple_objects[6]
        = { { 0x4c3f, 0x06a4, 0x06d6, (s16)0xfe70 }, { 0xe7ff, 0x08fc, 0x05dc, 0x0190 },
            { 0x0227, 0x0578, 0x06a4, 0x04b0 },      { 0x0227, 0x0708, 0x06a4, 0x04b0 },
            { 0x0227, 0x0064, 0x06a4, 0x04b0 },      { 0x0227, (s16)0xfe70, 0x06a4, 0x04b0 } };

CourseSimpleObject s_teresa_house_area2_simple_objects[8]
        = { { 0x8226, 0x0af0, 0x0000, 0x0898 },      { 0x8226, 0x0992, 0x0320, 0x0898 },
            { 0x443f, 0x04b0, (s16)0xf6d2, 0x00c8 }, { 0xe3ff, 0x0af0, (s16)0xfc18, 0x06a4 },
            { 0xe5ff, 0x0af0, 0x0258, 0x05dc },      { 0xce3f, 0x02bc, (s16)0xf768, 0x06d6 },
            { 0xee3c, 0x04b0, (s16)0xf768, 0x06a4 }, { 0xe225, (s16)0xf60a, (s16)0xf7fe, 0x0672 } };

CourseObject s_teresa_house_area6_objects[4]
        = { { 0x001e, (s16)0xf830, 0x00be, 0x0000, 0x0000, 0x0000, 0x0000, 0xff06 },
            { 0x0126, (s16)0xf8f8, 0x0000, 0x0050, 0x0000, 0x4000, 0x0000, 0xffff },
            { 0x0126, (s16)0xfbb4, 0x0000, 0x0000, 0x0000, (s16)0xc000, 0x0000, 0xffff },
            { 0x011f, (s16)0xfa88, 0x0113, 0x03b6, 0x0000, (s16)0x8000, 0x0000, 0xffff } };

CourseObjectSubList s_teresa_house_area6_obj_sub_tables[9] = {
    { LVL_OBJ_STANDARD, 4, { 0, 0 }, (void*)&s_teresa_house_area6_objects[0] },
    { LVL_OBJ_SIMPLE, 2, { 0, 0 }, (void*)&s_teresa_house_area6_simple_objects[0] },
    { LVL_OBJ_STAR(1) | LVL_OBJ_STANDARD, 2, { 0, 0 }, (void*)&s_teresa_house_area6_star1_objects[0] },
    { LVL_OBJ_STAR(2) | LVL_OBJ_STANDARD, 2, { 0, 0 }, (void*)&s_teresa_house_area6_star2_objects[0] },
    { LVL_OBJ_STAR(3) | LVL_OBJ_STANDARD, 2, { 0, 0 }, (void*)&s_teresa_house_area6_star3_objects[0] },
    { LVL_OBJ_STAR(4) | LVL_OBJ_STANDARD, 2, { 0, 0 }, (void*)&s_teresa_house_area6_star4_objects[0] },
    { LVL_OBJ_STAR(5) | LVL_OBJ_STANDARD, 2, { 0, 0 }, (void*)&s_teresa_house_area6_star5_objects[0] },
    { LVL_OBJ_STAR(6) | LVL_OBJ_STANDARD, 2, { 0, 0 }, (void*)&s_teresa_house_area6_star6_objects[0] },
    { LVL_OBJ_STAR(7) | LVL_OBJ_STANDARD, 2, { 0, 0 }, (void*)&s_teresa_house_area6_star7_objects[0] },
};

CourseObjectSubList s_teresa_house_area1_obj_sub_tables[9] = {
    { LVL_OBJ_STANDARD, 11, { 0, 0 }, (void*)&s_teresa_house_area1_objects[0] },
    { LVL_OBJ_SIMPLE, 5, { 0, 0 }, (void*)&s_teresa_house_area1_simple_objects[0] },
    { LVL_OBJ_STAR(1) | LVL_OBJ_STANDARD, 2, { 0, 0 }, (void*)&s_teresa_house_area1_star1_objects[0] },
    { LVL_OBJ_STAR(2) | LVL_OBJ_STANDARD, 2, { 0, 0 }, (void*)&s_teresa_house_area1_star2_objects[0] },
    { LVL_OBJ_STAR(3) | LVL_OBJ_STANDARD, 2, { 0, 0 }, (void*)&s_teresa_house_area1_star3_objects[0] },
    { LVL_OBJ_STAR(4) | LVL_OBJ_STANDARD, 2, { 0, 0 }, (void*)&s_teresa_house_area1_star4_objects[0] },
    { LVL_OBJ_STAR(5) | LVL_OBJ_STANDARD, 2, { 0, 0 }, (void*)&s_teresa_house_area1_star5_objects[0] },
    { LVL_OBJ_STAR(6) | LVL_OBJ_STANDARD, 2, { 0, 0 }, (void*)&s_teresa_house_area1_star6_objects[0] },
    { LVL_OBJ_STAR(7) | LVL_OBJ_STANDARD, 2, { 0, 0 }, (void*)&s_teresa_house_area1_star7_objects[0] },
};

CourseObjectSubList s_teresa_house_area5_obj_sub_tables[9] = {
    { LVL_OBJ_STANDARD, 2, { 0, 0 }, (void*)&s_teresa_house_area5_objects[0] },
    { LVL_OBJ_SIMPLE, 2, { 0, 0 }, (void*)&s_teresa_house_area5_simple_objects[0] },
    { LVL_OBJ_STAR(1) | LVL_OBJ_STANDARD, 1, { 0, 0 }, (void*)&s_teresa_house_area5_star1_objects },
    { LVL_OBJ_STAR(2) | LVL_OBJ_STANDARD, 1, { 0, 0 }, (void*)&s_teresa_house_area5_star2_objects },
    { LVL_OBJ_STAR(3) | LVL_OBJ_STANDARD, 1, { 0, 0 }, (void*)&s_teresa_house_area5_star3_objects },
    { LVL_OBJ_STAR(4) | LVL_OBJ_STANDARD, 1, { 0, 0 }, (void*)&s_teresa_house_area5_star4_objects },
    { LVL_OBJ_STAR(5) | LVL_OBJ_STANDARD, 1, { 0, 0 }, (void*)&s_teresa_house_area5_star5_objects },
    { LVL_OBJ_STAR(6) | LVL_OBJ_STANDARD, 1, { 0, 0 }, (void*)&s_teresa_house_area5_star6_objects },
    { LVL_OBJ_STAR(7) | LVL_OBJ_STANDARD, 1, { 0, 0 }, (void*)&s_teresa_house_area5_star7_objects },
};

CourseObjectSubList s_teresa_house_obj_sub_tables[9] = {
    { LVL_OBJ_PATH_NODE, 2, { 0, 0 }, (void*)&s_teresa_house_path_nodes[0] },
    { LVL_OBJ_PATH, 1, { 0, 0 }, (void*)&s_teresa_house_paths },
    { LVL_OBJ_VIEW, 21, { 0, 0 }, (void*)&s_teresa_house_views },
    { LVL_OBJ_MINIMAP_TILE, 5, { 0, 0 }, (void*)&s_teresa_house_minimap_tiles },
    { LVL_OBJ_ENTRANCE, 5, { 0, 0 }, (void*)&s_teresa_house_entrances[0] },
    { LVL_OBJ_DOOR, 25, { 0, 0 }, (void*)&s_teresa_house_doors[0] },
    { LVL_OBJ_MINIMAP_SCALE, 5, { 0, 0 }, (void*)&s_teresa_house_minimap_scales },
    { LVL_OBJ_STAR_CAMERA, 1, { 0, 0 }, (void*)&s_teresa_house_star_camera },
    { LVL_OBJ_EXIT, 1, { 0, 0 }, (void*)&s_teresa_house_exits },
};

CourseObjectSubList s_teresa_house_area2_obj_sub_tables[9] = {
    { LVL_OBJ_STANDARD, 22, { 0, 0 }, (void*)&s_teresa_house_area2_objects[0] },
    { LVL_OBJ_SIMPLE, 8, { 0, 0 }, (void*)&s_teresa_house_area2_simple_objects[0] },
    { LVL_OBJ_STAR(1) | LVL_OBJ_STANDARD, 2, { 0, 0 }, (void*)&s_teresa_house_area2_star1_objects[0] },
    { LVL_OBJ_STAR(2) | LVL_OBJ_STANDARD, 5, { 0, 0 }, (void*)&s_teresa_house_area2_star2_objects[0] },
    { LVL_OBJ_STAR(3) | LVL_OBJ_STANDARD, 5, { 0, 0 }, (void*)&s_teresa_house_area2_star3_objects[0] },
    { LVL_OBJ_STAR(4) | LVL_OBJ_STANDARD, 6, { 0, 0 }, (void*)&s_teresa_house_area2_star4_objects[0] },
    { LVL_OBJ_STAR(5) | LVL_OBJ_STANDARD, 5, { 0, 0 }, (void*)&s_teresa_house_area2_star5_objects[0] },
    { LVL_OBJ_STAR(6) | LVL_OBJ_STANDARD, 5, { 0, 0 }, (void*)&s_teresa_house_area2_star6_objects[0] },
    { LVL_OBJ_STAR(7) | LVL_OBJ_STANDARD, 5, { 0, 0 }, (void*)&s_teresa_house_area2_star7_objects[0] },
};

CourseObject s_teresa_house_area4_objects[5]
        = { { 0x0131, 0x02bc, 0x06a4, 0x0320, 0x0000, 0x0000, 0x0000, 0xff00 },
            { 0x0097, 0x0514, 0x076c, (s16)0xfea2, 0x0000, (s16)0xc000, 0x0000, 0x0006 },
            { 0x001e, 0x01d5, 0x079e, (s16)0xfd70, 0x0000, 0x0000, 0x0000, 0xff06 },
            { 0x002a, 0x07d0, 0x0708, 0x03b6, 0x0000, (s16)0xc000, 0x0000, 0x0f22 },
            { 0x0043, 0x0337, 0x06d6, (s16)0xff3e, 0x0000, (s16)0xc000, 0x0000, 0xff00 } };

CourseObject s_teresa_house_entrances[5]
        = { { 0x0000, 0x0384, 0x05dc, 0x16a8, 0x0000, (s16)0x8000, 0x0000, 0x0500 },
            { 0x0000, 0x02bc, 0x05dc, 0x15e0, 0x0000, (s16)0x8000, 0x0000, 0x0500 },
            { 0x0000, 0x01f4, 0x05dc, 0x16a8, 0x0000, (s16)0x8000, 0x0000, 0x0500 },
            { 0x0000, 0x02bc, 0x05dc, 0x1770, 0x0000, (s16)0x8000, 0x0000, 0x0500 },

            { 0x0000, 0x07d0, 0x076c, 0x03b6, 0x0000, (s16)0xc000, 0x0000, 0x059c } };

CourseObject s_teresa_house_area2_star2_objects[5]
        = { { 0x0043, 0x0bb8, 0x0032, 0x0190, 0x0000, 0x0000, 0x0000, 0x0100 },
            { 0x0043, 0x0abe, 0x003c, 0x0866, 0x0000, (s16)0x9556, 0x0000, 0x0100 },
            { 0x0044, (s16)0xfbbe, (s16)0xf6a0, 0x0442, 0x0000, 0x6000, 0x0000, 0x0201 },
            { 0x010a, 0x029e, (s16)0xf72c, (s16)0xfdb2, 0x0000, (s16)0xe000, 0x0000, 0xffff },
            { 0x0043, (s16)0xfbbe, (s16)0xf6d2, 0x0442, 0x0000, 0x6000, 0x0000, 0xff03 } };

CourseObject s_teresa_house_area2_star3_objects[5]
        = { { 0x0043, 0x0bb8, 0x0032, 0x0190, 0x0000, 0x0000, 0x0000, 0x0100 },
            { 0x0043, 0x0abe, 0x003c, 0x0866, 0x0000, (s16)0x9556, 0x0000, 0x0100 },
            { 0x0044, (s16)0xfbbe, (s16)0xf6a0, 0x0442, 0x0000, 0x6000, 0x0000, 0x0201 },
            { 0x010a, 0x029e, (s16)0xf72c, (s16)0xfdb2, 0x0000, (s16)0xe000, 0x0000, 0xffff },
            { 0x0043, (s16)0xfbbe, (s16)0xf6d2, 0x0442, 0x0000, 0x6000, 0x0000, 0xff03 } };

CourseObject s_teresa_house_area2_star5_objects[5]
        = { { 0x0044, (s16)0xfbbe, (s16)0xf6a0, 0x0442, 0x0000, 0x6000, 0x0000, 0x0201 },
            { 0x010a, 0x029e, (s16)0xf72c, (s16)0xfdb2, 0x0000, (s16)0xe000, 0x0000, 0xffff },
            { 0x0043, (s16)0xfbbe, (s16)0xf6d2, 0x0442, 0x0000, 0x6000, 0x0000, 0xff03 },
            { 0x0043, 0x0bb8, 0x0032, 0x0190, 0x0000, 0x0000, 0x0000, 0x0100 },
            { 0x0043, 0x0abe, 0x003c, 0x0866, 0x0000, (s16)0x9556, 0x0000, 0x0100 } };

CourseObject s_teresa_house_area2_star6_objects[5]
        = { { 0x0043, 0x0bb8, 0x0032, 0x0190, 0x0000, 0x0000, 0x0000, 0x0100 },
            { 0x0043, 0x0abe, 0x003c, 0x0866, 0x0000, (s16)0x9556, 0x0000, 0x0100 },
            { 0x010a, 0x029e, (s16)0xf72c, (s16)0xfdb2, 0x0000, (s16)0xe000, 0x0000, 0xffff },
            { 0x0043, (s16)0xfbbe, (s16)0xf6d2, 0x0442, 0x0000, 0x6000, 0x0000, 0xff03 },
            { 0x0044, (s16)0xfbbe, (s16)0xf6a0, 0x0442, 0x0000, 0x6000, 0x0000, 0x0201 } };

CourseObject s_teresa_house_area2_star7_objects[5]
        = { { 0x0043, 0x0bb8, 0x0032, 0x0190, 0x0000, 0x0000, 0x0000, 0x0100 },
            { 0x0043, 0x0abe, 0x003c, 0x0866, 0x0000, (s16)0x9556, 0x0000, 0x0100 },
            { 0x010a, 0x029e, (s16)0xf72c, (s16)0xfdb2, 0x0000, (s16)0xe000, 0x0000, 0xffff },
            { 0x0043, (s16)0xfbbe, (s16)0xf6d2, 0x0442, 0x0000, 0x6000, 0x0000, 0xff03 },
            { 0x0044, (s16)0xfbbe, (s16)0xf6a0, 0x0442, 0x0000, 0x6000, 0x0000, 0x0201 } };

CourseArea s_teresa_house_areas[7]
        = { { (CourseObjectList*)&s_teresa_house_area0_obj_table, 0, 0x00, { 0x00, 0xcc, 0x10 } },
            { (CourseObjectList*)&s_teresa_house_area1_obj_table, 0, 0x01, { 0x01, 0x40, 0x06 } },
            { (CourseObjectList*)&s_teresa_house_area2_obj_table,
              (void*)&s_teresa_house_area2_tex_anim,
              0x04,
              { 0x01, 0x8b, 0x0c } },
            { (CourseObjectList*)&s_teresa_house_area3_obj_table, 0, 0x01, { 0x01, 0x40, 0x06 } },
            { (CourseObjectList*)&s_teresa_house_area4_obj_table, 0, 0x03, { 0x01, 0xbc, 0x02 } },
            { (CourseObjectList*)&s_teresa_house_area5_obj_table, 0, 0x01, { 0x01, 0x40, 0x06 } },
            { (CourseObjectList*)&s_teresa_house_area6_obj_table, 0, 0x01, { 0x01, 0x90, 0x01 } } };

CourseObject s_teresa_house_area2_star4_objects[6]
        = { { 0x0043, 0x0bb8, 0x0032, 0x0190, 0x0000, 0x0000, 0x0000, 0x0100 },
            { 0x0043, 0x0abe, 0x003c, 0x0866, 0x0000, (s16)0x9556, 0x0000, 0x0100 },
            { 0x0014, 0x051b, 0x0000, (s16)0xfaf9, 0x0003, 0x2000, 0x0000, 0xffff },
            { 0x0044, (s16)0xfbbe, (s16)0xf6a0, 0x0442, 0x0000, 0x6000, 0x0000, 0x0201 },
            { 0x010a, 0x029e, (s16)0xf72c, (s16)0xfdb2, 0x0000, (s16)0xe000, 0x0000, 0xffff },
            { 0x0043, (s16)0xfbbe, (s16)0xf6d2, 0x0442, 0x0000, 0x6000, 0x0000, 0xff03 } };

CourseObject s_teresa_house_area3_objects[7]
        = { { 0x0047, (s16)0xf862, 0x0320, 0x00c8, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x003a, (s16)0xfaec, 0x0000, 0x0834, 0x0000, (s16)0xe71d, 0x0000, 0xffff },
            { 0x0126, (s16)0xfa0d, 0x0000, 0x0786, 0x0000, 0x238e, 0x0000, 0xffff },
            { 0x0120, (s16)0xfa88, 0x0352, 0x012c, 0x0000, 0x4000, 0x0000, 0xffff },
            { 0x0120, (s16)0xfd44, 0x0352, (s16)0xff9c, 0x0000, (s16)0xc000, 0x0000, 0xffff },
            { 0x0120, (s16)0xfa88, 0x0352, (s16)0xfda8, 0x0000, 0x4000, 0x0000, 0xffff },
            { 0x0120, (s16)0xfd44, 0x0352, (s16)0xfd12, 0x0000, (s16)0xc000, 0x0000, 0xffff } };

CourseObject s_teresa_house_area1_objects[11]
        = { { 0x00ab, 0x0a28, 0x0320, (s16)0xfb50, 0x0000, 0x0000, 0x0000, 0xff01 },
            { 0x00ab, 0x0b54, 0x0320, (s16)0xfb50, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x00ab, 0x0c80, 0x0320, (s16)0xfb50, 0x0000, 0x0000, 0x0000, 0xff01 },
            { 0x00ab, 0x0a28, 0x0320, (s16)0xfe0c, 0x0000, (s16)0x8000, 0x0000, 0xffff },
            { 0x00ab, 0x0b54, 0x0320, (s16)0xfe0c, 0x0000, (s16)0x8000, 0x0000, 0xff01 },
            { 0x00ab, 0x0c80, 0x0320, (s16)0xfe0c, 0x0000, (s16)0x8000, 0x0000, 0xffff },
            { 0x0096, 0x0640, 0x0398, (s16)0xfce0, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x001e, 0x04b0, 0x041a, 0x0708, 0x0000, 0x0000, 0x0000, 0xff06 },
            { 0x0108, 0x080c, 0x04b0, (s16)0xfbb4, 0x0000, (s16)0xc000, 0x0000, 0xffff },
            { 0x0108, 0x080c, 0x04b0, (s16)0xfe0c, 0x0000, (s16)0xc000, 0x0000, 0xffff },
            { 0x0108, 0x0514, 0x03ce, (s16)0xfaec, 0x0000, 0x2000, 0x0000, 0xffff } };

CourseViewEntry s_teresa_house_views[21] = {
    { 0x02, 0xff, 0x028a, 0x0137, 0x189c, { 0x00, 0x00 }, (s16)0x8000, 0x0000 },
    { 0x04, 0x01, 0x0d5c, (s16)0xf768, (s16)0xfa60, { 0x00, 0x00 }, 0x0000, 0x0000 },
    { 0x04, 0xff, (s16)0xfd62, 0x0a8c, 0x012c, { 0x00, 0x00 }, 0x4000, 0x0000 },
    { 0x02, 0x01, 0x044c, 0x079e, 0x03ca, { 0x00, 0x00 }, 0x4000, 0x0000 },
    { 0x04, 0x01, 0x00d7, 0x0140, 0x0dc0, { 0x00, 0x00 }, 0x71c7, 0x0000 },
    { 0x04, 0x01, 0x0d93, 0x06a4, 0x0226, { 0x00, 0x00 }, (s16)0xc000, 0x0000 },
    { 0x04, 0x01, 0x0d8e, 0x0514, 0x049c, { 0x00, 0x00 }, (s16)0xc000, 0x0000 },
    { 0x04, 0x01, 0x0384, 0x02bc, 0x07bc, { 0x00, 0x00 }, (s16)0x8000, 0x0000 },
    { 0x04, 0x01, (s16)0xf867, 0x0320, 0x08ed, { 0x00, 0x00 }, 0x6000, 0x0000 },
    { 0x04, 0x01, (s16)0xf786, 0x0226, 0x028a, { 0x00, 0x00 }, 0x4000, 0x0000 },
    { 0x04, 0x01, (s16)0xfa24, 0x01c2, (s16)0xff1f, { 0x00, 0x00 }, (s16)0x8000, 0x0000 },
    { 0x06, 0x00, (s16)0xfc7c, 0x05dc, (s16)0xfa24, { 0x00, 0x00 }, 0x0000, 0x0000 },
    { 0x04, 0x01, 0x0514, 0x0546, (s16)0xfaec, { 0x00, 0x00 }, 0x11c7, 0x0000 },
    { 0x04, 0x01, 0x073a, 0x044c, (s16)0xfce0, { 0x00, 0x00 }, 0x4000, 0x0000 },
    { 0x04, 0x01, (s16)0xfdf8, 0x03e8, (s16)0xfad8, { 0x00, 0x00 }, 0x1c71, 0x0000 },
    { 0x04, 0x01, (s16)0xf3dd, 0x00a0, 0x1194, { 0x00, 0x00 }, 0x2000, 0x0000 },
    { 0x04, 0x01, (s16)0xff38, (s16)0xf95c, 0x00c8, { 0x00, 0x00 }, (s16)0x8000, 0x0000 },
    { 0x04, 0x01, (s16)0xf894, 0x0320, 0x08fc, { 0x00, 0x00 }, 0x6000, 0x0000 },
    { 0x04, 0x01, 0x0a5a, (s16)0xf63c, 0x047e, { 0x00, 0x00 }, 0x0000, 0x0000 },
    { 0x04, 0x01, 0x012c, 0x0960, (s16)0xfed4, { 0x00, 0x00 }, 0x4000, 0x0000 },
    { 0x04, 0x01, 0x0d93, 0x0514, 0x0190, { 0x00, 0x00 }, (s16)0xc000, 0x0000 },
};

CourseDoorEntry s_teresa_house_doors[25] = { { 0x01f4, 0x0000, 0x0802, 0x0000, 0x0100, 0x0012 },
                                       { 0x0320, 0x0000, 0x0802, (s16)0x8000, 0x1000, 0x0012 },
                                       { (s16)0xf9c0, 0x0000, (s16)0xf9f2, 0x0000, 0x6000, 0x0012 },
                                       { (s16)0xf7a4, (s16)0xff38, 0x110f, (s16)0xe000, 0x2000, 0x0012 },
                                       { 0x0802, 0x0000, 0x0546, (s16)0xc000, 0x1200, 0x0012 },
                                       { 0x05dc, 0x0000, (s16)0xffce, 0x0000, 0x1200, 0x0012 },
                                       { 0x015e, 0x0000, (s16)0xffce, 0x0000, 0x1500, 0x0012 },
                                       { (s16)0xffce, 0x0000, 0x02bc, 0x4000, 0x1600, 0x0012 },
                                       { (s16)0xffce, 0x0000, 0x05dc, 0x4000, 0x1300, 0x0012 },
                                       { 0x0802, 0x0320, 0x06a4, (s16)0xc000, 0x1200, 0x0012 },
                                       { 0x0802, 0x0320, 0x0190, (s16)0xc000, 0x1200, 0x0012 },
                                       { 0x0064, 0x0320, (s16)0xffce, 0x0000, 0x1500, 0x0012 },
                                       { (s16)0xfd12, 0x0320, 0x05aa, 0x4000, 0x1300, 0x0012 },
                                       { 0x01f4, 0x0754, 0x073a, 0x0000, 0x0400, 0x0012 },
                                       { 0x0320, 0x0754, 0x073a, (s16)0x8000, 0x4000, 0x0012 },
                                       { (s16)0xf894, 0x0000, 0x041a, (s16)0x8000, 0x6300, 0x0012 },
                                       { (s16)0xfd12, 0x0320, 0x02bc, 0x4000, 0x1300, 0x0012 },
                                       { 0x0802, 0x06a4, 0x0226, 0x4000, 0x2400, 0x0012 },
                                       { 0x05dc, 0x0320, (s16)0xffce, 0x0000, 0x1100, 0x0012 },
                                       { 0x0c80, 0x0000, 0x041a, 0x0000, 0x2200, 0x0012 },
                                       { (s16)0xf830, 0x03e8, 0x041a, 0x0000, 0x3300, 0x0012 },
                                       { (s16)0xffb5, (s16)0xf6a0, 0x11c6, 0x0000, 0x2200, 0x0012 },
                                       { (s16)0xffb5, (s16)0xf6a0, 0x0802, 0x0000, 0x2200, 0x0012 },
                                       { (s16)0xf862, (s16)0xf6a0, 0x007d, (s16)0xc000, 0x2200, 0x0012 },
                                       { 0x060e, (s16)0xf6a0, 0x0113, 0x4000, 0x2200, 0x0012 } };

CourseObject s_teresa_house_area0_objects[19]
        = { { 0x0044, 0x041a, 0x07ea, 0x09c4, 0x0000, (s16)0xa000, 0x0000, 0x0500 },
            { 0x001f, 0x0285, 0x0be9, 0x044c, 0x0000, 0x0000, 0x0000, 0xff02 },
            { 0x0098, (s16)0xfe0c, (s16)0xff38, 0x170c, 0x0000, (s16)0x8000, 0x0000, 0xffff },
            { 0x0092, 0x0898, (s16)0xff38, 0x12c0, 0x0000, 0x0000, 0x0000, 0x0000 },
            { 0x0092, 0x0190, (s16)0xff38, (s16)0xf4ac, 0x0000, 0x0000, 0x0000, 0x0000 },
            { 0x0092, 0x0708, (s16)0xff38, (s16)0xf6a0, 0x0000, 0x0000, 0x0000, 0x0000 },
            { 0x001f, 0x04b0, 0x0031, (s16)0xf448, 0x0000, 0x0000, 0x0000, 0x0a00 },
            { 0x011c, (s16)0xf286, (s16)0xff38, 0x1068, 0x0000, 0x2000, 0x0000, 0xffff },
            { 0x011c, (s16)0xf358, (s16)0xff38, 0x0f96, 0x0000, 0x2000, 0x0000, 0xffff },
            { 0x004c, 0x0753, (s16)0xff38, 0x0b0e, (s16)0xffff, 0x0000, 0x0000, 0x073a },
            { 0x004c, 0x013f, (s16)0xff38, 0x0b52, (s16)0xffff, 0x0000, 0x0000, 0x04b0 },
            { 0x004c, (s16)0xfddc, (s16)0xff38, 0x0ae9, (s16)0xffff, 0x0000, 0x0000, 0x04b1 },
            { 0x004c, (s16)0xfa35, (s16)0xff38, 0x1212, (s16)0xffff, 0x5d27, 0x0000, 0x0742 },
            { 0x0108, 0x044c, 0x015e, 0x0857, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x0108, 0x00c8, 0x015e, 0x0857, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x001e, 0x047e, 0x08da, 0x08ca, 0x0000, 0x0000, 0x0000, 0xff06 },
            { 0x0031, 0x0096, 0x0c80, 0x012c, 0x0000, 0x0000, 0x0000, 0x00fc },
            { 0x0031, 0x01c2, 0x0c80, 0x012c, 0x0000, 0x0000, 0x0000, 0x0017 },
            { 0x0031, (s16)0xf47a, 0x044c, 0x14b4, 0x0000, 0x6000, 0x0000, 0x00f3 } };

CourseObject s_teresa_house_area2_objects[22]
        = { { 0x0048, (s16)0xff42, (s16)0xf66e, 0x00be, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x0049, 0x0af0, 0x0320, 0x073a, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x00e7, (s16)0xf49a, (s16)0xff38, 0x14a6, 0x0857, (s16)0xe000, (s16)0xffff, 0x0000 },
            { 0x00d2, 0x0b54, 0x0000, (s16)0xfb82, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x00d2, 0x0b54, 0x0000, (s16)0xfbe6, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x00d2, 0x0b54, 0x0000, (s16)0xfc4a, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x00d2, 0x0b54, 0x0000, (s16)0xfcae, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x00d2, 0x0b54, 0x0000, (s16)0xfd12, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x00d2, 0x0b54, 0x0000, (s16)0xfd76, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x00d2, 0x0b54, 0x0000, (s16)0xfdda, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x00d2, 0x0b54, 0x0000, (s16)0xfe3e, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x00d2, 0x0b54, 0x0000, (s16)0xfea2, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x0096, (s16)0xf768, (s16)0xffb0, 0x1388, 0x0000, 0x0000, 0x0000, 0xffff },
            { 0x00fe, 0x0cf8, (s16)0xf5d8, (s16)0xfbb4, 0x0000, (s16)0xe000, 0x0000, 0x1004 },
            { 0x011f, 0x0960, 0x0429, 0x0348, 0x0000, (s16)0x8000, 0x0000, 0xffff },
            { 0x011f, 0x0af0, 0x0429, 0x03c0, 0x0000, (s16)0x8000, 0x0000, 0xffff },
            { 0x002c, (s16)0xf60a, (s16)0xf6a0, 0x0672, 0x0000, 0x0000, 0x0000, 0x2007 },
            { 0x00fe, 0x0cf8, (s16)0xf5d8, (s16)0xfbb4, 0x0000, (s16)0xe000, 0x0000, 0x0004 },
            { 0x00fe, 0x07d9, (s16)0xf4ac, 0x064a, 0x0000, (s16)0x8000, 0x0000, 0x0204 },
            { 0x001e, 0x0ce4, 0x04e2, 0x00b4, 0x0000, 0x0000, 0x0000, 0xff06 },
            { 0x011c, (s16)0xf60a, (s16)0xf6a0, 0x0672, 0x00b6, 0x0000, 0x0000, 0xffff },
            { 0x00fe, 0x07d9, (s16)0xf4ac, 0x064a, 0x0000, (s16)0x8000, 0x0000, 0x1204 } };

const fx32 s_teresa_house_area2_tex_anim_translations[91]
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

CLPSBlock448 s_teresa_house_clps = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    54,
    { { CLPS_W0(0, 0, 3, CLPS_NO_VIEW, 0, CLPS_WATER), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 4, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 12, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 15, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 11, 16, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 10, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 10, 16, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(17, 0, 12, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 10, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(17, 0, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 19, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_ONLY), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 2, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, 2, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 4, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, 14, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 12, 14, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, 12, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, 13, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 11, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 11, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, 9, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, 11, 6, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, 9, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 9, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 10, 10, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, 1, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 4, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 5, 8, 0, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, CLPS_NO_VIEW, 0, CLPS_CAMERA_ONLY), CLPS_NO_PATH },
      { CLPS_W0(0, 3, 5, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 8, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 17, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, 8, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, 17, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 2, 4, 18, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 5, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 6, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 20, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 0, 7, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 5, 7, 8, 0), CLPS_NO_PATH },
      { CLPS_W0(0, 0, 4, 7, 8, 0), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};
