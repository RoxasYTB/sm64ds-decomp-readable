#ifndef DCAMERA_C_H
#define DCAMERA_C_H
#include "game/camera/view_base.h"

struct dActor_c;
struct CamMode;
struct CamViewObj;
struct dBgCh;
struct CutsceneSpline;

struct dCamera_c : dView_c {
    struct State;

    Vector3 lookAt;
    Vector3 pos;

    Vector3 m_target_pos;
    Vector3 m_look_at_offset;

    Vector3 saved_look_at;
    Vector3 saved_pos;

    Vector3 m_prev_look_at;
    Vector3 m_prev_pos;

    Vector3 m_wall_pos;
    Vector3 m_wall_normal;

    s32 m_aspect;
    s32 m_near;
    s32 m_far;

    s32 m_inv_sin_fov;
    s32 m_inv_cos_fov;
    u8 m_viewport[4];

    dActor_c *m_target_player;

    dActor_c *m_framed_actor;

    dActor_c *m_focus_actor;

    Vector3 *m_look_target;
    Vector3 m_look_target_pos;

    s32 m_focus_dist;
    s32 m_focus_blend;

    s32 m_shake_y;

    struct State* m_state;

    struct CamMode *m_mode;

    struct CamMode *m_area_mode;

    void *m_view_obj;
    void* m_fixed_view_pos;

    CutsceneSpline *m_look_at_path;
    CutsceneSpline *m_pos_path;

    u32 m_flags;

    s32 m_turn_sound;

    u32 m_weather;
    u32 m_weather2;

    u32 m_turn_buttons;

    s32 m_fov_blend;

    s32 m_path_progress;

    s32 m_script_param;

    s32 m_ramp_speed;

    s16 m_angle_z;
    s16 m_fov_angle;

    s16 m_angle_y;
    s16 m_angle_x;

    s16 m_eased_angle_y;
    s16 m_base_angle_y;
    s16 m_base_angle_offset;

    s16 m_target_angle_y;

    s16 m_input_yaw_lag;

    s16 m_roll_shake_phase;

    s16 m_roll_shake;
    s16 m_fov_shake;

    s16 m_fov_shake_decay;
    s16 m_fov_shake_phase;
    s16 m_fov_shake_phase_step;

    u16 m_state_timer;
    s16 m_path_index;

    s16 m_orbit_target_yaw;

    s16 m_input_scale;

    s16 m_behind_angle_y;
    u16 m_recentering;

    s16 m_pitch_offset;
    s16 m_yaw_offset;

    u8 m_turning_to_target;

    u8 m_path_node;
    dCamera_c() {}
    virtual ~dCamera_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void on_pending_destroy();

    int change_state(State * state);
    void go_behind_player(u32 player_id);
    int is_underwater() const;
    void save_camera_state_before_talk();
    void look_at_exit(dActor_c &actor);
    void set_flag_3();
    void set_look_at(const Vector3 & look_at_);
    void set_pos(const Vector3 & pos_);

    void set_default_state(int);
    void set_camera_zoom_state(int);
    void set_talk_state(u8);
    void set_water_surface_state(unsigned char);
    void set_underwater_state(unsigned char);
    void set_fly_state(unsigned char);
    void set_carried_state(unsigned char);
    void set_spin_state(unsigned char);
    void set_float_state(unsigned char);
    void set_climb_low_state(int);
    void set_climb_state(unsigned char);
    void set_headstand_state(int);
    void set_slide_state(unsigned char);
    void set_no_control_state(unsigned char);
    void set_enter_cannon_state(unsigned char);
    void set_inside_cannon_state(unsigned char);
    void set_look_target_state(unsigned char, Vector3 *);
    void set_focus_player_state(unsigned char);
    void set_grab_bowser_tail_state(unsigned char);

