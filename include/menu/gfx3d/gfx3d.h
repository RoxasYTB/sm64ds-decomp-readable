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

struct Vector3_16;

#ifdef __cplusplus
extern "C" {
#endif

extern VecFx32 gLightDefaultSource;

void AnimPlayer_Free(void *animPlayer);
void Camera_ApplyPreset(int preset);
Ov007Camera *Camera_Create(void);
void Camera_Destroy(Ov007Camera *cam);
void Camera_FrameItemViews(void);
void Camera_PlaceEyeOnOrbit(Ov007Camera *cam);
void Camera_Reset(Ov007Camera *cam);
void Camera_StepTweens(Ov007Camera *cam);
void Camera_Unproject(Ov007Camera *camera, int screenX, int screenY, int depth, VecFx32 *out);
Ov007Light *Light_Create(GXLightId id);
void Light_Free(void *block);
void Light_Load(Ov007Light *light);
void Light_UpdateDirection(Ov007Light *light);
Ov007MeshMaterial *MeshMaterial_Create(Ov007MeshMaterial *src);
void Mesh_ComputeFaceNormals(struct Vector3_16 *out, int cellColumns, int cellRows, const VecFx32 *points, s16 cellWidth, s16 cellHeight);
Ov007Mesh *Mesh_Create(int columns, int rows, int width, Ov007MeshParams *params);
void Mesh_Draw(Ov007Mesh *mesh, Ov007MeshMaterial *mat, VecFx32 *pos, int scaleZ, int smooth);
void Mesh_Push(Ov007Mesh *mesh, int i, int j, int strength);
void Mesh_StepSprings(Ov007Mesh *mesh, int shift);
void Mesh_SumPointNormal(s16 *sum, s16 *faceNormals, int cellColumns, int cellRows, int x, int y);
void Mesh_UpdateNormals(Ov007Mesh *mesh);
void Model_BindBoneAnims(Ov007Model *model, struct BCA_File **files, int n);
void Model_BindTexPatternAnims(Ov007Model *m, struct BTP_File **files, int n);
void Model_BindTexSrtAnims(Ov007Model *model, struct BTA_File **files, int n);
void Model_BuildMatrix(Ov007Model *model, Matrix4x3 *other);
Ov007Model *Model_Create(struct BMD_File *file, int flags);
void Model_CrossFadeBoneAnim(Ov007Model *model, int i, int startFrame, int fadeFrames);
void Model_Init(Ov007Model *self);
void Model_ResetPlacement(Ov007Model *model);
void Model_SetLightMask(Ov007Model *self, unsigned int lights);
void Model_StartBoneAnim(Ov007Model *model, int i, int startFrame);
void Model_StartTexPatternAnim(Ov007Model *model, int i, int startFrame);
void Model_StartTexSrtAnim(Ov007Model *model, int i, int startFrame);

#ifdef __cplusplus
}
#endif

void Camera_Load(int mode);
void Camera_Project(Ov007Camera *camera, void *worldPos, int *outX, int *outY);
void Mesh_Destroy(Ov007Mesh *mesh);
void Mesh_EmitFlat(VecFx32 *points, struct Vector3_16 *faceNormals, s32 cellColumns, s32 cellRows, s32 shift);
void Mesh_EmitSmooth(VecFx32 *points, struct Vector3_16 *normals, s32 *texOffsetS, s32 *texOffsetT, s32 cellColumns, s32 cellRows, s32 texS, s32 texT, s32 texStepS, s32 texStepT, s32 texScaleS, s32 texScaleT, s32 shift);
void Model_BlendPose(Ov007Model *m);
void Model_Destroy(Ov007Model *model);
void Model_Render(Ov007Model *model);
void Model_StepAnims(Ov007Model *self);
void Model_Update(Ov007Model *self, void *other);
void Camera_LoadProjection(Ov007Camera *cam);

#endif
