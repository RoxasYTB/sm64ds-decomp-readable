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

void follower_clear(MenuFollower* follower);
MenuFollower* follower_create(VecFx32* target, int mass);
void follower_free(void* block);
void follower_integrate_xy(MenuFollower* follower, int damping, int shift);
void follower_integrate_xyz(MenuFollower* follower, int damping, int shift);
void follower_integrate_z(MenuFollower* follower, int damping, int shift);
int follower_pull_toward(MenuFollower* follower, VecFx32* target, int pull, int reach, int snap_radius);
void grid_bind_links(MenuGrid* grid);
void grid_clear(MenuGrid* grid);
MenuGrid* grid_create(int spring_mode, int columns, int rows, int point_mass);
void grid_destroy(MenuGrid* grid);
void grid_integrate_z(MenuGrid* grid, int damping, int shift);
void grid_step_springs(MenuGrid* grid, int stiffness, int damping);
MenuLink* link_create(void);
void link_clear(void* link);
void link_free(void* block);
void link_connect(MenuLink* link, MenuFollower* from, MenuFollower* to);
void link_spring_to_length(MenuLink* link, int stiffness, int damping);
void link_spring_to_offset(MenuLink* link, int stiffness, int damping);
void link_spring_xy(MenuLink* link, int stiffness, int damping);
void link_spring_z(MenuLink* link, int stiffness, int damping);
void picker_draw_enter(void);
void picker_draw_update(void);
void picker_entry_update(void);
void picker_exit_update(void);
void picker_show_enter(void);
int picker_count_points(MenuPicker* picker);
void picker_draw_all(MenuPicker* self, int half_width, int color, int alpha, int unused);
void picker_draw_highlighted(
        MenuPicker* self,
        int half_width,
        int color,
        int alpha,
        int highlighted,
        unsigned short highlight_color,
        int highlight_alpha
);
void picker_get_center(MenuPicker* self, VecFx32* out);
void picker_grab(MenuPicker* self, VecFx32* target, int flag);
void picker_jitter_links(MenuPicker* self, int mode, int percent, int range_x, int range_y, int scale);
void picker_rebuild_links(MenuPicker* picker);
void picker_reset(MenuPicker* picker);
void picker_reset_points(MenuPicker* picker);
void picker_scale_link_dirs(struct MenuPicker* self, int scale_x, int scale_y);
void picker_simulate(MenuPicker* self, int shift);
void picker_snapshot_rest(MenuPicker* picker);
int picker_sum_progress(MenuPicker* self);
void picker_tie_group_ends(MenuPicker* picker);
void picker_transform_rest(MenuPicker* self, struct Mat2x2* matrix);
void point_list_bind_links(MenuPointList* list);
void point_list_clear(MenuPointList* list);
MenuPointList* point_list_create(int spring_mode, int count, int point_mass, int flags);
void point_list_destroy(MenuPointList* point_list);
void point_list_integrate(MenuPointList* list, int damping, int shift);
void point_list_remeasure_links(MenuPointList* list);
void point_list_set_rest_from_points(MenuPointList* list, VecFx32* rest);
void point_list_step_springs(MenuPointList* list, int stiffness, int damping);
int stroke_path_accepts_point(
        MenuStrokePath* path, const VecFx32* point, const VecFx32* last, int min_len, int max_len
);
int stroke_path_append_point(MenuStrokePath* path, int x, int y, int min_len, int max_len, int min_turn);
void stroke_path_clear(MenuStrokePath* strokePath);
MenuStrokePath* stroke_path_copy_range(MenuStrokePath* src, int start, int end);
MenuStrokePath* stroke_path_create(int representation, int capacity, int flags);
void stroke_path_destroy(MenuStrokePath* path);
int stroke_path_get_length(MenuStrokePath* path);
void stroke_path_init(MenuStrokePath* path);
int stroke_path_is_gentle_turn(MenuStrokePath* path, int point_index, int max_degrees);
void stroke_path_remove_point(MenuStrokePath* path, int idx);
void stroke_path_straighten(MenuStrokePath* path, int min_turn);
void stroke_path_update_extrema(MenuStrokePath* path);
void stroke_path_update_segment(MenuStrokePath* path, int n);
void stroke_path_update_segments(MenuStrokePath* path);
void stroke_draw_ribbon(int count, VecFx32* points, int half_width, int last_fraction);
void stroke_set_polygon_style(int color, int alpha);

#ifdef __cplusplus
}
#endif

void picker_exit_enter(void);
void picker_show_pick_anims(int cycle, int cycle_tick, int* scaleAnim, int* move_anim);
void picker_show_update(void);

#endif
