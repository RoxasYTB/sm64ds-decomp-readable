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

extern const BTA_File *gFaceDemoBtaSets[3][3];
extern const BTA_File gFaceDemoBlendMarioBta;
extern const BTA_File gFaceDemoBlendMarioFBta;
extern const BTA_File gFaceDemoBlendYoshiBta;
extern const BTA_File gFaceDemoMarioBta;
extern const BTA_File gFaceDemoWaitMarioBta;
extern const BTA_File gFaceDemoWaitYoshiBta;
extern const BTA_File gFaceDemoYoshiBta;
extern const Ov007CornerPair gScreenBlendColorsFrom[3];
extern const Ov007CornerPair gScreenBlendColorsTo[3];
extern const int gFaceDemoAnimSlots[5][3];
extern const int gFaceDemoModelSlots[2];
extern char gFaceDemoEyeLMaterialName[];
extern char gFaceDemoEyeRMaterialName[];
extern char gFaceDemoMarioEyeLMaterialName[];
extern char gFaceDemoMarioEyeRMaterialName[];
extern char gFaceDemoNoseMaterialName[];
extern u16 gFaceDemoBlendYoshiBtaRotations[];
extern u16 gFaceDemoMarioBtaRotations[];
extern u16 gFaceDemoWaitMarioBtaRotations[];
extern u16 gFaceDemoWaitYoshiBtaRotations[];
extern u16 gFaceDemoYoshiBtaRotations[];

void FigureScene_Create(void);
void FigureScene_Destroy(void);
void FigureScene_SetScreenBlend(int t);

#ifdef __cplusplus
}
#endif

Ov007Model *FigureScene_LoadModel(int figureIndex, int stage);

#endif
