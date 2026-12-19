#ifndef DSMT_FIGURE_SCENE_H
#define DSMT_FIGURE_SCENE_H

#include "base_types.h"
#include "menu/gfx3d/menu_model.h"
#include "engine/animation/texture_srt_anim_file.h"

typedef struct Ov007CornerPair {
    u16 outer;
    u16 inner;
} Ov007CornerPair;

#ifdef __cplusplus
extern "C" {
#endif

extern const BTAFile* g_face_demo_bta_sets[3][3];
extern const BTAFile g_face_demo_blend_mario_bta;
extern const BTAFile g_face_demo_blend_mario_f_bta;
extern const BTAFile g_face_demo_blend_yoshi_bta;
extern const BTAFile g_face_demo_mario_bta;
extern const BTAFile g_face_demo_wait_mario_bta;
extern const BTAFile g_face_demo_wait_yoshi_bta;
extern const BTAFile g_face_demo_yoshi_bta;
extern const Ov007CornerPair g_screen_blend_colors_from[3];
extern const Ov007CornerPair g_screen_blend_colors_to[3];
extern const int g_face_demo_anim_slots[5][3];
extern const int g_face_demo_model_slots[2];
extern char g_face_demo_eye_l_material_name[];
extern char g_face_demo_eye_r_material_name[];
extern char g_face_demo_mario_eye_l_material_name[];
extern char g_face_demo_mario_eye_r_material_name[];
extern char g_face_demo_nose_material_name[];
extern u16 g_face_demo_blend_yoshi_bta_rotations[];
extern u16 g_face_demo_mario_bta_rotations[];
extern u16 g_face_demo_wait_mario_bta_rotations[];
extern u16 g_face_demo_wait_yoshi_bta_rotations[];
extern u16 g_face_demo_yoshi_bta_rotations[];

void figure_scene_create(void);
void figure_scene_destroy(void);
void figure_scene_set_screen_blend(int t);

#ifdef __cplusplus
}
#endif

Ov007Model* figure_scene_load_model(int figure_index, int stage);

#endif
