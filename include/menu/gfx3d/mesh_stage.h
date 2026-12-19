#ifndef DSMT_MESH_SCENE_H
#define DSMT_MESH_SCENE_H

#include "base_types.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/menu_mesh.h"
#include "menu/core/swing_state.h"
#include "nitro/fx/fx_types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern MenuMeshMaterial g_mesh_material_templates[2];
extern MenuMeshParams g_mesh_template;
extern MenuMeshWaveParams g_mesh_wave_template;
extern MenuSwingParams g_mesh_swing_template;
extern VecFx32 g_mesh_draw_origin;
extern u8 g_mesh_material_texture_ids[];

void mesh_scene_create(void);
void mesh_scene_destroy(void);
void mesh_scene_update(void);

#ifdef __cplusplus
}
#endif

void mesh_scene_bind_swing(MenuCamera* camera, int idx);
void mesh_scene_draw(void);
void mesh_scene_poke(int x, int y, int strength);

#endif
