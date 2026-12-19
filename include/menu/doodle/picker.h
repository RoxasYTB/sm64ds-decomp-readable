#ifndef OV007_PICKER_H
#define OV007_PICKER_H

#include "base_types.h"
#include "menu/doodle/stroke_path.h"
#include "menu/doodle/spring.h"

struct Ov007Camera;

#define PICKER_MAIN_INTRO        1
#define PICKER_MAIN_DRAW         2
#define PICKER_MAIN_DRAWN        3
#define PICKER_MAIN_FADE_TO_EDIT 5
#define PICKER_DISPLAY_SHOW      5
#define PICKER_DISPLAY_IDLE      8

#define PICKER_MODE_MOVE 0
#define PICKER_MODE_DRAG 1
#define PICKER_MODE_LINK 2

#define PICKER_APPEND_REJECTED 0
#define PICKER_APPEND_ADDED    1
#define PICKER_APPEND_FULL     2
#define PICKER_COMMIT_NOTHING  0
#define PICKER_COMMIT_OK       1
#define PICKER_COMMIT_LAST     2

#define PICKER_LINK_UNSET 0xffff

#define PICKER_SPRING_LIST_STIFFNESS      0
#define PICKER_SPRING_LIST_DAMPING        1
#define PICKER_SPRING_POINT_STIFFNESS     2
#define PICKER_SPRING_POINT_DAMPING       3
#define PICKER_SPRING_ENDLINK_STIFFNESS   4
#define PICKER_SPRING_ENDLINK_DAMPING     5

#define PICKER_JITTER_SET        0
#define PICKER_JITTER_ADD        1
#define PICKER_JITTER_FROM_REST  2

#define SCALE_ANIM_RESET         0
#define SCALE_ANIM_JITTER        1
#define SCALE_ANIM_SWELL         2
#define SCALE_ANIM_WOBBLE        3
#define SCALE_ANIM_JITTER_BURSTS 4
#define MOVE_ANIM_STILL          0
#define MOVE_ANIM_SWAY_X         1
#define MOVE_ANIM_SWAY_Y         2
#define MOVE_ANIM_CIRCLE         3
#define MOVE_ANIM_CIRCLE_BACK    4
#define MOVE_ANIM_SCATTER        6

typedef struct Ov007PickerParams {
    int pointMass;
    int damping;
    int minLen;
    int maxLen;
    int minTurn;
    int word14;

    int mergeAngle;

    int closeFactor;
} Ov007PickerParams;

typedef char Ov007PickerParams_size_must_be_0x20[sizeof(Ov007PickerParams) == 0x20 ? 1 : -1];

typedef struct Ov007Picker {
    int word00;
    int mode;

    int groupCount;
    int maxGroups;
    int maxPoints;

    int totalPoints;

    const int *springConstants;
    const Ov007PickerParams *params;
    Ov007StrokePath *path;

    VecFx32 *pathPoints;

    VecFx32 **groupPoints;
    VecFx32 **groupPointCopies;
    int word30;
    Ov007Link ***groupLinks;
    Ov007StrokePath **groups;
    Ov007PointList **pointLists;

    Ov007Link **headLinks;
    Ov007Link **tailLinks;
    u16 *headLinkGroups;
    u16 *tailLinkGroups;
    u16 *headLinkPoints;
    u16 *tailLinkPoints;
    int hitGroup;
    int hitIndex;
    VecFx32 hitOffset;
    Ov007Follower *posPoint;
    VecFx32 pos;

    VecFx32 restPos;

    VecFx32 posOffset;
    Ov007Follower *anchorPoint;

    VecFx32 anchorPos;
    Ov007Link *link;
    struct Ov007Camera *camera;

    int limitGroup;
    int limitIndex;
    s16 limitFraction;

    VecFx32 boundsMin;
    VecFx32 boundsMax;
#ifdef __cplusplus
    int AdvanceDrawLimit(int x);
    void UpdateClampBounds();
#endif
} Ov007Picker;

typedef char Ov007Picker_size_must_be_0xd0[sizeof(Ov007Picker) == 0xd0 ? 1 : -1];
typedef char Ov007Picker_camera_must_be_at_0xa8[(int)&((Ov007Picker *)0)->camera == 0xa8 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif

struct Ov007Camera;

void Picker_DrawToLimit(Ov007Picker *picker, int half, int a2, int a3);
int Picker_PullToward(Ov007Picker *picker, VecFx32 *target, int pull, int snapRadius, int reach,
                        int scale);
void Picker_MoveGrab(Ov007Picker *picker, VecFx32 *src);
void Picker_MeasureBlendedLinks(Ov007Picker *picker, int idx, int t);
void Picker_MeasureGroupLinks(Ov007Picker *picker, int idx, int flag);
void Picker_MeasureAllLinks(Ov007Picker *picker, int flag);
void Picker_MeasureRestLinks(Ov007Picker *picker, int idx, int flag);
void Picker_MeasureAllRestLinks(Ov007Picker *picker, int flag);
int Picker_CommitStroke(Ov007Picker *picker);
int Picker_AppendPoint(Ov007Picker *picker, int x, int y, int progress);
void Picker_Destroy(Ov007Picker *picker);
void Picker_Clear(Ov007Picker *picker, int flag);
void Picker_CommitStrokeAt(Ov007Picker *picker, int idx);
void Picker_FreeGroup(Ov007Picker *picker, int idx);
void Picker_BuildGroup(Ov007Picker *picker, int idx);
void Picker_LoadDrawing(Ov007Picker *picker, int count, const int *pointCounts,
                         const void *xCoords, const void *yCoords,
                         const int *const *progressThresholds, int mode);
Ov007Picker *Picker_Create(int maxGroups, int maxPoints, int pathCapacity, struct Ov007Camera *camera, const Ov007PickerParams *params, const int *springConstants);

#ifdef __cplusplus
}
#endif

#endif
