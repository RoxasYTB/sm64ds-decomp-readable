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

extern Ov007MeshMaterial gMeshMaterialTemplates[2];
extern Ov007MeshParams gMeshTemplate;
extern Ov007MeshWaveParams gMeshWaveTemplate;
extern Ov007SwingParams gMeshSwingTemplate;
extern VecFx32 gMeshDrawOrigin;
extern u8 gMeshMaterialTextureIds[];

void MeshScene_Create(void);
void MeshScene_Destroy(void);
void MeshScene_Update(void);

#ifdef __cplusplus
}
#endif

void MeshScene_BindSwing(Ov007Camera *camera, int idx);
void MeshScene_Draw(void);
void MeshScene_Poke(int x, int y, int strength);

#endif
