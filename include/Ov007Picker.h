#ifndef OV007_PICKER_H
#define OV007_PICKER_H

#include "types.h"
#include "Ov007StrokePath.h"
#include "Ov007Spring.h"

/* Reconstructed names and layout, not an original class identity. */

/* The overlay's 0xd8-byte camera (Camera_Create), defined in
 * Ov007Camera.h. Only a pointer is held here, so the tag stays incomplete. */
struct Ov007Camera;

/* The picker scene's states (dsmt_picker_scene.cpp), as the menu requests and tests
 * them: its main machine, then its display machine. */
#define PICKER_MAIN_INTRO        1
#define PICKER_MAIN_DRAW         2
#define PICKER_MAIN_DRAWN        3
#define PICKER_MAIN_FADE_TO_EDIT 5
#define PICKER_DISPLAY_SHOW      5
#define PICKER_DISPLAY_IDLE      8

/* Ov007Picker::mode (Picker_Grab, Picker_MoveGrab, Picker_Simulate). */
#define PICKER_MODE_MOVE 0
#define PICKER_MODE_DRAG 1
#define PICKER_MODE_LINK 2

/* Picker_AppendPoint's results, and Picker_CommitStroke's. */
#define PICKER_APPEND_REJECTED 0 /* the path refused the point */
#define PICKER_APPEND_ADDED    1
#define PICKER_APPEND_FULL     2 /* the picker's point budget is used up */
#define PICKER_COMMIT_NOTHING  0
#define PICKER_COMMIT_OK       1
#define PICKER_COMMIT_LAST     2 /* this commit used the last group */

/* An unset headLinkGroups / tailLinkGroups / headLinkPoints / tailLinkPoints entry. */
#define PICKER_LINK_UNSET 0xffff

/* The six words of Ov007Picker::springConstants, as (stiffness, damping) pairs. */
#define PICKER_SPRING_LIST_STIFFNESS      0 /* PointList_StepSprings per point list */
#define PICKER_SPRING_LIST_DAMPING        1
#define PICKER_SPRING_POINT_STIFFNESS     2 /* Link_SpringXY per groupLinks entry */
#define PICKER_SPRING_POINT_DAMPING       3
#define PICKER_SPRING_ENDLINK_STIFFNESS   4 /* Link_SpringXY per headLinks/tailLinks entry */
#define PICKER_SPRING_ENDLINK_DAMPING     5

/* Picker_JitterLinks' modes (0 sets dir to the offset); the picker scene
 * (dsmt_picker_scene.cpp) defines the same two. */
#define PICKER_JITTER_SET        0
#define PICKER_JITTER_ADD        1
#define PICKER_JITTER_FROM_REST  2

/* The picker scene's scale and move animations (PickerShow_PickAnims picks
 * them; dsmt_picker_scene.cpp defines the same). */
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

/* The 0x20-byte picker parameters, gPickerParams
 * (PickerScene_Create passes it to Picker_Create). */
typedef struct Ov007PickerParams {
    int pointMass; /* 0x00: Q12, each group's points (PointList_Create) */
    int damping;   /* 0x04: Follower_IntegrateXY's damping for every point */
    int minLen;    /* 0x08: pixels between appended points (Picker_AppendPoint) */
    int maxLen;    /* 0x0c */
    int minTurn;   /* 0x10: degrees; a gentler turn drops the point */
    int word14;    /* 0x14: no reader found */
    /* 0x18: degrees; StrokePath_Straighten drops each point whose segment
     * turns by less than it (StrokePath_IsGentleTurn), and a negative value
     * keeps every point (Picker_CommitStrokeAt) */
    int mergeAngle;
    /* 0x1c: Q12; a group closes when its ends are within its length times
     * this (Picker_BuildGroup) */
    int closeFactor;
} Ov007PickerParams;

typedef char Ov007PickerParams_size_must_be_0x20[sizeof(Ov007PickerParams) == 0x20 ? 1 : -1];

/* The 0xd0-byte touch picker that Picker_Create allocates and
 * Picker_Reset resets. The player draws a stroke into `path`. Each
 * committed stroke becomes a group: a point list joined by spring links,
 * which Picker_Simulate steps toward `pos`. */
