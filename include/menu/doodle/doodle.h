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

void follower_clear(Ov007Follower* follower);
Ov007Follower* follower_create(VecFx32* target, int mass);
void follower_free(void* block);
void follower_integrate_xy(Ov007Follower* follower, int damping, int shift);
void follower_integrate_xyz(Ov007Follower* follower, int damping, int shift);
void follower_integrate_z(Ov007Follower* follower, int damping, int shift);
int follower_pull_toward(Ov007Follower* follower, VecFx32* target, int pull, int reach, int snap_radius);
void grid_bind_links(Ov007Grid* grid);
void grid_clear(Ov007Grid* grid);
Ov007Grid* grid_create(int spring_mode, int columns, int rows, int point_mass);
void grid_destroy(Ov007Grid* grid);
void grid_integrate_z(Ov007Grid* grid, int damping, int shift);
void grid_step_springs(Ov007Grid* grid, int stiffness, int damping);
Ov007Link* link_create(void);
void link_clear(void* link);
void link_free(void* block);
void link_connect(Ov007Link* link, Ov007Follower* from, Ov007Follower* to);
void link_spring_to_length(Ov007Link* link, int stiffness, int damping);
void link_spring_to_offset(Ov007Link* link, int stiffness, int damping);
void link_spring_xy(Ov007Link* link, int stiffness, int damping);
void link_spring_z(Ov007Link* link, int stiffness, int damping);
void picker_draw_enter(void);
void picker_draw_update(void);
void picker_entry_update(void);
void picker_exit_update(void);
void picker_show_enter(void);
int picker_count_points(Ov007Picker* picker);
void picker_draw_all(Ov007Picker* self, int half_width, int color, int alpha, int unused);
void picker_draw_highlighted(
        Ov007Picker* self,
        int half_width,
        int color,
        int alpha,
        int highlighted,
        unsigned short highlight_color,
        int highlight_alpha
);
void picker_get_center(Ov007Picker* self, VecFx32* out);
void picker_grab(Ov007Picker* self, VecFx32* target, int flag);
void picker_jitter_links(Ov007Picker* self, int mode, int percent, int range_x, int range_y, int scale);
void picker_rebuild_links(Ov007Picker* picker);
void picker_reset(Ov007Picker* picker);
void picker_reset_points(Ov007Picker* picker);
void picker_scale_link_dirs(struct Ov007Picker* self, int scale_x, int scale_y);
void picker_simulate(Ov007Picker* self, int shift);
void picker_snapshot_rest(Ov007Picker* picker);
int picker_sum_progress(Ov007Picker* self);
void picker_tie_group_ends(Ov007Picker* picker);
void picker_transform_rest(Ov007Picker* self, struct Matrix2x2* matrix);
void point_list_bind_links(Ov007PointList* list);
void point_list_clear(Ov007PointList* list);
Ov007PointList* point_list_create(int spring_mode, int count, int point_mass, int flags);
void point_list_destroy(Ov007PointList* point_list);
void point_list_integrate(Ov007PointList* list, int damping, int shift);
void point_list_remeasure_links(Ov007PointList* list);
void point_list_set_rest_from_points(Ov007PointList* list, VecFx32* rest);
void point_list_step_springs(Ov007PointList* list, int stiffness, int damping);
int stroke_path_accepts_point(
        Ov007StrokePath* path, const VecFx32* point, const VecFx32* last, int min_len, int max_len
);
int stroke_path_append_point(Ov007StrokePath* path, int x, int y, int min_len, int max_len, int min_turn);
void stroke_path_clear(Ov007StrokePath* strokePath);
Ov007StrokePath* stroke_path_copy_range(Ov007StrokePath* src, int start, int end);
Ov007StrokePath* stroke_path_create(int representation, int capacity, int flags);
void stroke_path_destroy(Ov007StrokePath* path);
int stroke_path_get_length(Ov007StrokePath* path);
void stroke_path_init(Ov007StrokePath* path);
int stroke_path_is_gentle_turn(Ov007StrokePath* path, int point_index, int max_degrees);
void stroke_path_remove_point(Ov007StrokePath* path, int idx);
void stroke_path_straighten(Ov007StrokePath* path, int min_turn);
void stroke_path_update_extrema(Ov007StrokePath* path);
void stroke_path_update_segment(Ov007StrokePath* path, int n);
void stroke_path_update_segments(Ov007StrokePath* path);
void stroke_draw_ribbon(int count, VecFx32* points, int half_width, int last_fraction);
void stroke_set_polygon_style(int color, int alpha);

#ifdef __cplusplus
}
#endif

void picker_exit_enter(void);
void picker_show_pick_anims(int cycle, int cycle_tick, int* scaleAnim, int* move_anim);
void picker_show_update(void);

#endif
