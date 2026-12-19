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
    int point_mass;
    int damping;
    int min_len;
    int max_len;
    int min_turn;
    int word14;

    int merge_angle;

    int close_factor;
} Ov007PickerParams;

typedef char Ov007PickerParamsSizeMustBe0x20[sizeof(Ov007PickerParams) == 0x20 ? 1 : -1];

typedef struct Ov007Picker {
    int word00;
    int mode;

    int group_count;
    int max_groups;
    int max_points;

    int total_points;

    const int* spring_constants;
    const Ov007PickerParams* params;
    Ov007StrokePath* path;

    VecFx32* path_points;

    VecFx32** group_points;
    VecFx32** group_point_copies;
    int word30;
    Ov007Link*** group_links;
    Ov007StrokePath** groups;
    Ov007PointList** point_lists;

    Ov007Link** head_links;
    Ov007Link** tail_links;
    u16* head_link_groups;
    u16* tail_link_groups;
    u16* head_link_points;
    u16* tail_link_points;
    int hit_group;
    int hit_index;
    VecFx32 hit_offset;
    Ov007Follower* pos_point;
    VecFx32 pos;

    VecFx32 rest_pos;

    VecFx32 pos_offset;
    Ov007Follower* anchor_point;

    VecFx32 anchor_pos;
    Ov007Link* link;
    struct Ov007Camera* camera;

    int limit_group;
    int limit_index;
    s16 limit_fraction;

    VecFx32 bounds_min;
    VecFx32 bounds_max;
#ifdef __cplusplus
    int advance_draw_limit(int x);
    void update_clamp_bounds();
#endif
} Ov007Picker;

typedef char Ov007PickerSizeMustBe0xd0[sizeof(Ov007Picker) == 0xd0 ? 1 : -1];
typedef char Ov007PickerCameraMustBeAt0xa8[(int)&((Ov007Picker*)0)->camera == 0xa8 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif

struct Ov007Camera;

void picker_draw_to_limit(Ov007Picker* picker, int half, int a2, int a3);
int picker_pull_toward(Ov007Picker* picker, VecFx32* target, int pull, int snap_radius, int reach, int scale);
void picker_move_grab(Ov007Picker* picker, VecFx32* src);
void picker_measure_blended_links(Ov007Picker* picker, int idx, int t);
void picker_measure_group_links(Ov007Picker* picker, int idx, int flag);
void picker_measure_all_links(Ov007Picker* picker, int flag);
void picker_measure_rest_links(Ov007Picker* picker, int idx, int flag);
void picker_measure_all_rest_links(Ov007Picker* picker, int flag);
int picker_commit_stroke(Ov007Picker* picker);
int picker_append_point(Ov007Picker* picker, int x, int y, int progress);
void picker_destroy(Ov007Picker* picker);
void picker_clear(Ov007Picker* picker, int flag);
void picker_commit_stroke_at(Ov007Picker* picker, int idx);
void picker_free_group(Ov007Picker* picker, int idx);
void picker_build_group(Ov007Picker* picker, int idx);
void picker_load_drawing(
        Ov007Picker* picker,
        int count,
        const int* point_counts,
        const void* x_coords,
        const void* y_coords,
        const int* const* progress_thresholds,
        int mode
);
Ov007Picker* picker_create(
        int max_groups,
        int max_points,
        int path_capacity,
        struct Ov007Camera* camera,
        const Ov007PickerParams* params,
        const int* spring_constants
);

#ifdef __cplusplus
}
#endif

#endif
