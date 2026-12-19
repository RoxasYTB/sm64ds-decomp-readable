#ifndef DSMT_TITLE_H
#define DSMT_TITLE_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "menu/gfx3d/figure_model.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int gOpeningTouchTick;
extern int gOpeningRiseTick;

void TitleRestart_Enter(void);
void TitleRestart_Update(void);
void Title_DrawScreenSprites(void);
int Title_GetGrowthEase(int frame, int *out);
void Title_GetZoomTarget(VecFx32 *out, fx32 *distance);
void Title_HoldAnims(void);
void Title_OnFadedIn(void);
void Title_OnLeaveFaded(void);
void Title_OpeningFigureHook(Ov007Figure *figure);
void Title_ResetPanels(void);
void Title_StartModelAnim(int anim, int startFrame, int fadeFrames);
void Title_Update(void);
void Title_UpdateDialog(void);
void Title_UpdateGrow(void);
int Title_UpdateGrowthEase(void);
void Title_UpdateIdle(void);
void Title_UpdateLeave(void);
void Title_UpdateOpening(void);
void Title_UpdateReturn(void);
void Title_UpdateSettings(void);
void Title_UpdateShortOpening(void);
void Title_UpdateWait(void);
void Title_UpdateZoom(void);

#ifdef __cplusplus
}
#endif

void Title_DrawModels(void);
void Title_Enter(void);

#endif
