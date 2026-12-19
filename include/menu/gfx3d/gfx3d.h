#ifndef DSMT_G3D_H
#define DSMT_G3D_H

#include "base_types.h"
#include "engine/animation/bone_anim_file.h"
#include "engine/model/model_file.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/menu_light.h"
#include "menu/gfx3d/menu_mesh.h"
#include "menu/gfx3d/menu_model.h"
#include "nitro/fx/fx_types.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "engine/animation/texture_pattern_anim_file.h"

struct Vector316;

#ifdef __cplusplus
extern "C" {
#endif

extern VecFx32 g_light_default_source;

void anim_player_free(void* anim_player);
void camera_apply_preset(int preset);
MenuCamera* camera_create(void);
void camera_destroy(MenuCamera* cam);
void camera_frame_item_views(void);
void camera_place_eye_on_orbit(MenuCamera* cam);
void camera_reset(MenuCamera* cam);
void camera_step_tweens(MenuCamera* cam);
void camera_unproject(MenuCamera* camera, int screen_x, int screen_y, int depth, VecFx32* out);
MenuLight* light_create(GXLightId id);
void light_free(void* block);
void light_load(MenuLight* light);
void light_update_direction(MenuLight* light);
MenuMeshMaterial* mesh_material_create(MenuMeshMaterial* src);
void mesh_compute_face_normals(
        struct Vector316* out,
        int cell_columns,
        int cell_rows,
        const VecFx32* points,
        s16 cell_width,
        s16 cell_height
);
MenuMesh* mesh_create(int columns, int rows, int width, MenuMeshParams* params);
void mesh_draw(MenuMesh* mesh, MenuMeshMaterial* mat, VecFx32* pos, int scale_z, int smooth);
void mesh_push(MenuMesh* mesh, int i, int j, int strength);
void mesh_step_springs(MenuMesh* mesh, int shift);
void mesh_sum_point_normal(s16* sum, s16* face_normals, int cell_columns, int cell_rows, int x, int y);
void mesh_update_normals(MenuMesh* mesh);
void model_bind_bone_anims(MenuModel* model, struct BCAFile** files, int n);
void model_bind_tex_pattern_anims(MenuModel* m, struct BTPFile** files, int n);
void model_bind_tex_srt_anims(MenuModel* model, struct BTAFile** files, int n);
void model_build_matrix(MenuModel* model, Mat4x3* other);
MenuModel* model_create(struct BMDFile* file, int flags);
void model_cross_fade_bone_anim(MenuModel* model, int i, int start_frame, int fade_frames);
void model_init(MenuModel* self);
void model_reset_placement(MenuModel* model);
void model_set_light_mask(MenuModel* self, unsigned int lights);
void model_start_bone_anim(MenuModel* model, int i, int start_frame);
void model_start_tex_pattern_anim(MenuModel* model, int i, int start_frame);
void model_start_tex_srt_anim(MenuModel* model, int i, int start_frame);

#ifdef __cplusplus
}
#endif

void camera_load(int mode);
void camera_project(MenuCamera* camera, void* world_pos, int* out_x, int* out_y);
void mesh_destroy(MenuMesh* mesh);
void mesh_emit_flat(
        VecFx32* points, struct Vector316* face_normals, s32 cell_columns, s32 cell_rows, s32 shift
);
void mesh_emit_smooth(
        VecFx32* points,
        struct Vector316* normals,
        s32* tex_offset_s,
        s32* tex_offset_t,
        s32 cell_columns,
        s32 cell_rows,
        s32 tex_s,
        s32 tex_t,
        s32 tex_step_s,
        s32 tex_step_t,
        s32 tex_scale_s,
        s32 tex_scale_t,
        s32 shift
);
void model_blend_pose(MenuModel* m);
void model_destroy(MenuModel* model);
void model_render(MenuModel* model);
void model_step_anims(MenuModel* self);
void model_update(MenuModel* self, void* other);
void camera_load_projection(MenuCamera* cam);

#endif