    void prepare_bg_ch(dBgCh &);
    void clamp_pos_above_target();
    void update_target_pos();
    int keep_pos_out_of_walls();
    int approach_dist(int);
    int approach_look_at_and_angles(Vector3 *, int, int);
    void update_angles();
    int is_target_near_star_marker();
    unsigned int scale_height_by_fov(int);
    unsigned int scale_dist_by_fov(int);
    int approach_fov_angle(u8 *);
    int approach_orbit(u8 *);
    int approach_look_at_from_player(u8 *);
    int approach_pos(u8 *);
    int approach_look_at(u8 *);
    int approach_script_param(u8 *);
    int set_script_param(u8 *);
    int follow_paths_above_demo_actor();
    int add_demo_actor_height_to_pos();
    int set_look_at_above_demo_actor();
    int approach_heights_above_demo_actor();
    int set_look_at_behind_script_player();
    int clamp_look_at_above_script_player(u8 *, int);
    int follow_paths(u8 *, int);
    int expand_viewport(u8 *, int, int);
    int approach_fov(u8 *);
    int set_fov_from_record(u8 *);
    int set_look_at_and_pos_from_record(u8 *, int, int);
    s32 set_pos_from_record(u8 *, int, int);
    int set_look_at_from_record(u8 *);
    short get_scaled_input_y();
    short get_scaled_input_x();
    int update_input_scale();
    int move_along_paths();
    int reset_path_progress();
    void focus_player_state_main();
    int focus_player_state_init();
    int look_at_exit_state_main();
    int look_at_exit_state_init();
    int inside_cannon_state_main();
    int inside_cannon_state_init();
    int enter_cannon_state_init();
    void no_control_state_main();
    int no_control_state_init();
    int talk_state_main();
    int talk_state_init();
    int camera_zoom_state_main();
    int camera_zoom_state_init();
    int slide_state_init();
    int climb_state_init();
    int float_state_init();
    int spin_state_init();
    int carried_state_init();
    int fly_state_init();
    int underwater_state_init();
    int water_surface_state_init();
    s32 update_default_camera();
    int default_state_init();
    void calc_pause_view(Vector3 *, Vector3 *, short *);
    void update_parallel_tracking_camera(CamViewObj *, int);
    void update_spiral_stairs_camera(CamViewObj *, int);
    void update_fixed_camera(CamViewObj *, int);
    void update_radial_camera(CamViewObj *, int);
    void mode8_directions_camera(CamViewObj *);
    int update_follow_look_at(Vector3 *, int, char *, int);
    int choose_mode_for_area_type(int, void *, Vector3 *, void **, int *);
    int choose_area_mode(Vector3 *, int *, int *, int *);
    void apply_rise_slope_flags(s32 *, s32 *);
    int update_state();
    int enter_state();
    void set_mode(int);
    void restore_camera_state_after_talk();
    void place_behind_target_player();
    void reset_camera();
    void set_rise_slope_flag(unsigned char, int);
    void zoom_in(unsigned char);
    int zoom_out(unsigned int);
    void snap_to_player();
    void start_dance_cutscene(unsigned int, int);
    void warp(const Vector3 *);
    void start_roll_shake();
    void shake_from_point(const Vector3 *, int);
    void set_fov_angle(short);
    void set_fov_shake(int, int, int);
    void grab_bowser_tail_state_main();
    int grab_bowser_tail_state_init();
    int go_behind_player_state_main();
    int go_behind_player_state_init();
    int look_target_state_main();
};

typedef char CameraSizeMustBe0x1a8[sizeof(struct dCamera_c) == 0x1a8 ? 1 : -1];

#define CAMERA_FLAG_SCRIPT_HOLD   0x8
#define CAMERA_FLAG_MEGA          0x80
#define CAMERA_FLAG_USER_TURN     0x1000
#define CAMERA_FLAG_FOV_BLEND     0x2000
#define CAMERA_FLAG_TALK_SAVED    0x4000
#define CAMERA_FLAG_TALK_RESTORE  0x8000

#endif
