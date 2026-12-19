#ifndef DSMT_PICKER_H
#define DSMT_PICKER_H

#include "base_types.h"
#include "engine/math/matrix_2d.h"
#include "menu/doodle/picker.h"
#include "menu/doodle/spring.h"
#include "menu/doodle/stroke_path.h"
#include "menu/core/transition_state.h"
#include "nitro/fx/fx_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void Follower_Clear(Ov007Follower *follower);
Ov007Follower *Follower_Create(VecFx32 *target, int mass);
void Follower_Free(void *block);
void Follower_IntegrateXY(Ov007Follower *follower, int damping, int shift);
void Follower_IntegrateXYZ(Ov007Follower *follower, int damping, int shift);
void Follower_IntegrateZ(Ov007Follower *follower, int damping, int shift);
int Follower_PullToward(Ov007Follower *follower, VecFx32 *target, int pull, int reach, int snapRadius);
void Grid_BindLinks(Ov007Grid *grid);
void Grid_Clear(Ov007Grid *grid);
Ov007Grid *Grid_Create(int springMode, int columns, int rows, int pointMass);
void Grid_Destroy(Ov007Grid *grid);
void Grid_IntegrateZ(Ov007Grid *grid, int damping, int shift);
void Grid_StepSprings(Ov007Grid *grid, int stiffness, int damping);
Ov007Link *Link_Create(void);
void Link_Clear(void *link);
void Link_Free(void *block);
void Link_Connect(Ov007Link *link, Ov007Follower *from, Ov007Follower *to);
void Link_SpringToLength(Ov007Link *link, int stiffness, int damping);
void Link_SpringToOffset(Ov007Link *link, int stiffness, int damping);
void Link_SpringXY(Ov007Link *link, int stiffness, int damping);
void Link_SpringZ(Ov007Link *link, int stiffness, int damping);
void PickerDraw_Enter(void);
void PickerDraw_Update(void);
void PickerEntry_Update(void);
void PickerExit_Update(void);
void PickerShow_Enter(void);
int Picker_CountPoints(Ov007Picker *picker);
void Picker_DrawAll(Ov007Picker *self, int halfWidth, int color, int alpha, int unused);
void Picker_DrawHighlighted(Ov007Picker *self, int halfWidth, int color, int alpha, int highlighted, unsigned short highlightColor, int highlightAlpha);
void Picker_GetCenter(Ov007Picker *self, VecFx32 *out);
void Picker_Grab(Ov007Picker *self, VecFx32 *target, int flag);
void Picker_JitterLinks(Ov007Picker *self, int mode, int percent, int rangeX, int rangeY, int scale);
void Picker_RebuildLinks(Ov007Picker *picker);
void Picker_Reset(Ov007Picker *picker);
void Picker_ResetPoints(Ov007Picker *picker);
void Picker_ScaleLinkDirs(struct Ov007Picker *self, int scaleX, int scaleY);
void Picker_Simulate(Ov007Picker *self, int shift);
void Picker_SnapshotRest(Ov007Picker *picker);
int Picker_SumProgress(Ov007Picker *self);
void Picker_TieGroupEnds(Ov007Picker *picker);
void Picker_TransformRest(Ov007Picker *self, struct Matrix2x2 *matrix);
void PointList_BindLinks(Ov007PointList *list);
void PointList_Clear(Ov007PointList *list);
Ov007PointList *PointList_Create(int springMode, int count, int pointMass, int flags);
void PointList_Destroy(Ov007PointList *pointList);
void PointList_Integrate(Ov007PointList *list, int damping, int shift);
void PointList_RemeasureLinks(Ov007PointList *list);
void PointList_SetRestFromPoints(Ov007PointList *list, VecFx32 *rest);
void PointList_StepSprings(Ov007PointList *list, int stiffness, int damping);
int StrokePath_AcceptsPoint(Ov007StrokePath *path, const VecFx32 *point, const VecFx32 *last, int minLen, int maxLen);
int StrokePath_AppendPoint(Ov007StrokePath *path, int x, int y, int minLen, int maxLen, int minTurn);
void StrokePath_Clear(Ov007StrokePath *strokePath);
Ov007StrokePath *StrokePath_CopyRange(Ov007StrokePath *src, int start, int end);
Ov007StrokePath *StrokePath_Create(int representation, int capacity, int flags);
void StrokePath_Destroy(Ov007StrokePath *path);
int StrokePath_GetLength(Ov007StrokePath *path);
void StrokePath_Init(Ov007StrokePath *path);
int StrokePath_IsGentleTurn(Ov007StrokePath *path, int pointIndex, int maxDegrees);
void StrokePath_RemovePoint(Ov007StrokePath *path, int idx);
void StrokePath_Straighten(Ov007StrokePath *path, int minTurn);
void StrokePath_UpdateExtrema(Ov007StrokePath *path);
void StrokePath_UpdateSegment(Ov007StrokePath *path, int n);
void StrokePath_UpdateSegments(Ov007StrokePath *path);
void Stroke_DrawRibbon(int count, VecFx32 *points, int halfWidth, int lastFraction);
void Stroke_SetPolygonStyle(int color, int alpha);

#ifdef __cplusplus
}
#endif

void PickerExit_Enter(void);
void PickerShow_PickAnims(int cycle, int cycleTick, int *scaleAnim, int *moveAnim);
void PickerShow_Update(void);

#endif
