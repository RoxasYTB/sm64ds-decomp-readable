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
Ov007Camera* camera_create(void);
void camera_destroy(Ov007Camera* cam);
void camera_frame_item_views(void);
void camera_place_eye_on_orbit(Ov007Camera* cam);
void camera_reset(Ov007Camera* cam);
void camera_step_tweens(Ov007Camera* cam);
void camera_unproject(Ov007Camera* camera, int screen_x, int screen_y, int depth, VecFx32* out);
Ov007Light* light_create(GXLightId id);
void light_free(void* block);
void light_load(Ov007Light* light);
void light_update_direction(Ov007Light* light);
Ov007MeshMaterial* mesh_material_create(Ov007MeshMaterial* src);
void mesh_compute_face_normals(
        struct Vector316* out,
        int cell_columns,
        int cell_rows,
        const VecFx32* points,
        s16 cell_width,
        s16 cell_height
);
Ov007Mesh* mesh_create(int columns, int rows, int width, Ov007MeshParams* params);
void mesh_draw(Ov007Mesh* mesh, Ov007MeshMaterial* mat, VecFx32* pos, int scale_z, int smooth);
void mesh_push(Ov007Mesh* mesh, int i, int j, int strength);
void mesh_step_springs(Ov007Mesh* mesh, int shift);
void mesh_sum_point_normal(s16* sum, s16* face_normals, int cell_columns, int cell_rows, int x, int y);
void mesh_update_normals(Ov007Mesh* mesh);
void model_bind_bone_anims(Ov007Model* model, struct BCAFile** files, int n);
void model_bind_tex_pattern_anims(Ov007Model* m, struct BTPFile** files, int n);
void model_bind_tex_srt_anims(Ov007Model* model, struct BTAFile** files, int n);
void model_build_matrix(Ov007Model* model, Matrix4x3* other);
Ov007Model* model_create(struct BMDFile* file, int flags);
void model_cross_fade_bone_anim(Ov007Model* model, int i, int start_frame, int fade_frames);
void model_init(Ov007Model* self);
void model_reset_placement(Ov007Model* model);
void model_set_light_mask(Ov007Model* self, unsigned int lights);
void model_start_bone_anim(Ov007Model* model, int i, int start_frame);
void model_start_tex_pattern_anim(Ov007Model* model, int i, int start_frame);
void model_start_tex_srt_anim(Ov007Model* model, int i, int start_frame);

#ifdef __cplusplus
}
#endif

void camera_load(int mode);
void camera_project(Ov007Camera* camera, void* world_pos, int* out_x, int* out_y);
void mesh_destroy(Ov007Mesh* mesh);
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
void model_blend_pose(Ov007Model* m);
void model_destroy(Ov007Model* model);
void model_render(Ov007Model* model);
void model_step_anims(Ov007Model* self);
void model_update(Ov007Model* self, void* other);
void camera_load_projection(Ov007Camera* cam);

#endif