typedef struct Ov007Picker {
    int word00; /* 0x00: no reader found */
    int mode;   /* 0x04: Picker_Grab switches on it (0 move, 1 drag, 2 link) */
    /* 0x08: committed strokes. Picker_CommitStroke commits the stroke as
     * group groupCount and counts it, Picker_Clear clears it */
    int groupCount;
    int maxGroups; /* 0x0c: Picker_CommitStroke stops committing at it */
    int maxPoints; /* 0x10: Picker_AppendPoint stops appending at it */
    /* 0x14, medium confidence: Picker_LoadDrawing seeds it with
     * Picker_CountPoints's point total over the stroke and every group. Undo
     * and redo take a group's capacity out or put it back */
    int totalPoints;
    /* 0x18: three (stiffness, damping) pairs that Picker_Simulate hands
     * to the spring steps: [0..1] PointList_StepSprings per point list, [2..3]
     * Link_SpringXY per groupLinks entry, [4..5] the same for
     * headLinks/tailLinks. One six-int row of gPickerSpringSets
     * (PickerScene_UpdatePicker) */
    int *springConstants;
    Ov007PickerParams *params; /* 0x1c */
    Ov007StrokePath *path;     /* 0x20: the stroke being drawn (StrokePath_Create) */
    /* 0x24: the path's points; Picker_AppendPoint unprojects each appended
     * point into it through `camera` */
    VecFx32 *pathPoints;
    /* 0x28: per group, the points unprojected through camera
     * (Picker_BuildGroup); the springs move them */
    VecFx32 **groupPoints;
    VecFx32 **groupPointCopies;  /* 0x2c: per group, the rest copy of groupPoints */
    int word30;                  /* 0x30: Picker_Create clears it; no reader found */
    Ov007Link ***groupLinks;     /* 0x34: per group, one link per point from posPoint */
    Ov007StrokePath **groups;    /* 0x38: committed strokes (Picker_CommitStrokeAt) */
    Ov007PointList **pointLists; /* 0x3c: per group (PointList_Create) */
    /* 0x40: per group, the link Picker_BuildGroup appends after the
     * per-point ones; Picker_MeasureGroupLinks measures it from the group's first
     * point to groupPointCopies[headLinkGroups[i]][headLinkPoints[i]] */
    Ov007Link **headLinks;
    Ov007Link **tailLinks;   /* 0x44: likewise from the group's last point */
    u16 *headLinkGroups;     /* 0x48: per group, 0xffff = unset */
    u16 *tailLinkGroups;     /* 0x4c */
    u16 *headLinkPoints;     /* 0x50 */
    u16 *tailLinkPoints;     /* 0x54 */
    int hitGroup;            /* 0x58: picked group, -1 = none */
    int hitIndex;            /* 0x5c: picked point in that group, -1 = none */
    VecFx32 hitOffset;       /* 0x60 */
    Ov007Follower *posPoint; /* 0x6c: Follower_Create's follower over pos */
    VecFx32 pos;             /* 0x70 */
    /* 0x7c: Picker_SnapshotRest snapshots pos here; Picker_ResetPoints
     * copies it back, Picker_MeasureRestLinks measures rest link lengths from it */
    VecFx32 restPos;
    /* 0x88: Picker_Simulate adds it to pos for one simulation step and
     * then restores pos; PickerScene_UpdateMoveAnim sweeps it per menu state */
    VecFx32 posOffset;
    /* 0x94: Follower_Create's follower over anchorPos; `link`'s from end */
    Ov007Follower *anchorPoint;
    /* 0x98: Picker_MeasureAllRestLinks copies pos into it; mode 2 of
     * Picker_Grab moves it to the hit point */
    VecFx32 anchorPos;
    Ov007Link *link;            /* 0xa4: Link_Create; from anchorPoint to posPoint */
    struct Ov007Camera *camera; /* 0xa8: Picker_AppendPoint unprojects through it */
    /* 0xac/0xb0: the draw limit. Picker_DrawToLimit draws whole groups
     * before limitGroup, then that group's first limitIndex points;
     * Picker_Grab's flagged picks stop before it */
    int limitGroup;
    int limitIndex;
    s16 limitFraction; /* 0xb4: Q12 progress toward point limitIndex (AdvanceDrawLimit) */
    /* 0xb8/0xc4: the screen rectangle UpdateClampBounds unprojects; pos
     * (Picker_MoveGrab) and every point (Picker_Simulate) are clamped
     * to it on x and y */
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
Ov007Picker *Picker_Create(int maxGroups, int maxPoints, int pathCapacity,
                                 struct Ov007Camera *camera, void *params, void *springConstants);

#ifdef __cplusplus
}
#endif

#endif
