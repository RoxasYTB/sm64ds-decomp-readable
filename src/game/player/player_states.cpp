#pragma defer_codegen off

#define VECTOR3_DECLARE_STRUCTORS
#include "game/cutscene/cutscene_script.h"
#include "game/game_mode.h"
#include "audio/sound_ids.h"
#include "base_types.h"
#include "engine/math/vector3_s16.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/game_common.h"
#include "game/player/player_actor.h"
#include "game/player/ending_flight_path.h"
#include "game/actor/spawn_params.h"
#include "engine/model/model_dual_anim.h"
#include "game/player/player_controls.h"
#include "engine/input/controller_state.h"
#include "engine/display/fader_color.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/course_random.h"
#include "engine/path/path_cursor.h"
#include "engine/particle/particle_engine.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/collision/terrain_query_actor.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "game/camera/camera.h"
#include "engine/save/save_file.h"
#include "game/stage/course_timer.h"
#include "game/actors/item/one_up_logo.h"
#include "game/actors/enemy/whomp.h"
#include "game/actors/npc/hoot.h"
#include "game/actors/item/koopa_shell.h"
#include "game/actors/trigger/sound_object.h"
#include "game/actors/enemy/tornado.h"
#include "game/actors/item/yoshi_egg.h"
#include "game/actors/item/key.h"
#include "game/actors/item/power_star.h"
#include "game/scene/scene_base.h"
#include "nitro/fx/fx_types.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_3d_engine.h"
#include "engine/heap/memory_api.h"
#include "msl/msl_core.h"
#include "engine/math/approach.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/pad/pad_key_masks.h"

#define MFLAG_FAR_AWAY 0x10
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000
#define CURRENT_FLOW_NUM_SPEEDS 4

#define MTX_C_DECL extern "C"
MTX_C_DECL void MTX_Concat43(const Mat4x3*, const Mat4x3*, Mat4x3*);
MTX_C_DECL void MTX_MultVec43(VecFx32*, Mat4x3*, VecFx32*);
MTX_C_DECL void matrix4_x3_from_translation(Mat4x3*, int, int, int);
MTX_C_DECL void matrix4_x3_apply_in_place_to_rotation_x(Mat4x3*, short);
MTX_C_DECL void matrix4_x3_apply_in_place_to_rotation_y(Mat4x3*, short);
MTX_C_DECL void matrix4_x3_apply_in_place_to_rotation_z(Mat4x3*, short);
#undef MTX_C_DECL

extern "C" {
int _ffix(int, int);
void update_mega_water_surface_effect(daPly_c*);
int try_grabbed_by_wario(daPly_c*, daPly_c*, int);
void play_land_voice(daPly_c*);
void player_render_mirror_reflection(dExtSimpleModel_c*, FxVec3*, unsigned int);
void play_yoshi_wake_up_effect(daPly_c*);
}

extern "C" {
extern PadInputState g_controller_inputs[];
extern PadSample g_pad_data[];
extern dFdColor_c g_scene_color_fader;
extern int g_sub_sound_id;
extern signed char g_next_sublevel;
extern signed char g_current_area_id;
extern signed char g_last_course_sublevel;
extern u8 g_player_characters[];
extern int g_level_max_y;
extern short g_player_health[];
extern int g_sub_volume;
extern CourseTimer g_race_timer;
extern unsigned char g_msg_box_open;
extern u8 g_return_entrance_id;
extern u8 g_level_clear_screen_active;
extern unsigned char g_game_mode;
extern unsigned char g_num_players;
extern u8 g_local_player_id;
extern u8 g_carried_yoshi_egg_params;
extern u8 g_current_entrance_id;
extern unsigned char g_camera_zoom_unused_flag;
extern unsigned char g_new_star_collected;
extern PadInputState g_controller_inputs[];
extern u8 g_controller_inputs_cnt[];
extern u8 g_session_slot_present[];
extern s32 g_session_state;
extern const u8 s_stuck_in_ground_pop_out_frames[4] = { 40, 30, 36, 0 };
extern const unsigned char s_character_sound_groups[4] = { 0x30, 0x31, 0x32, 0x33 };
extern const unsigned char s_character_voice_groups[4] = { 0x34, 0x35, 0x36, 0x37 };
extern const u8 s_eat_success_start_frames[8] = { 11, 10, 9, 8, 7, 0, 0, 0 };
extern const int s_dive_voices[2] = { NCS_SE_VO_JUMP_SL0, NCS_SE_VO_JUMP_SL1 };
extern const s16 s_first_change_messages[4] = { 383, 384, 385, 383 };
extern const u16 s_first_change_message_frames[4] = { 40, 44, 55, 40 };
extern const unsigned int s_enter_door_anims[2] = { PLAYER_ANIM_DOOR_PUSH, PLAYER_ANIM_DOOR_PULL };
extern const int s_hurt_voices[2] = { NCS_SE_VO_DAMAGE_S, NCS_SE_VO_DAMAGE_H };
extern const u16 s_character_damage_percents[4] = { 150, 150, 80, 200 };
extern const int s_slide_kick_voices[2] = { NCS_SE_VO_JUMP_SL0, NCS_SE_VO_JUMP_SL1 };
extern const u16 s_first_change_cap_off_frames[2] = { 17, 11 };
extern const u16 s_first_change_cap_on_frames[2] = { 70, 34 };
extern const unsigned short s_character_vert_speed_factors[6] = { 0x1000, 0x1000, 0xd1e, 0xe66, 0x1000, 0x0 };
extern const u8 s_character_change_times[12] = { 20, 10, 30, 15, 15, 31, 21, 21, 21, 10, 0, 0 };
extern const unsigned short s_character_swim_speed_factors[6] = { 0x1000, 0x1800, 0xa66, 0xe66, 0x1000, 0x0 };
extern const int s_on_wall_anims[3] = { PLAYER_ANIM_WALL_WALK_L, PLAYER_ANIM_WALL_WALK_R, PLAYER_ANIM_PUSH };
extern const unsigned short s_character_speed_factors[6] = { 0xe66, 0xccc, 0xc00, 0xccc, 0xe66, 0x1333 };
extern const int s_crazed_crate_bounce_vert_speeds[3] = { 0x2d000, 0x3c000, 0x6e000 };
extern const int s_crazed_crate_bounce_horz_speeds[3] = { 0x24000, 0x36000, 0x44000 };
extern const int s_punch_kick_voices[3] = { NCS_SE_VO_PUNCH, NCS_SE_VO_PUNCH2, NCS_SE_VO_KICK };
extern const short s_star_count_messages[8] = { 376, 377, 378, 379, 380, 381, 382, 0 };
extern const int s_dash_voices[4] = { NCS_SE_VO_DASH0, NCS_SE_VO_DASH1, NCS_SE_VO_DASH2, NCS_SE_VO_DASH1 };
extern const int s_character_hold_light_speeds[4] = { 0x11000, 0xc000, 0x1e000, 0x11000 };
extern const int s_character_hold_heavy_speeds[4] = { 0x4000, 0x2000, 0x18000, 0x4000 };
extern const int s_character_water_sink_speeds[4] = { 0x1000, 0xccc, 0x1800, 0xb33 };
extern const int s_character_swim_turn_speeds[4] = { 0x1000, 0x1333, 0xb33, 0x1333 };
extern const s32 s_floor_push_speeds[4] = { 4, 8, 12, 28 };
extern const s32 s_current_flow_scales[CURRENT_FLOW_NUM_SPEEDS] = { 0x400, 0x800, 0xc00, 0x1400 };
extern const int s_scale_anim_rates[4] = { 0x100, 0x200, 0x180, 0x300 };
extern const unsigned char s_level_enter_kind_by_entrance[20]
        = { 0, 1, 2, 3, 4, 4, 4, 4, 8, 8, 10, 11, 11, 13, 0, 4, 8, 17, 0, 0 };
extern const int s_hold_heavy_anims[6] = {
    PLAYER_ANIM_H_CARRY_START, PLAYER_ANIM_CARRY_START,  PLAYER_ANIM_H_CARRY_WAIT,
    PLAYER_ANIM_CARRY_WAIT,    PLAYER_ANIM_H_CARRY_WALK, PLAYER_ANIM_WALK,
};
extern const short s_event_messages[12] = { 397, 398, 399, 400, 401, 403, 352, 353, 355, 360, 369, 371 };
extern const unsigned int s_jump_voices[6] = { NCS_SE_VO_JUMP_S0, NCS_SE_VO_JUMP_S1, NCS_SE_VO_JUMP_M0,
                                               NCS_SE_VO_JUMP_M1, NCS_SE_VO_JUMP_B0, NCS_SE_VO_JUMP_B1 };
extern const unsigned short s_player_vs_player_knockback[18]
        = { 0x0,    0x1800, 0xccc,  0x2000, 0x1800, 0x0,   0xccc, 0x2000, 0x4000,
            0x4000, 0x0,    0x4000, 0xccc,  0xccc,  0xccc, 0x0,   0x4000, 0xa66 };
extern const int s_scale_anim_targets[12]
        = { 0x800, 0xd00, 0x880, 0xf00, 0x900, 0x1000, 0x400, 0xc00, 0x600, 0xe00, 0x800, 0x1000 };
extern TexPatternFileRef g_tx_ed_kiss_wait_tex_seq_file;
extern TexPatternFileRef g_l_tx_wait_tex_seq_file;
extern TexPatternFileRef g_w_tx_wait_tex_seq_file;
extern TexPatternFileRef g_y_tx_wait_tex_seq_file;
extern TexPatternFileRef g_tx_ed_kiss_to_pose_tex_seq_file;
extern TexPatternFileRef g_l_tx_ed_amazed_tex_seq_file;
extern TexPatternFileRef g_w_tx_ed_amazed_tex_seq_file;
extern TexPatternFileRef g_tx_firejmp_tex_seq_file;
extern TexPatternFileRef g_l_tx_firejmp_tex_seq_file;
extern TexPatternFileRef g_w_tx_firejmp_tex_seq_file;
extern TexPatternFileRef g_y_tx_firejmp_tex_seq_file;
extern TexPatternFileRef g_tx_gas_wait_tex_seq_file;
extern TexPatternFileRef g_l_tx_gas_wait_tex_seq_file;
extern TexPatternFileRef g_w_tx_gas_wait_tex_seq_file;
extern TexPatternFileRef g_y_tx_gas_wait_tex_seq_file;
extern TexPatternFileRef g_tx_lie_end_tex_seq_file;
extern TexPatternFileRef g_l_tx_lie_end_tex_seq_file;
extern TexPatternFileRef g_w_tx_lie_end_tex_seq_file;
extern TexPatternFileRef g_y_tx_lie_end_tex_seq_file;
extern TexPatternFileRef g_tx_lie_wait_tex_seq_file;
extern TexPatternFileRef g_l_tx_lie_wait_tex_seq_file;
extern TexPatternFileRef g_w_tx_lie_wait_tex_seq_file;
extern TexPatternFileRef g_y_tx_lie_wait_tex_seq_file;
extern TexPatternFileRef g_tx_sleep_to_lie_tex_seq_file;
extern TexPatternFileRef g_l_tx_sleep_to_lie_tex_seq_file;
extern TexPatternFileRef g_w_tx_sleep_to_lie_tex_seq_file;
extern TexPatternFileRef g_y_tx_sleep_to_lie_tex_seq_file;
extern TexPatternFileRef g_tx_sleep_end_tex_seq_file;
extern TexPatternFileRef g_l_tx_sleep_end_tex_seq_file;
extern TexPatternFileRef g_w_tx_sleep_end_tex_seq_file;
extern TexPatternFileRef g_y_tx_sleep_end_tex_seq_file;
extern TexPatternFileRef g_tx_sleep_wait_tex_seq_file;
extern TexPatternFileRef g_l_tx_sleep_wait_tex_seq_file;
extern TexPatternFileRef g_w_tx_sleep_wait_tex_seq_file;
extern TexPatternFileRef g_y_tx_sleep_wait_tex_seq_file;
extern TexPatternFileRef g_tx_sleep_start_tex_seq_file;
extern TexPatternFileRef g_l_tx_sleep_start_tex_seq_file;
extern TexPatternFileRef g_w_tx_sleep_start_tex_seq_file;
extern TexPatternFileRef g_y_tx_sleep_start_tex_seq_file;
extern TexPatternFileRef g_tx_damage_start_tex_seq_file;
extern TexPatternFileRef g_l_tx_damage_start_tex_seq_file;
extern TexPatternFileRef g_w_tx_damage_start_tex_seq_file;
extern TexPatternFileRef g_y_tx_damage_start_tex_seq_file;
extern TexPatternFileRef g_tx_damage_wait_tex_seq_file;
extern TexPatternFileRef g_l_tx_damage_wait_tex_seq_file;
extern TexPatternFileRef g_w_tx_damage_wait_tex_seq_file;
extern TexPatternFileRef g_y_tx_damage_wait_tex_seq_file;
extern TexPatternFileRef g_tx_return_down_tex_seq_file;
extern TexPatternFileRef g_l_tx_return_down_tex_seq_file;
extern TexPatternFileRef g_w_tx_return_down_tex_seq_file;
extern TexPatternFileRef g_y_tx_return_down_tex_seq_file;
extern TexPatternFileRef g_tx_sdown_tex_seq_file;
extern TexPatternFileRef g_l_tx_sdown_tex_seq_file;
extern TexPatternFileRef g_w_tx_sdown_tex_seq_file;
extern TexPatternFileRef g_y_tx_sdown_tex_seq_file;
extern TexPatternFileRef g_tx_bkdwn_tex_seq_file;
extern TexPatternFileRef g_l_tx_bkdwn_tex_seq_file;
extern TexPatternFileRef g_w_tx_bkdwn_tex_seq_file;
extern TexPatternFileRef g_y_tx_bkdwn_tex_seq_file;
extern TexPatternFileRef g_tx_jfdwn_tex_seq_file;
extern TexPatternFileRef g_l_tx_jfdwn_tex_seq_file;
extern TexPatternFileRef g_w_tx_jfdwn_tex_seq_file;
extern TexPatternFileRef g_y_tx_jfdwn_tex_seq_file;
extern TexPatternFileRef g_tx_fjpend_tex_seq_file;
extern TexPatternFileRef g_l_tx_fjpend_tex_seq_file;
extern TexPatternFileRef g_w_tx_fjpend_tex_seq_file;
extern TexPatternFileRef g_y_tx_fjpend_tex_seq_file;
extern TexPatternFileRef g_tx_wait_tex_seq_file;
extern AnimationFileRef g_carry_pose_animation_file;
extern AnimationFileRef g_w_carry_pose_animation_file;
extern AnimationFileRef g_carry_walk_animation_file;
extern AnimationFileRef g_carry_wait_animation_file;
extern AnimationFileRef g_w_carry_wait_animation_file;
extern AnimationFileRef g_ride_animation_file;
extern AnimationFileRef g_ride_start_animation_file;
extern AnimationFileRef g_brake_animation_file;
extern AnimationFileRef g_brend_animation_file;
extern AnimationFileRef g_attack1_animation_file;
extern AnimationFileRef g_attack2_animation_file;
extern AnimationFileRef g_attack3_animation_file;
extern AnimationFileRef g_hipsr_animation_file;
extern AnimationFileRef g_hipat_animation_file;
extern AnimationFileRef g_hiped_animation_file;
extern AnimationFileRef g_lost_animation_file;
extern AnimationFileRef g_run_animation_file;
extern AnimationFileRef g_l_run_animation_file;
extern AnimationFileRef g_w_run_animation_file;
extern AnimationFileRef g_y_run_animation_file;
extern AnimationFileRef g_sldct_animation_file;
extern AnimationFileRef g_slip_animation_file;
extern AnimationFileRef g_sliped_animation_file;
extern AnimationFileRef g_slpbk_animation_file;
extern AnimationFileRef g_slpla_animation_file;
extern AnimationFileRef g_trned_animation_file;
extern AnimationFileRef g_turn_animation_file;
extern AnimationFileRef g_wait_animation_file;
extern AnimationFileRef g_l_wait_animation_file;
extern AnimationFileRef g_w_wait_animation_file;
extern AnimationFileRef g_y_wait_animation_file;
extern AnimationFileRef g_walk_animation_file;
extern AnimationFileRef g_l_walk_animation_file;
extern AnimationFileRef g_w_walk_animation_file;
extern AnimationFileRef g_y_walk_animation_file;
extern AnimationFileRef g_fly_pose_animation_file;
extern AnimationFileRef g_jump_to_fly_animation_file;
extern AnimationFileRef g_roll_jump_animation_file;
extern AnimationFileRef g_roll_jump_end_animation_file;
extern AnimationFileRef g_tjmp1_animation_file;
extern AnimationFileRef g_tjmp2_animation_file;
extern AnimationFileRef g2_jmp1_animation_file;
extern AnimationFileRef g2_jmp2_animation_file;
extern AnimationFileRef g2_jmped_animation_file;
extern AnimationFileRef g_jmped_animation_file;
extern AnimationFileRef g_jump_animation_file;
extern AnimationFileRef g_land_animation_file;
extern AnimationFileRef g_laend_animation_file;
extern AnimationFileRef g_roll_animation_file;
extern AnimationFileRef g_monkey_wait_l_animation_file;
extern AnimationFileRef g_monkey_wait_r_animation_file;
extern AnimationFileRef g_monkey_l_to_r_animation_file;
extern AnimationFileRef g_monkey_r_to_l_animation_file;
extern AnimationFileRef g_monkey_start_animation_file;
extern AnimationFileRef g_wall_walk_l_animation_file;
extern AnimationFileRef g_wall_walk_r_animation_file;
extern AnimationFileRef g_wall_wait_animation_file;
extern AnimationFileRef g_spin_jump_animation_file;
extern AnimationFileRef g_spin_jump_end_animation_file;
extern AnimationFileRef g_soft_step_animation_file;
extern AnimationFileRef g_crawl_end_animation_file;
extern AnimationFileRef g_crawl_animation_file;
extern AnimationFileRef g_crawl_start_animation_file;
extern AnimationFileRef g_push_animation_file;
extern AnimationFileRef g_sliding_kick_end_animation_file;
extern AnimationFileRef g_sliding_kick_animation_file;
extern AnimationFileRef g_roll_kick_animation_file;
extern AnimationFileRef g_sfbdn_animation_file;
extern AnimationFileRef g_sffdn_animation_file;
extern AnimationFileRef g_puton_cap_animation_file;
extern AnimationFileRef g_y_eat_animation_file;
extern AnimationFileRef g_w_gswing_start_animation_file;
extern AnimationFileRef g_y_eat_out_animation_file;
extern AnimationFileRef g_w_gswing_pose_animation_file;
extern AnimationFileRef g_y_eat_fail_animation_file;
extern AnimationFileRef g_w_gswing_throw_animation_file;
extern AnimationFileRef g_y_eat_success_animation_file;
extern AnimationFileRef g_w_gswing_end_animation_file;
extern AnimationFileRef g_y_lay_egg_animation_file;
extern AnimationFileRef g_struggle_animation_file;
extern AnimationFileRef g_shoot_to_fly_animation_file;
extern AnimationFileRef g_shoot_animation_file;
extern AnimationFileRef g_sdrop_leg_animation_file;
extern AnimationFileRef g_sdrop_leg_wait_animation_file;
extern AnimationFileRef g_sdrop_leg_end_animation_file;
extern AnimationFileRef g_sdrop_hip_end_animation_file;
extern AnimationFileRef g_sdrop_hip_animation_file;
extern AnimationFileRef g_sdrop_hip_wait_animation_file;
extern AnimationFileRef g_sdrop_head_end_animation_file;
extern AnimationFileRef g_sdrop_head_wait_animation_file;
extern AnimationFileRef g_sdrop_head_animation_file;
extern AnimationFileRef g_sdrop_wait_animation_file;
extern AnimationFileRef g_sdrop_walk_animation_file;
extern AnimationFileRef g_p_koopa_throw_animation_file;
extern AnimationFileRef g_p_koopa_h_wait_animation_file;
extern AnimationFileRef g_p_koopa_hold_animation_file;
extern AnimationFileRef g_fall_sand_animation_file;
extern AnimationFileRef g_swim_die_animation_file;
extern AnimationFileRef g_drown_die_animation_file;
extern AnimationFileRef g_return_star_animation_file;
extern AnimationFileRef g_n_carry_start_animation_file;
extern AnimationFileRef g_n_carry_wait_animation_file;
extern AnimationFileRef g_n_carry_walk_animation_file;
extern AnimationFileRef g_n_carry_pose_animation_file;
extern AnimationFileRef g_n_carry_put_animation_file;
extern AnimationFileRef g_n_carry_lost_animation_file;
extern AnimationFileRef g_door_push_animation_file;
extern AnimationFileRef g_door_pull_animation_file;
extern AnimationFileRef g_h_carry_start_animation_file;
extern AnimationFileRef g_h_carry_walk_animation_file;
extern AnimationFileRef g_h_carry_wait_animation_file;
extern AnimationFileRef g_h_carry_throw_animation_file;
extern AnimationFileRef g_star_open_animation_file;
extern AnimationFileRef g_key_open_animation_file;
extern AnimationFileRef g_key_get_animation_file;
extern AnimationFileRef g_w_key_get_animation_file;
extern AnimationFileRef g_cold_wait_start_animation_file;
extern AnimationFileRef g_cold_wait_animation_file;
extern AnimationFileRef g_cold_wait_end_animation_file;
extern AnimationFileRef g_puton_t_cap_animation_file;
extern AnimationFileRef g_first_change_animation_file;
extern AnimationFileRef g_l_first_change_animation_file;
extern AnimationFileRef g_w_first_change_animation_file;
extern AnimationFileRef g_scale_up_animation_file;
extern AnimationFileRef g_su_jump_end_animation_file;
extern AnimationFileRef g_su_jump_animation_file;
extern AnimationFileRef g_su_walk_end_animation_file;
extern AnimationFileRef g_su_walk_animation_file;
extern AnimationFileRef g_su_walk_start_animation_file;
extern AnimationFileRef g_su_wait_animation_file;
extern AnimationFileRef g_su_hiped_animation_file;
extern AnimationFileRef g_su_hipat_animation_file;
extern AnimationFileRef g_su_hipsr_animation_file;
extern AnimationFileRef g_su_run_animation_file;
extern AnimationFileRef g_return_nocap_animation_file;
extern AnimationFileRef g_swim_animation_file;
extern AnimationFileRef g_swim_in_animation_file;
extern AnimationFileRef g_swim_wait_animation_file;
extern AnimationFileRef g_paddle1_animation_file;
extern AnimationFileRef g_paddle2_animation_file;
extern AnimationFileRef g_paddle_end_animation_file;
extern AnimationFileRef g_swim_star_get_animation_file;
extern AnimationFileRef g_swim_damage_animation_file;
extern AnimationFileRef g_swim_attack_animation_file;
extern AnimationFileRef g_swim_carry_animation_file;
extern AnimationFileRef g_paddle_carry_animation_file;
extern AnimationFileRef g_swim_throw_animation_file;
extern AnimationFileRef g_op_go_animation_file;
extern AnimationFileRef g_l_op_nod_animation_file;
extern AnimationFileRef g_w_op_nod_animation_file;
extern AnimationFileRef g_y_op_lie_to_sit_animation_file;
extern AnimationFileRef g_op_wait_animation_file;
extern AnimationFileRef g_y_op_sit_to_stand_animation_file;
extern AnimationFileRef g_y_op_sit_wait_animation_file;
extern AnimationFileRef g_l_op_turn_animation_file;
extern AnimationFileRef g_w_op_turn_animation_file;
extern AnimationFileRef g_y_op_stand_wait_animation_file;
extern AnimationFileRef g_l_op_look_wario_animation_file;
extern AnimationFileRef g_w_op_look_luigi_animation_file;
extern AnimationFileRef g_w_op_point_animation_file;
extern AnimationFileRef g_ed_wait_animation_file;
extern AnimationFileRef g_l_ed_wait_animation_file;
extern AnimationFileRef g_w_ed_wait_animation_file;
extern AnimationFileRef g_y_ed_wait_animation_file;
extern AnimationFileRef g_ed_kiss_wait_animation_file;
extern AnimationFileRef g_ed_kiss_to_pose_animation_file;
extern AnimationFileRef g_l_ed_amazed_animation_file;
extern AnimationFileRef g_w_ed_amazed_wair_animation_file;
extern AnimationFileRef g_y_ed_shy_wait_animation_file;
extern AnimationFileRef g_e_down_animation_file;
extern AnimationFileRef g_shf_die_animation_file;
extern AnimationFileRef g_s_die_animation_file;
extern AnimationFileRef g_gas_wait_animation_file;
extern AnimationFileRef g_gas_die_animation_file;
extern AnimationFileRef g_fall_die_animation_file;
extern AnimationFileRef g_lie_end_animation_file;
extern AnimationFileRef g_l_lie_end_animation_file;
extern AnimationFileRef g_w_lie_end_animation_file;
extern AnimationFileRef g_y_lie_end_animation_file;
extern AnimationFileRef g_lie_wait_animation_file;
extern AnimationFileRef g_l_lie_wait_animation_file;
extern AnimationFileRef g_w_lie_wait_animation_file;
extern AnimationFileRef g_y_lie_wait_animation_file;
extern AnimationFileRef g_sleep_to_lie_animation_file;
extern AnimationFileRef g_l_sleep_to_lie_animation_file;
extern AnimationFileRef g_w_sleep_to_lie_animation_file;
extern AnimationFileRef g_y_sleep_to_lie_animation_file;
extern AnimationFileRef g_sleep_end_animation_file;
extern AnimationFileRef g_l_sleep_end_animation_file;
extern AnimationFileRef g_w_sleep_end_animation_file;
extern AnimationFileRef g_y_sleep_end_animation_file;
extern AnimationFileRef g_sleep_wait_animation_file;
extern AnimationFileRef g_l_sleep_wait_animation_file;
extern AnimationFileRef g_w_sleep_wait_animation_file;
extern AnimationFileRef g_y_sleep_wait_animation_file;
extern AnimationFileRef g_sleep_start_animation_file;
extern AnimationFileRef g_l_sleep_start_animation_file;
extern AnimationFileRef g_w_sleep_start_animation_file;
extern AnimationFileRef g_y_sleep_start_animation_file;
extern AnimationFileRef g_damage_start_animation_file;
extern AnimationFileRef g_damage_wait_animation_file;
extern AnimationFileRef g_return_down_animation_file;
extern AnimationFileRef g_e_shock_animation_file;
extern AnimationFileRef g_sdown_animation_file;
extern AnimationFileRef g_bkdwn_animation_file;
extern AnimationFileRef g_shfdn_animation_file;
extern AnimationFileRef g_jfdwn_animation_file;
extern AnimationFileRef g_firejmp_animation_file;
extern AnimationFileRef g_fjpend_animation_file;
extern AnimationFileRef g_carry_lost_animation_file;
extern AnimationFileRef g_w_carry_lost_animation_file;
extern AnimationFileRef g_star_get_animation_file;
extern AnimationFileRef g_broad_jump_animation_file;
extern AnimationFileRef g_broad_jump_end_animation_file;
extern AnimationFileRef g_handstand_jump_animation_file;
extern AnimationFileRef g_handstand_wait_animation_file;
extern AnimationFileRef g_handstand_start_animation_file;
extern AnimationFileRef g_handstand_end_animation_file;
extern AnimationFileRef g_hang_jump_up_animation_file;
extern AnimationFileRef g_hang_wait_animation_file;
extern AnimationFileRef g_hang_start_animation_file;
extern AnimationFileRef g_hang_up_animation_file;
extern AnimationFileRef g_tree_climb_animation_file;
extern AnimationFileRef g_tree_pose_animation_file;
extern AnimationFileRef g_tree_wait_animation_file;
extern AnimationFileRef g_tree_start_animation_file;
extern AnimationFileRef g_wjmp_animation_file;
extern AnimationFileRef g_wsld_animation_file;
extern AnimationFileRef g_back_jump_animation_file;
extern AnimationFileRef g_back_jump_end_animation_file;
extern AnimationFileRef g_squat_wait_animation_file;
extern AnimationFileRef g_squat_start_animation_file;
extern AnimationFileRef g_squat_end_animation_file;
extern AnimationFileRef g_carry_start_animation_file;
extern AnimationFileRef g_w_carry_start_animation_file;
extern AnimationFileRef g_carry_throw_animation_file;
extern AnimationFileRef g_w_carry_throw_animation_file;
extern SharedFileRef* const g_player_tex_seq_files[100] = {
    &g_tx_ed_kiss_wait_tex_seq_file,   &g_l_tx_wait_tex_seq_file,          &g_w_tx_wait_tex_seq_file,
    &g_y_tx_wait_tex_seq_file,         &g_tx_ed_kiss_to_pose_tex_seq_file, &g_l_tx_ed_amazed_tex_seq_file,
    &g_w_tx_ed_amazed_tex_seq_file,    &g_y_tx_wait_tex_seq_file,          &g_tx_firejmp_tex_seq_file,
    &g_l_tx_firejmp_tex_seq_file,      &g_w_tx_firejmp_tex_seq_file,       &g_y_tx_firejmp_tex_seq_file,
    &g_tx_firejmp_tex_seq_file,        &g_l_tx_firejmp_tex_seq_file,       &g_w_tx_firejmp_tex_seq_file,
    &g_y_tx_firejmp_tex_seq_file,      &g_tx_firejmp_tex_seq_file,         &g_l_tx_firejmp_tex_seq_file,
    &g_w_tx_firejmp_tex_seq_file,      &g_y_tx_firejmp_tex_seq_file,       &g_tx_gas_wait_tex_seq_file,
    &g_l_tx_gas_wait_tex_seq_file,     &g_w_tx_gas_wait_tex_seq_file,      &g_y_tx_gas_wait_tex_seq_file,
    &g_tx_firejmp_tex_seq_file,        &g_l_tx_firejmp_tex_seq_file,       &g_w_tx_firejmp_tex_seq_file,
    &g_y_tx_firejmp_tex_seq_file,      &g_tx_firejmp_tex_seq_file,         &g_l_tx_firejmp_tex_seq_file,
    &g_w_tx_firejmp_tex_seq_file,      &g_y_tx_firejmp_tex_seq_file,       &g_tx_lie_end_tex_seq_file,
    &g_l_tx_lie_end_tex_seq_file,      &g_w_tx_lie_end_tex_seq_file,       &g_y_tx_lie_end_tex_seq_file,
    &g_tx_lie_wait_tex_seq_file,       &g_l_tx_lie_wait_tex_seq_file,      &g_w_tx_lie_wait_tex_seq_file,
    &g_y_tx_lie_wait_tex_seq_file,     &g_tx_sleep_to_lie_tex_seq_file,    &g_l_tx_sleep_to_lie_tex_seq_file,
    &g_w_tx_sleep_to_lie_tex_seq_file, &g_y_tx_sleep_to_lie_tex_seq_file,  &g_tx_sleep_end_tex_seq_file,
    &g_l_tx_sleep_end_tex_seq_file,    &g_w_tx_sleep_end_tex_seq_file,     &g_y_tx_sleep_end_tex_seq_file,
    &g_tx_sleep_wait_tex_seq_file,     &g_l_tx_sleep_wait_tex_seq_file,    &g_w_tx_sleep_wait_tex_seq_file,
    &g_y_tx_sleep_wait_tex_seq_file,   &g_tx_sleep_start_tex_seq_file,     &g_l_tx_sleep_start_tex_seq_file,
    &g_w_tx_sleep_start_tex_seq_file,  &g_y_tx_sleep_start_tex_seq_file,   &g_tx_damage_start_tex_seq_file,
    &g_l_tx_damage_start_tex_seq_file, &g_w_tx_damage_start_tex_seq_file,  &g_y_tx_damage_start_tex_seq_file,
    &g_tx_damage_wait_tex_seq_file,    &g_l_tx_damage_wait_tex_seq_file,   &g_w_tx_damage_wait_tex_seq_file,
    &g_y_tx_damage_wait_tex_seq_file,  &g_tx_return_down_tex_seq_file,     &g_l_tx_return_down_tex_seq_file,
    &g_w_tx_return_down_tex_seq_file,  &g_y_tx_return_down_tex_seq_file,   &g_tx_firejmp_tex_seq_file,
    &g_l_tx_firejmp_tex_seq_file,      &g_w_tx_firejmp_tex_seq_file,       &g_y_tx_firejmp_tex_seq_file,
    &g_tx_sdown_tex_seq_file,          &g_l_tx_sdown_tex_seq_file,         &g_w_tx_sdown_tex_seq_file,
    &g_y_tx_sdown_tex_seq_file,        &g_tx_bkdwn_tex_seq_file,           &g_l_tx_bkdwn_tex_seq_file,
    &g_w_tx_bkdwn_tex_seq_file,        &g_y_tx_bkdwn_tex_seq_file,         &g_tx_sdown_tex_seq_file,
    &g_l_tx_sdown_tex_seq_file,        &g_w_tx_sdown_tex_seq_file,         &g_y_tx_sdown_tex_seq_file,
    &g_tx_jfdwn_tex_seq_file,          &g_l_tx_jfdwn_tex_seq_file,         &g_w_tx_jfdwn_tex_seq_file,
    &g_y_tx_jfdwn_tex_seq_file,        &g_tx_firejmp_tex_seq_file,         &g_l_tx_firejmp_tex_seq_file,
    &g_w_tx_firejmp_tex_seq_file,      &g_y_tx_firejmp_tex_seq_file,       &g_tx_fjpend_tex_seq_file,
    &g_l_tx_fjpend_tex_seq_file,       &g_w_tx_fjpend_tex_seq_file,        &g_y_tx_fjpend_tex_seq_file,
    &g_tx_wait_tex_seq_file,           &g_l_tx_wait_tex_seq_file,          &g_w_tx_wait_tex_seq_file,
    &g_y_tx_wait_tex_seq_file
};
extern AnimationFileRef* const g_player_char_anim_files[540] = { &g_carry_pose_animation_file,
                                                          &g_carry_pose_animation_file,
                                                          &g_w_carry_pose_animation_file,
                                                          &g_carry_pose_animation_file,
                                                          &g_carry_walk_animation_file,
                                                          &g_carry_walk_animation_file,
                                                          &g_carry_walk_animation_file,
                                                          &g_carry_walk_animation_file,
                                                          &g_carry_wait_animation_file,
                                                          &g_carry_wait_animation_file,
                                                          &g_w_carry_wait_animation_file,
                                                          &g_carry_wait_animation_file,
                                                          &g_ride_animation_file,
                                                          &g_ride_animation_file,
                                                          &g_ride_animation_file,
                                                          &g_ride_animation_file,
                                                          &g_ride_start_animation_file,
                                                          &g_ride_start_animation_file,
                                                          &g_ride_start_animation_file,
                                                          &g_ride_start_animation_file,
                                                          &g_brake_animation_file,
                                                          &g_brake_animation_file,
                                                          &g_brake_animation_file,
                                                          &g_brake_animation_file,
                                                          &g_brend_animation_file,
                                                          &g_brend_animation_file,
                                                          &g_brend_animation_file,
                                                          &g_brend_animation_file,
                                                          &g_attack1_animation_file,
                                                          &g_attack1_animation_file,
                                                          &g_attack1_animation_file,
                                                          &g_attack1_animation_file,
                                                          &g_attack2_animation_file,
                                                          &g_attack2_animation_file,
                                                          &g_attack2_animation_file,
                                                          &g_attack2_animation_file,
                                                          &g_attack3_animation_file,
                                                          &g_attack3_animation_file,
                                                          &g_attack3_animation_file,
                                                          &g_attack3_animation_file,
                                                          &g_hipsr_animation_file,
                                                          &g_hipsr_animation_file,
                                                          &g_hipsr_animation_file,
                                                          &g_hipsr_animation_file,
                                                          &g_hipat_animation_file,
                                                          &g_hipat_animation_file,
                                                          &g_hipat_animation_file,
                                                          &g_hipat_animation_file,
                                                          &g_hiped_animation_file,
                                                          &g_hiped_animation_file,
                                                          &g_hiped_animation_file,
                                                          &g_hiped_animation_file,
                                                          &g_lost_animation_file,
                                                          &g_lost_animation_file,
                                                          &g_lost_animation_file,
                                                          &g_lost_animation_file,
                                                          &g_run_animation_file,
                                                          &g_l_run_animation_file,
                                                          &g_w_run_animation_file,
                                                          &g_y_run_animation_file,
                                                          &g_sldct_animation_file,
                                                          &g_sldct_animation_file,
                                                          &g_sldct_animation_file,
                                                          &g_sldct_animation_file,
                                                          &g_slip_animation_file,
                                                          &g_slip_animation_file,
                                                          &g_slip_animation_file,
                                                          &g_slip_animation_file,
                                                          &g_sliped_animation_file,
                                                          &g_sliped_animation_file,
                                                          &g_sliped_animation_file,
                                                          &g_sliped_animation_file,
                                                          &g_slpbk_animation_file,
                                                          &g_slpbk_animation_file,
                                                          &g_slpbk_animation_file,
                                                          &g_slpbk_animation_file,
                                                          &g_slpla_animation_file,
                                                          &g_slpla_animation_file,
                                                          &g_slpla_animation_file,
                                                          &g_slpla_animation_file,
                                                          &g_trned_animation_file,
                                                          &g_trned_animation_file,
                                                          &g_trned_animation_file,
                                                          &g_trned_animation_file,
                                                          &g_turn_animation_file,
                                                          &g_turn_animation_file,
                                                          &g_turn_animation_file,
                                                          &g_turn_animation_file,
                                                          &g_wait_animation_file,
                                                          &g_l_wait_animation_file,
                                                          &g_w_wait_animation_file,
                                                          &g_y_wait_animation_file,
                                                          &g_walk_animation_file,
                                                          &g_l_walk_animation_file,
                                                          &g_w_walk_animation_file,
                                                          &g_y_walk_animation_file,
                                                          &g_fly_pose_animation_file,
                                                          &g_fly_pose_animation_file,
                                                          &g_fly_pose_animation_file,
                                                          &g_fly_pose_animation_file,
                                                          &g_jump_to_fly_animation_file,
                                                          &g_jump_to_fly_animation_file,
                                                          &g_jump_to_fly_animation_file,
                                                          &g_jump_to_fly_animation_file,
                                                          &g_roll_jump_animation_file,
                                                          &g_roll_jump_animation_file,
                                                          &g_roll_jump_animation_file,
                                                          &g_roll_jump_animation_file,
                                                          &g_roll_jump_end_animation_file,
                                                          &g_roll_jump_end_animation_file,
                                                          &g_roll_jump_end_animation_file,
                                                          &g_roll_jump_end_animation_file,
                                                          &g_tjmp1_animation_file,
                                                          &g_tjmp1_animation_file,
                                                          &g_tjmp1_animation_file,
                                                          &g_tjmp1_animation_file,
                                                          &g_tjmp2_animation_file,
                                                          &g_tjmp2_animation_file,
                                                          &g_tjmp2_animation_file,
                                                          &g_tjmp2_animation_file,
                                                          &g2_jmp1_animation_file,
                                                          &g2_jmp1_animation_file,
                                                          &g2_jmp1_animation_file,
                                                          &g2_jmp1_animation_file,
                                                          &g2_jmp2_animation_file,
                                                          &g2_jmp2_animation_file,
                                                          &g2_jmp2_animation_file,
                                                          &g2_jmp2_animation_file,
                                                          &g2_jmped_animation_file,
                                                          &g2_jmped_animation_file,
                                                          &g2_jmped_animation_file,
                                                          &g2_jmped_animation_file,
                                                          &g_jmped_animation_file,
                                                          &g_jmped_animation_file,
                                                          &g_jmped_animation_file,
                                                          &g_jmped_animation_file,
                                                          &g_jump_animation_file,
                                                          &g_jump_animation_file,
                                                          &g_jump_animation_file,
                                                          &g_jump_animation_file,
                                                          &g_land_animation_file,
                                                          &g_land_animation_file,
                                                          &g_land_animation_file,
                                                          &g_land_animation_file,
                                                          &g_laend_animation_file,
                                                          &g_laend_animation_file,
                                                          &g_laend_animation_file,
                                                          &g_laend_animation_file,
                                                          &g_roll_animation_file,
                                                          &g_roll_animation_file,
                                                          &g_roll_animation_file,
                                                          &g_roll_animation_file,
                                                          &g_monkey_wait_l_animation_file,
                                                          &g_monkey_wait_l_animation_file,
                                                          &g_monkey_wait_l_animation_file,
                                                          &g_monkey_wait_l_animation_file,
                                                          &g_monkey_wait_r_animation_file,
                                                          &g_monkey_wait_r_animation_file,
                                                          &g_monkey_wait_r_animation_file,
                                                          &g_monkey_wait_r_animation_file,
                                                          &g_monkey_l_to_r_animation_file,
                                                          &g_monkey_l_to_r_animation_file,
                                                          &g_monkey_l_to_r_animation_file,
                                                          &g_monkey_l_to_r_animation_file,
                                                          &g_monkey_r_to_l_animation_file,
                                                          &g_monkey_r_to_l_animation_file,
                                                          &g_monkey_r_to_l_animation_file,
                                                          &g_monkey_r_to_l_animation_file,
                                                          &g_monkey_start_animation_file,
                                                          &g_monkey_start_animation_file,
                                                          &g_monkey_start_animation_file,
                                                          &g_monkey_start_animation_file,
                                                          &g_wall_walk_l_animation_file,
                                                          &g_wall_walk_l_animation_file,
                                                          &g_wall_walk_l_animation_file,
                                                          &g_wall_walk_l_animation_file,
                                                          &g_wall_walk_r_animation_file,
                                                          &g_wall_walk_r_animation_file,
                                                          &g_wall_walk_r_animation_file,
                                                          &g_wall_walk_r_animation_file,
                                                          &g_wall_wait_animation_file,
                                                          &g_wall_wait_animation_file,
                                                          &g_wall_wait_animation_file,
                                                          &g_wall_wait_animation_file,
                                                          &g_spin_jump_animation_file,
                                                          &g_spin_jump_animation_file,
                                                          &g_spin_jump_animation_file,
                                                          &g_spin_jump_animation_file,
                                                          &g_spin_jump_end_animation_file,
                                                          &g_spin_jump_end_animation_file,
                                                          &g_spin_jump_end_animation_file,
                                                          &g_spin_jump_end_animation_file,
                                                          &g_soft_step_animation_file,
                                                          &g_soft_step_animation_file,
                                                          &g_soft_step_animation_file,
                                                          &g_soft_step_animation_file,
                                                          &g_crawl_end_animation_file,
                                                          &g_crawl_end_animation_file,
                                                          &g_crawl_end_animation_file,
                                                          &g_crawl_end_animation_file,
                                                          &g_crawl_animation_file,
                                                          &g_crawl_animation_file,
                                                          &g_crawl_animation_file,
                                                          &g_crawl_animation_file,
                                                          &g_crawl_start_animation_file,
                                                          &g_crawl_start_animation_file,
                                                          &g_crawl_start_animation_file,
                                                          &g_crawl_start_animation_file,
                                                          &g_push_animation_file,
                                                          &g_push_animation_file,
                                                          &g_push_animation_file,
                                                          &g_push_animation_file,
                                                          &g_sliding_kick_end_animation_file,
                                                          &g_sliding_kick_end_animation_file,
                                                          &g_sliding_kick_end_animation_file,
                                                          &g_sliding_kick_end_animation_file,
                                                          &g_sliding_kick_animation_file,
                                                          &g_sliding_kick_animation_file,
                                                          &g_sliding_kick_animation_file,
                                                          &g_sliding_kick_animation_file,
                                                          &g_roll_kick_animation_file,
                                                          &g_roll_kick_animation_file,
                                                          &g_roll_kick_animation_file,
                                                          &g_roll_kick_animation_file,
                                                          &g_sfbdn_animation_file,
                                                          &g_sfbdn_animation_file,
                                                          &g_sfbdn_animation_file,
                                                          &g_sfbdn_animation_file,
                                                          &g_sffdn_animation_file,
                                                          &g_sffdn_animation_file,
                                                          &g_sffdn_animation_file,
                                                          &g_sffdn_animation_file,
                                                          &g_puton_cap_animation_file,
                                                          &g_puton_cap_animation_file,
                                                          &g_puton_cap_animation_file,
                                                          &g_puton_cap_animation_file,
                                                          &g_y_eat_animation_file,
                                                          &g_y_eat_animation_file,
                                                          &g_w_gswing_start_animation_file,
                                                          &g_y_eat_animation_file,
                                                          &g_y_eat_out_animation_file,
                                                          &g_y_eat_out_animation_file,
                                                          &g_w_gswing_pose_animation_file,
                                                          &g_y_eat_out_animation_file,
                                                          &g_y_eat_fail_animation_file,
                                                          &g_y_eat_fail_animation_file,
                                                          &g_w_gswing_throw_animation_file,
                                                          &g_y_eat_fail_animation_file,
                                                          &g_y_eat_success_animation_file,
                                                          &g_y_eat_success_animation_file,
                                                          &g_w_gswing_end_animation_file,
                                                          &g_y_eat_success_animation_file,
                                                          &g_y_lay_egg_animation_file,
                                                          &g_y_lay_egg_animation_file,
                                                          &g_y_lay_egg_animation_file,
                                                          &g_y_lay_egg_animation_file,
                                                          &g_struggle_animation_file,
                                                          &g_struggle_animation_file,
                                                          &g_struggle_animation_file,
                                                          &g_struggle_animation_file,
                                                          &g_shoot_to_fly_animation_file,
                                                          &g_shoot_to_fly_animation_file,
                                                          &g_shoot_to_fly_animation_file,
                                                          &g_shoot_to_fly_animation_file,
                                                          &g_shoot_animation_file,
                                                          &g_shoot_animation_file,
                                                          &g_shoot_animation_file,
                                                          &g_shoot_animation_file,
                                                          &g_sdrop_leg_animation_file,
                                                          &g_sdrop_leg_animation_file,
                                                          &g_sdrop_leg_animation_file,
                                                          &g_sdrop_leg_animation_file,
                                                          &g_sdrop_leg_wait_animation_file,
                                                          &g_sdrop_leg_wait_animation_file,
                                                          &g_sdrop_leg_wait_animation_file,
                                                          &g_sdrop_leg_wait_animation_file,
                                                          &g_sdrop_leg_end_animation_file,
                                                          &g_sdrop_leg_end_animation_file,
                                                          &g_sdrop_leg_end_animation_file,
                                                          &g_sdrop_leg_end_animation_file,
                                                          &g_sdrop_hip_end_animation_file,
                                                          &g_sdrop_hip_end_animation_file,
                                                          &g_sdrop_hip_end_animation_file,
                                                          &g_sdrop_hip_end_animation_file,
                                                          &g_sdrop_hip_animation_file,
                                                          &g_sdrop_hip_animation_file,
                                                          &g_sdrop_hip_animation_file,
                                                          &g_sdrop_hip_animation_file,
                                                          &g_sdrop_hip_wait_animation_file,
                                                          &g_sdrop_hip_wait_animation_file,
                                                          &g_sdrop_hip_wait_animation_file,
                                                          &g_sdrop_hip_wait_animation_file,
                                                          &g_sdrop_head_end_animation_file,
                                                          &g_sdrop_head_end_animation_file,
                                                          &g_sdrop_head_end_animation_file,
                                                          &g_sdrop_head_end_animation_file,
                                                          &g_sdrop_head_wait_animation_file,
                                                          &g_sdrop_head_wait_animation_file,
                                                          &g_sdrop_head_wait_animation_file,
                                                          &g_sdrop_head_wait_animation_file,
                                                          &g_sdrop_head_animation_file,
                                                          &g_sdrop_head_animation_file,
                                                          &g_sdrop_head_animation_file,
                                                          &g_sdrop_head_animation_file,
                                                          &g_sdrop_wait_animation_file,
                                                          &g_sdrop_wait_animation_file,
                                                          &g_sdrop_wait_animation_file,
                                                          &g_sdrop_wait_animation_file,
                                                          &g_sdrop_walk_animation_file,
                                                          &g_sdrop_walk_animation_file,
                                                          &g_sdrop_walk_animation_file,
                                                          &g_sdrop_walk_animation_file,
                                                          &g_p_koopa_throw_animation_file,
                                                          &g_p_koopa_throw_animation_file,
                                                          &g_p_koopa_throw_animation_file,
                                                          &g_p_koopa_throw_animation_file,
                                                          &g_p_koopa_h_wait_animation_file,
                                                          &g_p_koopa_h_wait_animation_file,
                                                          &g_p_koopa_h_wait_animation_file,
                                                          &g_p_koopa_h_wait_animation_file,
                                                          &g_p_koopa_hold_animation_file,
                                                          &g_p_koopa_hold_animation_file,
                                                          &g_p_koopa_hold_animation_file,
                                                          &g_p_koopa_hold_animation_file,
                                                          &g_fall_sand_animation_file,
                                                          &g_fall_sand_animation_file,
                                                          &g_fall_sand_animation_file,
                                                          &g_fall_sand_animation_file,
                                                          &g_swim_die_animation_file,
                                                          &g_swim_die_animation_file,
                                                          &g_swim_die_animation_file,
                                                          &g_swim_die_animation_file,
                                                          &g_drown_die_animation_file,
                                                          &g_drown_die_animation_file,
                                                          &g_drown_die_animation_file,
                                                          &g_drown_die_animation_file,
                                                          &g_return_star_animation_file,
                                                          &g_return_star_animation_file,
                                                          &g_return_star_animation_file,
                                                          &g_return_star_animation_file,
                                                          &g_n_carry_start_animation_file,
                                                          &g_n_carry_start_animation_file,
                                                          &g_n_carry_start_animation_file,
                                                          &g_n_carry_start_animation_file,
                                                          &g_n_carry_wait_animation_file,
                                                          &g_n_carry_wait_animation_file,
                                                          &g_n_carry_wait_animation_file,
                                                          &g_n_carry_wait_animation_file,
                                                          &g_n_carry_walk_animation_file,
                                                          &g_n_carry_walk_animation_file,
                                                          &g_n_carry_walk_animation_file,
                                                          &g_n_carry_walk_animation_file,
                                                          &g_n_carry_pose_animation_file,
                                                          &g_n_carry_pose_animation_file,
                                                          &g_n_carry_pose_animation_file,
                                                          &g_n_carry_pose_animation_file,
                                                          &g_n_carry_put_animation_file,
                                                          &g_n_carry_put_animation_file,
                                                          &g_n_carry_put_animation_file,
                                                          &g_n_carry_put_animation_file,
                                                          &g_n_carry_lost_animation_file,
                                                          &g_n_carry_lost_animation_file,
                                                          &g_n_carry_lost_animation_file,
                                                          &g_n_carry_lost_animation_file,
                                                          &g_door_push_animation_file,
                                                          &g_door_push_animation_file,
                                                          &g_door_push_animation_file,
                                                          &g_door_push_animation_file,
                                                          &g_door_pull_animation_file,
                                                          &g_door_pull_animation_file,
                                                          &g_door_pull_animation_file,
                                                          &g_door_pull_animation_file,
                                                          &g_h_carry_start_animation_file,
                                                          &g_h_carry_start_animation_file,
                                                          &g_h_carry_start_animation_file,
                                                          &g_h_carry_start_animation_file,
                                                          &g_h_carry_walk_animation_file,
                                                          &g_h_carry_walk_animation_file,
                                                          &g_h_carry_walk_animation_file,
                                                          &g_h_carry_walk_animation_file,
                                                          &g_h_carry_wait_animation_file,
                                                          &g_h_carry_wait_animation_file,
                                                          &g_h_carry_wait_animation_file,
                                                          &g_h_carry_wait_animation_file,
                                                          &g_h_carry_throw_animation_file,
                                                          &g_h_carry_throw_animation_file,
                                                          &g_h_carry_throw_animation_file,
                                                          &g_h_carry_throw_animation_file,
                                                          &g_star_open_animation_file,
                                                          &g_star_open_animation_file,
                                                          &g_star_open_animation_file,
                                                          &g_star_open_animation_file,
                                                          &g_key_open_animation_file,
                                                          &g_key_open_animation_file,
                                                          &g_key_open_animation_file,
                                                          &g_key_open_animation_file,
                                                          &g_key_get_animation_file,
                                                          &g_key_get_animation_file,
                                                          &g_key_get_animation_file,
                                                          &g_w_key_get_animation_file,
                                                          &g_cold_wait_start_animation_file,
                                                          &g_cold_wait_start_animation_file,
                                                          &g_cold_wait_start_animation_file,
                                                          &g_cold_wait_start_animation_file,
                                                          &g_cold_wait_animation_file,
                                                          &g_cold_wait_animation_file,
                                                          &g_cold_wait_animation_file,
                                                          &g_cold_wait_animation_file,
                                                          &g_cold_wait_end_animation_file,
                                                          &g_cold_wait_end_animation_file,
                                                          &g_cold_wait_end_animation_file,
                                                          &g_cold_wait_end_animation_file,
                                                          &g_puton_t_cap_animation_file,
                                                          &g_puton_t_cap_animation_file,
                                                          &g_puton_t_cap_animation_file,
                                                          &g_puton_t_cap_animation_file,
                                                          &g_first_change_animation_file,
                                                          &g_l_first_change_animation_file,
                                                          &g_w_first_change_animation_file,
                                                          &g_first_change_animation_file,
                                                          &g_scale_up_animation_file,
                                                          &g_scale_up_animation_file,
                                                          &g_scale_up_animation_file,
                                                          &g_scale_up_animation_file,
                                                          &g_su_jump_end_animation_file,
                                                          &g_su_jump_end_animation_file,
                                                          &g_su_jump_end_animation_file,
                                                          &g_su_jump_end_animation_file,
                                                          &g_su_jump_animation_file,
                                                          &g_su_jump_animation_file,
                                                          &g_su_jump_animation_file,
                                                          &g_su_jump_animation_file,
                                                          &g_su_walk_end_animation_file,
                                                          &g_su_walk_end_animation_file,
                                                          &g_su_walk_end_animation_file,
                                                          &g_su_walk_end_animation_file,
                                                          &g_su_walk_animation_file,
                                                          &g_su_walk_animation_file,
                                                          &g_su_walk_animation_file,
                                                          &g_su_walk_animation_file,
                                                          &g_su_walk_start_animation_file,
                                                          &g_su_walk_start_animation_file,
                                                          &g_su_walk_start_animation_file,
                                                          &g_su_walk_start_animation_file,
                                                          &g_su_wait_animation_file,
                                                          &g_su_wait_animation_file,
                                                          &g_su_wait_animation_file,
                                                          &g_su_wait_animation_file,
                                                          &g_su_hiped_animation_file,
                                                          &g_su_hiped_animation_file,
                                                          &g_su_hiped_animation_file,
                                                          &g_su_hiped_animation_file,
                                                          &g_su_hipat_animation_file,
                                                          &g_su_hipat_animation_file,
                                                          &g_su_hipat_animation_file,
                                                          &g_su_hipat_animation_file,
                                                          &g_su_hipsr_animation_file,
                                                          &g_su_hipsr_animation_file,
                                                          &g_su_hipsr_animation_file,
                                                          &g_su_hipsr_animation_file,
                                                          &g_su_run_animation_file,
                                                          &g_su_run_animation_file,
                                                          &g_su_run_animation_file,
                                                          &g_su_run_animation_file,
                                                          &g_return_nocap_animation_file,
                                                          &g_return_nocap_animation_file,
                                                          &g_return_nocap_animation_file,
                                                          &g_return_nocap_animation_file,
                                                          &g_swim_animation_file,
                                                          &g_swim_animation_file,
                                                          &g_swim_animation_file,
                                                          &g_swim_animation_file,
                                                          &g_swim_in_animation_file,
                                                          &g_swim_in_animation_file,
                                                          &g_swim_in_animation_file,
                                                          &g_swim_in_animation_file,
                                                          &g_swim_wait_animation_file,
                                                          &g_swim_wait_animation_file,
                                                          &g_swim_wait_animation_file,
                                                          &g_swim_wait_animation_file,
                                                          &g_paddle1_animation_file,
                                                          &g_paddle1_animation_file,
                                                          &g_paddle1_animation_file,
                                                          &g_paddle1_animation_file,
                                                          &g_paddle2_animation_file,
                                                          &g_paddle2_animation_file,
                                                          &g_paddle2_animation_file,
                                                          &g_paddle2_animation_file,
                                                          &g_paddle_end_animation_file,
                                                          &g_paddle_end_animation_file,
                                                          &g_paddle_end_animation_file,
                                                          &g_paddle_end_animation_file,
                                                          &g_swim_star_get_animation_file,
                                                          &g_swim_star_get_animation_file,
                                                          &g_swim_star_get_animation_file,
                                                          &g_swim_star_get_animation_file,
                                                          &g_swim_damage_animation_file,
                                                          &g_swim_damage_animation_file,
                                                          &g_swim_damage_animation_file,
                                                          &g_swim_damage_animation_file,
                                                          &g_swim_attack_animation_file,
                                                          &g_swim_attack_animation_file,
                                                          &g_swim_attack_animation_file,
                                                          &g_swim_attack_animation_file,
                                                          &g_swim_carry_animation_file,
                                                          &g_swim_carry_animation_file,
                                                          &g_swim_carry_animation_file,
                                                          &g_swim_carry_animation_file,
                                                          &g_paddle_carry_animation_file,
                                                          &g_paddle_carry_animation_file,
                                                          &g_paddle_carry_animation_file,
                                                          &g_paddle_carry_animation_file,
                                                          &g_swim_throw_animation_file,
                                                          &g_swim_throw_animation_file,
                                                          &g_swim_throw_animation_file,
                                                          &g_swim_throw_animation_file,
                                                          &g_op_go_animation_file,
                                                          &g_l_op_nod_animation_file,
                                                          &g_w_op_nod_animation_file,
                                                          &g_y_op_lie_to_sit_animation_file,
                                                          &g_op_wait_animation_file,
                                                          &g_op_wait_animation_file,
                                                          &g_op_wait_animation_file,
                                                          &g_y_op_sit_to_stand_animation_file,
                                                          &g_y_op_sit_wait_animation_file,
                                                          &g_l_op_turn_animation_file,
                                                          &g_w_op_turn_animation_file,
                                                          &g_y_op_sit_wait_animation_file,
                                                          &g_y_op_stand_wait_animation_file,
                                                          &g_l_op_look_wario_animation_file,
                                                          &g_w_op_look_luigi_animation_file,
                                                          &g_y_op_stand_wait_animation_file,
                                                          &g_w_op_point_animation_file,
                                                          &g_w_op_point_animation_file,
                                                          &g_w_op_point_animation_file,
                                                          &g_w_op_point_animation_file,
                                                          &g_ed_wait_animation_file,
                                                          &g_l_ed_wait_animation_file,
                                                          &g_w_ed_wait_animation_file,
                                                          &g_y_ed_wait_animation_file };
u8 s_dead_hit_fall_frames[] = { 46, 20, 0, 0 };
u16 s_punch_kick_cooldowns[] = { 6, 9, 15, 0 };
u8 s_hurt_land_frames[] = { 24, 24, 9, 10, 46, 18, 0, 0 };
u8 s_hurt_fall_start_frames[] = { 9, 10, 0, 0, 0, 0, 0, 0 };
extern int s_hurt_water_anims[];
extern u32 s_dead_hit_die_anims[];
int s_stuck_in_ground_start_anims[3]
        = { PLAYER_ANIM_SDROP_LEG, PLAYER_ANIM_SDROP_HEAD, PLAYER_ANIM_SDROP_HIP };
u32 s_stuck_in_ground_wait_anims[3]
        = { PLAYER_ANIM_SDROP_LEG_WAIT, PLAYER_ANIM_SDROP_HEAD_WAIT, PLAYER_ANIM_SDROP_HIP_WAIT };
u32 s_stuck_in_ground_end_anims[3]
        = { PLAYER_ANIM_SDROP_LEG_END, PLAYER_ANIM_SDROP_HEAD_END, PLAYER_ANIM_SDROP_HIP_END };
}

static inline int is_holding_object(daPly_c* player)
{
    return player->m_held_obj != 0;
}

static inline int is_riding_shell(daPly_c* player)
{
    return player->m_riding_shell != 0;
}

static inline int has_obj_in_mouth(daPly_c* player)
{
    return player->m_obj_in_mouth != 0;
}

enum PlayerActorId {
    da_ply_actor_yoshi_egg = 0x009,
    da_ply_actor_hatena_block = 0x014,
    da_ply_actor_item_block = 0x015,
    da_ply_actor_dosun = 0x0a1,
    da_ply_actor_batan = 0x0a4,
    da_ply_actor_batanking = 0x0a5,
    da_ply_actor_star = 0x0b2,
    da_ply_actor_silver_star = 0x0b3,
    da_ply_actor_bombking = 0x0bd,
    da_ply_actor_holhei = 0x0be,
    da_ply_actor_player = 0x0bf,
    da_ply_actor_batta_block = 0x0c1,
    da_ply_actor_block_s = 0x0c2,
    da_ply_actor_bombhei = 0x0ce,
    da_ply_actor_monkey_thief = 0x10b,
    da_ply_actor_monkey_star = 0x10c,
    da_ply_actor_obj_mario_cap = 0x10d,
    da_ply_actor_koopatail = 0x116,
    da_ply_actor_obj_key = 0x11a,
    da_ply_actor_dokan = 0x12a,
    da_ply_actor_power_up_item = 0x132,
    da_ply_actor_obj_1_uplogo = 0x14b
};

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == da_ply_actor_player;
}

static inline int IsVsMode(void)
{
    return g_game_mode == GAME_MODE_VS;
}

static inline int is_castle_fall_cutscene_running(void)
{
    return g_game_mode == GAME_MODE_CASTLE_FALL;
}

static inline int is_flag_set(dActor_c* actor, u32 bit)
{
    return (actor->m_flags & bit) != 0;
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

static inline int is_being_eaten(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_A) != 0;
}

VecFx32 s_endless_stairs_offset = { 0, -0xcd000, 0x19a000 };
extern "C" {
extern ModelFileRef g_luigi_cap_model_file;
extern ModelFileRef g_number_model_file;
extern ModelFileRef g_wario_cap_model_file;
extern ModelFileRef g_abuku_model_file;
extern ModelFileRef g_mario_cap_model_file;
extern int s_body_clsn_offset[];
extern int g_mirror_luigi_fade_dither;
extern int g_mirror_luigi_fade;
}

extern void enter_big_boos_haunt(void);
extern void exit_level(void);
extern "C" void release_transition_fader_if_idle(void);
extern "C" void open_circle_wipe(void);
extern void close_circle_wipe(void);
extern "C" {
extern int _fls(int a, int b);
extern int _fgr(int a, int b);
extern int _fflt(int value);
}

#include "menu/message/message_screen.h"
#include "engine/collision/terrain_event.h"
#include "engine/link/wireless_settings.h"

extern "C" int d_bg_ch_actr_is_on_ceiling(dBgCh_Actr*);
extern "C" void* d_bg_ch_actr_get_under_result(void*);
extern void d_bg_ch_actr_set_max_normal_y(dBgCh_Actr*, int);
extern "C" int clps_is_toxic(int*);
extern "C" void link_set_player_input_yaw(int idx_value, unsigned short val);
extern int slope_is_steep(unsigned int sel, int r1);
#include "game/actors/object/door.h"
#include "game/stage/area_ids.h"
#include "engine/link/wireless_session.h"

#define SQUISH_STEP_PRESSING 0
#define SQUISH_STEP_RECOVER 1
#define SQUISH_STEP_FLAT 2
#define SQUISH_STEP_HURT 3
#define SQUISH_STEP_CRUSHED 4

#define CANNON_STEP_ENTER 0
#define CANNON_STEP_AIM 1
#define CANNON_STEP_SHOT 2
#define CANNON_STEP_TO_FLY 3

#define JUMP_COMBO_SINGLE 0
#define JUMP_COMBO_DOUBLE 1
#define JUMP_COMBO_TRIPLE 2

#define PLAYER_DEATH_FELL_OUT 1
#define PLAYER_DEATH_KNOCKED_DOWN 2
#define PLAYER_DEATH_QUICKSAND 3
#define PLAYER_DEATH_ELECTROCUTED 4
#define PLAYER_DEATH_TOXIC_GAS 5
#define PLAYER_DEATH_EATEN 6
#define PLAYER_DEATH_OUT_OF_AIR 7
#define PLAYER_DEATH_DROWNED 8
#define PLAYER_DEATH_WHIRLPOOL 9

#define PUNCH_KICK_STEP_PUNCH 0
#define PUNCH_KICK_STEP_KICK 2

#define HEAD_ROT_OFF 0
#define HEAD_ROT_ADD 1
#define HEAD_ROT_SET 2
#define HEAD_ROT_SET_SWIZZLED 3
#define HEAD_ROT_EASE_BACK 4

#define ROOT_MOTION_OFF 0
#define ROOT_MOTION_HORZ_LATCH 1
#define ROOT_MOTION_WITH_Y_LATCH 3

#define PHASE_JUMBO_STAR_CUTSCENE_FALLING 0
#define PHASE_JUMBO_STAR_CUTSCENE_FLYING 2

#define PLAYER_EVENT_NONE 0
#define PLAYER_EVENT_WING_CAP 1
#define PLAYER_EVENT_BALLOON 2
#define PLAYER_EVENT_VANISH 3
#define PLAYER_EVENT_METAL 4
#define PLAYER_EVENT_FIRE 5
#define PLAYER_EVENT_FIRST_CAP 6
#define PLAYER_EVENT_FIRST_LEVEL_EVENT 7

#define PLAYER_EVENT_STEP_AIM_CAMERA 0
#define PLAYER_EVENT_STEP_FREEZE 1
#define PLAYER_EVENT_STEP_OPEN_MESSAGE 2
#define PLAYER_EVENT_STEP_WAIT_MESSAGE 3
#define PLAYER_EVENT_STEP_WAIT_CAMERA 4

#define LEVEL_ENTER_STAND 0
#define LEVEL_ENTER_SWIM 1
#define LEVEL_ENTER_FLY 2
#define LEVEL_ENTER_ROLL 3
#define LEVEL_ENTER_FALL 4
#define LEVEL_ENTER_FALL_LOST_LIFE 5
#define LEVEL_ENTER_RETURN 8
#define LEVEL_ENTER_RETURN_LOST_LIFE 9
#define LEVEL_ENTER_FLY_ROLL 0xa
#define LEVEL_ENTER_PAINTING 0xb
#define LEVEL_ENTER_PAINTING_LOST_LIFE 0xc
#define LEVEL_ENTER_JUMP_OUT 0xd
#define LEVEL_ENTER_FALL_WITH_STAR 0xf
#define LEVEL_ENTER_RETURN_WITH_KEY 0x10
#define LEVEL_ENTER_JUMP_OUT_SHORT 0x11
#define LEVEL_ENTER_PAINTING_WITH_KEY 0x12

#define LEVEL_ENTER_PHASE_FALL 0
#define LEVEL_ENTER_PHASE_LANDING 1
#define LEVEL_ENTER_PHASE_FINISH 2
#define LEVEL_ENTER_PHASE_FLY_IN 3
#define LEVEL_ENTER_PHASE_FIND_WATER 4
#define LEVEL_ENTER_PHASE_LAUNCH 5
#define LEVEL_ENTER_PHASE_SHOW_KEY 6

#define PLAYER_RES_SILVER_STARS     0x1
#define PLAYER_RES_MARIO_CAP        0x2
#define PLAYER_RES_LUIGI_CAP        0x4
#define PLAYER_RES_WARIO_CAP        0x8
#define PLAYER_RES_KEY_MODELS       0x10
#define PLAYER_RES_POWERUP_MODELS   0x20
#define PLAYER_RES_OTHER_CHAR_ANIMS 0x40

#define CAP_PHASE_MASK 7
#define CAP_PHASE_NONE 0
#define CAP_PHASE_TOON_ON 1
#define CAP_PHASE_WAIT 2
#define CAP_PHASE_LOAD_ANIMS 3
#define CAP_PHASE_FLICKER 4
#define CAP_PHASE_SETTLE 5
#define CAP_PHASE_FADE 6
#define CAP_PHASE_TOON_OFF 7
#define CAP_FLAG_OTHER_CHAR 0x8000

#define ANIM_SCRIPT_NONE 0
#define ANIM_SCRIPT_OP_WAIT 1
#define ANIM_SCRIPT_OP_GO 2
#define ANIM_SCRIPT_OP_STAND_UP 3
#define ANIM_SCRIPT_OP_POINT 4
#define ANIM_SCRIPT_ED_WAIT 5
#define ANIM_SCRIPT_ED_LOOK_LEFT 6
#define ANIM_SCRIPT_ED_NOD 7
#define ANIM_SCRIPT_ED_CAP_OFF 8
#define ANIM_SCRIPT_ED_KISS_WAIT 9
#define ANIM_SCRIPT_ED_KISS_TO_POSE 10
#define ANIM_SCRIPT_ED_WAVE 11
#define ANIM_SCRIPT_ED_PUT_UP_WAIT 12
#define ANIM_SCRIPT_ED_KISS_POSE 13
#define ANIM_SCRIPT_ED_FLY_START 14
#define ANIM_SCRIPT_ED_FLY 15
#define ANIM_SCRIPT_ED_LOOK_LEFT2 16
#define ANIM_SCRIPT_ED_BRAKE 17
#define ANIM_SCRIPT_ED_CAP_OFF_WAIT 18

#define QUICKSAND_RUN_ON_SAND 0x1
#define QUICKSAND_RUN_LATCHED 0x80

#define POWERUP_DURATION 600
#define WING_CAP_DURATION 1800
#define POWERUP_BLINK_FRAMES 63
#define HURT_INVINCIBLE_FRAMES 36
#define SLEEP_IDLE_FRAMES 900
#define DIZZY_FRAMES 300
#define TELEPORT_FADE_FRAMES 0x10
#define TELEPORT_COOLDOWN_FRAMES 60
#define YOSHI_MOUTH_HOLD_FRAMES 90
#define YOSHI_EGG_FRAMES 210

#define ON_WALL_STEP_SIDLE_LEFT 0
#define ON_WALL_STEP_SIDLE_RIGHT 1
#define ON_WALL_STEP_PUSH 2

#define DEAD_HIT_WORK_FALL 0
#define DEAD_HIT_WORK_LAND 1
#define DEAD_HIT_WORK_DIE 2
#define DEAD_HIT_WORK_DEAD 3

#define CEILING_GRATE_STEP_GRAB 0
#define CEILING_GRATE_STEP_HANG 1
#define CEILING_GRATE_STEP_MOVE 2
#define CROUCH_STEP_START 0
#define CROUCH_STEP_WAIT 1
#define CROUCH_STEP_END 2
#define CRAWL_STEP_START 3
#define CRAWL_STEP_MOVE 4
#define CRAWL_STEP_END 5
#define BURN_STEP_JUMP 0
#define BURN_STEP_RUN 1
#define OPENING_STEP_SIT_DOWN 0
#define OPENING_STEP_SITTING 1
#define OPENING_STEP_STAND_UP 2
#define OPENING_STEP_STANDING 3
#define RESPAWN_STEP_FALL 0
#define RESPAWN_STEP_LAND 1
#define RESPAWN_STEP_STAND 2
#define SWING_STEP_EAT_OUT 0
#define SWING_STEP_PULL 1
#define SWING_STEP_SUCCESS 2
#define SWING_STEP_FAIL 3
#define TELEPORT_STEP_FADE_OUT 0
#define TELEPORT_STEP_FADE_IN 1
#define HEADSTAND_STEP_START 2
#define HEADSTAND_STEP_WAIT 3
#define HEADSTAND_STEP_END 4
#define OWL_STEP_RISE 0
#define OWL_STEP_CARRIED 1
#define OWL_STEP_MESSAGE 2
#define OWL_STEP_CAMERA_BACK 3
#define OWL_STEP_CARRIED_TIMED 4

#define PLY_NO_FLOOR_Y 0x80000000

#define ENDLESS_STAIRS_STAR_COUNT              80
#define GROUND_SOUND_SUBMUSIC_A                0xa
#define GROUND_SOUND_SUBMUSIC_B                0xb

#define DASH_CHARGE_FRAMES                     30
#define DASH_ANIM_SPEED_STEP                   0x111

#define CLIMB_WALK_TIMER_FRAMES                3
#define CROUCH_TIMER_FRAMES                    10
#define HOLD_HEAVY_TIMER_FRAMES                10
#define DASH_BOOST_TIMER_FRAMES                30
#define STICK_GRACE_TIMER_FRAMES               4
#define SCALE_ANIM_HOLD_FRAMES                 10
#define SLIDE_STOPPED_FRAMES                   30

#define MARIO_CAP_KIND_ED_CAP_OFF              0x14
#define MARIO_CAP_KIND_ED_KISS_WAIT            0x15
#define MARIO_CAP_KIND_ED_KISS_TO_POSE         0x16
#define MARIO_CAP_KIND_CHANGE                  0xa
#define MARIO_CAP_KIND_DOOR_REWARD             0xf
#define MARIO_CAP_KIND_DROPPED                 5

#define PLAYER_HEALTH_FULL                     0x880
#define TALK_ARG_FIELD_MASK                    3
#define TALK_ARG_CAMERA_SHIFT                  2
#define TALK_AFTER_END                         0
#define TALK_AFTER_HELD_BY_ACTOR               1
#define TALK_AFTER_FADE_MUSIC                  2
#define TALK_CAMERA_LOOK_TARGET                0
#define TALK_CAMERA_TALK                       1
#define TALK_CAMERA_HOLD_SCRIPT                     2

#define PLAYER_TEXSEQ_VS_FIRST                 0x11
#define PLAYER_TEXSEQ_END                      0x19

#define PLY_BONE_SPINE                         8
#define PLY_BONE_HEAD                          15
#define GROUND_SOUND_WATER                     3
#define RGB555_R_MASK                          0x1f
#define RGB555_G_MASK                          0x3e0
#define RGB555_B_MASK                          0x7c00

#define CONTROLLER_INPUT_STRIDE                0x18
#define STICK_LOW_SINGLE                       0x471
#define STICK_LOW_DUAL                         0x555
#define STICK_HIGH_SINGLE                      0x955
#define STICK_HIGH_DUAL                        0xaaa
#define STICK_SCALE_SINGLE                     0x24
#define STICK_SCALE_DUAL                       0x30
#define STICK_LOSPD_SINGLE                     0xa
#define STICK_LOSPD_DUAL                       0x10
#define STICK_HISPD_SINGLE                     0x15
#define STICK_HISPD_DUAL                       0x20
#define STICK_FULL_SINGLE                      0xdc7
#define STICK_FULL_DUAL                        0xe00
#define PLAYER_OPACITY_MAX                     0x1f
#define EGG_PARAM_COUNT_MASK                   0xf
#define EGG_PARAM_COUNT_SHIFT                  2

#define FLOOR_CLASS_NORMAL                     0
#define FLOOR_CLASS_GRIPPY_A                   1
#define FLOOR_CLASS_GRIPPY_B                   2
#define FLOOR_CLASS_SLIPPERY                   3
#define FLOOR_CLASS_VERY_SLIPPERY_A            4
#define FLOOR_CLASS_VERY_SLIPPERY_B            5
#define QUICKSAND_JUMP_TIMER_FRAMES            2
#define WATER_ENTRY_WALK_TIMER_FRAMES          15
#define SWIM_ENTRY_JUMP_COMBO_FRAMES           20
#define RACE_TIMER_CLOCK_HZ                    33514000
#define RACE_STAR_TIME_LIMIT_SECONDS           20
#define LOW_HEALTH_ALARM_MAX                   2
#define PLAYER_HEALTH_UNIT                     0x100
#define TOXIC_DAMAGE_INTERVAL_FRAMES           64
#define QUICKSAND_RUN_TIMER_FRAMES             30
#define WATER_RUN_TIMER_FAST_FRAMES            60
#define WATER_RUN_TIMER_SLOW_FRAMES            30
#define spl_ine_num_control_points              4
#define spl_ine_speed_divisor                   1000
#define JUMBO_STAR_DUST_FRAME_A                0x6d
#define JUMBO_STAR_DUST_FRAME_B                0x8d
#define JUMBO_STAR_VOICE_FRAME_A               0x77
#define JUMBO_STAR_VOICE_FRAME_B               0x97
#define OPENING_WIPE_WAIT_FRAMES               38
#define RESPAWN_TIMER_FRAMES                   10
#define PLAYER_EVENT_FREEZE_FRAMES             10
#define FIRST_CAP_SOUND_OBJ_TYPE               5
#define FIRST_CAP_SOUND_ID                     0x2a
#define KUPPA_MSG_BGM_FRAMES                   30
#define PLAYER_EVENT_BOMBHEI_MAP               7
#define PLAYER_EVENT_BATTAN_KING_MAP           8
#define PLAYER_EVENT_SNOW_MT                   9
#define PLAYER_EVENT_FIRE_LAND                 10
#define PLAYER_EVENT_KOOPA1_MAP                11
#define PLAYER_EVENT_HABATAKE                  12

#define ANIM_ED_NOD_PARTICLE_FRAME             0x1e
#define SCRIPT_WINGS_FRAMES                    408
#define SCRIPT_POS_Y_OFFSET                    2
#define SCRIPT_POS_Z_OFFSET                    4
#define SCRIPT_POS_ANGLE_OFFSET                6
#define SCRIPT_RECORD_CMD_OFFSET               6
#define SCRIPT_RECORD_ARGS_OFFSET              7
#define SCRIPT_CMD_SET_POSE                    0
#define SCRIPT_CMD_WALK_TO_POS                 1
#define SCRIPT_CMD_SET_ACTOR_FLAGS             2
#define SCRIPT_CMD_FALL_ASLEEP                 3
#define SCRIPT_CMD_PLAY_VOICE                  4
#define SCRIPT_CMD_PLAY_BANK0_SOUND            5
#define SCRIPT_CMD_PLAY_BANK3_SOUND            6
#define SCRIPT_CMD_PRESS_BUTTONS               7
#define SCRIPT_CMD_GIVE_WINGS                  8
#define SCRIPT_CMD_KNOCK_AWAY                  9
#define SCRIPT_CMD_SET_ANIM_SCRIPT             10
#define SCRIPT_CMD_TURN_TO_ANGLE               11
#define SCRIPT_CMD_SET_WALK_SPEED              12
#define SCRIPT_CMD_DESPAWN                     13
#define HELD_OBJ_QUEUE_SIZE                    5
#define MEGA_KILLS_FOR_1UP                     8
#define SCALE_ANIM_SHRINK_FROM_MEGA            3
#define PLY_BODY_MODEL_METAL                   4
#define PLY_HEAD_MODEL_ALT_OFFSET              4
#define PLY_HEAD_MODEL_BALLOON                 8
#define PLY_HEAD_MODEL_METAL                   9
#define PLY_HEAD_MODEL_FIRST_SPECIAL           4
#define PLAYER_CHAR_INDEX_MASK                 3
#define PLAYER_ANIM_FILES_PER_ANIM             4
#define PLAYER_ANIM_VS_FIRST                   0x11
#define PLAYER_ANIM_VS_END                     0x72
#define PLY_POLYGON_MODE_TOON                  2
#define CAP_FLICKER_PERIOD_SAME_CHAR           3
#define CAP_FLICKER_PERIOD_OTHER_CHAR          2
#define CAP_TIME_ROW_LEN                       5
#define CAP_TIME(phase)                        ((phase) - CAP_PHASE_WAIT)
#define CAP_CHANGE_SETTLE_FRAMES               47
#define GROUND_SOUND_SNOW                      6
#define GROUND_SOUND_SAND                      8
#define GROUND_SOUND_FLOWER                    9
#define CURRENT_FLOW_PARTICLE_BACK_OFFSET      0x2bc

#define ANIM_ED_CAP_OFF_CAP_REMOVED_FRAME      0xc
#define ANIM_ED_KISS_CAP_BACK_FRAME            0x5d
#define ANIM_ED_KISS_THROW_FRAME               0x45
#define PLY_CRAWL_STEP_FRAME_A                 0xe
#define PLY_CRAWL_STEP_FRAME_B                 0x1c
#define PLY_FOOTSTEP_FRAME_A                   4
#define PLY_FOOTSTEP_FRAME_B                   0x13
#define PLY_LIFT_GRAB_FRAME                    6
#define ANIM_RETURN_VOICE_FRAME                0x58
#define ANIM_RETURN_CLEAR_SCREEN_FRAME         0x75
#define ANIM_RETURN_DOWN_MAMMAMIA_FRAME        0x52
#define ANIM_RETURN_STAR_VOICE_FRAME           0x20
#define ANIM_RETURN_NOCAP_VOICE_FRAME          0x23
#define ANIM_RETURN_NOCAP_CLEAR_SCREEN_FRAME   0x8e
#define ANIM_PUT_CAP_ON_FRAME                  0x1c
#define ANIM_DOOR_UNLOCK_SOUND_FRAME           0x5f
#define ANIM_DOOR_KEY_SET_SOUND_FRAME          0x3c
#define ANIM_STAR_DOOR_UNLOCK_SOUND_FRAME      0x40
#define ANIM_MEGA_GROW_PARTICLE_A_FRAME        4
#define ANIM_MEGA_GROW_PARTICLE_B_FRAME        2
#define ANIM_MEGA_GROW_END_FRAME               0x2f
#define ANIM_STAR_DOOR_TIMER_START_FRAME       0x20
#define ANIM_HANG_JUMP_UP_LAND_SOUND_FRAME     0x1e
#define ANIM_MARIO_YAWN_VOICE_FRAME            0x5a
#define ANIM_MARIO_TAPWAIST_FRAME_A            0x3a
#define ANIM_MARIO_TAPWAIST_FRAME_B            0x44
#define ANIM_LUIGI_YAWN_VOICE_FRAME            0x6e
#define ANIM_LUIGI_HANDRUB_FRAME               0x32
#define ANIM_WARIO_NECK_FRAME                  0x20
#define ANIM_WARIO_SHOULDER_FRAME_A            0x47
#define ANIM_WARIO_SHOULDER_FRAME_B            0x60
#define ANIM_YOSHI_BOUND_FRAME                 0xad
#define YOSHI_MOUTH_ANIM_RESET_FRAME           3
#define YOSHI_EGG_LAY_FRAME                    7
#define YOSHI_EAT_OBJ_TO_BODY_FRAME            0xa
#define YOSHI_EAT_TRY_FRAME                    0xc
#define YOSHI_SPIT_START_FRAME                 3
#define YOSHI_SPIT_RELEASE_FRAME               4
#define YOSHI_EGG_THROW_FRAME                  6
#define SQUISH_SCAN_NONE_ABOVE -64
#define SQUISH_SCAN_MAX 0xa0
#define SQUISH_FLATTEN_START 0x20
#define SQUISH_HURT_UNITS 3
#define HURT_VARIANT_DIZZY 2
#define WAKE_UP_AIRBORNE 2
#define BLEND_BRIGHTNESS_ALL_PLANES 0x3f
#define PLAYER_MODEL_SETS 4
#define PLAYER_HEAD_NOCAP_BASE 4
#define PLAYER_MODEL_INDEX_YOSHI 3
#define PLAYER_ID_SHIFT 6
#define PLAYER_SUB_SHIFT 3
#define SLIDE_FLAT_NORMAL_Y_SLIPPERY 0xf04
#define SLIDE_FLAT_NORMAL_Y_VERY_SLIPPERY 0xf74
#define SLIDE_FLAT_NORMAL_Y_DEFAULT 0xddb
#define PLAYER_FALL_DAMAGE_BIG 4
#define PLAYER_FALL_DAMAGE_MEDIUM 2
#define PLAYER_INVINCIBLE_BLINK_BIT 2
#define PLY_SHADOW_ALPHA 0xf
#define PLY_BONE_FLY_TRAIL_A 14
#define PLY_BONE_FLY_TRAIL_B 11
#define FLY_LOOP_PITCH_MAX 0x100
#define LAND_TIMER_FRAMES 2
#define LAND_COMBO_FRAMES 8
#define CRAZED_CRATE_BOUNCE_LARGE 2
#define PUNCH_KICK_COOLDOWN_FRAMES 16
#define PUNCH_KICK_INIT_TIMER_FRAMES 2
#define DCC_STUN_HIT 0x10000
#define GROUND_POUND_STEP_START 2
#define GROUND_POUND_LAND_TIMER_FRAMES 6
#define BALLOON_WOBBLE_LIMIT 0x100
#define BALLOON_WOBBLE_DAMP 0x20
#define BALLOON_WOBBLE_PULL 0x10
#define BALLOON_BOUNCE_SOUND_FRAMES 30
#define BALLOON_JUMP_TIMER_FRAMES 8
#define BALLOON_BOUNCE_WAIT_FRAMES 30
#define QUICKSAND_JUMP_FRAMES 6
#define OWL_CARRIED_TIMED_FRAMES 60
#define OWL_MESSAGE_ID 0xa3
#define HURT_ARG_INVINCIBLE 2
#define HURT_JUMP_COMBO_FRAMES 5
#define FALL_CHECK_NONE 0
#define FALL_CHECK_HURT 1
#define FALL_CHECK_BIG_LANDING 2
#define SWING_START_QUARTER_TURNS 5
#define SWING_START_FRAMES 60
#define SWING_SPIN_TIMER_FRAMES 10
#define SWING_FAST_SPIN_SPEED 0xf99
#define SWING_SLOW_SPIN_SPEED 0x800
#define BOWSER_TAIL_FAST_SPIN_SPEED 0xe00
#define BOWSER_TAIL_IDLE_FRAMES 0x78
#define THROW_RELEASE_FRAME 5
#define THROW_HEAVY_RELEASE_FRAME 7
#define THROW_PUT_DOWN_FRAME 0xd
#define GRABBED_MASH_TIMER_FRAMES 6
#define THROWN_TIMER_FRAMES 4
#define SLIDE_PHASE_STOPPED 2
#define BUTT_SLIDE_WAIT_FRAMES 6
#define SLIDE_BOUNCE_MIN_NORMAL_Y 0xfc1
#define SLIDE_FALL_STEPS 0x1e
#define PLAYER_ANIM_CARRY_POSE_FILE (PLAYER_ANIM_CARRY_POSE * PLAYER_ANIM_FILES_PER_ANIM)
#define PLAYER_ANIM_N_CARRY_POSE_FILE (PLAYER_ANIM_N_CARRY_POSE * PLAYER_ANIM_FILES_PER_ANIM)
#define TONGUE_END_PLAIN 0
#define TONGUE_END_CATCH 1
#define TONGUE_END_REWIND 2
#define FIND_EAT_TARGET_ANGLE DEG(50)
#define YOSHI_TONGUE_REWIND_FRAMES 10
#define YOSHI_SWALLOW_FRAMES 8
#define YOSHI_SWALLOW_CAP_FRAMES 12
#define FIRE_BREATH_FIRST_FRAME 4
#define YOSHI_FIRE_BREATHS 2
#define FIRE_BREATH_FRAMES 30
#define PUNCH_KICK_ATTACK_FIRST_PUNCH 0
#define PUNCH_KICK_ATTACK_SECOND_PUNCH 1
#define PUNCH_KICK_ATTACK_KICK 2
#define PUNCH_KICK_ATTACK_SWEEP_KICK 3
#define PLAYER_ATTACK_HIT_MASK 0x27fe0
#define BOUNCE_JUMP_COMBO_FRAMES 10
#define DROP_STAR_SOUND_OBJ_TYPE 3
#define STAR_DROP_SPAWN_PARAM 0x10
#define HURT_PHASE_LAND 0
#define HURT_PHASE_SLOW_DOWN 1
#define HURT_PHASE_TIMER 2
#define HURT_WORK_ANIM_MASK 0xf
#define HURT_WORK_VARIANT_MASK 0xf0
#define HURT_DIZZY_FRAMES 90
#define SLEEP_BUBBLE_SHRINK_FIRST_FRAME 6
#define SLEEP_BUBBLE_SHRINK_LAST_FRAME 0x1c
#define SLEEP_BUBBLE_GROW_FIRST_FRAME 0x24
#define SLEEP_BUBBLE_GROW_LAST_FRAME 0x3a
#define SLEEP_BUBBLE_POP_FRAME 0x3b
#define SLEEP_BUBBLE_STEP 0x180
#define SLEEP_BUBBLE_FAST_STEP 0x300
#define SLEEP_BUBBLE_FAST_FROM 0x2800
#define SLEEP_BUBBLE_POP_STEP 0x10
#define LOW_HEALTH_TIRED_MAX 2
#define TURN_RAMP_MAX 24
#define TURN_RAMP_DECAY 2
#define TURN_DIVISOR_MIN 4
#define TURN_DIVISOR_MAX 16
#define WALK_TIMER_FRAMES 60
#define WALK_START_TIMER_FRAMES 16
#define WALK_FAST_WAIT_FRAMES 16
#define NUM_DASH_VOICES 4
#define WALK_SOFT_STEP_FRAMES 0x17
#define WALK_SLOW_SOUND_FRAMES 0x1e
#define BONK_TIMER_FRAMES 16
#define BURN_TIMER_FRAMES 81
#define BURN_WORK_STEP 2
#define BURN_WORK_END 0xa0
#define ELECTROCUTE_WORK_UNDERWATER 2
#define ELECTROCUTE_FRAMES 30
#define ELECTROCUTE_INVINCIBLE_FRAMES 30
#define SPAT_OUT_FRAMES 4
#define LEDGE_REACH 64
#define LEDGE_REACH_MEGA 208
#define LEDGE_PROBE_HEIGHT 200
#define LEDGE_PROBE_HEIGHT_MEGA 500
#define LEDGE_TOP_MIN_HEIGHT 100
#define LEDGE_TOP_MIN_HEIGHT_MEGA 400
#define LEDGE_TOP_WINDOW 100
#define LEDGE_HANG_WAIT_FRAMES 2
#define WALL_SLIDE_TIMER_FRAMES 7
#define CROUCH_ENTER_TIMER_FRAMES 30
#define WAIT_SLEEP_TIMER_FRAMES 1800
#define SLEEP_VOICE_FRAME 0xd
#define HEAVY_CARRY_ANIM_WALK_OFFSET 4
#define HEAVY_CARRY_ANIM_WAIT_OFFSET 2
#define SWIM_TURN_ACCEL 0x40
#define DEBUG_SETTING_EGG_FLAG 0x238
#define DEBUG_SETTING_SLOPE_PUSH 0x244
#define DEBUG_SETTING_NO_DAMAGE 0x248
#define DEBUG_SETTING_RESET_STATE_WORK 0x24c
#define SWIM_IDLE_GRACE_FRAMES 30
#define SWIM_CARRY_FRAMES 240
#define SWIM_ATTACK_CLSN_FIRST_FRAME 5
#define SWIM_ATTACK_CLSN_LAST_FRAME 7
#define SWIM_THROW_RELEASE_FRAME 13
#define BUBBLE_SOUND_COOLDOWN_FRAMES 10
#define WATER_CAMERA_UNDERWATER 2
#define AIR_REFILL_TIMER_FRAMES 15
#define AIR_DRAIN_PERIOD_FRAMES 240
#define AIR_DRAIN_PERIOD_SNOW_WATER_FRAMES 80
#define YOSHI_SLEEP_STAGE_BUBBLE 2
#define CAMERA_VIEW_NEAR 0
#define CAMERA_VIEW_FAR 1
#define CAMERA_VIEW_ZOOM 2
#define CAMERA_ZOOM_STATE_ZOOM 1
#define CAMERA_ZOOM_STATE_NULL 2
#define LIGHT_BEAM_MIN_STARS 14
#define HABATAKE_RETURN_ENTRANCE 0xe
#define CLIMB_COOLDOWN_FRAMES 8
#define CLIMB_TIMER_FRAMES 30
#define SWIM_ATTACK_FRAMES 16
#define SWIM_ATTACK_START_FRAMES 2
#define SWIM_STROKE2_FRAMES 7
#define SWIM_STROKE1_FRAMES 15
#define COLLECT_MESSAGE_DELAY_FRAMES 20
#define STAR_EXIT_DELAY_FRAMES 60
#define PREV_RETURN_EXIT 1
#define PREV_RETURN_DEATH 2
#define LEVEL_ENTER_BOUNCE_BACK_A 6
#define LEVEL_ENTER_BOUNCE_BACK_B 7
#define LEVEL_ENTER_UNUSED_E 0xe
#define LEVEL_ENTER_PAINTING_WAIT_FRAMES 6
#define LEVEL_ENTER_STAND_WAIT_FRAMES 30
#define LEVEL_ENTER_LAUNCH_WAIT_FRAMES 32
#define LEVEL_ENTER_SHORT_LAUNCH_WAIT_FRAMES 2
#define KEY_MODEL_KOOPA1 0
#define KEY_MODEL_KOOPA2 1
#define KEY_MODEL_EX_MARIO 2
#define KEY_MODEL_EX_LUIGI 3
#define KEY_MODEL_EX_WARIO 4
#define RETURN_ENTRANCE_METAL_SWITCH_B1 7
#define RETURN_ENTRANCE_KOOPA1_1F 0xa
#define RETURN_ENTRANCE_KOOPA2_B1 9
#define RETURN_ENTRANCE_EX_MARIO_PLAYROOM 3
#define RETURN_ENTRANCE_EX_WARIO_2F 0xb
#define DOOR_REWARD_DELAY_FRAMES 2
#define WAIT_BEFORE_WALK_FRAMES 20
#define WARP_WAIT_FRAMES 3
#define DOOR_REWARD_STAR_MESSAGE 0x187
#define DOOR_REWARD_STAR_SPAWN_PARAM 0x6f
#define STAR_DOOR_UNLOCK_MESSAGE 0x188
#define STAR_DOOR_UNLOCK_MESSAGE_ALT 0x29
#define JUMBO_STAR_FLY_WORK_START 0
#define JUMBO_STAR_FLY_WORK_FOLLOW 1
#define JUMBO_STAR_FLY_WORK_DONE 2
#define STUCK_WORK_STRUGGLE 0
#define STUCK_WORK_WAIT 1
#define STUCK_WORK_POP_OUT 2
#define PLAYER_TALK_STATE_TURNING 0
#define PLAYER_TALK_STATE_READING 1
#define PLAYER_TALK_STATE_HELD_BY_ACTOR 2
#define PLAYER_TALK_STATE_ENDING 3
#define BOWSER_QUAKE_WAIT_FRAMES 48
#define HIT_DEATH_PLANE_NONE 0
#define HIT_DEATH_PLANE_DEATH 2
#define U8_BIAS(first) (0x100 - (first))
#define DEATH_SHOCK_FRAMES 100
#define DEATH_EATEN_FRAMES 60
#define DEATH_EATEN_INVISIBLE_FRAMES 30
#define DEATH_VS_RESPAWN_WAIT_FRAMES 30
#define LINE_CLSN_ACTOR_FLAG_SQUISHES 0x1000000
#define LINE_CLSN_ACTOR_FLAG_SQUISHING_NOW 0x2000000
#define SQUISH_WORK_ABOVE 1
#define SQUISH_WORK_BELOW 2
#define SQUISH_RELEASE_WAIT_FRAMES 10
#define SQUISH_CRUSHED_FRAMES 30
#define PLY_BLEND_ALL_PLANES (GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD)
#define LEVEL_ENTRY_EVENT_MESSAGE 0x177
#define SLIDE_BUTT 1
#define SLIDE_STOMACH 2
#define SLIDE_BY_FACING 3
#define YOSHI_TRAIL_FLAG_AIRBORNE 0x80
#define YOSHI_TRAIL_FLAG_MOVING 0x40
#define SUBMUSIC_A_MUSIC_VOLUME 0x2d
#define SUBMUSIC_A_SUB_VOLUME 0x28

extern "C" int give_health(int, int);
extern "C" void give_lives(int);
extern "C" {
extern u16 g_kuppa_script_frame;
extern s32 g_running_kuppa_script;
}

static inline int is_kuppa_script_running()
{
    return g_running_kuppa_script != 0;
}

extern void hit_death_plane(int return_state);
extern "C" void kill_player(void);
extern void load_key_models(int idx_value);
extern void load_silver_star_and_number(void);
extern "C" int sublevel_to_level(int);
extern int clps_is_water(int*);
extern "C" {
extern signed char g_current_sublevel;
extern const unsigned int s_sign_anims[4] = {
    PLAYER_ANIM_WAIT,
    PLAYER_ANIM_WALK,
    PLAYER_ANIM_SQUAT_START,
    PLAYER_ANIM_CRAWL_START,
};
extern SharedFileRef* const g_player_anim_files[196] = { &g_ed_kiss_wait_animation_file,
                                                         &g_ed_kiss_wait_animation_file,
                                                         &g_ed_kiss_wait_animation_file,
                                                         &g_ed_kiss_wait_animation_file,
                                                         &g_ed_kiss_to_pose_animation_file,
                                                         &g_l_ed_amazed_animation_file,
                                                         &g_w_ed_amazed_wair_animation_file,
                                                         &g_y_ed_shy_wait_animation_file,
                                                         &g_e_down_animation_file,
                                                         &g_e_down_animation_file,
                                                         &g_e_down_animation_file,
                                                         &g_e_down_animation_file,
                                                         &g_shf_die_animation_file,
                                                         &g_shf_die_animation_file,
                                                         &g_shf_die_animation_file,
                                                         &g_shf_die_animation_file,
                                                         &g_s_die_animation_file,
                                                         &g_s_die_animation_file,
                                                         &g_s_die_animation_file,
                                                         &g_s_die_animation_file,
                                                         &g_gas_wait_animation_file,
                                                         &g_gas_wait_animation_file,
                                                         &g_gas_wait_animation_file,
                                                         &g_gas_wait_animation_file,
                                                         &g_gas_die_animation_file,
                                                         &g_gas_die_animation_file,
                                                         &g_gas_die_animation_file,
                                                         &g_gas_die_animation_file,
                                                         &g_fall_die_animation_file,
                                                         &g_fall_die_animation_file,
                                                         &g_fall_die_animation_file,
                                                         &g_fall_die_animation_file,
                                                         &g_lie_end_animation_file,
                                                         &g_l_lie_end_animation_file,
                                                         &g_w_lie_end_animation_file,
                                                         &g_y_lie_end_animation_file,
                                                         &g_lie_wait_animation_file,
                                                         &g_l_lie_wait_animation_file,
                                                         &g_w_lie_wait_animation_file,
                                                         &g_y_lie_wait_animation_file,
                                                         &g_sleep_to_lie_animation_file,
                                                         &g_l_sleep_to_lie_animation_file,
                                                         &g_w_sleep_to_lie_animation_file,
                                                         &g_y_sleep_to_lie_animation_file,
                                                         &g_sleep_end_animation_file,
                                                         &g_l_sleep_end_animation_file,
                                                         &g_w_sleep_end_animation_file,
                                                         &g_y_sleep_end_animation_file,
                                                         &g_sleep_wait_animation_file,
                                                         &g_l_sleep_wait_animation_file,
                                                         &g_w_sleep_wait_animation_file,
                                                         &g_y_sleep_wait_animation_file,
                                                         &g_sleep_start_animation_file,
                                                         &g_l_sleep_start_animation_file,
                                                         &g_w_sleep_start_animation_file,
                                                         &g_y_sleep_start_animation_file,
                                                         &g_damage_start_animation_file,
                                                         &g_damage_start_animation_file,
                                                         &g_damage_start_animation_file,
                                                         &g_damage_start_animation_file,
                                                         &g_damage_wait_animation_file,
                                                         &g_damage_wait_animation_file,
                                                         &g_damage_wait_animation_file,
                                                         &g_damage_wait_animation_file,
                                                         &g_return_down_animation_file,
                                                         &g_return_down_animation_file,
                                                         &g_return_down_animation_file,
                                                         &g_return_down_animation_file,
                                                         &g_e_shock_animation_file,
                                                         &g_e_shock_animation_file,
                                                         &g_e_shock_animation_file,
                                                         &g_e_shock_animation_file,
                                                         &g_sdown_animation_file,
                                                         &g_sdown_animation_file,
                                                         &g_sdown_animation_file,
                                                         &g_sdown_animation_file,
                                                         &g_bkdwn_animation_file,
                                                         &g_bkdwn_animation_file,
                                                         &g_bkdwn_animation_file,
                                                         &g_bkdwn_animation_file,
                                                         &g_shfdn_animation_file,
                                                         &g_shfdn_animation_file,
                                                         &g_shfdn_animation_file,
                                                         &g_shfdn_animation_file,
                                                         &g_jfdwn_animation_file,
                                                         &g_jfdwn_animation_file,
                                                         &g_jfdwn_animation_file,
                                                         &g_jfdwn_animation_file,
                                                         &g_firejmp_animation_file,
                                                         &g_firejmp_animation_file,
                                                         &g_firejmp_animation_file,
                                                         &g_firejmp_animation_file,
                                                         &g_fjpend_animation_file,
                                                         &g_fjpend_animation_file,
                                                         &g_fjpend_animation_file,
                                                         &g_fjpend_animation_file,
                                                         &g_carry_lost_animation_file,
                                                         &g_carry_lost_animation_file,
                                                         &g_w_carry_lost_animation_file,
                                                         &g_carry_lost_animation_file,
                                                         &g_star_get_animation_file,
                                                         &g_star_get_animation_file,
                                                         &g_star_get_animation_file,
                                                         &g_star_get_animation_file,
                                                         &g_broad_jump_animation_file,
                                                         &g_broad_jump_animation_file,
                                                         &g_broad_jump_animation_file,
                                                         &g_broad_jump_animation_file,
                                                         &g_broad_jump_end_animation_file,
                                                         &g_broad_jump_end_animation_file,
                                                         &g_broad_jump_end_animation_file,
                                                         &g_broad_jump_end_animation_file,
                                                         &g_handstand_jump_animation_file,
                                                         &g_handstand_jump_animation_file,
                                                         &g_handstand_jump_animation_file,
                                                         &g_handstand_jump_animation_file,
                                                         &g_handstand_wait_animation_file,
                                                         &g_handstand_wait_animation_file,
                                                         &g_handstand_wait_animation_file,
                                                         &g_handstand_wait_animation_file,
                                                         &g_handstand_start_animation_file,
                                                         &g_handstand_start_animation_file,
                                                         &g_handstand_start_animation_file,
                                                         &g_handstand_start_animation_file,
                                                         &g_handstand_end_animation_file,
                                                         &g_handstand_end_animation_file,
                                                         &g_handstand_end_animation_file,
                                                         &g_handstand_end_animation_file,
                                                         &g_hang_jump_up_animation_file,
                                                         &g_hang_jump_up_animation_file,
                                                         &g_hang_jump_up_animation_file,
                                                         &g_hang_jump_up_animation_file,
                                                         &g_hang_wait_animation_file,
                                                         &g_hang_wait_animation_file,
                                                         &g_hang_wait_animation_file,
                                                         &g_hang_wait_animation_file,
                                                         &g_hang_start_animation_file,
                                                         &g_hang_start_animation_file,
                                                         &g_hang_start_animation_file,
                                                         &g_hang_start_animation_file,
                                                         &g_hang_up_animation_file,
                                                         &g_hang_up_animation_file,
                                                         &g_hang_up_animation_file,
                                                         &g_hang_up_animation_file,
                                                         &g_tree_climb_animation_file,
                                                         &g_tree_climb_animation_file,
                                                         &g_tree_climb_animation_file,
                                                         &g_tree_climb_animation_file,
                                                         &g_tree_pose_animation_file,
                                                         &g_tree_pose_animation_file,
                                                         &g_tree_pose_animation_file,
                                                         &g_tree_pose_animation_file,
                                                         &g_tree_wait_animation_file,
                                                         &g_tree_wait_animation_file,
                                                         &g_tree_wait_animation_file,
                                                         &g_tree_wait_animation_file,
                                                         &g_tree_start_animation_file,
                                                         &g_tree_start_animation_file,
                                                         &g_tree_start_animation_file,
                                                         &g_tree_start_animation_file,
                                                         &g_wjmp_animation_file,
                                                         &g_wjmp_animation_file,
                                                         &g_wjmp_animation_file,
                                                         &g_wjmp_animation_file,
                                                         &g_wsld_animation_file,
                                                         &g_wsld_animation_file,
                                                         &g_wsld_animation_file,
                                                         &g_wsld_animation_file,
                                                         &g_back_jump_animation_file,
                                                         &g_back_jump_animation_file,
                                                         &g_back_jump_animation_file,
                                                         &g_back_jump_animation_file,
                                                         &g_back_jump_end_animation_file,
                                                         &g_back_jump_end_animation_file,
                                                         &g_back_jump_end_animation_file,
                                                         &g_back_jump_end_animation_file,
                                                         &g_squat_wait_animation_file,
                                                         &g_squat_wait_animation_file,
                                                         &g_squat_wait_animation_file,
                                                         &g_squat_wait_animation_file,
                                                         &g_squat_start_animation_file,
                                                         &g_squat_start_animation_file,
                                                         &g_squat_start_animation_file,
                                                         &g_squat_start_animation_file,
                                                         &g_squat_end_animation_file,
                                                         &g_squat_end_animation_file,
                                                         &g_squat_end_animation_file,
                                                         &g_squat_end_animation_file,
                                                         &g_carry_start_animation_file,
                                                         &g_carry_start_animation_file,
                                                         &g_w_carry_start_animation_file,
                                                         &g_carry_start_animation_file,
                                                         &g_carry_throw_animation_file,
                                                         &g_carry_throw_animation_file,
                                                         &g_w_carry_throw_animation_file,
                                                         &g_carry_throw_animation_file };
extern unsigned int s_script_commands_ready;
extern TexPatternFileRef g_tx_sdown_tex_seq_file;
extern TexPatternFileRef g_tx_lie_wait_tex_seq_file;
extern TexPatternFileRef g_tx_sleep_start_tex_seq_file;
extern TexPatternFileRef g_tx_sleep_wait_tex_seq_file;
extern TexPatternFileRef g_tx_jfdwn_tex_seq_file;
extern TexPatternFileRef g_y_tx_sleep_to_lie_tex_seq_file;
extern TexPatternFileRef g_tx_ed_kiss_to_pose_tex_seq_file;
extern TexPatternFileRef g_tx_firejmp_tex_seq_file;
extern TexPatternFileRef g_l_tx_return_down_tex_seq_file;
extern TexPatternFileRef g_y_tx_sdown_tex_seq_file;
extern TexPatternFileRef g_y_tx_bkdwn_tex_seq_file;
extern TexPatternFileRef g_w_tx_return_down_tex_seq_file;
extern TexPatternFileRef g_w_tx_sleep_wait_tex_seq_file;
extern TexPatternFileRef g_y_tx_firejmp_tex_seq_file;
extern TexPatternFileRef g_y_tx_jfdwn_tex_seq_file;
extern TexPatternFileRef g_y_tx_sleep_wait_tex_seq_file;
extern TexPatternFileRef g_y_tx_wait_tex_seq_file;
extern TexPatternFileRef g_tx_damage_wait_tex_seq_file;
extern TexPatternFileRef g_tx_ed_kiss_wait_tex_seq_file;
extern TexPatternFileRef g_l_tx_lie_end_tex_seq_file;
extern TexPatternFileRef g_tx_fjpend_tex_seq_file;
extern TexPatternFileRef g_tx_return_down_tex_seq_file;
extern AnimationFileRef g_wing_flutter_animation_file;
extern TexPatternFileRef g_tx_sleep_end_tex_seq_file;
extern TexPatternFileRef g_tx_sleep_to_lie_tex_seq_file;
extern AnimationFileRef g_w_carry_pose_animation_file;
extern TexPatternFileRef g_tx_wait_tex_seq_file;
extern TexPatternFileRef g_l_tx_bkdwn_tex_seq_file;
extern TexPatternFileRef g_l_tx_damage_wait_tex_seq_file;
extern AnimationFileRef g_n_carry_pose_animation_file;
extern TexPatternFileRef g_l_tx_sleep_end_tex_seq_file;
extern TexPatternFileRef g_w_tx_sleep_to_lie_tex_seq_file;
extern TexPatternFileRef g_w_tx_jfdwn_tex_seq_file;
extern TexPatternFileRef g_w_tx_damage_wait_tex_seq_file;
extern TexPatternFileRef g_w_tx_firejmp_tex_seq_file;
extern TexPatternFileRef g_w_tx_fjpend_tex_seq_file;
extern TexPatternFileRef g_w_tx_lie_wait_tex_seq_file;
extern TexPatternFileRef g_w_tx_sleep_end_tex_seq_file;
extern AnimationFileRef g_y_head_eat_fail_animation_file;
extern TexPatternFileRef g_y_tx_damage_start_tex_seq_file;
extern ModelFileRef g_b_mario_all_model_file;
extern TexPatternFileRef g_y_tx_gas_wait_tex_seq_file;
extern TexPatternFileRef g_y_tx_return_down_tex_seq_file;
extern TexPatternFileRef g_y_tx_sleep_end_tex_seq_file;
extern TexPatternFileRef g_tx_bkdwn_tex_seq_file;
extern ModelFileRef g_wario_metal_model_file;
extern TexPatternFileRef g_tx_damage_start_tex_seq_file;
extern AnimationFileRef g_carry_pose_animation_file;
extern ModelFileRef g_wing_model_file;
extern TexPatternFileRef g_tx_gas_wait_tex_seq_file;
extern TexPatternFileRef g_tx_lie_end_tex_seq_file;
extern TexPatternFileRef g_l_tx_firejmp_tex_seq_file;
extern TexPatternFileRef g_l_tx_bodytrans_tex_seq_file;
extern TexPatternFileRef g_l_tx_damage_start_tex_seq_file;
extern TexPatternFileRef g_l_tx_lie_wait_tex_seq_file;
extern TexPatternFileRef g_l_tx_ed_amazed_tex_seq_file;
extern TexPatternFileRef g_l_tx_wait_tex_seq_file;
extern TexPatternFileRef g_l_tx_fjpend_tex_seq_file;
extern TexPatternFileRef g_l_tx_sdown_tex_seq_file;
extern TexPatternFileRef g_w_tx_damage_start_tex_seq_file;
extern TexPatternFileRef g_l_tx_gas_wait_tex_seq_file;
extern TexPatternFileRef g_l_tx_sleep_to_lie_tex_seq_file;
extern TexPatternFileRef g_l_tx_jfdwn_tex_seq_file;
extern TexPatternFileRef g_w_tx_bkdwn_tex_seq_file;
extern TexPatternFileRef g_w_tx_ed_amazed_tex_seq_file;
extern TexPatternFileRef g_w_tx_gas_wait_tex_seq_file;
extern TexPatternFileRef g_w_tx_lie_end_tex_seq_file;
extern TexPatternFileRef g_w_tx_sdown_tex_seq_file;
extern TexPatternFileRef g_w_tx_sleep_start_tex_seq_file;
extern AnimationFileRef g_y_head_eat_success_animation_file;
extern TexPatternFileRef g_w_tx_wait_tex_seq_file;
extern TexPatternFileRef g_y_tx_damage_wait_tex_seq_file;
extern TexPatternFileRef g_l_tx_headtrans_tex_seq_file;
extern TexPatternFileRef g_y_tx_lie_end_tex_seq_file;
extern TexPatternFileRef g_y_tx_lie_wait_tex_seq_file;
extern TexPatternFileRef g_y_tx_sleep_start_tex_seq_file;
extern TexPatternFileRef g_l_tx_sleep_start_tex_seq_file;
extern TexPatternFileRef g_l_tx_sleep_wait_tex_seq_file;
extern TexPatternFileRef g_y_tx_fjpend_tex_seq_file;
}

extern int slope_get_slide_loss_factor(int sel);
extern "C" {
extern void player_turn_mouthful_into_egg(daPly_c& player);
extern void player_restore_tex_image_params(void* model, int* saved);
extern int* player_save_tex_image_params(void* model);
}

extern "C" short get_angle_to_camera(int index);
extern struct ObjTeleport* get_teleport_dest_obj(int index);
extern "C" {
extern u8 g_show_touch_screen_arrows;
}

extern void load_level(int level_id, u32 entrance_id, int star_id, u32 load_mode, s8 return_entrance_id);
extern u8 count_stars(void);

extern int slope_get_slide_accel(int sel);
extern "C" {
extern int angle_delta(int a, int b);
extern struct StickYView g_controller_inputs_ny[];
extern void set_fire_breath_attack_clsn(daPly_c* player);
extern void player_rotate_toon_table(void* unused);
extern void player_blend_toon_table(void* ramp, int blend);
extern void player_clear_tex_image_params(void* model);
extern signed char g_star_select_picked_character;
extern unsigned char g_vs_countdown_number;
extern int g_water_height;
}

extern void d_bg_ch_actr_set_actor_pos(dBgCh_Actr*, const FxVec3*);
extern "C" {
extern u8 g_meter_shown_health;
extern unsigned char g_show_race_timer;
extern struct EatAnimPair s_tongue_end_head_anims;
extern struct EatAnimPair s_tongue_end_anims;
extern daPly_c* g_players[];
}

extern int play_char_voice_long(
        unsigned int reg_id, unsigned int character, unsigned int voice, const FxVec3* pos, short fade_frames
);
extern "C" {
extern ModelFileRef g_big1_up_number_model_file;
extern void matrix4_x3_apply_in_place_to_translation(union Mat4x3* m_f, fx32 x, fx32 y, fx32 z);
extern void matrix4_x3_apply_in_place_to_rotation_xyz_ext(Mat4x3* m, int x, int y, int z);
extern s8 g_return_sublevel;
}

extern void sound_load_voice_group(void* self);
extern int sound_load_group_above_voices(void* x);

class dFdColor_c;
extern dFdColor_c g_scene_color_fader;

namespace Audio {
void play_bank0(unsigned int, const FxVec3&);
}

struct CameraRaw;

struct StickMagnitudeView {
    s16 magnitude;
    char _pad[0x16];
};
extern EndingFlightPoint g_jumbo_star_keyframes[];
struct ObjTeleport {
    s16 x, y, z;
    u16 param;
};
struct State2I {
    int a;
    int b;
};
struct StickYView {
    short ny;
    char pad[0x16];
};
struct PressedView {
    u16 pressed;
    char pad[0x16];
};
struct StickWordsView {
    short magnitude;
    short b;
    int c[5];
};

typedef int (daPly_c::*script_command)(unsigned char*, int, int);

extern "C" {
extern daPly_c::MachineState st_ledge_hang;
extern daPly_c::MachineState st_ledge_grab;
extern daPly_c::MachineState st_ceiling_grate;
extern daPly_c::MachineState st_yoshi_power;
extern daPly_c::MachineState st_swallow;
extern daPly_c::MachineState st_in_yoshi_mouth;
extern daPly_c::MachineState st_small_launch_up;
extern daPly_c::MachineState st_hurt;
extern daPly_c::MachineState st_hurt_water;
extern daPly_c::MachineState st_electrocute;
extern daPly_c::MachineState st_burn_fire;
extern daPly_c::MachineState st_burn_lava;
extern daPly_c::MachineState st_dead_hit;
extern daPly_c::MachineState st_dead_pit;
extern daPly_c::MachineState st_walk;
extern daPly_c::MachineState st_grabbed;
extern daPly_c::MachineState st_turn_around;
extern daPly_c::MachineState st_jump;
extern daPly_c::MachineState st_fall;
extern daPly_c::MachineState st_thrown;
extern daPly_c::MachineState st_side_flip;
extern daPly_c::MachineState st_slide_kick_recover;
extern daPly_c::MachineState st_fly;
extern daPly_c::MachineState st_no_control;
extern daPly_c::MachineState st_debug_fly;
extern daPly_c::MachineState st_wind_carry;
extern daPly_c::MachineState st_balloon;
extern daPly_c::MachineState st_teleport;
extern daPly_c::MachineState st_tornado_spin;
extern daPly_c::MachineState st_cannon;
extern daPly_c::MachineState st_squish;
extern daPly_c::MachineState st_shell;
extern daPly_c::MachineState st_stomach_slide;
extern daPly_c::MachineState st_butt_slide;
extern daPly_c::MachineState st_dizzy_stars;
extern daPly_c::MachineState st_hold_light;
extern daPly_c::MachineState st_bonk;
extern daPly_c::MachineState st_hold_heavy;
extern daPly_c::MachineState st_wall_slide;
extern daPly_c::MachineState st_bowser_earthquake;
extern daPly_c::MachineState st_wall_jump;
extern daPly_c::MachineState st_slope_jump;
extern daPly_c::MachineState st_stuck_in_ground;
extern daPly_c::MachineState st_land;
extern daPly_c::MachineState st_on_wall;
extern daPly_c::MachineState st_spin;
extern daPly_c::MachineState st_talk;
extern daPly_c::MachineState st_crazed_crate;
extern daPly_c::MachineState st_wait_quicksand;
extern daPly_c::MachineState st_level_enter;
extern daPly_c::MachineState st_jump_quicksand;
extern daPly_c::MachineState st_crouch;
extern daPly_c::MachineState st_respawn;
extern daPly_c::MachineState st_crawl;
extern daPly_c::MachineState st_back_flip;
extern daPly_c::MachineState st_opening_wake_up;
extern daPly_c::MachineState st_long_jump;
extern daPly_c::MachineState st_punch_kick;
extern daPly_c::MachineState st_ending_fly;
extern daPly_c::MachineState st_ground_pound;
extern daPly_c::MachineState st_dive;
extern daPly_c::MachineState st_throw;
extern daPly_c::MachineState st_grab_bowser_tail;
extern daPly_c::MachineState st_swing_player;
extern daPly_c::MachineState st_sweep_kick;
extern daPly_c::MachineState st_slide_kick;
extern daPly_c::MachineState st_camera_zoom;
extern daPly_c::MachineState st_null;
extern daPly_c::MachineState st_swim;
extern daPly_c::MachineState st_water_jump;
extern daPly_c::MachineState st_metal_water_ground;
extern daPly_c::MachineState st_metal_water_water;
extern daPly_c::MachineState st_climb;
extern daPly_c::MachineState st_headstand;
extern daPly_c::MachineState st_climb_jump;
extern daPly_c::MachineState st_headstand_jump;
extern script_command pmf_player_set_actor_flags_command;
extern script_command pmf_player_set_walk_speed;
extern script_command pmf_player_play_bank3_sound;
extern script_command pmf_player_play_bank0_sound;
extern script_command pmf_player_fall_asleep_command;
extern script_command pmf_player_walk_to_pos;
extern script_command pmf_player_set_pose_from_record;
extern script_command pmf_player_despawn;
extern script_command pmf_player_turn_to_angle;
extern script_command pmf_player_set_anim_script;
extern script_command pmf_player_press_buttons;
extern script_command pmf_player_knock_away;
extern script_command pmf_player_give_wings_command;
extern script_command pmf_player_play_voice;
extern script_command s_script_commands[14];
}

int daPly_c::despawn(unsigned char* params, int beginFrame, int end_frame)
{
    this->mark_for_destruction();
    return 1;
}

int daPly_c::set_walk_speed(unsigned char* params, int beginFrame, int end_frame)
{
    m_horz_speed = scale_by_char_factor(FX32_CONST(10));
    return 1;
}

int daPly_c::turn_to_angle(unsigned char* params, int beginFrame, int end_frame)
{
    s16 cur;

    if (beginFrame == g_kuppa_script_frame) {
        int dt = end_frame - beginFrame;
        this->m_angle_y_speed = (short)angle_delta(this->m_angle.y, read_unaligned_short(params)) / dt;
        this->m_state_work = (u8)dt;
        this->m_anim_script_id = ANIM_SCRIPT_NONE;
        this->m_anim_script_step = 0;
        this->set_anim(PLAYER_ANIM_WALK, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }

    cur = this->m_angle_y_speed;
    approach_angle(&this->m_angle.y, read_unaligned_short(params), this->m_state_work, cur, cur);
    this->m_prev_angle.y = this->m_angle.y;
    return 1;
}

extern "C" {
typedef struct {
    int w[2];
} anim_script_step;

int s_hurt_water_anims[2] = { PLAYER_ANIM_SWIM_DAMAGE, PLAYER_ANIM_SWIM_DAMAGE };
anim_script_step s_anim_script_op_wait[1] = { { PLAYER_ANIM_OP_WAIT, PLAYER_ANIM_FLAG_LOOP } };
u32 s_dead_hit_die_anims[2] = { PLAYER_ANIM_S_DIE, PLAYER_ANIM_SHF_DIE };
}

struct EatAnimPair {
    void* by_result[2];
};
extern "C" {
extern AnimationFileRef g_y_head_eat_fail_animation_file;
extern AnimationFileRef g_y_head_eat_success_animation_file;
}

struct EatAnimPair s_tongue_end_head_anims
        = { { &g_y_head_eat_fail_animation_file, &g_y_head_eat_success_animation_file } };
extern "C" {
anim_script_step s_anim_script_ed_wait[1] = { { PLAYER_ANIM_ED_WAIT, PLAYER_ANIM_FLAG_LOOP } };
}

struct EatAnimPair s_tongue_end_anims
        = { { (void*)PLAYER_ANIM_Y_EAT_FAIL, (void*)PLAYER_ANIM_Y_EAT_SUCCESS } };

struct blend_color_ramp {
    unsigned short base[32];
    unsigned short blended[32];

    blend_color_ramp();
};

extern "C" void player_start_collect(daPly_c*);
extern "C" void player_update_jump_gravity(daPly_c*);
extern "C" void player_level_enter_find_water(daPly_c*);
union PlayerFreePmf {
    void (*free)(daPly_c*);
    void (daPly_c::*pmf)();
};
extern "C" {
PlayerFreePmf pmf_player_start_collect = { player_start_collect };
PlayerFreePmf pmf_player_update_jump_gravity = { player_update_jump_gravity };
PlayerFreePmf pmf_player_update_jump_gravity_2 = { player_update_jump_gravity };
PlayerFreePmf pmf_player_start_collect_4 = { player_start_collect };
PlayerFreePmf pmf_player_start_collect_3 = { player_start_collect };
PlayerFreePmf pmf_player_start_collect_2 = { player_start_collect };
PlayerFreePmf pmf_player_level_enter_find_water = { player_level_enter_find_water };
}

extern "C" {
anim_script_step s_anim_script_ed_kiss_pose[] = { { PLAYER_ANIM_ED_KISS_TO_POSE, PLAYER_ANIM_FLAG_LOOP } };
int s_dead_hit_fall_anims[] = { PLAYER_ANIM_BKDWN, PLAYER_ANIM_JFDWN };
anim_script_step s_anim_script_ed_put_up_wait[] = { { PLAYER_ANIM_ED_PUTUP_WAIT, PLAYER_ANIM_FLAG_LOOP } };
void player_update_luigi_scuttle(daPly_c*);
PlayerFreePmf pmf_player_update_luigi_scuttle = { player_update_luigi_scuttle };
anim_script_step s_anim_script_ed_wave[] = { { PLAYER_ANIM_ED_WAVE, PLAYER_ANIM_FLAG_LOOP } };

extern ModelFileRef g_mario_model_file;
extern ModelFileRef g_luigi_model_file;
extern ModelFileRef g_wario_model_file;
extern ModelFileRef g_yoshi_model_file;
extern ModelFileRef g_mario_head_cap_model_file;
extern ModelFileRef g_luigi_head_cap_model_file;
extern ModelFileRef g_wario_head_cap_model_file;
extern ModelFileRef g_yoshi_head_model_file;
extern ModelFileRef g_mario_head_nocap_model_file;
extern ModelFileRef g_luigi_head_nocap_model_file;
extern ModelFileRef g_wario_head_nocap_model_file;
extern ModelFileRef g_yoshi_head_fill_model_file;

int s_jump_combo_speeds[3] = { 0x2a000, 0x34000, 0x45000 };
int s_jump_combo_anims[3] = { PLAYER_ANIM_JUMP, PLAYER_ANIM_2JMP1, PLAYER_ANIM_ROLL_JUMP };
int s_jump_combo_land_anims[3] = { PLAYER_ANIM_JMPED, PLAYER_ANIM_2JMPED, PLAYER_ANIM_ROLL_JUMP_END };
int s_punch_kick_anims[3] = { PLAYER_ANIM_ATTACK1, PLAYER_ANIM_ATTACK2, PLAYER_ANIM_ATTACK3 };
u16 s_punch_kick_hit_frames[8] = { 5, 7, 6, 8, 2, 6, 3, 13 };
u16 s_punch_kick_guard_frames[8] = { 5, 9, 6, 10, 2, 8, 0, 0 };
anim_script_step s_anim_script_ed_fly_start[2] = {
    { PLAYER_ANIM_ED_FLY_START, PLAYER_ANIM_FLAG_ONCE },
    { 0, 0 },
};
anim_script_step s_anim_script_ed_fly[2] = {
    { PLAYER_ANIM_ED_FLY, PLAYER_ANIM_FLAG_ONCE },
    { 0, 0 },
};
u32 s_ceiling_grate_anims[4] = {
    PLAYER_ANIM_MONKEY_WAIT_R, PLAYER_ANIM_MONKEY_WAIT_L, PLAYER_ANIM_MONKEY_L_TO_R, PLAYER_ANIM_MONKEY_R_TO_L
};
anim_script_step s_anim_script_op_go[2] = {
    { PLAYER_ANIM_OP_GO, PLAYER_ANIM_FLAG_ONCE },
    { 0, 0 },
};
anim_script_step s_anim_script_ed_look_left2[2] = {
    { PLAYER_ANIM_ED_LOOK_LEFT, PLAYER_ANIM_FLAG_ONCE },
    { PLAYER_ANIM_ED_LOOK_LEFT_WAIT, PLAYER_ANIM_FLAG_LOOP },
};
anim_script_step s_anim_script_op_point[2] = {
    { PLAYER_ANIM_W_OP_POINT, PLAYER_ANIM_FLAG_ONCE },
    { 0, 0 },
};
anim_script_step s_anim_script_ed_look_left[2] = {
    { PLAYER_ANIM_ED_LOOK_LEFT, PLAYER_ANIM_FLAG_ONCE },
    { PLAYER_ANIM_ED_LOOK_LEFT_WAIT, PLAYER_ANIM_FLAG_LOOP },
};
anim_script_step s_anim_script_ed_cap_off_wait[2] = {
    { PLAYER_ANIM_ED_CAP_OFF_WAIT, PLAYER_ANIM_FLAG_ONCE },
    { PLAYER_ANIM_ED_PUTUP_WAIT, PLAYER_ANIM_FLAG_LOOP },
};
anim_script_step s_anim_script_ed_cap_off[2] = {
    { PLAYER_ANIM_ED_CAP_OFF, PLAYER_ANIM_FLAG_ONCE },
    { PLAYER_ANIM_ED_CAP_OFF_WAIT, PLAYER_ANIM_FLAG_LOOP },
};
anim_script_step s_anim_script_ed_kiss_to_pose[2] = {
    { PLAYER_ANIM_ED_KISS_TO_POSE, PLAYER_ANIM_FLAG_ONCE },
    { 0, 0 },
};
SharedFileRef* s_body_model_files[4] = {
    &g_mario_model_file,
    &g_luigi_model_file,
    &g_wario_model_file,
    &g_yoshi_model_file,
};
SharedFileRef* s_head_cap_model_files[4] = {
    &g_mario_head_cap_model_file,
    &g_luigi_head_cap_model_file,
    &g_wario_head_cap_model_file,
    &g_yoshi_head_model_file,
};
SharedFileRef* s_head_no_cap_model_files[4] = {
    &g_mario_head_nocap_model_file,
    &g_luigi_head_nocap_model_file,
    &g_wario_head_nocap_model_file,
    &g_yoshi_head_fill_model_file,
};
anim_script_step s_anim_script_ed_brake[3] = {
    { PLAYER_ANIM_BRAKE, PLAYER_ANIM_FLAG_ONCE },
    { PLAYER_ANIM_BREND, PLAYER_ANIM_FLAG_ONCE },
    { PLAYER_ANIM_ED_WAIT, PLAYER_ANIM_FLAG_LOOP },
};
u32 s_hurt_anims[6] = { PLAYER_ANIM_SFBDN, PLAYER_ANIM_SFFDN, PLAYER_ANIM_SDOWN,
                        PLAYER_ANIM_SHFDN, PLAYER_ANIM_BKDWN, PLAYER_ANIM_JFDWN };
int s_hurt_fall_anims[6] = { PLAYER_ANIM_SDOWN, PLAYER_ANIM_SHFDN, 0, 0, 0, 0 };

SpawnInfo<daPly_c> g_profile_player = {
    da_ply_c_class_init, 191, 18, 0x00000002, 0x000fa000, 0x000fa000, 0x02ee0000, 0x02ee0000,
};

extern anim_script_step s_anim_script_ed_kiss_wait[];

anim_script_step s_anim_script_op_stand_up[4] = {
    { PLAYER_ANIM_Y_OP_STAND_WAIT, PLAYER_ANIM_FLAG_ONCE },
    { PLAYER_ANIM_Y_OP_SIT_WAIT, PLAYER_ANIM_FLAG_ONCE },
    { PLAYER_ANIM_OP_GO, PLAYER_ANIM_FLAG_ONCE },
    { PLAYER_ANIM_OP_WAIT, PLAYER_ANIM_FLAG_LOOP },
};
anim_script_step s_anim_script_ed_nod[4] = {
    { PLAYER_ANIM_ED_LOOK_LEFT_END, PLAYER_ANIM_FLAG_ONCE },
    { PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_ONCE },
    { PLAYER_ANIM_ED_NOD, PLAYER_ANIM_FLAG_ONCE },
    { PLAYER_ANIM_ED_PUTUP_WAIT, PLAYER_ANIM_FLAG_LOOP },
};

u16 s_rainbow_toon_table[32] = {
    0x3e1f, 0x3e1f, 0x3e1f, 0x3e1f, 0x3f1f, 0x3f1f, 0x3f1f, 0x3f1f, 0x43ff, 0x43ff, 0x43ff,
    0x43ff, 0x4bef, 0x4bef, 0x4bef, 0x4bef, 0x7fef, 0x7fef, 0x7fef, 0x7fef, 0x7df0, 0x7df0,
    0x7df0, 0x7df0, 0x7df8, 0x7df8, 0x7df8, 0x7df8, 0x69ff, 0x69ff, 0x69ff, 0x69ff,
};

anim_script_step* s_anim_scripts[] = {
    s_anim_script_op_wait,         s_anim_script_op_go,        s_anim_script_op_stand_up,
    s_anim_script_op_point,        s_anim_script_ed_wait,      s_anim_script_ed_look_left,
    s_anim_script_ed_nod,          s_anim_script_ed_cap_off,   s_anim_script_ed_kiss_wait,
    s_anim_script_ed_kiss_to_pose, s_anim_script_ed_wave,      s_anim_script_ed_put_up_wait,
    s_anim_script_ed_kiss_pose,    s_anim_script_ed_fly_start, s_anim_script_ed_fly,
    s_anim_script_ed_look_left2,   s_anim_script_ed_brake,     s_anim_script_ed_cap_off_wait,
};

u32 s_level_enter_anims[] = {
    PLAYER_ANIM_WAIT,        PLAYER_ANIM_SWIM_WAIT,   PLAYER_ANIM_JUMP_TO_FLY, PLAYER_ANIM_ROLL,
    PLAYER_ANIM_LAND,        PLAYER_ANIM_RETURN_DOWN, PLAYER_ANIM_LAND,        PLAYER_ANIM_LAND,
    PLAYER_ANIM_RETURN_STAR, PLAYER_ANIM_RETURN_DOWN, PLAYER_ANIM_ROLL,        PLAYER_ANIM_RETURN_STAR,
    PLAYER_ANIM_RETURN_DOWN, PLAYER_ANIM_JUMP,        PLAYER_ANIM_JUMP,        PLAYER_ANIM_RETURN_STAR,
    PLAYER_ANIM_RETURN_STAR, PLAYER_ANIM_JUMP,        PLAYER_ANIM_RETURN_STAR,
};
}
void daPly_c::update_anim_script()
{
    anim_script_step* base;
    anim_script_step cur;
    int id;
    dExtFrameCtrl_c* anim;
    unsigned int frame;

    if (this->m_anim_script_id == ANIM_SCRIPT_NONE)
        return;

    base = s_anim_scripts[this->m_anim_script_id - 1];
    cur = base[this->m_anim_script_step];

    this->set_anim(cur.w[0], cur.w[1], FX32_ONE, 0);

    if (cur.w[0] == PLAYER_ANIM_ED_CAP_OFF) {
        id = this->get_body_model_id(this->create_param & PLAYER_PARAM_CHAR_MASK, 0);
        anim = &static_cast<dExtFrameCtrl_c&>(*this->m_models.m_body_models[id]);
        if (anim->will_hit_frame(ANIM_ED_CAP_OFF_CAP_REMOVED_FRAME)) {
            this->m_has_no_cap = 1;
        }
    } else if (cur.w[0] == PLAYER_ANIM_ED_KISS_TO_POSE) {
        id = this->get_body_model_id(this->create_param & PLAYER_PARAM_CHAR_MASK, 0);
        anim = &static_cast<dExtFrameCtrl_c&>(*this->m_models.m_body_models[id]);
        if (anim->will_hit_frame(ANIM_ED_KISS_CAP_BACK_FRAME)) {
            this->m_has_no_cap = 0;
        } else {
            id = this->get_body_model_id(this->create_param & PLAYER_PARAM_CHAR_MASK, 0);
            anim = &static_cast<dExtFrameCtrl_c&>(*this->m_models.m_body_models[id]);
            if (anim->will_hit_frame(ANIM_ED_KISS_THROW_FRAME)) {
                FxVec3 ptcl_pos(this->m_pos.x, this->m_pos.y + FX32_CONST(80), this->m_pos.z);
                ParticleFx::EffectSystem::new_simple(PTCL_ED_KISS_THROW, ptcl_pos.x, ptcl_pos.y, ptcl_pos.z);

                Audio::play_char_voice(this->m_character, NCS_SE_VO_KP_THROW_1, this->m_cam_space_pos);
            }
        }
    }

    if (this->create_param == PLAYER_CHAR_MARIO) {
        if (cur.w[0] == PLAYER_ANIM_ED_NOD) {
            anim = &static_cast<dExtFrameCtrl_c&>(*this->m_models.m_body_models[this->get_body_model_id(
                    this->create_param & PLAYER_PARAM_CHAR_MASK, 0
            )]);
            frame = (unsigned int)(anim->curr_frame << 4) >> 0x10;
            if (frame >= ANIM_ED_NOD_PARTICLE_FRAME)
                goto particle;
        }
        if (cur.w[0] == PLAYER_ANIM_ED_PUTUP_WAIT) {
        particle:
            FxVec3 ptcl_pos(this->m_pos.x, this->m_pos.y + FX32_CONST(75), this->m_pos.z);
            this->m_particle1 = ParticleFx::EffectSystem::New(
                    this->m_particle1, PTCL_ED_PUTUP_WAIT, ptcl_pos.x, ptcl_pos.y, ptcl_pos.z, 0, 0
            );
        }
    }

    if (this->m_cap_actor != 0) {
        dActor_c* actor = this->m_cap_actor;
        actor->m_angle.x = this->m_angle.x;
        actor->m_angle.y = this->m_angle.y;
        actor->m_angle.z = this->m_angle.z;
        actor = this->m_cap_actor;
        actor->m_pos.x = this->m_pos.x;
        actor->m_pos.y = this->m_pos.y;
        actor->m_pos.z = this->m_pos.z;
    }

    if (!this->finished_anim())
        return;

    cur.w[0] = base[this->m_anim_script_step + 1].w[0];
    cur.w[1] = base[this->m_anim_script_step + 1].w[1];
    if (cur.w[0] != 0) {
        this->m_anim_script_step += 1;
    }
}

void daPly_c::change_anim_script(unsigned int script_id)
{
    int flag;

    flag = 0;

    switch (this->m_anim_script_id) {
        case ANIM_SCRIPT_ED_CAP_OFF:
            if (this->create_param != PLAYER_CHAR_MARIO) {
                this->m_has_no_cap = 0;
            }
        case ANIM_SCRIPT_ED_KISS_WAIT:
        case ANIM_SCRIPT_ED_KISS_TO_POSE:
            if (this->m_cap_actor != 0) {
                this->m_cap_actor->mark_for_destruction();
                this->m_cap_actor = 0;
            }
            break;
        case ANIM_SCRIPT_ED_FLY:
            this->m_root_motion_mode = ROOT_MOTION_OFF;
            break;
        default:
            break;
    }

    switch (script_id) {
        case ANIM_SCRIPT_ED_CAP_OFF:
            flag = MARIO_CAP_KIND_ED_CAP_OFF;
            break;
        case ANIM_SCRIPT_ED_KISS_WAIT:
            flag = MARIO_CAP_KIND_ED_KISS_WAIT;
            break;
        case ANIM_SCRIPT_ED_KISS_TO_POSE:
            flag = MARIO_CAP_KIND_ED_KISS_TO_POSE;
            break;
        case ANIM_SCRIPT_ED_WAIT:
            if (!this->is_state(daPly_c::s_state_wait)) {
                this->change_state(daPly_c::s_state_wait);
            }
            break;
        case ANIM_SCRIPT_ED_FLY_START:
            this->m_root_motion_mode = ROOT_MOTION_HORZ_LATCH;
            break;
        case ANIM_SCRIPT_OP_GO:
            Audio::play_bank0(NCS_SE_PT_OP_LETSGO_M, m_cam_space_pos);
            break;
        case ANIM_SCRIPT_OP_POINT:
            Audio::play_bank0(NCS_SE_PT_OP_CASTLE_W, m_cam_space_pos);
            break;
        default:
            break;
    }

    if (flag == 0)
        return;
    if (this->m_cap_actor != 0)
        return;

    flag |= this->create_param << 8;
    this->m_cap_actor = spawn(da_ply_actor_obj_mario_cap, flag, m_pos, 0, this->m_area_id, -1);

    {
        dActor_c* cap = this->m_cap_actor;
        cap->m_angle.x = this->m_angle.x;
        cap->m_angle.y = this->m_angle.y;
        cap->m_angle.z = this->m_angle.z;
    }
}

int daPly_c::set_anim_script(unsigned char* params, int beginFrame, int end_frame)
{
    if (m_anim_script_id != *params) {
        change_anim_script(*params);
        m_anim_script_id = *params;
        m_anim_script_step = 0;
    }
    return 1;
}

int daPly_c::knock_away(unsigned char* params, int beginFrame, int end_frame)
{
    FxVec3 cap_pos, cap_offset, knock_pos, knock_offset, v;
    this->m_angle.y = read_unaligned_short(params);
    cap_offset.x = 0;
    cap_offset.y = 0;
    cap_offset.z = FX32_CONST(80);
    vec3_rotate_y_and_translate(&cap_pos, &m_pos, this->m_angle.y, &cap_offset);
    this->m_is_airborne = 1;
    this->m_land_sound_played = 0;
    v.x = cap_pos.x;
    v.y = cap_pos.y;
    v.z = cap_pos.z;
    this->hurt(v, 0, FX32_CONST(12), 1, 0, 1);
    this->m_speed.y = FX32_CONST(32);
    this->m_horz_speed = FX32_CONST(12);
    if (create_param == PLAYER_CHAR_LUIGI) {
        knock_offset.x = 0;
        knock_offset.y = FX32_CONST(100);
        knock_offset.z = FX32_CONST(50);
        vec3_rotate_y_and_translate(&knock_pos, &m_pos, this->m_angle.y, &knock_offset);
        ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_A, knock_pos.x, knock_pos.y, knock_pos.z);
        ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_B, knock_pos.x, knock_pos.y, knock_pos.z);
    }
    return 1;
}

int daPly_c::give_wings_command(unsigned char* params, int beginFrame, int end_frame)
{
    if (beginFrame == g_kuppa_script_frame) {
        this->m_has_wings = 1;
        if (this->m_powerup_timer == 0)
            this->m_powerup_timer = SCRIPT_WINGS_FRAMES;
    }
    this->m_speed.y = -FX32_CONST(32);
    this->m_peak_y = this->m_pos.y;
    return 1;
}

int daPly_c::press_buttons(unsigned char* params, int beginFrame, int end_frame)
{
    extern PadInputState g_controller_inputs[];

    u16 val = read_unaligned_ushort(params);
    if (beginFrame == g_kuppa_script_frame) {
        g_controller_inputs[this->m_player_no].pressed
                = val | g_controller_inputs[g_active_player_slot].pressed;
    }
    val |= g_controller_inputs[g_active_player_slot].held;
    g_controller_inputs[this->m_player_no].held = val;
    return 1;
}

int daPly_c::play_bank3_sound(unsigned char* params, int beginFrame, int end_frame)
{
    extern void play_bank3_sound_at_position(unsigned int, const FxVec3*);
    unsigned int v = read_unaligned_int(params);
    play_bank3_sound_at_position(v, &m_cam_space_pos);
    return 1;
}

int daPly_c::play_bank0_sound(unsigned char* params, int beginFrame, int end_frame)
{
    unsigned int v = read_unaligned_int(params);
    Audio::play_bank0(v, m_cam_space_pos);
    return 1;
}

int daPly_c::play_voice(unsigned char* params, int beginFrame, int end_frame)
{
    unsigned int v = read_unaligned_int(params);
    Audio::play_char_voice(m_character, v, m_cam_space_pos);
    return 1;
}

int daPly_c::fall_asleep_command(unsigned char* params, int beginFrame, int end_frame)
{
    fall_asleep();
    return 1;
}

int daPly_c::set_actor_flags_command(unsigned char* params, int beginFrame, int end_frame)
{
    m_flags |= (ACTOR_UPDATE_MASK_KUPPA_SCRIPT | ACTOR_UPDATE_MASK_STAR_CUTSCENE);
    return 1;
}

int daPly_c::walk_to_pos(unsigned char* data, int beginFrame, int end_frame)
{
    extern char g_controller_inputs_ang[];
    extern char g_controller_inputs_mag[];
    extern char g_controller_inputs_touching[];
    extern char g_controller_inputs_held[];
    FxVec3 v;
    int y, z;
    int idx_value;

    link_set_player_input_yaw(0, 0);
    z = read_unaligned_short(data + SCRIPT_POS_Z_OFFSET) << 12;
    y = read_unaligned_short(data + SCRIPT_POS_Y_OFFSET) << 12;
    v.x = read_unaligned_short(data) << 12;
    v.y = y;
    v.z = z;

    if (vec3_horz_dist(&m_pos, &v) <= this->m_horz_speed) {
        this->m_pos.x = v.x;
        this->m_pos.z = v.z;
        this->m_horz_speed = 0;
        return 1;
    } else {
        s16 ang = vec3_horz_angle(&m_pos, &v);
        idx_value = this->m_player_no;
        g_controller_inputs[idx_value].ang = ang;
        s16 v6 = read_unaligned_short(data + SCRIPT_POS_ANGLE_OFFSET);
        g_controller_inputs[this->m_player_no].mag = v6;
        g_controller_inputs[this->m_player_no].touching = 1;
        g_controller_inputs[this->m_player_no].held
                = g_controller_inputs[g_active_player_slot].held | PLAYER_INPUT_DASH;
        return 1;
    }
}

int daPly_c::set_pose_from_record(unsigned char* data, int beginFrame, int end_frame)
{
    s32 x, y, z;
    z = read_unaligned_short(data + SCRIPT_POS_Z_OFFSET) << 12;
    y = read_unaligned_short(data + SCRIPT_POS_Y_OFFSET) << 12;
    x = read_unaligned_short(data) << 12;
    this->m_pos.x = x;
    this->m_pos.y = y;
    this->m_pos.z = z;
    this->m_angle.y = read_unaligned_short(data + SCRIPT_POS_ANGLE_OFFSET);
    this->m_prev_angle.y = this->m_angle.y;
    return 1;
}

int daPly_c::run_command(unsigned char* cmd, int beginFrame, int end_frame)
{
    if (!(s_script_commands_ready & 1)) {
        s_script_commands_ready |= 1;
        s_script_commands[SCRIPT_CMD_SET_POSE] = &daPly_c::set_pose_from_record;
        s_script_commands[SCRIPT_CMD_WALK_TO_POS] = &daPly_c::walk_to_pos;
        s_script_commands[SCRIPT_CMD_SET_ACTOR_FLAGS] = &daPly_c::set_actor_flags_command;
        s_script_commands[SCRIPT_CMD_FALL_ASLEEP] = &daPly_c::fall_asleep_command;
        s_script_commands[SCRIPT_CMD_PLAY_VOICE] = &daPly_c::play_voice;
        s_script_commands[SCRIPT_CMD_PLAY_BANK0_SOUND] = &daPly_c::play_bank0_sound;
        s_script_commands[SCRIPT_CMD_PLAY_BANK3_SOUND] = &daPly_c::play_bank3_sound;
        s_script_commands[SCRIPT_CMD_PRESS_BUTTONS] = &daPly_c::press_buttons;
        s_script_commands[SCRIPT_CMD_GIVE_WINGS] = &daPly_c::give_wings_command;
        s_script_commands[SCRIPT_CMD_KNOCK_AWAY] = &daPly_c::knock_away;
        s_script_commands[SCRIPT_CMD_SET_ANIM_SCRIPT] = &daPly_c::set_anim_script;
        s_script_commands[SCRIPT_CMD_TURN_TO_ANGLE] = &daPly_c::turn_to_angle;
        s_script_commands[SCRIPT_CMD_SET_WALK_SPEED] = &daPly_c::set_walk_speed;
        s_script_commands[SCRIPT_CMD_DESPAWN] = &daPly_c::despawn;
    }
    return (this->*s_script_commands[cmd[SCRIPT_RECORD_CMD_OFFSET]])(
            cmd + SCRIPT_RECORD_ARGS_OFFSET, beginFrame, end_frame
    );
}

extern "C" {
extern daPly_c::MachineState st_swim;
extern daPly_c::MachineState st_metal_water_ground;
}

int daPly_c::can_pause()
{
    if (m_is_underwater) {
        if (this->is_state(st_swim) || this->is_state(st_metal_water_ground))
            return 1;
    } else if (!m_is_airborne && !m_is_taking_damage && !m_is_no_control) {
        return 1;
    }
    return 0;
}

int daPly_c::has_control()
{
    return m_is_no_control == 0;
}

void daPly_c::end_state_music(u32 music)
{
    u32 other = m_powerup_music;
    if (other == 0) {
        Audio::end_music(m_player_no);
        m_playing_music = 0;
    } else if (m_playing_music == music && other != music) {
        Audio::end_music(m_player_no);
        Audio::set_music(m_player_no, m_powerup_music);
        m_playing_music = m_powerup_music;
    }
    m_state_music = 0;
}

void daPly_c::start_state_music(u32 music)
{
    u32 other = m_powerup_music;
    if (other == music) {
        m_state_music = music;
        return;
    }
    if ((other | m_state_music) != 0) {
        Audio::end_music(m_player_no);
    }
    m_state_music = music;
    m_playing_music = music;
    Audio::set_music(m_player_no, music);
}

void daPly_c::end_powerup_music(u32 music)
{
    u32 other = m_state_music;
    if (other == 0) {
        Audio::end_music(m_player_no);
        m_playing_music = 0;
    } else if (m_playing_music == music && other != music) {
        Audio::end_music(m_player_no);
        Audio::set_music(m_player_no, m_state_music);
        m_playing_music = m_state_music;
    }
    m_powerup_music = 0;
}

void daPly_c::start_powerup_music(u32 music)
{
    u32 other = m_state_music;
    if (other == music) {
        m_powerup_music = music;
        return;
    }
    if ((m_powerup_music | other) != 0) {
        Audio::end_music(m_player_no);
    }
    m_powerup_music = music;
    m_playing_music = music;
    Audio::set_music(m_player_no, music);
}

void daPly_c::end_all_powerups()
{
    m_powerup_timer = 0;
    end_wings();
    end_vanish();
    end_metal();
    end_fire();
    end_mega();
    leave_shell_ride();
    end_balloon();
}

int daPly_c::has_no_cap()
{
    if (g_current_sublevel == SUBLEVEL_HABATAKE)
        return 0;
    if (!is_castle_fall_cutscene_running() && !this->is_state(st_ending_fly) && !IsVsMode()
        && SaveImage::has_player_lost_cap())
        return 1;
    if (create_param == PLAYER_CHAR_YOSHI)
        return 0;
    return m_has_no_cap != 0;
}

void daPly_c::release_held_and_mouth_objs(int arg)
{
    this->clear_held_obj_queue();
    release_held_actor();
    if (arg != 0)
        return;
    if (this->m_obj_in_mouth == 0)
        return;
    this->reset_yoshi_mouth_anim();
    {
        int r = m_obj_in_mouth->on_yoshi_try_eat();
        if (r == YOSHI_EAT_NONE)
            return;
    }
    {
        dActor_c* obj = m_obj_in_mouth;
        if (is_player_actor(obj)) {
            ((daPly_c*)obj)->be_spit_out();
            (this->m_state_flags) &= ~PLAYER_SF_MOUTHFUL;
        } else {
            obj->on_turn_into_egg(*this);
        }
    }
    this->m_obj_in_mouth = 0;
}

void daPly_c::clear_held_obj_queue()
{
    int index;
    for (index = 0; index < HELD_OBJ_QUEUE_SIZE; index++) {
        dActor_c** a = m_held_obj_queue;
        if (a[index] != 0) {
            ((daYegg_c*)a[index])->burst_and_pay_out();
            a = m_held_obj_queue;
            a[index] = 0;
        }
    }
}

void daPly_c::inc_mega_kill_count()
{
    FxVec3 v;
    daObj1UpLogo_c* logo;
    int y;
    if ((m_is_mega) == 0) {
        return;
    }
    ++m_mega_kill_count;
    if (m_mega_kill_count >= MEGA_KILLS_FOR_1UP) {
        m_mega_kill_count = MEGA_KILLS_FOR_1UP;
        Audio::play_bank3(NCS_SE_SCT_1UP, m_cam_space_pos);
        give_lives(1);
    }
    v.x = m_pos.x;
    y = m_pos.y;
    v.y = y;
    v.z = m_pos.z;
    v.y = y + FX32_CONST(400);
    logo = (daObj1UpLogo_c*)spawn(da_ply_actor_obj_1_uplogo, m_mega_kill_count, v, 0, m_area_id, -1);
    if (logo == 0) {
        return;
    }
    logo->m_delay = 0;
    logo->set_follow_target(0);
}

void daPly_c::end_mega()
{
    extern dCamera_c* g_camera;
    if (this->m_is_mega == 1) {
        start_scale_anim(SCALE_ANIM_SHRINK_FROM_MEGA);
        {
            g_camera->m_flags &= ~CAMERA_FLAG_MEGA;
        }
        this->end_powerup_music(NCS_BGM_BIG);
        this->m_water_still_particle = 0;
        this->m_water_move_particle = this->m_water_still_particle;
        this->m_particle1 = 0;
        m_mega_kill_count = 0;
    }
    this->m_is_mega = 0;
}

void daPly_c::end_metal()
{
    if (m_is_metal != 1)
        return;
    m_is_metal = 0;
    unsigned int v = this->create_param;
    int id = this->get_body_model_id(v & PLAYER_PARAM_CHAR_MASK, 0);
    SharedFileRef* t = g_player_anim_files[m_char_file_base + v];
    m_models.m_body_models[id]->copy_state_from(*m_models.m_body_models[PLY_BODY_MODEL_METAL], (char*)t->file_ptr, 0);
    end_powerup_music(NCS_BGM_METAL);
}

void daPly_c::init_metal_wario()
{
    u32 v;
    u32 id;

    end_all_powerups();
    if (is_changing_cap() != 0) {
        u32 b = m_hat_character;
        if (b != PLAYER_CHAR_WARIO)
            return;
        this->turn_off_toon_shading(b);
        this->turn_off_toon_shading(m_prev_character);
        m_cap_flags = 0;
        create_param = m_hat_character;
        m_has_no_cap = 0;
    }

    m_is_metal = 1;

    v = create_param;
    id = this->get_body_model_id(v & PLAYER_PARAM_CHAR_MASK, 0);
    m_models.m_body_models[id]->copy_state_from(
            *m_models.m_body_models[v], (char*)g_player_anim_files[m_char_file_base + v]->file_ptr, 0
    );

    m_powerup_timer = POWERUP_DURATION;
    start_powerup_music(NCS_BGM_METAL);
    start_event(PLAYER_EVENT_METAL);
}

void daPly_c::end_vanish()
{
    if (m_is_vanish == 0)
        return;
    m_models.m_tex_seq_player[0].refresh_frame(m_models.m_body_models[1]->data);
    m_models.m_tex_seq_player[1].refresh_frame(m_models.m_head_models[1]->data);
    m_models.m_tex_seq_player[0].curr_frame = 0;
    m_models.m_tex_seq_player[1].curr_frame = 0;
    m_is_vanish = 0;
    end_powerup_music(NCS_BGM_MUTEKI);
}

void daPly_c::init_vanish_luigi()
{
    end_all_powerups();
    m_is_vanish = 1;
    m_powerup_timer = POWERUP_DURATION;
    start_powerup_music(NCS_BGM_MUTEKI);
    start_event(PLAYER_EVENT_VANISH);
}

void daPly_c::init_mega()
{
    extern dCamera_c* g_camera;
    end_all_powerups();
    m_scale_anim_step = 0;
    if (m_is_mega == 0) {
        this->set_no_control_state(PLAYER_NOCTRL_MEGA_GROW, -1, 0);
        sound_play_bank2_2_d(NCS_SE_SYS_BIG);
    }
    m_is_mega = 1;
    m_mega_timer = POWERUP_DURATION;
    g_camera->m_flags |= CAMERA_FLAG_MEGA;
    start_powerup_music(NCS_BGM_BIG);
}

void daPly_c::apply_pending_hat_character()
{
    if (IsVsMode())
        return;
    if (was_state(&st_level_enter) == 0)
        return;
    {
        int picked_character = g_star_select_picked_character;
        if (picked_character < 0)
            return;
        if (picked_character == create_param)
            return;
        set_new_hat_character(picked_character & PLAYER_PARAM_CHAR_MASK, 0, 0);
        set_no_control_state(PLAYER_NOCTRL_CHANGE_CAP, -1, 0);
        dActor_c::spawn(
                da_ply_actor_obj_mario_cap,
                (picked_character << 8) | MARIO_CAP_KIND_CHANGE,
                m_pos,
                0,
                m_area_id,
                -1
        );
        g_star_select_picked_character = -1;
    }
}

void daPly_c::set_new_hat_character(unsigned int character, unsigned int keep_mouth_obj, bool silent)
{
    unsigned int old = create_param;
    if (character == old)
        return;
    m_prev_character = (unsigned char)old;
    m_hat_character = (unsigned char)character;
    m_cap_flags = CAP_PHASE_TOON_ON;
    if (character != m_character) {
        this->m_cap_flags |= CAP_FLAG_OTHER_CHAR;
    }
    release_held_and_mouth_objs(keep_mouth_obj);
    end_all_powerups();
    if (this->is_state(st_swing_player)) {
        throw_swung_obj();
        drop_held_object();
        this->change_state(st_walk);
    }
    if (silent == 0) {
        if (character != m_character)
            sound_play_bank2_2_d(NCS_SE_SYS_CHANGE_CHAR);
        else
            sound_play_bank2_2_d(NCS_SE_SYS_RETURN_CHAR);
    }
    create_param = m_hat_character;
    load_character_voices();
    create_param = m_prev_character;
}

void daPly_c::set_real_character(unsigned int chr_)
{
    u32 chr = chr_;

    u32 cur = create_param;
    u32 base = m_char_file_base;
    u32 new_body_model, old_body_model;

    ((g_player_anim_files[base + (cur & PLAYER_CHAR_INDEX_MASK)]))->release();
    this->set_new_hat_character(chr, 0, 1);
    create_param = chr;
    m_character = (u8)chr;
    g_player_characters[m_player_no] = (u8)create_param;
    g_save_block.file.m_character = (u8)create_param;
    dExtFrameCtrl_c::load_file(
            *g_player_anim_files[m_char_file_base + (create_param & PLAYER_CHAR_INDEX_MASK)]
    );
    play_character_sound();
    this->heal(PLAYER_HEALTH_FULL);
    m_cap_flags = 0;

    new_body_model = this->get_body_model_id(chr, 0);
    old_body_model = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    m_models.m_body_models[new_body_model]->copy_state_from(
            *m_models.m_body_models[old_body_model],
            (char*)g_player_anim_files[m_char_file_base + chr]->file_ptr,
            0
    );
    new_body_model = this->get_body_model_id(chr, 0);
    m_models.m_body_models[new_body_model]->set_other_anim(
            (BCAFile*)g_player_anim_files[chr + PLAYER_ANIM_CARRY_POSE * PLAYER_ANIM_FILES_PER_ANIM]
                    ->file_ptr,
            0,
            FX32_ONE,
            0
    );
}

void daPly_c::turn_off_toon_shading(unsigned int j)
{
    dExtSimpleModel_c* m;
    m = m_models.m_body_models[this->get_body_model_id(j, 0)];
    m->set_polygon_mode(0);
    player_restore_tex_image_params(m, m_models.m_body_tex_params[j]);
    m = m_models.m_head_models[j];
    m->set_polygon_mode(0);
    player_restore_tex_image_params(m, m_models.m_head_tex_params[j]);
    m = m_models.m_head_models[j + PLY_HEAD_MODEL_ALT_OFFSET];
    m->set_polygon_mode(0);
    player_restore_tex_image_params(m, m_models.m_head_tex_params[j + PLY_HEAD_MODEL_ALT_OFFSET]);
}

void daPly_c::update_character_change()
{
    extern blend_color_ramp s_cap_toon_ramp;
    void* body_model;
    void* head_model;
    int flicker_period;
    int timer_row;
    u16 cap_flags;
    int phase;

    cap_flags = m_cap_flags;
    flicker_period = CAP_FLICKER_PERIOD_SAME_CHAR;
    timer_row = 0;
    if (cap_flags & CAP_FLAG_OTHER_CHAR) {
        flicker_period = CAP_FLICKER_PERIOD_OTHER_CHAR;
        timer_row = CAP_TIME_ROW_LEN;
    }
    phase = cap_flags & CAP_PHASE_MASK;

    switch (phase) {
        case CAP_PHASE_NONE:
            return;
        case CAP_PHASE_TOON_ON: {
            dExtSimpleModel_c* model
                    = m_models.m_body_models[this->get_body_model_id((u8)(this->create_param), 0)];
            model->set_polygon_mode(PLY_POLYGON_MODE_TOON);
            {
                dExtSimpleModel_c* m2
                        = m_models.m_head_models[get_head_model_id((u8)(this->create_param), 0)];
                m2->set_polygon_mode(PLY_POLYGON_MODE_TOON);
            }
            m_cap_palette_blend = 0;
            m_cap_timer = s_character_change_times[timer_row];
            m_cap_flags++;
            this->create_param = m_prev_character;
            break;
        }
        case CAP_PHASE_WAIT:
            m_cap_palette_blend += 0x199;
            if ((u32)m_cap_palette_blend >= FX32_CONST(1)) {
                m_cap_palette_blend = FX32_CONST(1);
            }
            if (m_cap_timer == 0) {
                m_cap_flags++;
                m_cap_timer = s_character_change_times[timer_row + 1];
            }
            this->create_param = m_prev_character;
            break;
        case CAP_PHASE_LOAD_ANIMS: {
            if ((m_cap_timer % flicker_period) == 0) {
                body_model = m_models.m_body_models[this->get_body_model_id((u8)(this->create_param), 0)];
                head_model = m_models.m_head_models[get_head_model_id((u8)(this->create_param), 0)];
                if ((m_cap_timer % (flicker_period * 2)) == 0) {
                    player_restore_tex_image_params(
                            body_model, m_models.m_body_tex_params[this->create_param]
                    );
                    player_restore_tex_image_params(
                            head_model,
                            m_models.m_head_tex_params[get_head_model_id((u8)(this->create_param), 0)]
                    );
                } else {
                    player_clear_tex_image_params(body_model);
                    player_clear_tex_image_params(head_model);
                }
            }
            if (m_cap_timer == 0) {
                dExtSimpleModel_c* t1;
                dExtSimpleModel_c* t2;
                player_clear_tex_image_params(body_model);
                player_clear_tex_image_params(head_model);
                m_cap_flags++;
                m_cap_timer = s_character_change_times[timer_row + CAP_TIME(CAP_PHASE_FLICKER)];
                t1 = m_models.m_body_models[this->get_body_model_id(m_hat_character, 0)];
                t1->set_polygon_mode(PLY_POLYGON_MODE_TOON);
                player_clear_tex_image_params(t1);
                t2 = m_models.m_head_models[get_head_model_id(m_hat_character, 0)];
                t2->set_polygon_mode(PLY_POLYGON_MODE_TOON);
                player_clear_tex_image_params(t2);
                m_quicksand_run_flags = 0;
                m_water_run_latch = m_quicksand_run_flags;
                m_water_run_timer = m_water_run_latch;
                m_detect_water = 0;
                end_fire();
                m_fire_breaths = 0;
                m_use_alt_body_model = 0;
                dExtFrameCtrl_c::load_file(*g_player_anim_files[m_char_file_base + m_hat_character]);
                {
                    u32 mm1 = this->get_body_model_id(m_hat_character, 0);
                    m_models.m_body_models[mm1]->copy_state_from(
                            *m_models.m_body_models[this->get_body_model_id(m_prev_character, 0)],
                            (char*)g_player_anim_files[m_char_file_base + m_hat_character]->file_ptr,
                            0
                    );
                }
                m_loaded_resource_flags |= PLAYER_RES_OTHER_CHAR_ANIMS;
            }
            this->create_param = m_prev_character;
            break;
        }
        case CAP_PHASE_FLICKER:
            if ((m_cap_timer % flicker_period) == 0) {
                if ((m_cap_timer % (flicker_period * 2)) == 0) {
                    this->create_param = m_prev_character;
                } else {
                    this->create_param = m_hat_character;
                }
            }
            if (m_cap_timer == 0) {
                u32 mm;
                m_cap_flags++;
                m_cap_timer = s_character_change_times[timer_row + CAP_TIME(CAP_PHASE_SETTLE)];
                this->create_param = m_hat_character;
                g_player_characters[m_player_no] = (u8)(this->create_param);
                if (m_hat_character == m_character) {
                    m_has_no_cap = 0;
                }
                {
                    unsigned int hat_id = this->get_body_model_id(m_hat_character, 0);
                    player_restore_tex_image_params(
                            m_models.m_body_models[hat_id], m_models.m_body_tex_params[this->m_hat_character]
                    );
                }
                {
                    unsigned int prev_id = this->get_body_model_id(m_prev_character, 0);
                    player_restore_tex_image_params(
                            m_models.m_body_models[prev_id],
                            m_models.m_body_tex_params[this->m_prev_character]
                    );
                }
                {
                    int h1 = get_head_model_id(m_hat_character, 0);
                    player_restore_tex_image_params(
                            m_models.m_head_models[h1], m_models.m_head_tex_params[h1]
                    );
                }
                {
                    int h2 = get_head_model_id(m_prev_character, 0);
                    player_restore_tex_image_params(
                            m_models.m_head_models[h2], m_models.m_head_tex_params[h2]
                    );
                }
                mm = this->create_param;
                m_models.m_body_models[this->get_body_model_id((u8)mm, 0)]->set_other_anim(
                        (BCAFile*)g_player_char_anim_files[mm]->file_ptr, 0, FX32_ONE, 0
                );
                g_player_anim_files[m_char_file_base + m_prev_character]->release();
                m_loaded_resource_flags &= ~PLAYER_RES_OTHER_CHAR_ANIMS;
                release_held_and_mouth_objs(0);
            } else {
                u8 a, b;
                u32 idx_a;
                b = m_prev_character;
                if (b == this->create_param) {
                    a = m_hat_character;
                } else {
                    a = b;
                    b = m_hat_character;
                }
                idx_a = this->get_body_model_id(a, 0);
                m_models.m_body_models[idx_a]->copy_state_from(
                        *m_models.m_body_models[this->get_body_model_id(b, 0)],
                        (char*)g_player_anim_files[m_char_file_base + a]->file_ptr,
                        0
                );
            }
            break;
        case CAP_PHASE_SETTLE:
            if (m_cap_timer == 0) {
                m_cap_flags++;
                m_cap_timer = s_character_change_times[timer_row + CAP_TIME(CAP_PHASE_FADE)];
                if (m_hat_character != m_character && this->is_state(st_level_enter) == 0) {
                    Audio::play_char_voice(m_character, NCS_SE_VO_AFTER_CHG, m_cam_space_pos);
                }
            }
            break;
        case CAP_PHASE_FADE: {
            int divv = s_character_change_times[timer_row + CAP_TIME(CAP_PHASE_FADE)];
            m_cap_palette_blend -= FX32_CONST(1) / divv;
            if ((s16)m_cap_palette_blend < 0) {
                m_cap_palette_blend = 0;
            }
            if (m_cap_timer == 0) {
                m_cap_flags++;
            }
            break;
        }
        case CAP_PHASE_TOON_OFF:
            this->turn_off_toon_shading(m_hat_character);
            this->turn_off_toon_shading(m_prev_character);
            m_cap_flags = CAP_PHASE_NONE;
            break;
    }

    if (m_cap_timer != 0) {
        m_cap_timer--;
    }
    player_rotate_toon_table(&s_cap_toon_ramp);
    player_blend_toon_table(&s_cap_toon_ramp, m_cap_palette_blend);
}

int daPly_c::is_changing_cap()
{
    return m_cap_flags != 0;
}

int daPly_c::is_collecting_cap()
{
    unsigned short v = m_cap_flags;
    if (v != 0 && (v & CAP_PHASE_MASK) < CAP_PHASE_SETTLE)
        return 1;
    return 0;
}

void daPly_c::start_cap_change()
{
    m_cap_flags = CAP_PHASE_SETTLE;
    m_cap_timer = CAP_CHANGE_SETTLE_FRAMES;
    m_cap_palette_blend = FX32_CONST(1);
    this->m_prev_character = this->m_character;
    this->m_hat_character = this->m_prev_character;
    unsigned int id = get_body_model_id(this->m_character, 0);
    m_models.m_body_models[id]->set_polygon_mode(PLY_POLYGON_MODE_TOON);
    unsigned int id2 = get_head_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    m_models.m_head_models[id2]->set_polygon_mode(PLY_POLYGON_MODE_TOON);
}

int daPly_c::count_mash_inputs()
{
    extern unsigned short g_controller_inputs_pressed;
    extern unsigned short g_pad_data_pressed;
    unsigned char idx_value = g_active_player_slot;
    unsigned char count = 0;
    unsigned short f = g_controller_inputs[idx_value].pressed;
    if (f & PLAYER_SF_ON_SLIPPERY_FLOOR)
        count++;
    if (f & PLAYER_INPUT_JUMP)
        count++;
    if (f & PLAYER_INPUT_CROUCH)
        count++;
    if (f & PLAYER_INPUT_DASH)
        count++;
    if (g_pad_data[idx_value].pressed & PAD_PLUS_KEY_MASK)
        count++;
    if (angle_delta(m_prev_desired_angle_y, m_desired_angle_y) >= DEG(90))
        count += 8;
    return count;
}

void daPly_c::release_vs_anim_files()
{
    int index;
    for (index = PLAYER_ANIM_VS_FIRST * PLAYER_ANIM_FILES_PER_ANIM;
         index < PLAYER_ANIM_VS_END * PLAYER_ANIM_FILES_PER_ANIM;
         index += PLAYER_ANIM_FILES_PER_ANIM) {
        ((g_player_anim_files[index]))->release();
        ((g_player_anim_files[index + 1]))->release();
        ((g_player_anim_files[index + PLAYER_CHAR_WARIO]))->release();
        ((g_player_anim_files[index + PLAYER_CHAR_YOSHI]))->release();
    }
}

void daPly_c::load_vs_anim_files()
{
    int index;
    for (index = PLAYER_ANIM_VS_FIRST * PLAYER_ANIM_FILES_PER_ANIM;
         index < PLAYER_ANIM_VS_END * PLAYER_ANIM_FILES_PER_ANIM;
         index += PLAYER_ANIM_FILES_PER_ANIM) {
        dExtFrameCtrl_c::load_file(*g_player_anim_files[index]);
        dExtFrameCtrl_c::load_file(*g_player_anim_files[index + 1]);
        dExtFrameCtrl_c::load_file(*g_player_anim_files[index + PLAYER_CHAR_WARIO]);
        dExtFrameCtrl_c::load_file(*g_player_anim_files[index + PLAYER_CHAR_YOSHI]);
    }
}

int daPly_c::is_sign_anim(unsigned int index)
{
    return this->is_anim(s_sign_anims[index]);
}

void daPly_c::set_sign_anim(unsigned int a, int b, fx32 d, u16 e)
{
    set_anim(s_sign_anims[a], b, d, e);
}

unsigned int daPly_c::get_body_model_id(unsigned int a, bool b_) const
{
    if (b_ == 0) {
        if (m_is_metal)
            a = PLY_BODY_MODEL_METAL;
    } else {
        if (m_drawn_is_metal)
            a = PLY_BODY_MODEL_METAL;
    }
    return a;
}

int daPly_c::get_head_model_id(int v, int use_drawn_state)
{
    int cond;
    int r1;
    if (use_drawn_state == 0) {
        if (this->m_is_metal)
            v = PLY_HEAD_MODEL_METAL;
        if (this->m_is_balloon)
            v = PLY_HEAD_MODEL_BALLOON;
        cond = this->has_no_cap();
    } else {
        if (this->m_drawn_is_metal)
            v = PLY_HEAD_MODEL_METAL;
        if (this->m_drawn_is_balloon)
            v = PLY_HEAD_MODEL_BALLOON;
        cond = this->m_drawn_has_no_cap;
    }
    r1 = 0;
    if ((unsigned int)v >= PLY_HEAD_MODEL_FIRST_SPECIAL) {
        if (cond)
            r1 = 1;
    } else if (v == PLAYER_CHAR_YOSHI) {
        if (this->m_use_alt_body_model)
            r1 = PLY_HEAD_MODEL_ALT_OFFSET;
    } else {
        if (cond)
            r1 = PLY_HEAD_MODEL_ALT_OFFSET;
    }
    return (r1 + v) & 0xff;
}

int daPly_c::finished_anim()
{
    unsigned int model_id = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    dExtAnmModel_c* model = m_models.m_body_models[model_id];
    return model->finished() != 0;
}

void daPly_c::advance_anims()
{
    unsigned int model_id = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    dExtAnmModel_c* model = m_models.m_body_models[model_id];
    model->advance();

    if (is_anim(PLAYER_ANIM_SCALE_UP) || is_anim(PLAYER_ANIM_STAR_GET) || is_anim(PLAYER_ANIM_SWIM_STAR_GET)
        || is_anim(PLAYER_ANIM_PUTON_CAP) || is_anim(PLAYER_ANIM_RETURN_STAR) || is_anim(PLAYER_ANIM_KEY_GET)
        || is_anim(PLAYER_ANIM_PUTON_T_CAP) || is_anim(PLAYER_ANIM_FIRST_CHANGE)) {
        m_models.m_tex_seq_body[create_param].curr_frame = 0;
    }
    m_models.m_tex_seq_body[create_param].advance();
}

int daPly_c::is_anim(unsigned int a)
{
    int ip = create_param;
    SharedFileRef* cursor = g_player_anim_files[ip + a * 4];
    BCAFile* v = (BCAFile*)cursor->file_ptr;
    unsigned int id = this->get_body_model_id(ip & PLAYER_PARAM_CHAR_MASK, 0);
    dExtAnmModel_c* model = m_models.m_body_models[id];

    int matches = (model->file == v);
    return matches ? 1 : 0;
}

void daPly_c::set_anim(u32 animId, int flags, fx32 speed, u16 start_frame)
{
    u32 cap_char;
    SharedFileRef* cap_file;
    s32 tex_idx;
    int character;
    u32 file_base;
    int tex_flags;
    dExtAnmModel_c* body;

    if (IsVsMode()) {
        if ((int)animId < PLAYER_ANIM_VS_FIRST || (int)animId >= PLAYER_ANIM_VS_END) {
            m_state_flags |= PLAYER_SF_ANIM_CHANGED;
            return;
        }
    }

    file_base = animId << 2;
    if (file_base != m_char_file_base) {
        g_player_anim_files[m_char_file_base + (create_param & PLAYER_CHAR_INDEX_MASK)]->release();
        dExtFrameCtrl_c::load_file(*g_player_anim_files[file_base + (create_param & PLAYER_CHAR_INDEX_MASK)]);

        body = m_models.m_body_models[get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)];
        body->file = 0;

        if ((m_cap_flags & CAP_PHASE_MASK) == CAP_PHASE_FLICKER) {
            cap_char = m_hat_character;
            if (cap_char == create_param)
                cap_char = m_prev_character;

            g_player_anim_files[m_char_file_base + cap_char]->release();
            cap_file = g_player_anim_files[file_base + cap_char];
            dExtFrameCtrl_c::load_file(*cap_file);
            m_models.m_body_models[get_body_model_id(cap_char & PLAYER_PARAM_CHAR_MASK, 0)]->set_anim(
                    (BCAFile*)cap_file->file_ptr, flags, speed, start_frame
            );
            m_cap_timer++;
        }
    }

    character = create_param;
    tex_idx = animId * 4;
    m_models.m_body_models[get_body_model_id(character & PLAYER_PARAM_CHAR_MASK, 0)]->set_anim(
            (BCAFile*)g_player_anim_files
                    [(character & PLAYER_CHAR_INDEX_MASK) + animId * PLAYER_ANIM_FILES_PER_ANIM]
                            ->file_ptr,
            flags,
            speed,
            start_frame
    );

    character = create_param;
    if (tex_idx >= 0x60)
        tex_idx = 0x60;
    tex_idx += character & PLAYER_CHAR_INDEX_MASK;
    tex_flags = PLAYER_ANIM_FLAG_LOOP;
    if ((tex_idx >> 2) == 1)
        tex_flags = PLAYER_ANIM_FLAG_ONCE;
    m_models.m_tex_seq_body[character].set_file(
            *(BTPFile*)g_player_tex_seq_files[tex_idx]->file_ptr, tex_flags, FX32_ONE, 0
    );

    m_char_file_base = file_base;
}

void daPly_c::update_yoshi_trail()
{
    int vel;
    int* dst;
    short s, cs;
    int ang;
    int speed_scale, flags;
    FxVec3 v;
    if (create_param != PLAYER_CHAR_YOSHI)
        return;
    dst = (int*)m_trail_pos;
    if (dst == 0)
        return;
    vel = this->m_horz_speed;
    ang = this->m_angle.y;
    {
        int idx_value = (unsigned short)(short)(ang + DEG(180)) >> 4;
        s = FX_SinCosTable_[idx_value * 2];
        cs = FX_SinCosTable_[idx_value * 2 + 1];
    }
    v.x = this->m_pos.x;
    v.y = this->m_pos.y;
    v.z = this->m_pos.z;
    v.x = s * 0x78 + v.x;
    v.z = cs * 0x78 + v.z;
    speed_scale = vel >> 5;
    if (speed_scale > FX32_CONST(1))
        speed_scale = FX32_CONST(1);
    if (speed_scale < 0)
        speed_scale = 0;
    {
        unsigned char is_airborne = m_is_airborne;
        int ip = (speed_scale + FX32_CONST(1)) >> 8;
        flags = ip & 0xff;
        if (is_airborne != 0)
            flags = (flags | YOSHI_TRAIL_FLAG_AIRBORNE) & 0xff;
        if (vel != 0)
            flags = (flags | YOSHI_TRAIL_FLAG_MOVING) & 0xff;
        dst[0] = v.x;
        dst[1] = v.y + FX32_CONST(12);
        dst[2] = v.z;
        *m_trail_flags = (unsigned char)flags;
    }
}

int daPly_c::scale_by_stick_mag(int speed, int min_speed)
{
    extern struct StickMagnitudeView g_controller_inputs_mag[];
    speed = FX_MUL(speed, g_controller_inputs_mag[g_active_player_slot].magnitude);
    if (speed < min_speed)
        speed = min_speed;
    return speed;
}

int daPly_c::scale_gravity_by_char_factor(int value)
{
    int character = create_param;
    int is_yoshi;
    if (m_is_mega != 0)
        return value;
    is_yoshi = (character == PLAYER_CHAR_YOSHI);
    if (is_yoshi != 0)
        return value * 0x5a / 100;
    if (character == PLAYER_CHAR_LUIGI)
        value >>= 2;
    return value;
}

void daPly_c::set_vert_speed_by_char_factor(fx32 speed)
{
    void* c = this;
    fx32 factor = s_character_vert_speed_factors[create_param];
    this->m_speed.y = FX_MUL(speed, factor);
}

fx32 daPly_c::scale_by_char_factor(fx32 a)
{
    int idx_value = create_param & PLAYER_PARAM_CHAR_MASK;
    fx32 t = s_character_speed_factors[idx_value];
    return FX_MUL(a, t);
}

void daPly_c::add_clamped(int* cursor, int delta, int limit)
{
    int neg = -limit;
    *cursor = *cursor + delta;
    if (*cursor < neg) {
        *cursor = neg;
        return;
    }
    if (*cursor > limit) {
        *cursor = limit;
    }
}

void daPly_c::update_pos_with_surface_forces(dCc_c* clsn)
{
    fx32 saved;
    unsigned char f = this->m_is_no_control;
    if (f == 0)
        this->apply_current_flow();
    if ((this->m_clsn_flags & PLAYER_CLSN_GROUND) || this->m_is_underwater)
        this->apply_floor_path_push(1);
    if (m_climb_clsn != 0)
        return;
    saved = this->m_horz_speed;
    if (this->m_clsn_flags & PLAYER_CLSN_GROUND)
        this->m_horz_speed = FX_MUL(saved, this->m_floor_normal.y);
    update_pos(clsn);
    this->m_horz_speed = saved;
    clamp_swim_height();
}

int daPly_c::loop_endless_stairs()
{
    extern dCamera_c* g_camera;
    FxVec3 pos;
    FxVec3 off;
    if (count_stars() < ENDLESS_STAIRS_STAR_COUNT || create_param != PLAYER_CHAR_MARIO) {
        VEC_Add(&m_pos, &s_endless_stairs_offset, &m_pos);
        off.x = s_endless_stairs_offset.x;
        off.y = s_endless_stairs_offset.y;
        off.z = s_endless_stairs_offset.z;
        g_camera->warp(&off);
        dBgCh_Gnd rg;
        {
            int py = this->m_pos.y;
            int pz = this->m_pos.z;
            pos.x = this->m_pos.x;
            pos.y = py + FX32_CONST(160);
            pos.z = pz;
        }
        rg.set_obj_and_pos(pos, this);
        if (rg.detect_clsn()) {
            m_ground_y = rg.clsn_y;
        }
        return 1;
    }
    return 0;
}

int daPly_c::heal(int amt)
{
    int r = this->is_state(st_dead_hit);
    if (r)
        return r;
    r = this->is_state(st_dead_pit);
    if (r)
        return r;
    return give_health(m_player_no, amt);
}

int daPly_c::get_health()
{
    unsigned char index = m_player_no;
    return (signed char)(g_player_health[index] >> 8);
}

int daPly_c::get_slope_decel(int decel_coef)
{
    int factor;
    switch (get_floor_class()) {
        case FLOOR_CLASS_VERY_SLIPPERY_A:
        case FLOOR_CLASS_VERY_SLIPPERY_B:
            factor = 0x199;
            break;
        case FLOOR_CLASS_SLIPPERY:
            factor = 0x599;
            break;
        default:
        case FLOOR_CLASS_NORMAL:
            factor = FX32_CONST(1);
            break;
        case FLOOR_CLASS_GRIPPY_A:
        case FLOOR_CLASS_GRIPPY_B:
            factor = FX32_CONST(1);
            break;
    }
    return FX_MUL(decel_coef, factor);
}

void daPly_c::spawn_mega_footstep()
{
    int flag;
    int id;
    FxVec3 output;
    FxVec3 src;
    int target;
    int new_id;
    int state;

    if (m_is_mega == 0)
        return;

    flag = 0;
    if (this->is_anim(PLAYER_ANIM_SU_WALK) || this->is_anim(PLAYER_ANIM_SU_RUN)) {
        id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        if (m_models.m_body_models[id]->will_hit_frame(PLY_CRAWL_STEP_FRAME_A)
            || m_models.m_body_models[this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)]
                       ->will_hit_frame(PLY_CRAWL_STEP_FRAME_B))
            flag = 1;
    }
    if (!flag)
        return;

    id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    if (m_models.m_body_models[id]->will_hit_frame(PLY_CRAWL_STEP_FRAME_B)) {
        src.x = FX32_CONST(64);
    } else {
        src.x = -FX32_CONST(64);
    }
    src.y = FX32_CONST(27);
    src.z = FX32_CONST(64);

    vec3_rotate_y_and_translate(&output, &m_pos, this->m_angle.y, &src);

    if (m_is_in_shallow_water != 0 || m_is_underwater != 0) {
        ParticleFx::EffectSystem::new_simple(PTCL_HEAVY_STEP_WATER, output.x, output.y, output.z);
    } else {
        ParticleFx::EffectSystem::new_simple(PTCL_HEAVY_STEP, output.x, output.y, output.z);
    }

    Audio::play_bank0(NCS_SE_PT_BIG_WALK, m_cam_space_pos);

    if (m_is_in_shallow_water != 0 && m_is_underwater == 0) {
        new_id = ParticleFx::EffectSystem::new_check_water_ripple(
                m_particle1, PTCL_HEAVY_STEP_RIPPLE, this->m_pos.x, g_water_height, this->m_pos.z, 0
        );
        m_particle1 = new_id;
    }

    state = m_ground_sound_type;
    target = -1;
    if (state != GROUND_SOUND_SNOW) {
        if (state != GROUND_SOUND_SAND) {
            if (state == GROUND_SOUND_FLOWER)
                target = PTCL_MEGA_FOOTSTEP_FLOWER;
        } else {
            target = PTCL_MEGA_FOOTSTEP_SAND;
        }
    } else {
        target = PTCL_MEGA_FOOTSTEP_SNOW;
    }

    if (target == -1)
        return;

    src.y = 0;
    ParticleFx::EffectSystem::new_simple(target, output.x, output.y, output.z);
}

void daPly_c::spawn_current_flow_particle(Vector316f v)
{
    FxVec3 pos(
            m_pos.x - v.x * CURRENT_FLOW_PARTICLE_BACK_OFFSET,
            m_pos.y - v.y * CURRENT_FLOW_PARTICLE_BACK_OFFSET,
            m_pos.z - v.z * CURRENT_FLOW_PARTICLE_BACK_OFFSET
    );
    m_particle1 = ParticleFx::EffectSystem::New(m_particle1, PTCL_CURRENT_FLOW, pos.x, pos.y, pos.z, &v, 0);
}

void daPly_c::spawn_ground_dust()
{
    if (m_is_in_shallow_water)
        return;
    if (g_sub_sound_id == NCS_BGM_MUGEN)
        return;
    if (m_is_mega)
        ParticleFx::mega_running_sliding_dust_at(this->m_pos.x, this->m_pos.y, this->m_pos.z);
    else
        ParticleFx::running_sliding_dust_at(this->m_pos.x, this->m_pos.y, this->m_pos.z);
}

void daPly_c::play_slide_sound_and_dust()
{
    if (this->m_horz_speed == 0)
        return;
    if (m_is_airborne != 0)
        return;
    if (m_is_in_shallow_water != 0)
        return;
    if (g_sub_sound_id == NCS_BGM_MUGEN)
        return;

    if (m_is_mega != 0)
        ParticleFx::mega_running_sliding_dust_at(this->m_pos.x, this->m_pos.y, this->m_pos.z);
    else
        ParticleFx::running_sliding_dust_at(this->m_pos.x, this->m_pos.y, this->m_pos.z);

    m_looping_sound_handle = sound_keep_looping_at_scaled(
            m_looping_sound_handle,
            NCS_SEQARC_PLAYER,
            m_ground_sound_type + NCS_SE_PL_SLIP_NOCODE,
            &m_cam_space_pos,
            this->m_horz_speed,
            0
    );
}

void daPly_c::spawn_mega_landing_puff()
{
    FxVec3 v;
    if (g_sub_sound_id == NCS_BGM_MUGEN)
        return;
    if (m_is_mega == 0) {
        spawn_ground_puff_here(0);
        return;
    }
    v.x = this->m_pos.x;
    v.y = this->m_pos.y;
    v.z = this->m_pos.z;
    if (m_is_in_shallow_water != 0) {
        v.y += FX32_CONST(25);
        ParticleFx::EffectSystem::new_simple(PTCL_MEGA_GROUND_PUFF_WATER, v.x, v.y, v.z);
    } else {
        v.y += FX32_CONST(35);
        ParticleFx::EffectSystem::new_simple(PTCL_MEGA_GROUND_PUFF, v.x, v.y, v.z);
    }
}

#define SIN(a) FX_SinCosTable_[((u16)(a) >> 4) * 2]
#define COS(a) FX_SinCosTable_[((u16)(a) >> 4) * 2 + 1]

int daPly_c::apply_current_flow()
{
    s32 n;
    s32 index;
    u32 idx_value;
    s16 horz;
    s16 vert;
    s32 k;
    s32 scale;

    if (m_surface_type != SURFACE_TYPE_CURRENT)
        return 0;
    if (m_floor_path_id != CLPS_NO_PATH) {
        PathRef path;
        Vector316f dir;
        FxVec3 nodes[2];
        FxVec3 vel;
        path.from_id(m_floor_path_id);
        n = path.count_points();
        for (index = 0; index < n; index++) {
            path.get_node(nodes[index], index);
        }
        idx_value = (u8)path.get_param();
        if (idx_value >= CURRENT_FLOW_NUM_SPEEDS)
            idx_value = 1;
        horz = vec3_horz_angle(&nodes[0], &nodes[1]);
        vert = vec3_vert_angle(&nodes[0], &nodes[1]);
        dir.y = SIN(vert);
        dir.x = FX_MUL(COS(vert), SIN(horz));
        dir.z = FX_MUL(COS(vert), COS(horz));
        spawn_current_flow_particle(dir);
        m_surface_sound_handle = Audio::play_long(
                m_surface_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_BLOWUP_WIND, m_cam_space_pos, 0
        );
        if (m_is_metal != 0 || m_is_no_control != 0 || is_flying() != 0)
            return 0;
        if (m_is_airborne == 0) {
            if (this->is_state(st_walk) || this->is_state(daPly_c::s_state_wait) || this->is_state(st_punch_kick)
                || this->is_state(st_turn_around) || this->is_state(st_crawl) || this->is_state(st_crouch)
                || this->is_state(st_hold_light) || this->is_state(st_camera_zoom)) {
                if (m_horz_speed <= 0) {
                    k = FX32_CONST(8);
                } else {
                    scale = s_current_flow_scales[idx_value];
                    k = FX_MUL(scale, m_horz_speed);
                }
                m_pos.x += FX_MUL(k, dir.x);
                m_pos.z += FX_MUL(k, dir.z);
            }
        } else {
            if (this->is_state(st_fall) || this->is_state(st_cannon))
                return 1;
            vel.x = FX_MUL(m_horz_speed, SIN(m_prev_angle.y));
            vel.x += FX_MUL(dir.x, FX32_CONST(2.5));
            vel.z = FX_MUL(m_horz_speed, COS(m_prev_angle.y));
            vel.z += FX_MUL(dir.z, FX32_CONST(2.5));
            m_prev_angle.y = CoreLib::atan2(vel.x, vel.z);
            m_horz_speed = vec3_horz_len(&vel);
        }
        return 1;
    }
    return 0;
}

#undef SIN
#undef COS

int daPly_c::update_quicksand()
{
    int state = m_surface_type;
    int inc;

    if (state == SURFACE_TYPE_LAVA) {
        if (m_is_metal != 0)
            state = SURFACE_TYPE_QUICKSAND_DEEP;
    }

    if (state < SURFACE_TYPE_QUICKSAND_SHALLOW || state > SURFACE_TYPE_QUICKSAND_SINK) {
        if (!this->is_state(st_dead_pit)) {
            m_sink_depth = 0;
        }
        return 0;
    }

    if (m_is_airborne != 0 || this->is_in_air() || m_climb_clsn != 0 || m_is_mega != 0
        || m_is_no_control != 0) {
        return 0;
    }

    m_quicksand_run_flags |= QUICKSAND_RUN_ON_SAND;

    if (is_riding_shell(this) || m_quicksand_run_timer != 0) {
        m_sink_depth = 0;
        return 0;
    }

    inc = FX32_CONST(0.25);
    if (this->is_state(daPly_c::s_state_wait) || this->is_state(st_wait_quicksand)) {
        inc = FX32_CONST(0.5);
    }

    if (this->is_state(st_land)) {
        if (was_state(&st_jump_quicksand) == 0) {
            m_quicksand_jump_timer = QUICKSAND_JUMP_TIMER_FRAMES;
        }
    }

    if (m_sink_depth < FX32_CONST(1.0625))
        m_sink_depth = FX32_CONST(1.0625);

    switch (state) {
        case SURFACE_TYPE_QUICKSAND_SHALLOW:
            m_sink_depth += inc;
            if (m_sink_depth >= FX32_CONST(10))
                m_sink_depth = FX32_CONST(10);
            break;
        case SURFACE_TYPE_QUICKSAND_MEDIUM:
            m_sink_depth += inc;
            if (m_sink_depth >= FX32_CONST(60))
                m_sink_depth = FX32_CONST(60);
            break;
        case SURFACE_TYPE_QUICKSAND_DEEP:
            m_sink_depth += inc;
            if (m_sink_depth < FX32_CONST(160))
                break;
        case SURFACE_TYPE_QUICKSAND_SINK:
            die(PLAYER_DEATH_QUICKSAND);
            return 1;
        default:
            m_sink_depth = 0;
            break;
    }
    return 0;
}

int daPly_c::apply_floor_path_push(int p1)
{
    typedef unsigned char u8;
    typedef unsigned short u16;
    typedef short s16;
    typedef unsigned int u32;
    typedef int s32;
    if (this->m_is_metal != 0 || (this->m_is_no_control != 0 && p1 != 0) || this->is_state(st_shell)
        || this->is_state(st_debug_fly))
        return 0;

    if (this->m_surface_type == SURFACE_TYPE_CURRENT)
        return 0;

    if (m_floor_path_id != CLPS_NO_PATH) {
        s32 s;
        s32 i_x, i_y;
        s32 w;
        u32 idx_value;
        int numNodes;
        int index;
        int a_h, a_v;
        FxVec3 nodes[3];
        PathRef path;

        path.from_id(m_floor_path_id);
        numNodes = path.count_points();

        for (index = 0; index < numNodes; index++) {
            path.get_node(nodes[index], index);
        }

        idx_value = path.get_param() & 0xff;
        if (idx_value >= CURRENT_FLOW_NUM_SPEEDS)
            idx_value = 1;

        a_h = vec3_horz_angle(&nodes[0], &nodes[1]);
        a_v = vec3_vert_angle(&nodes[0], &nodes[1]);

        i_y = (u16)a_v >> 4;
        i_x = (u16)a_h >> 4;

        w = s_floor_push_speeds[idx_value] << 12;

        this->m_pos.y += FX_MUL(w, FX_SinCosTable_[i_y * 2]);
        s = FX_MUL(w, FX_SinCosTable_[i_y * 2 + 1]);
        this->m_pos.x += FX_MUL(s, FX_SinCosTable_[i_x * 2]);
        this->m_pos.z += FX_MUL(s, FX_SinCosTable_[i_x * 2 + 1]);

        return 1;
    }

    return 0;
}

#undef AT

extern "C" {
extern daPly_c::MachineState st_crawl;
}

int daPly_c::get_floor_class()
{
    int floor_class = this->m_floor_class;
    if (this->is_state(st_crawl) && this->m_floor_normal.y > FX32_CONST(0.5)) {
        if (floor_class == 0)
            floor_class = FLOOR_CLASS_GRIPPY_B;
    }
    return floor_class;
}

void daPly_c::begin_sliding(u32 arg)
{
    int butt_slide;

    if (this->is_state(st_butt_slide))
        return;
    if (this->is_state(st_stomach_slide))
        return;

    butt_slide = 0;
    if (arg == SLIDE_BY_FACING) {
        if (angle_delta(this->m_floor_angle, this->m_angle.y) < DEG(90))
            butt_slide = 1;
    } else {
        if (arg & 1)
            butt_slide = 1;
    }

    if (butt_slide) {
        this->change_state(st_butt_slide);
    } else {
        this->change_state(st_stomach_slide);
        this->set_anim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    }
}

int daPly_c::should_begin_sliding()
{
    unsigned short above_slide = m_state_flags & PLAYER_SF_ON_SLIPPERY_FLOOR;
    if (above_slide) {
        if (m_floor_class == FLOOR_CLASS_VERY_SLIPPERY_B)
            return 1;
        if (this->m_horz_speed < 0)
            return 1;
        if (is_facing_downhill())
            return 1;
    }
    return 0;
}

int daPly_c::is_facing_downhill()
{
    return angle_delta(m_floor_angle, this->m_angle.y) <= DEG(90);
}

int daPly_c::apply_slope_accel()
{
    int horz_len;
    int ang_diff;
    int sel;
    int slope_accel;
    int speed;
    int accel;
    int ret;

    horz_len = vec3_horz_len(&m_floor_normal);
    ang_diff = angle_delta(m_floor_angle, this->m_prev_angle.y);

    if (m_walk_timer != 0) {
        if (m_floor_class == FLOOR_CLASS_NORMAL)
            return m_floor_class;
    }

    sel = get_floor_class();
    ret = slope_is_steep(sel, m_floor_normal.y);
    if (ret == 0)
        return ret;

    sel = 0;
    if (!this->is_state(st_dead_hit))
        sel = get_floor_class();
    if (this->is_state(st_shell)) {
        if (sel == FLOOR_CLASS_VERY_SLIPPERY_A)
            sel = 0;
    }

    switch (sel) {
        case FLOOR_CLASS_VERY_SLIPPERY_A:
        case FLOOR_CLASS_VERY_SLIPPERY_B:
            slope_accel = 0x54cc;
            break;
        case FLOOR_CLASS_SLIPPERY:
            slope_accel = 0x2b33;
            break;
        case FLOOR_CLASS_NORMAL:
        default:
            slope_accel = 0x1b33;
            break;
        case FLOOR_CLASS_GRIPPY_A:
        case FLOOR_CLASS_GRIPPY_B:
            slope_accel = 0;
            break;
    }

    speed = this->m_horz_speed - FX32_CONST(19);
    if (speed < FX32_CONST(1.0))
        speed = FX32_CONST(1.0);
    if (speed >= FX32_CONST(1.5))
        speed = FX32_CONST(1.5);

    accel = FX_MUL(slope_accel, speed);

    if (ang_diff < DEG(90)) {
        int* cursor = &this->m_horz_speed;
        int v = *cursor + FX_MUL(accel, horz_len);
        *cursor = v;
        return v;
    } else {
        int* cursor = &this->m_horz_speed;
        int v = *cursor - FX_MUL(accel, horz_len);
        *cursor = v;
        return v;
    }
}

int daPly_c::snap_to_slide_ground()
{
    if (m_is_airborne == 0)
        return 1;
    if (m_slide_type != 0) {
        int d = this->m_pos.y - m_ground_y;
        if (d < FX32_CONST(180) && d >= 0) {
            this->m_pos.y = m_ground_y;
            return 1;
        }
    } else if (m_is_sliding_on_ground != 0) {
        int d = this->m_pos.y - m_ground_y;
        if (d < FX32_CONST(40)) {
            this->m_pos.y = m_ground_y;
            return 1;
        }
    }
    return 0;
}

int daPly_c::update_sliding(int arg)
{
    extern PadInputState g_controller_inputs[];
    FxVec3 slide;
    FxVec3 ray_start;
    FxVec3 ray_end;
    FxVec3 vel;
    int a;
    int t;
    int b;
    int v;
    int spd;
    int r5v;
    int r4v;
    int ang;

    if (this->m_is_airborne != 0)
        return 0;
    if ((this->m_floor_normal.y | this->m_horz_speed) == 0)
        return 0;

    a = 0;
    b = a;
    if (g_controller_inputs[g_active_player_slot].mag >= FX32_CONST(0.125)) {
        s16 d = (s16)(this->m_desired_angle_y - this->m_prev_angle.y);
        int j = ((u16)d >> 4) * 2;
        a = FX_SinCosTable_[j + 1];
        b = FX_SinCosTable_[j];
    }

    t = slope_get_slide_loss_factor(this->get_floor_class());
    t = t + FX_MUL(g_controller_inputs[g_active_player_slot].mag, FX_MUL(a, 0x52));

    v = slope_get_slide_accel(this->get_floor_class());
    {
        int j = ((u16)m_prev_angle.y >> 4) * 2;
        spd = this->m_horz_speed;
        r5v = FX_MUL(spd, FX_SinCosTable_[j]);
        r4v = FX_MUL(spd, FX_SinCosTable_[j + 1]);
    }

    if (this->m_slide_type != 0) {
        if (g_controller_inputs[g_active_player_slot].touching != 0) {
            int m = (b < 0) ? -b : b;
            s16 s2;
            if (m < FX32_CONST(0.0625))
                b = 0;
            s2 = g_controller_inputs[g_active_player_slot].mag;
            if (s2 < FX32_CONST(0.25))
                m_angle_y_speed = FX_MUL(b, 0x64);
            else if (s2 < FX32_CONST(0.5))
                m_angle_y_speed = FX_MUL(b, 0xC8);
            else if (s2 < FX32_CONST(0.75))
                m_angle_y_speed = FX_MUL(b, 0x190);
            else
                m_angle_y_speed = FX_MUL(b, 0x300);
        } else {
            m_angle_y_speed = FX_MUL(b, 0x220);
        }
    } else {
        m_angle_y_speed = (int)((((long long)b << 8) + 0x800) >> 12);
    }

    slide.x = FX_MUL(v, FX_SinCosTable_[((u16)m_floor_angle >> 4) * 2]);
    slide.z = FX_MUL(v, FX_SinCosTable_[((u16)m_floor_angle >> 4) * 2 + 1]);
    {
        int len = vec3_horz_len(&m_floor_normal);
        slide.x = FX_MUL(slide.x, len);
        slide.z = FX_MUL(slide.z, len);
    }

    if ((this->m_clsn_flags & PLAYER_CLSN_WALL) != 0
        && (u16)(this->m_state_flags & PLAYER_SF_ON_SLIPPERY_FLOOR) == 0
        && this->m_horz_speed <= FX32_CONST(16)) {
        int slide_angle = CoreLib::atan2(slide.x, slide.z);
        dBgCh_Lin ray;
        {
            int tz, ty, tx;
            int pos_x = this->m_pos.x;
            int p64 = this->m_pos.z;
            int j = ((u16)slide_angle >> 4) * 2;
            int pos_y = this->m_pos.y;
            VecFx32 t;
            t.x = pos_x;
            t.y = pos_y + FX32_CONST(50);
            t.z = p64;
            ray_start.x = t.x;
            ray_start.y = t.y;
            ray_start.z = t.z;
            tx = FX_SinCosTable_[j] * 0x46 + this->m_pos.x;
            tz = FX_SinCosTable_[j + 1] * 0x46 + this->m_pos.z;
            ty = this->m_pos.y + FX32_CONST(50);
            ray_end.x = tx;
            ray_end.y = ty;
            ray_end.z = tz;
        }
        ray.set_obj_and_line(ray_start, ray_end, this);
        if (ray.detect_clsn() != 0) {
            slide.x = 0;
            slide.z = 0;
        }
    }

    {
        s32 s1 = r5v + slide.x;
        s32 s2 = r4v + slide.z;
        s32 fx = FX_MUL(s1, t);
        s32 fz = FX_MUL(s2, t);
        vel.x = fx;
        vel.z = fz;
        ang = CoreLib::atan2(fx, fz);
    }
    this->m_horz_speed = vec3_horz_len(&vel);
    if (this->m_horz_speed > FX32_CONST(100))
        this->m_horz_speed = FX32_CONST(100);
    this->m_prev_angle.y = (s16)(ang + this->m_angle_y_speed);
    {
        s16 cur = this->m_prev_angle.y;
        if (angle_delta(cur, this->m_angle.y) >= DEG(90))
            cur = (s16)(this->m_prev_angle.y + DEG(180));
        approach_angle(&this->m_angle.y, cur, 8, DEG(90), 0x10);
    }
    {
        int s = this->m_horz_speed;
        if (s < 0)
            s = -s;
        if (s < arg) {
            if (slope_is_steep(this->get_floor_class(), this->m_floor_normal.y) == 0) {
                this->m_horz_speed = 0;
                return 0;
            }
            if (this->m_slide_type != 0)
                this->m_horz_speed = arg;
        }
    }
    return 1;
}

int daPly_c::floor_is_slippery()
{
    int t;
    int floorDist;
    if ((m_clsn_flags & PLAYER_CLSN_GROUND) == 0)
        return 0;
    floorDist = m_ground_y - this->m_pos.y;
    if (floorDist < 0)
        floorDist = -floorDist;
    if (floorDist >= FX32_CONST(80))
        return 0;
    switch (get_floor_class()) {
        case FLOOR_CLASS_VERY_SLIPPERY_A:
            t = 0xfc1;
            break;
        case FLOOR_CLASS_VERY_SLIPPERY_B:
            t = 0xfff;
            break;
        case FLOOR_CLASS_SLIPPERY:
            t = 0xf04;
            break;
        default:
        case FLOOR_CLASS_NORMAL:
            t = 0xc9b;
            break;
        case FLOOR_CLASS_GRIPPY_A:
        case FLOOR_CLASS_GRIPPY_B:
            t = 0;
            break;
    }
    if (m_floor_normal.y <= t) {
        (this->m_state_flags) |= PLAYER_SF_ON_SLIPPERY_FLOOR;
        return 1;
    }
    return 0;
}

int daPly_c::check_water_entry(int y)
{
    int flag = (this->m_is_in_shallow_water != 0);

    this->m_is_in_shallow_water = 0;
    if (y == (int)PLY_NO_FLOOR_Y)
        return 0;

    if (this->m_is_underwater != 0)
        flag = 1;
    if (y >= this->m_pos.y + FX32_CONST(10)) {
        this->m_is_in_shallow_water = 1;
    }

    if (flag != (this->m_is_in_shallow_water != 0)) {
        if (this->m_is_airborne != 0) {
            if (this->m_is_mega == 0) {
                ParticleFx::EffectSystem::new_splash(this->m_pos.x, y, this->m_pos.z);
            } else {
                this->m_particle1 = ParticleFx::EffectSystem::new_check_water_ripple(
                        this->m_particle1, PTCL_MEGA_SPLASH, this->m_pos.x, g_water_height, this->m_pos.z, 0
                );
            }
        }
    }

    if (((y - FX32_CONST(100)) >> 12) < (this->m_pos.y >> 12))
        return 0;
    if (this->m_speed.y > 0)
        return 0;

    if (this->m_is_balloon != 0 || (this->is_state(st_cannon) && this->m_state_step < CANNON_STEP_SHOT)
        || this->m_is_underwater != 0 || this->is_state(st_metal_water_ground)
        || this->is_state(st_metal_water_water) || this->is_state(st_teleport)) {
        return 0;
    }

    if (this->try_no_control_splash())
        return 1;

    this->m_walk_timer = WATER_ENTRY_WALK_TIMER_FRAMES;
    if (this->m_is_metal != 0 || this->m_is_mega != 0) {
        this->change_state(st_metal_water_ground);
    } else {
        this->change_state(st_swim);
        this->m_jump_combo_timer = SWIM_ENTRY_JUMP_COMBO_FRAMES;
    }

    spawn_water_splash();
    apply_pending_hat_character();
    return 1;
}

int daPly_c::check_ground_events()
{
    int r;
    switch (this->m_surface_type) {
        case SURFACE_TYPE_DEATH_PIT:

        case SURFACE_TYPE_SAFE_PIT:
            if ((r = this->check_death_barrier()) != 0) {
                return r;
            }
            break;

        case SURFACE_TYPE_WIND:
            if ((r = try_enter_wind_carry()) != 0) {
                return r;
            }
            if ((r = this->check_death_barrier()) != 0) {
                return r;
            }
            break;

        case SURFACE_TYPE_ENDLESS_STAIRS:
            if ((r = this->loop_endless_stairs()) != 0) {
                return r;
            }
            break;

        case SURFACE_TYPE_RACE_START:
            if (g_show_race_timer != 0) {
                break;
            }
            g_race_timer.reset_timer();
            g_show_race_timer = 1;
            g_race_timer.start_timer();
            break;

        case SURFACE_TYPE_RACE_GOAL:
            if (g_race_timer.m_is_running == 0) {
                break;
            }
            g_race_timer.stop_timer();
            {
                unsigned long long t = g_race_timer.get_time();
                if (((t << 6) / RACE_TIMER_CLOCK_HZ) > RACE_STAR_TIME_LIMIT_SECONDS) {
                    break;
                }
            }
            {
                FxVec3 pos(m_pos.x, m_pos.y + FX32_CONST(130), m_pos.z);
                spawn(da_ply_actor_star, 0x42, pos, 0, this->m_area_id, -1);
            }
            break;
    }

    if (g_current_sublevel == SUBLEVEL_KOOPA2_BOSS) {
        if ((this->m_pos.y) < (-FX32_CONST(1000))) {
            this->m_pos.y = -FX32_CONST(1000);
            if ((r = this->try_enter_burn_lava_state()) != 0) {
                return r;
            }
        }
    }
    if (this->m_mesh_clsn.is_on_ground()) {
        if (this->m_probed_surface_type == SURFACE_TYPE_LAVA) {
            int d = (this->m_pos.y) - (this->m_probed_ground_y);
            if (d < 0) {
                d = -d;
            }
            if (d < FX32_CONST(2)) {
                if ((r = this->try_enter_burn_lava_state()) != 0) {
                    return r;
                }
            }
        }
        if ((r = this->update_quicksand()) != 0) {
            return r;
        }
    }
    if ((r = this->check_water_entry(this->m_water_surface_y)) != 0) {
        return r;
    }
    if ((r = try_grab_ledge_behind()) != 0) {
        return r;
    }
    return this->floor_is_slippery();
}

void daPly_c::update_ground_sub_sound()
{
    unsigned int music_volume, sub_volume;
    int fx;
    if (g_current_sublevel != SUBLEVEL_TERESA_HOUSE && g_current_sublevel != SUBLEVEL_EX_L_MAP)
        return;
    switch (m_ground_sound_type) {
        case GROUND_SOUND_SUBMUSIC_A:
            music_volume = SUBMUSIC_A_MUSIC_VOLUME;
            sub_volume = SUBMUSIC_A_SUB_VOLUME;
            fx = (g_sub_volume >> 12 > SUBMUSIC_A_SUB_VOLUME) ? FX32_CONST(8.7) : FX32_CONST(0.8198);
            m_ground_sub_sound_active = 1;
            break;
        case GROUND_SOUND_SUBMUSIC_B:
            m_ground_sub_sound_active = 1;
            music_volume = 0;
            sub_volume = SOUND_VOLUME_MAX;
            fx = FX32_CONST(8.7);
            break;
        default:
            fx = FX32_CONST(1.2698);
            music_volume = SOUND_VOLUME_MAX;
            sub_volume = 0;
            break;
    }
    if (m_ground_sub_sound_active == 0)
        return;
    if (Audio::play_sub(NCS_BGM_MERRY, music_volume, sub_volume, fx, 0) == 0)
        return;
    if (m_ground_sound_type == GROUND_SOUND_SUBMUSIC_A)
        return;
    if (m_ground_sound_type != GROUND_SOUND_SUBMUSIC_B)
        m_ground_sub_sound_active = 0;
}

void daPly_c::update_toxic_damage()
{
    typedef unsigned char u8;
    if (m_is_metal != 0)
        return;
    {
        int lim = m_toxic_surface_y;
        if (lim != (int)PLY_NO_FLOOR_Y && this->m_pos.y < lim - FX32_CONST(100)) {
            if (!is_vulnerable())
                return;
            if (m_is_airborne != 0)
                return;
            if (this->get_health() <= LOW_HEALTH_ALARM_MAX)
                m_surface_sound_handle = Audio::play_long(
                        m_surface_sound_handle, NCS_SEQARC_SYSTEM, NCS_SE_SYS_ALARM_LV, m_cam_space_pos, 0
                );
            if (m_damage_tick_timer != 0) {
                m_damage_tick_timer--;
                return;
            }
            {
                FxVec3 v;
                v.x = this->m_pos.x;
                v.y = this->m_pos.y;
                v.z = this->m_pos.z;
                if (!this->hurt(v, 0, 0, 1, 0, 0))
                    return;
            }
            Audio::play_char_voice(m_character, NCS_SE_VO_DAMAGE_S, m_cam_space_pos);
            if (take_damage(PLAYER_HEALTH_UNIT, 0) != 0 && this->get_health() == 0)
                die(PLAYER_DEATH_TOXIC_GAS);
            m_damage_tick_timer = TOXIC_DAMAGE_INTERVAL_FRAMES;
            return;
        }
    }
    m_damage_tick_timer = 0;
}

void daPly_c::probe_surfaces()
{
    dBgCh_Gnd rg;
    FxVec3 pos;
    int saved_y;

    saved_y = PLY_NO_FLOOR_Y;
    if (is_in_no_control_kind(PLAYER_NOCTRL_ENTER_DOOR)
        || is_in_no_control_kind(PLAYER_NOCTRL_ENTER_STAR_DOOR)
        || is_in_no_control_kind(PLAYER_NOCTRL_UNLOCK_KEY_DOOR)
        || is_in_no_control_kind(PLAYER_NOCTRL_UNLOCK_STAR_DOOR))
        saved_y = m_pos.y;
    m_probed_ground_y = PLY_NO_FLOOR_Y;
    m_ground_y = m_probed_ground_y;
    m_water_surface_y = PLY_NO_FLOOR_Y;
    {
        int t = m_pos.y + FX32_CONST(160);
        if (t >= m_toxic_surface_y)
            m_toxic_surface_y = PLY_NO_FLOOR_Y;
    }
    m_probed_surface_type = 0;
    m_surface_type = m_probed_surface_type;
    m_floor_class = 0;
    {
        int z = m_pos.z;
        int y = m_pos.y + FX32_CONST(160);
        int x = m_pos.x;
        pos.x = x;
        pos.y = y;
        pos.z = z;
    }
    rg.set_obj_and_pos(pos, this);
    if (rg.detect_clsn()) {
        {
            dBgPi floor(rg);
            set_floor_surface_info(floor);
        }
        m_probed_ground_y = rg.clsn_y;
        m_ground_y = m_probed_ground_y;
        m_probed_surface_type = m_surface_type;
    }

    pos.y = m_pos.y + FX32_CONST(300);
    rg.start_detecting_water();
    rg.start_detecting_toxic();
    rg.stop_detecting_ordinary();
    rg.set_obj_and_pos(pos, this);
    if (rg.detect_clsn()) {
        if (clps_is_water((int*)&rg.surface) != 0) {
            m_water_surface_y = rg.clsn_y;
            g_water_height = m_water_surface_y;
        }
        if (clps_is_toxic((int*)&rg.surface) != 0) {
            m_toxic_surface_y = rg.clsn_y;
        }
    }

    m_state_flags &= ~PLAYER_SF_ON_SLIPPERY_FLOOR;
    m_state_flags &= ~0x10;
    update_toxic_damage();

    if (saved_y != (int)PLY_NO_FLOOR_Y)
        m_ground_y = saved_y;
}

void daPly_c::set_floor_surface_info(const dBgPi& hit)
{
    FxVec3 v;
    m_floor_path_id = hit.surface.clps.get_path_id();
    m_surface_type = hit.surface.clps.get_surface_type();
    m_floor_camera_behavior = hit.surface.clps.get_camera_behavior();
    m_floor_view_id = hit.surface.clps.get_view_id();
    m_ground_sound_type = hit.surface.clps.get_sound_type();
    if (m_floor_class == FLOOR_CLASS_GRIPPY_A)
        return;
    m_floor_class = hit.surface.clps.get_floor_class();
    hit.surface.copy_normal_to(v);
    m_floor_normal.x = v.x;
    m_floor_normal.y = v.y;
    m_floor_normal.z = v.z;
    m_floor_angle = CoreLib::atan2(m_floor_normal.x, m_floor_normal.z);
}

int daPly_c::get_slope_angle(int angle)
{
    FxVec3 v1;
    FxVec3 v2;
    int idx_value = (unsigned short)(short)(m_prev_angle.y + angle);
    int y_end = m_pos.y;
    int y2 = y_end;
    idx_value >>= 4;
    short delta_x = FX_SinCosTable_[idx_value * 2];
    short delta_y = FX_SinCosTable_[idx_value * 2 + 1];
    int ox = delta_x * 5;
    int oy = delta_y * 5;
    dBgCh_Gnd rg;
    {
        int z = m_pos.z + oy;
        int y = m_pos.y + FX32_CONST(100);
        int x = m_pos.x + ox;
        v1.x = x;
        v1.y = y;
        v1.z = z;
    }
    rg.set_obj_and_pos(v1, this);
    if (rg.detect_clsn())
        y_end = rg.clsn_y;
    {
        int z = m_pos.z - oy;
        int x = m_pos.x - ox;
        int y = m_pos.y + FX32_CONST(100);
        v2.x = x;
        v2.y = y;
        v2.z = z;
    }
    rg.set_obj_and_pos(v2, this);
    if (rg.detect_clsn())
        y2 = rg.clsn_y;
    {
        int r = CoreLib::atan2(y_end - y2, DEG(225));
        return r;
    }
}

void daPly_c::tilt_to_floor(int p1)
{
    if (m_is_airborne != 0)
        return;
    if (m_floor_normal.y == 0)
        return;
    {
        int a = get_slope_angle(0);
        int idx_value = (unsigned short)a >> 4;
        int sinv = FX_SinCosTable_[idx_value * 2 + 1];
        int nx = m_floor_normal.x;
        int nz = m_floor_normal.z;
        FxVec3 v;
        v.x = nx;
        v.y = sinv;
        v.z = nz;
        m_angle.x = get_pitch_along_heading(&v, m_angle.y);
        m_angle.z = get_pitch_along_heading(&v, (short)(m_angle.y - DEG(90)));
    }
    if (p1 == 0)
        return;
    {
        int r0v = scale_by_char_factor(FX32_CONST(40));
        int divr = (m_horz_speed << 12) / r0v;
        m_angle.x = (short)FX_MUL(m_angle.x, divr);
        m_angle.z = (short)FX_MUL(m_angle.z, divr);
    }
}

int daPly_c::is_wall_ahead(int dist, int height)
{
    int angle = (unsigned short)m_angle.y;
    dBgCh_Lin line;
    int k = angle >> 4;
    int cs = FX_SinCosTable_[k * 2];
    int sn = FX_SinCosTable_[k * 2 + 1];
    FxVec3 v1(this->m_pos.x, this->m_pos.y + (height << 12), this->m_pos.z);
    FxVec3 v2(dist * cs + this->m_pos.x, this->m_pos.y + (height << 12), dist * sn + this->m_pos.z);
    FxVec3 nrm;
    line.set_obj_and_line(v1, v2, this);
    if (!line.detect_clsn()) {
        return 0;
    }
    line.surface.copy_normal_to(nrm);
    if (nrm.y != 0) {
        return 0;
    }
    return 1;
}

int daPly_c::try_enter_on_wall(int ang)
{
    extern PadInputState g_controller_inputs[];
    int d;
    int a = ang;

    if (this->m_is_airborne != 0)
        return 0;
    if (this->should_begin_sliding() != 0) {
        this->begin_sliding(SLIDE_BY_FACING);
        return 0;
    }
    if (!this->is_state(st_walk)) {
        if (!this->is_state(st_on_wall))
            return 0;
    }
    if (this->is_wall_ahead(0x50, 0x32) == 0)
        return 0;

    a = (int)(a + DEG(180));
    d = angle_delta(this->m_desired_angle_y, (s16)a);
    if (d < DEG(90)) {
        if (d < DEG(30)) {
            if (this->is_state(st_on_wall)) {
                if (this->m_state_step == ON_WALL_STEP_PUSH)
                    return 0;
            }
            if (g_controller_inputs[g_active_player_slot].mag == 0)
                return 0;
            this->m_state_step = ON_WALL_STEP_PUSH;
        } else {
            if (this->is_state(st_on_wall)) {
                if (this->m_state_step != ON_WALL_STEP_PUSH)
                    return 0;
            }
            this->m_state_step = ON_WALL_STEP_SIDLE_LEFT;
            if ((s16)a == (s16)(this->m_angle.y + d)) {
                this->m_state_step = ON_WALL_STEP_SIDLE_RIGHT;
            }
        }
        m_angle.y = a;
        this->change_state(st_on_wall);
        return 1;
    }
    return 0;
}

int daPly_c::try_enter_wall_slide(int arg)
{
    int a;
    int cursor;

    if ((u16)(this->m_state_flags & PLAYER_SF_NO_WALL_SLIDE) || !this->m_is_airborne
        || (this)->is_hanging_from_ceiling() || this->m_is_mega || is_flying() || this->m_eating_player
        || this->m_is_underwater)
        return 0;

    if (angle_delta(arg, this->m_prev_angle.y) < DEG(135))
        return 0;

    if (this->is_state(st_water_jump) || m_is_taking_damage || this->m_is_no_control)
        return 0;

    if (this->m_horz_speed < FX32_CONST(3))
        return 0;

    if (this->m_speed.y > 0)
        return 0;

    a = arg + DEG(180);
    cursor = this->m_prev_angle.y;
    this->m_angle_y_speed = (s16)(cursor - (s16)(cursor - a) * 2);
    this->m_angle.y = (s16)a;
    this->m_prev_angle.y = this->m_angle.y;

    if (create_param == PLAYER_CHAR_MARIO) {
        if (this->is_wall_ahead(0x3c, 0x78))
            this->change_state(st_wall_slide);
    } else {
        if (this->is_wall_ahead(0x64, 0x96)) {
            this->m_horz_speed = -FX32_CONST(18);
            this->change_state(st_fall);
        } else {
            this->m_horz_speed = 0;
        }
    }
    return 1;
}

extern "C" {
int player_reflect_off_wall(daPly_c* cursor, int x)
{
    cursor->m_prev_angle.y = (short)((x << 1) - cursor->m_prev_angle.y + DEG(180));
    cursor->m_horz_speed = FX_MUL(cursor->m_horz_speed, FX32_CONST(0.875));
    if (cursor->m_horz_speed < FX32_CONST(4))
        cursor->m_horz_speed = FX32_CONST(4);
    return 1;
}
}

void daPly_c::start_wall_bonk(int dmg)
{
    typedef int Fx12;
    FxVec3 output;
    FxVec3 offset;
    Vector316 vec;

    Audio::play_bank0(NCS_SE_PT_WALL_HIT, m_cam_space_pos);
    m_angle.y = m_prev_angle.y;
    m_angle.z = 0;
    m_angle.x = m_angle.z;
    m_state_step = 0;
    if (m_is_airborne) {
        m_state_step += 2;
    }
    m_angle.y = (short)(dmg * 2 - m_angle.y);
    m_prev_angle.y = (short)(m_angle.y + DEG(180));
    m_horz_speed = FX32_CONST(10);
    m_state_step |= 0x20;
    m_hurt_damage = 0;
    this->change_state(st_hurt);

    offset.x = 0;
    offset.y = FX32_CONST(50);
    offset.z = FX32_CONST(40);
    vec3_rotate_y_and_translate(&output, &m_pos, (short)(dmg + DEG(180)), &offset);

    {
        int idx_value = ((unsigned short)dmg >> 4);
        vec.x = FX_SinCosTable_[idx_value * 2];
        vec.z = FX_SinCosTable_[idx_value * 2 + 1];
        vec.y = 0;
        ParticleFx::EffectSystem::New(0, PTCL_WALL_BONK, output.x, output.y, output.z, (const Vector316f*)(&vec), 0);
    }
    take_damage(0, 1);
}

int daPly_c::try_wall_bonk(int arg)
{
    if (this->m_slide_type == 1)
        return player_reflect_off_wall(this, arg);

    if (this->m_is_no_control)
        return 0;

    if (this->is_state(st_dive) || this->is_state(st_stomach_slide) || this->is_state(st_butt_slide)
        || this->is_state(st_long_jump) || this->is_being_shot_out_of_cannon() || this->is_state(st_fly)) {
        if (this->m_horz_speed <= FX32_CONST(16))
            return 0;

        if (this->is_being_shot_out_of_cannon())
            ((TerrainContactEvent*)&m_mesh_clsn)->notify_wall_hit_by_cannon_blasted_char(this);
    } else {
        return 0;
    }

    this->start_wall_bonk(arg);
    return 1;
}

int daPly_c::check_wall_hit()
{
    int ang;
    if (this->m_is_underwater || this->m_is_balloon)
        return 0;
    if (this->m_wall_normal.y)
        return 0;
    if (m_climb_clsn || m_is_taking_damage)
        return 0;
    ang = CoreLib::atan2(this->m_wall_normal.x, this->m_wall_normal.z);
    if (angle_delta(ang, this->m_prev_angle.y) < DEG(135))
        return 0;
    if (this->try_wall_bonk(ang))
        return 1;
    if (is_holding_object(this) || is_riding_shell(this))
        return 0;
    if (this->try_enter_wall_slide(ang))
        return 1;
    return this->try_enter_on_wall(ang);
}

int daPly_c::snap_to_floor_along_line(FxVec3* start, FxVec3* end)
{
    dBgCh_Lin line;
    line.set_obj_and_line(*start, *end, this);
    if (line.detect_clsn()) {
        if (line.surface.clps.get_floor_class() == FLOOR_CLASS_GRIPPY_A) {
            ::FxVec3 clsn_pos = line.get_clsn_pos();
            m_pos.x = clsn_pos.x;
            m_pos.y = clsn_pos.y;
            m_pos.z = clsn_pos.z;
            m_snap_to_floor = 1;
            return 1;
        }
    }
    return 0;
}

int daPly_c::snap_to_ground()
{
    FxVec3 half_step;
    FxVec3 pos;
    u8 snap_to_floor;
    s32 pos_y;
    s32 d;
    s32 ground_y;
    s32 xx;
    s32 zz;
    int idx_value;

    snap_to_floor = m_snap_to_floor;

    if (m_ground_y == (s32)PLY_NO_FLOOR_Y) {
        if (snap_to_floor == 0)
            return 0;

        VEC_Subtract(&m_pos, &m_pre_clsn_pos, &half_step);
        half_step.x >>= 1;
        half_step.y >>= 1;
        half_step.z >>= 1;
        VEC_Add(&m_pre_clsn_pos, &half_step, &m_pos);
        probe_surfaces();

        if (m_ground_y == (s32)PLY_NO_FLOOR_Y)
            return 0;
    }

    if (m_water_surface_y != (s32)PLY_NO_FLOOR_Y)
        return 0;

    if (this->is_state(st_walk) || this->is_state(st_turn_around) || this->is_state(st_shell)
        || (this->is_state(st_hold_light)
            && (this->is_anim(PLAYER_ANIM_CARRY_WAIT) | this->is_anim(PLAYER_ANIM_N_CARRY_WAIT)) == 0)
        || this->is_state(st_crouch) || this->is_state(st_crawl) || this->is_state(st_burn_fire)) {
        if (m_floor_class == FLOOR_CLASS_GRIPPY_A && m_floor_normal.y < 0xfff) {
            ground_y = m_ground_y;
            pos_y = this->m_pos.y;
            d = pos_y - ground_y;
            if (d < 0)
                d = -d;
            if (d < FX32_CONST(200)) {
                this->m_pos.y = ground_y;
                m_snap_to_floor = 1;
                return 1;
            }

            if (snap_to_floor == 0) {
                idx_value = (u16)(s16)(this->m_prev_angle.y + DEG(180)) >> 4;
                zz = FX_SinCosTable_[idx_value * 2 + 1] * 0x50 + this->m_pos.z;
                xx = FX_SinCosTable_[idx_value * 2] * 0x50 + this->m_pos.x;
                pos.x = xx;
                pos.y = pos_y;
                pos.z = zz;
                if (snap_to_floor_along_line(&m_pos, &pos))
                    return 1;
            }
        }

        if (snap_to_floor == 1) {
            d = this->m_pos.y - m_ground_y;
            if (d < 0)
                d = -d;
            if (d < FX32_CONST(200))
                this->m_pos.y = m_ground_y;
        }
    }

    m_snap_to_floor = 0;
    return 0;
}

void daPly_c::update_mesh_collision(int force_grounded)
{
    int ret;
    FxVec3 v;
    FxVec3 wn;
    dBgPi* fr;

    d_bg_ch_actr_latch_ground_normal(&m_mesh_clsn);
    m_mesh_clsn.stop_detecting_water();

    if (is_riding_shell(this) || m_detect_water || m_is_balloon)
        m_mesh_clsn.start_detecting_water();

    m_mesh_clsn.stop_ignoring_vanish_surfaces();

    if (m_is_vanish)
        m_mesh_clsn.start_ignoring_vanish_surfaces();

    m_mesh_clsn.stop_skipping_edge_filter();

    if (m_is_mega)
        m_mesh_clsn.start_skipping_edge_filter();

    m_mesh_clsn.stop_ignoring_type14_walls();

    if (is_state(st_crawl))
        m_mesh_clsn.start_ignoring_type14_walls();

    m_mesh_clsn.stop_snapping_to_surface();

    if (is_riding_shell(this))
        m_mesh_clsn.start_snapping_to_surface();

    m_mesh_clsn.clear_lim_mov_flag();

    if (is_state(st_burn_lava) && m_speed.y > 0)
        m_mesh_clsn.set_lim_mov_flag();

    m_mesh_clsn.stop_ignoring_platform_motion();

    if (is_state(st_squish))
        m_mesh_clsn.start_ignoring_platform_motion();

    d_bg_ch_actr_update_extra_continous_veneer(&m_mesh_clsn);

    if (m_is_mega)
        ((TerrainContactEvent*)&m_mesh_clsn)->notify_hit_by_mega_char(this);

    if (m_speed.y > FX32_CONST(30))
        m_mesh_clsn.clear_ground_flag();

    if (m_mesh_clsn.is_on_ground())
        m_clsn_flags |= PLAYER_CLSN_GROUND;

    if (m_mesh_clsn.is_on_wall())
        m_clsn_flags |= PLAYER_CLSN_WALL;

    if (d_bg_ch_actr_is_on_ceiling(&m_mesh_clsn))
        m_clsn_flags |= PLAYER_CLSN_CEILING;

    if (m_is_underwater == 0)
        m_mesh_clsn.snap_to_ground_on_landing();

    if (m_clsn_flags & PLAYER_CLSN_GROUND) {
        fr = m_mesh_clsn.get_floor_result();
        {
            dBgPi floor(*fr);
            set_floor_surface_info(floor);
        }

        m_ground_y = m_pos.y;
        ret = fr->surface.clps.get_floor_class();

        if (m_is_underwater == 0 && ret != 1) {
            fr->surface.copy_normal_to(v);
            if (v.y != 0) {
                int t = FX_Div(FX_MUL(v.x, m_speed.x) + FX_MUL(v.z, m_speed.z), v.y);
                t = -(t + DEG(180));
                if (t < 0)
                    m_speed.y = t;
            }
        }
        m_is_airborne = 0;
        m_is_in_air_state = 0;
    } else {
        if (m_mesh_clsn.test_left_ground_flag())
            m_peak_y = m_pos.y;
        m_is_airborne = 1;
        m_land_sound_played = 0;
        if (d_bg_ch_actr_is_on_ceiling(&m_mesh_clsn) && m_speed.y > 0)
            m_speed.y = -FX32_ONE;
        check_ceiling_hit();
    }

    if (force_grounded != 0) {
        m_clsn_flags |= PLAYER_CLSN_GROUND;
        m_is_airborne = 0;
        m_is_in_air_state = 0;
    }

    if ((m_clsn_flags & PLAYER_CLSN_WALL) == 0)
        return;

    m_mesh_clsn.get_wall_result()->surface.copy_normal_to(wn);
    m_wall_normal.x = wn.x;
    m_wall_normal.y = wn.y;
    m_wall_normal.z = wn.z;

    if (m_is_underwater == 0) {
        m_pos.x -= m_wall_normal.x * 2;
        m_pos.z -= m_wall_normal.z * 2;
    }

    if (try_grab_ledge() != 0)
        return;
    if (check_wall_hit() != 0)
        return;
}

void daPly_c::arm_quicksand_run_timer()
{
    if (create_param != PLAYER_CHAR_LUIGI)
        return;
    if (this->m_is_mega != 0)
        return;
    unsigned char flags = m_quicksand_run_flags;
    if ((flags & QUICKSAND_RUN_ON_SAND) && !(flags & QUICKSAND_RUN_LATCHED)) {
        if (this->m_horz_speed >= scale_by_char_factor(FX32_CONST(40))) {
            if (this->is_state(st_walk)) {
                m_quicksand_run_timer = QUICKSAND_RUN_TIMER_FRAMES;
            } else if (this->is_state(st_fall) && this->m_speed.y < 0
                       && (this->m_peak_y - this->m_pos.y) < FX32_CONST(100)) {
                m_quicksand_run_timer = QUICKSAND_RUN_TIMER_FRAMES;
            }
        }
        m_quicksand_run_flags = QUICKSAND_RUN_LATCHED;
    } else if (flags & QUICKSAND_RUN_LATCHED) {
        if (m_mesh_clsn.is_on_ground()) {
            int r = m_mesh_clsn.get_floor_result()->surface.clps.get_surface_type();
            if (r >= SURFACE_TYPE_QUICKSAND_SHALLOW && r <= SURFACE_TYPE_QUICKSAND_SINK)
                return;
            m_quicksand_run_flags = 0;
            m_quicksand_run_timer = 0;
        } else {
            m_quicksand_run_flags = 0;
            m_quicksand_run_timer = 0;
        }
    }
}

void daPly_c::arm_water_run_timer()
{
    FxVec3 v;

    if (create_param != PLAYER_CHAR_LUIGI)
        return;
    if (m_is_mega != 0)
        return;

    if (m_water_run_latch == 0) {
        int limit;

        if (!m_mesh_clsn.is_on_ground())
            return;
        if (!clps_is_water((int*)&m_mesh_clsn.get_floor_result()->surface.clps))
            return;

        limit = scale_by_char_factor(FX32_CONST(32));
        if (m_horz_speed >= limit)
            m_water_run_timer = WATER_RUN_TIMER_FAST_FRAMES;
        else
            m_water_run_timer = WATER_RUN_TIMER_SLOW_FRAMES;
        m_water_run_latch = 1;
        return;
    }

    if (m_water_run_timer != 0) {
        if (!m_mesh_clsn.is_on_ground())
            goto clear_timer;
        if (!clps_is_water((int*)&m_mesh_clsn.get_floor_result()->surface.clps))
            goto clear_timer;

        m_is_in_shallow_water = 1;

        if (m_water_run_timer == 0 || m_horz_speed < FX32_CONST(1.0)) {
            m_water_run_timer = 0;
            m_pos.y += m_model_offset_y;
            if (m_pos.y < m_ground_y)
                m_pos.y = m_ground_y;
            return;
        }

        int limit2 = scale_by_char_factor(FX32_CONST(40));

        if (m_horz_speed < limit2) {
            if (m_water_run_timer >= WATER_RUN_TIMER_SLOW_FRAMES)
                m_water_run_timer = WATER_RUN_TIMER_SLOW_FRAMES;
        }

        m_floor_normal.z = 0;
        {
            int t = m_floor_normal.z;
            m_floor_normal.x = t;
            m_floor_normal.y = FX32_ONE;
        }

        {
            int yy = m_pos.y;
            int zz = m_pos.z;
            int xx = m_pos.x;
            int yy2 = yy + FX32_CONST(100);
            v.x = xx;
            v.y = yy2;
            v.z = zz;
        }

        {
            dBgCh_Gnd rg;
            rg.set_obj_and_pos(v, this);

            if (rg.detect_clsn() != 0) {
                m_ground_y = rg.clsn_y;
                if (m_pos.y + m_model_offset_y < rg.clsn_y)
                    m_water_run_timer = 0;
            }
        }
        return;

    clear_timer:
        m_water_run_timer = 0;
        return;
    }

    m_detect_water = 0;
    if (!m_mesh_clsn.is_on_ground())
        return;
    if (clps_is_water((int*)&m_mesh_clsn.get_floor_result()->surface.clps) != 0)
        return;
    if (m_is_in_shallow_water != 0)
        return;

    if (is_state(st_walk)) {
        m_water_run_latch = 0;
        m_detect_water = 1;
    }
    return;
}

void daPly_c::update_ground_collision()
{
    probe_surfaces();
    m_clsn_flags = 0;
    if (m_skip_ground_update != 0)
        return;
    m_slide_type = 0;
    if (m_floor_class == FLOOR_CLASS_VERY_SLIPPERY_B)
        m_slide_type = 1;
    if (snap_to_ground() == 0) {
        d_bg_ch_actr_set_max_normal_y(&m_mesh_clsn, FX32_CONST(1));
        update_mesh_collision(0);
    } else {
        d_bg_ch_actr_set_max_normal_y(&m_mesh_clsn, 0);
        update_mesh_collision(1);
    }
    update_ground_sub_sound();
    check_ground_events();
    check_fell_out_of_world();
    try_enter_squish_state();
    ((TerrainContactEvent*)&m_mesh_clsn)->check_hazard_surfaces(this);
    arm_water_run_timer();
    arm_quicksand_run_timer();
}

void daPly_c::check_warp_request()
{
    unsigned char w = is_player_warping(m_player_no);
    if (w == 0)
        return;
    if (!this->is_state(daPly_c::s_state_wait)) {
        clear_player_warp(m_player_no);
        return;
    }
    m_teleport_id = w;
    unsigned short* cursor = &this->m_state_flags;
    *cursor |= PLAYER_SF_TELEPORT_REQUEST;
}

extern "C" {
extern daPly_c::MachineState st_teleport;
}

int daPly_c::can_warp()
{
    if (this->is_state(s_state_wait) || this->is_state(st_teleport))
        return 1;
    return 0;
}

int daPly_c::is_in_air()
{
    if (m_is_airborne)
        return m_is_in_air_state != 0;
    return 0;
}

void daPly_c::play_landing_sound_once()
{
    if (this->m_land_sound_played)
        return;
    this->m_land_sound_played = 1;
    if (this->m_is_metal) {
        Audio::play_bank0(NCS_SE_PT_METAL_LAND, m_cam_space_pos);
        return;
    }
    if (this->m_is_mega) {
        Audio::play_bank0(NCS_SE_PT_BIG_LAND, m_cam_space_pos);
        return;
    }
    Audio::play_bank0(this->m_ground_sound_type + NCS_SE_PT_LAND_NOCODE, m_cam_space_pos);
}

#define CURVE_BEGIN_1 1
#define CURVE_BEGIN_2 2
#define CURVE_MIDDLE 3
#define CURVE_END_1 4
#define CURVE_END_2 5

int daPly_c::anim_spline_poll(int* output)
{
    fx32 weights[spl_ine_num_control_points];
    int index;
    int ret;
    EndingFlightPoint* row;

    ret = 0;
    output[0] = 0;
    output[1] = 0;
    output[2] = 0;
    spline_get_weights(weights);

    row = &g_jumbo_star_keyframes[m_spline_keyframe];
    for (index = 0; index < spl_ine_num_control_points; index++) {
        output[0] += weights[index] * row[index].x;
        output[1] += weights[index] * row[index].y;
        output[2] += weights[index] * row[index].z;
    }

    m_spline_keyframe_fraction += (row[0].speed << 12) / spl_ine_speed_divisor;
    if (m_spline_keyframe_fraction >= FX32_CONST(1)) {
        m_spline_keyframe++;
        m_spline_keyframe_fraction -= FX32_CONST(1);
        switch (m_spline_state) {
            case CURVE_END_2:
                ret = 1;
                break;
            case CURVE_MIDDLE:
                if (g_jumbo_star_keyframes[m_spline_keyframe + 2].speed == 0) {
                    m_spline_state = CURVE_END_1;
                }
                break;
            default:
                m_spline_state++;
                break;
        }
    }
    return ret;
}

void daPly_c::anim_spline_init()
{
    m_spline_keyframe = 0;
    m_spline_keyframe_fraction = 0;
    m_spline_state = CURVE_BEGIN_1;
}

extern "C" {
static inline int FX(int a, int b)
{
    return FX_MUL((a), (b));
}
}

void daPly_c::spline_get_weights(fx32* output)
{
    int t = m_spline_keyframe_fraction;
    int u = FX32_CONST(1) - t;
    int u2 = FX(u, u);
    int u3 = FX(u2, u);
    int t2 = FX(t, t);
    int t3 = FX(t2, t);

    switch (m_spline_state) {
        case 0:
            break;
        case CURVE_BEGIN_1: {
            int a = FX(t, 0x3000);
            int b = FX(t3, 0x1c00);
            int c = FX(t2, 0x4800);
            output[0] = u3;
            output[1] = a + (b - c);
            output[2] = FX(t2, 0x1800) - FX(t3, 0xeaa);
            output[3] = FX(t3, 0x2aa);
            break;
        }
        case CURVE_BEGIN_2: {
            output[0] = FX(u3, 0x400);
            output[1] = FX(t, 0x400) + (FX(t3, 0x955) - FX(t2, 0x1400)) + 0x955;
            output[2] = FX(t, 0x800) + (FX(t2, 0x800) - FX(t3, 0x800)) + 0x2aa;
            output[3] = FX(t3, 0x2aa);
            break;
        }
        case CURVE_MIDDLE: {
            output[0] = FX(u3, 0x2aa);
            output[1] = FX(t3, 0x800) - t2 + 0xaaa;
            output[2] = FX(t, 0x800) + (FX(t2, 0x800) - FX(t3, 0x800)) + 0x2aa;
            output[3] = FX(t3, 0x2aa);
            break;
        }
        case CURVE_END_1: {
            output[0] = FX(u3, 0x2aa);
            output[1] = FX(u, 0x800) + (FX(u2, 0x800) - FX(u3, 0x800)) + 0x2aa;
            output[2] = FX(u, 0x400) + (FX(u3, 0x955) - FX(u2, 0x1400)) + 0x955;
            output[3] = FX(t3, 0x400);
            break;
        }
        case CURVE_END_2: {
            output[0] = FX(u3, 0x2aa);
            output[1] = FX(u2, 0x1800) - FX(u3, 0xeaa);
            output[2] = FX(u, 0x3000) + (FX(u3, 0x1c00) - FX(u2, 0x4800));
            output[3] = t3;
            break;
        }
    }
}

void daPly_c::spawn_jumbo_star_fly_particles(const FxVec3* offset)
{
    unsigned int id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    Mat4x3* bone = &m_models.m_body_models[id]->data.transforms[PLY_BONE_SPINE];
    unsigned int id2 = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    FxVec3 v;
    FxVec3 s;
    MTX_MultVec43(&bone->t, &m_models.m_body_models[id2]->mat4x3, &v);
    vec3_mul_scalar(&s, &v, FX32_CONST(8));
    v = s;
    vec3_rotate_y_and_translate(&v, &v, this->m_angle.y, offset);
    m_particle1 = ParticleFx::EffectSystem::New(m_particle1, PTCL_JUMBO_STAR_FLY_A, v.x, v.y, v.z, 0, 0);
    m_particle2 = ParticleFx::EffectSystem::New(m_particle2, PTCL_JUMBO_STAR_FLY_B, v.x, v.y, v.z, 0, 0);
}

void daPly_c::jumbo_star_cutscene_flying()
{
    FxVec3 start_offset, spline_pos, delta, particle_offset;
    int hlen;
    int ang;
    unsigned char* cursor;

    start_offset.x = 0;
    start_offset.y = 0;
    start_offset.z = FX32_CONST(96);
    particle_offset.x = 0;
    particle_offset.y = 0;
    particle_offset.z = FX32_CONST(96);
    spawn_jumbo_star_fly_particles(&particle_offset);
    spline_pos.x = 0;
    spline_pos.y = 0;
    spline_pos.z = 0;
    switch (m_state_work) {
        case JUMBO_STAR_FLY_WORK_START:
            this->set_anim(PLAYER_ANIM_ED_FLY, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            m_root_motion_mode = ROOT_MOTION_OFF;
            anim_spline_init();
            m_model_offset_y = -FX32_CONST(32);
            cursor = &this->m_state_work;
            *cursor = *cursor + 1;
        case JUMBO_STAR_FLY_WORK_FOLLOW:
            if (anim_spline_poll((int*)&spline_pos) != 0) {
                cursor = &this->m_state_work;
                *cursor = *cursor + 1;
                return;
            }
            delta.x = spline_pos.x - this->m_pos.x;
            delta.y = spline_pos.y - this->m_pos.y;
            delta.z = spline_pos.z - this->m_pos.z;
            hlen = vec3_horz_len(&delta);
            ang = CoreLib::atan2(delta.x, delta.z);
            this->m_pos.x = spline_pos.x;
            this->m_pos.y = spline_pos.y;
            this->m_pos.z = spline_pos.z;
            if ((delta.x | delta.z) == 0) {
                this->m_angle.x = 0;
                this->m_angle.y = 0x7fff;
                return;
            }
            this->m_angle.x = -CoreLib::atan2(delta.y, hlen);
            approach_linear2(this->m_angle.z, DEG(45), 0x10);
            this->m_angle.y = ang;
            break;
        case JUMBO_STAR_FLY_WORK_DONE:
            break;
    }
}

#undef LA

int daPly_c::jumbo_star_cutscene_taking_off()
{
    unsigned int frame;
    int id;

    if (m_state_work == 0) {
        m_attach_offset_y = 0;
        id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        if (m_models.m_body_models[id]->will_hit_frame(0x5a)) {
            ParticleFx::running_sliding_dust_at(this->m_pos.x, this->m_pos.y, this->m_pos.z);
            Audio::play_char_voice(m_character, NCS_SE_VO_JUMP_S0, m_cam_space_pos);
            m_state_work += 1;
        }
    } else {
        FxVec3 start_offset, particle_offset;
        start_offset.x = 0;
        start_offset.y = 0;
        start_offset.z = 0;
        particle_offset.x = 0;
        particle_offset.y = 0;
        particle_offset.z = 0;
        spawn_jumbo_star_fly_particles(&particle_offset);
        dExtFrameCtrl_c& anim
                = *m_models.m_body_models[get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)];
        frame = (unsigned int)(anim.curr_frame << 4) >> 0x10;
        if (frame == JUMBO_STAR_DUST_FRAME_A || frame == JUMBO_STAR_DUST_FRAME_B) {
            ParticleFx::running_sliding_dust_at(this->m_pos.x, this->m_pos.y, this->m_pos.z);
        }
        switch (frame) {
            case JUMBO_STAR_VOICE_FRAME_A:
                Audio::play_char_voice(m_character, NCS_SE_VO_JUMP_M0, m_cam_space_pos);
                break;
            case JUMBO_STAR_VOICE_FRAME_B:
                Audio::play_char_voice(m_character, NCS_SE_VO_JUMP_B0, m_cam_space_pos);
                break;
        }
        m_attach_offset_y -= FX32_CONST(33);
        if (this->finished_anim()) {
            advance_cutscene_step();
            return 1;
        }
    }

    this->m_pos.x = 0;
    this->m_pos.z = m_attach_offset_y;
    advance_anims();
    return 0;
}

void daPly_c::jumbo_star_cutscene_falling()
{
    if (m_state_work == 0) {
        m_has_wings = 1;
        m_powerup_timer = WING_CAP_DURATION;
        this->m_prev_angle.y = -DEG(180);
        this->m_angle.y = this->m_prev_angle.y;
        this->m_pos.z = 0;
        this->m_pos.x = this->m_pos.z;
        this->m_horz_speed = 0;
        this->m_vert_accel = -FX32_CONST(2);
        if (m_is_airborne == 0) {
            this->set_anim(PLAYER_ANIM_LAEND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            this->m_state_work += 1;
        }
    } else {
        if (this->finished_anim()) {
            CutsceneScript::start_ending_cutscene();
            advance_cutscene_step();
            this->set_anim(PLAYER_ANIM_ED_FLY_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            m_root_motion_mode = ROOT_MOTION_WITH_Y_LATCH;
            m_skip_ground_update = 1;
            m_is_body_clsn_enabled = 0;
            this->m_speed.y = 0;
            this->m_vert_accel = 0;
            this->m_pos.y = FX32_CONST(350);
        }
    }
    advance_anims();
}

void daPly_c::advance_cutscene_step()
{
    m_state_step = 0;
    m_state_work = m_state_step;
    (this->m_state_phase)++;
}

int daPly_c::st_ending_fly_main()
{
    switch (m_state_phase) {
        case PHASE_JUMBO_STAR_CUTSCENE_FALLING:
            jumbo_star_cutscene_falling();
            break;
        case 1:
            if (jumbo_star_cutscene_taking_off() == 0)
                break;
        case PHASE_JUMBO_STAR_CUTSCENE_FLYING:
            jumbo_star_cutscene_flying();
            break;
    }
    return 1;
}

int daPly_c::st_ending_fly_init()
{
    disable_interaction();
    m_is_control_disabled = 1;
    m_state_phase = PHASE_JUMBO_STAR_CUTSCENE_FALLING;
    m_state_work = m_state_phase;
    this->set_anim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    return 1;
}

void daPly_c::start_ending_fly()
{
    this->change_state(st_ending_fly);
}

int daPly_c::st_opening_wake_up_main()
{
    switch (m_state_step) {
        case OPENING_STEP_SIT_DOWN:
            if (this->finished_anim()) {
                this->set_anim(PLAYER_ANIM_Y_OP_SIT_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                m_state_step += 1;
            }
            break;
        case OPENING_STEP_SITTING:
            break;
        case OPENING_STEP_STAND_UP:
            if (this->finished_anim()) {
                this->set_anim(PLAYER_ANIM_Y_OP_STAND_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                m_state_step += 1;
            }
            break;
        case OPENING_STEP_STANDING:
            break;
    }
    advance_anims();
    return 1;
}

void daPly_c::start_walk()
{
    this->change_state(st_walk);
}

int daPly_c::start_opening_wait()
{
    this->set_anim(PLAYER_ANIM_OP_WAIT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = OPENING_STEP_STAND_UP;
    return OPENING_STEP_STAND_UP;
}

int daPly_c::st_opening_wake_up_init()
{
    m_sleep_stage = 0;
    this->set_anim(PLAYER_ANIM_OP_GO, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = OPENING_STEP_SIT_DOWN;
    return 1;
}

extern "C" {
void player_wake_up_for_opening(daPly_c* player)
{
    player->m_state_phase = 1;
    (player)->play_yoshi_wake_up_effect();
}
}

void daPly_c::start_opening_wake_up()
{
    this->change_state(st_opening_wake_up);
}

int daPly_c::st_respawn_main()
{
    switch (m_state_step) {
        case RESPAWN_STEP_FALL: {
            u16 t = m_state_timer;
            if (t != 0) {
                if (t == 1) {
                    m_vert_accel = -FX32_CONST(4);
                    if (m_player_no == g_local_player_id) {
                        open_circle_wipe();
                        m_state_wait_timer = OPENING_WIPE_WAIT_FRAMES;
                    }
                }
            } else {
                if (m_is_airborne == 0) {
                    this->set_anim(PLAYER_ANIM_LAEND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                    m_state_step += 1;
                }
            }
            break;
        }
        case RESPAWN_STEP_LAND:
            if (this->finished_anim() != 0) {
                this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                m_state_step += 1;
            }
            break;
        case RESPAWN_STEP_STAND:
            if (m_state_wait_timer == 0) {
                if (m_player_no == g_local_player_id) {
                    release_transition_fader_if_idle();
                }
                this->change_state(daPly_c::s_state_wait);
            }
            break;
    }
    advance_anims();
    return 1;
}

int daPly_c::st_respawn_init()
{
    extern dCamera_c* g_camera;
    disable_interaction();
    m_pos = m_spawn_pos;
    m_pos.y += FX32_CONST(1000);
    d_bg_ch_actr_set_actor_pos(&m_mesh_clsn, &m_pos);
    m_prev_pos.x = m_pos.x;
    m_prev_pos.y = m_pos.y;
    m_prev_pos.z = m_pos.z;
    m_prev_angle.y = m_spawn_angle_y;
    m_angle.y = m_prev_angle.y;
    m_is_body_clsn_enabled = 1;
    m_skip_ground_update = 0;
    if (m_player_no == g_local_player_id) {
        g_camera->reset_camera();
    }
    this->set_anim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = RESPAWN_STEP_FALL;
    m_peak_y = m_pos.y;
    m_horz_speed = 0;
    m_speed.y = m_horz_speed;
    m_vert_accel = 0;
    m_state_timer = RESPAWN_TIMER_FRAMES;
    return 1;
}

int daPly_c::update_event()
{
    extern dCamera_c* g_camera;
    extern int g_next_actor_update_mask;
    dCamera_c* cursor;

    if (mEventId == PLAYER_EVENT_NONE) {
        return 0;
    }

    cursor = g_camera;

    switch (m_event_step) {
        case PLAYER_EVENT_STEP_AIM_CAMERA:
            if (mEventId == PLAYER_EVENT_FIRST_CAP) {
                m_event_step++;
            } else {
                if (mEventId < PLAYER_EVENT_FIRST_LEVEL_EVENT) {
                    cursor->set_look_target_state(m_player_no, 0);
                } else {
                    cursor->hold_for_script();
                }
                m_event_step++;
                if (mEventId >= PLAYER_EVENT_FIRST_LEVEL_EVENT) {
                    break;
                }
                return 0;
            }
        case PLAYER_EVENT_STEP_FREEZE:
            m_flags |= ACTOR_UPDATE_MASK_TALK;
            g_next_actor_update_mask |= ACTOR_UPDATE_MASK_TALK;
            m_event_wait = PLAYER_EVENT_FREEZE_FRAMES;
            m_event_step++;
            break;
        case PLAYER_EVENT_STEP_OPEN_MESSAGE:
            if (m_event_wait != 0) {
                m_event_wait--;
                break;
            }
            DialogMessage::open_message(s_event_messages[mEventId - 1]);
            if (mEventId == PLAYER_EVENT_FIRST_CAP) {
                m_attached_actor = spawn_sound_obj(FIRST_CAP_SOUND_OBJ_TYPE);
            }
            m_event_step++;
            break;
        case PLAYER_EVENT_STEP_WAIT_MESSAGE:
            if (g_msg_box_open != 0) {
                break;
            }
            m_event_step++;
            m_flags &= ~ACTOR_UPDATE_MASK_TALK;
            g_next_actor_update_mask &= ~ACTOR_UPDATE_MASK_TALK;
            if (mEventId >= PLAYER_EVENT_FIRST_LEVEL_EVENT) {
                cursor->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
            }
            cursor->set_default_state(m_player_no);
            if (mEventId == PLAYER_EVENT_FIRST_CAP) {
                daSoundObj_c* obj = (daSoundObj_c*)m_attached_actor;
                if (obj->m_sound_id == FIRST_CAP_SOUND_ID) {
                    obj->m_counter_limit = 0;
                }
            }
            break;
        case PLAYER_EVENT_STEP_WAIT_CAMERA:
            if (cursor->m_flags & CAMERA_FLAG_TALK_RESTORE) {
                break;
            }
            mEventId = PLAYER_EVENT_NONE;
            m_event_step = PLAYER_EVENT_STEP_AIM_CAMERA;
            m_flags &= ~ACTOR_UPDATE_MASK_TALK;
            g_next_actor_update_mask &= ~ACTOR_UPDATE_MASK_TALK;
            break;
    }

    update_player_matrices();
    return 1;
}

void daPly_c::start_event(unsigned int idx_value)
{
    if (IsVsMode())
        return;
    switch (idx_value) {
        case PLAYER_EVENT_WING_CAP:
            if (g_save_block.file.event_flags & FILE_EVENT_WING_CAP_EVENT_DONE)
                return;
            g_save_block.file.event_flags |= FILE_EVENT_WING_CAP_EVENT_DONE;
            break;
        case PLAYER_EVENT_BALLOON:
            if (g_save_block.file.event_flags & FILE_EVENT_BALLOON_EVENT_DONE)
                return;
            g_save_block.file.event_flags |= FILE_EVENT_BALLOON_EVENT_DONE;
            break;
        case PLAYER_EVENT_VANISH:
            if (g_save_block.file.event_flags & FILE_EVENT_VANISH_EVENT_DONE)
                return;
            g_save_block.file.event_flags |= FILE_EVENT_VANISH_EVENT_DONE;
            break;
        case PLAYER_EVENT_METAL:
            if (g_save_block.file.event_flags & FILE_EVENT_METAL_EVENT_DONE)
                return;
            g_save_block.file.event_flags |= FILE_EVENT_METAL_EVENT_DONE;
            break;
        case PLAYER_EVENT_FIRE:
            if (g_save_block.file.event_flags & FILE_EVENT_FIRE_EVENT_DONE)
                return;
            g_save_block.file.event_flags |= FILE_EVENT_FIRE_EVENT_DONE;
            break;
        case PLAYER_EVENT_FIRST_CAP:
            if (g_save_block.file.event_flags & FILE_EVENT_FIRST_CAP_EVENT_DONE)
                return;
            g_save_block.file.event_flags |= FILE_EVENT_FIRST_CAP_EVENT_DONE;
            break;
        case PLAYER_EVENT_NONE:
            break;
    }
    mEventId = (unsigned char)idx_value;
    m_event_step = PLAYER_EVENT_STEP_AIM_CAMERA;
}

int daPly_c::try_start_level_entry_event()
{
    extern void play_bank3_sound_at_position(unsigned int id, const FxVec3* v);
    FxVec3 pos;
    int state;
    int r4val;

    r4val = -1;
    if (!IsVsMode()
        && ((g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) == 0 || is_castle_fall_cutscene_running()
        ))
        return 0;

    if (SaveImage::count_stars_collected_in_level(sublevel_to_level(g_current_sublevel)) != 0) {
        return 0;
    }

    state = g_current_sublevel;

    switch (state) {
        case SUBLEVEL_CASTLE_1F:
            if ((g_save_block.file.event_flags & FILE_EVENT_CASTLE_1F_INTRO_DONE) == 0) {
                g_save_block.file.event_flags |= FILE_EVENT_CASTLE_1F_INTRO_DONE;
                static FxVec3 s_level_intro_off(0, FX32_CONST(150), FX32_CONST(100));
                vec3_rotate_y_and_translate(&pos, &m_pos, this->m_angle.y, &s_level_intro_off);
                this->show_message(
                        *this, LEVEL_ENTRY_EVENT_MESSAGE, &pos, TALK_AFTER_FADE_MUSIC, TALK_CAMERA_HOLD_SCRIPT
                );
                daDoor_c::start_kuppa_msg_bgm(KUPPA_MSG_BGM_FRAMES);
                daDoor_c::update_kuppa_msg_bgm();
                play_bank3_sound_at_position(NCS_SE_SCT_KPP_MESSAGE_MUTE, &m_cam_space_pos);
                m_play_music_after_talk = 1;
                return 1;
            }
            break;
        case SUBLEVEL_BOMBHEI_MAP:
            r4val = PLAYER_EVENT_BOMBHEI_MAP;
            break;
        case SUBLEVEL_BATTAN_KING_MAP:
            r4val = PLAYER_EVENT_BATTAN_KING_MAP;
            break;
        case SUBLEVEL_SNOW_MT:
            if (g_current_entrance_id == 0) {
                r4val = PLAYER_EVENT_SNOW_MT;
            }
            break;
        case SUBLEVEL_FIRE_LAND:
            if (g_current_entrance_id == 0) {
                r4val = PLAYER_EVENT_FIRE_LAND;
            }
            break;
        case SUBLEVEL_KOOPA1_MAP:
            if (g_current_entrance_id == 0) {
                r4val = PLAYER_EVENT_KOOPA1_MAP;
                sound_play_bank2_2_d(NCS_SE_SYS_KUPPA_LAUGH);
            }
            break;
        case SUBLEVEL_HABATAKE:
            if (g_save_block.file.file_flags & FILE_FLAG_QUESTION_SWITCH_PRESSED) {
                return 0;
            }
            r4val = PLAYER_EVENT_HABATAKE;
            break;
    }

    if (r4val == -1) {
        return 0;
    }

    this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    start_event(r4val & 0xff);
    return 0;
}

int daPly_c::st_talk_cleanup()
{
    extern u32 g_next_actor_update_mask;
    extern dCamera_c* g_camera;
    dActor_c* cursor = (dActor_c*)m_talk_actor;
    if (cursor) {
        cursor->m_flags &= ~ACTOR_UPDATE_MASK_TALK;
        m_talk_actor = 0;
    }
    m_flags &= ~ACTOR_UPDATE_MASK_TALK;
    g_next_actor_update_mask &= ~ACTOR_UPDATE_MASK_TALK;
    g_camera->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
    if (m_play_music_after_talk) {
        Audio::load_and_set_music_layer1(NCS_BGM_SHIRO);
        m_play_music_after_talk = 0;
    }
    return 1;
}

int daPly_c::turn_toward_state_target()
{
    FxVec3 vec;
    int r, a;
    fx32 y;
    vec.x = this->m_pos.x;
    y = this->m_pos.y;
    vec.y = y;
    vec.z = this->m_pos.z;
    vec.y = y + FX32_CONST(100);
    m_head_rot[0] = 0;
    m_head_rot[1] = 0;
    r = approach_linear2(m_angle_y_speed, (short)(-vec3_vert_angle(&m_state_target, &vec)), DEG(2.8125));
    m_head_rot[0] = m_angle_y_speed;
    a = approach_angle(
            &this->m_angle.y,
            (short)(vec3_horz_angle(&m_state_target, &vec) + DEG(180)),
            4,
            DEG(22.5),
            DEG(2.8125)
    );
    m_head_rot_mode = HEAD_ROT_SET_SWIZZLED;
    if (r != 0 && a == 0)
        return 1;
    return 0;
}

int daPly_c::st_talk_main()
{
    extern int g_next_actor_update_mask;
    extern dCamera_c* g_camera;
    if (m_restore_music_volume != 0) {
        if (Audio::change_music_volume(SOUND_VOLUME_MAX, 0x7222) != 0)
            m_restore_music_volume = 0;
    }

    if (m_no_ctrl_kind == 0) {
        dActor_c* cursor = (dActor_c*)m_talk_actor;
        if (cursor != 0)
            cursor->m_flags |= ACTOR_UPDATE_MASK_TALK;
        m_flags |= ACTOR_UPDATE_MASK_TALK;
        g_next_actor_update_mask |= ACTOR_UPDATE_MASK_TALK;
        m_no_ctrl_kind = 1;
    }

    switch (m_state_step) {
        case PLAYER_TALK_STEP_TURN:
            if (m_state_work != 0)
                turn_toward_state_target();
            break;
        case PLAYER_TALK_STEP_OPEN_MESSAGE:
            if (!this->is_anim(PLAYER_ANIM_CRAWL_START)) {
                if (!turn_toward_state_target())
                    break;
            }
            m_state_step = PLAYER_TALK_STEP_READ;
            if (m_state_work == 0)
                DialogMessage::open_object_message(m_attach_offset_y);
            else
                DialogMessage::open_message((short)m_attach_offset_y);
            {
                dCamera_c* cam = g_camera;
                switch ((m_state_arg >> TALK_ARG_CAMERA_SHIFT) & TALK_ARG_FIELD_MASK) {
                    case TALK_CAMERA_LOOK_TARGET:
                        cam->set_look_target_state(m_player_no, &m_state_target);
                        break;
                    case TALK_CAMERA_TALK:
                        cam->set_talk_state(m_player_no);
                        break;
                }
            }
            break;
        case PLAYER_TALK_STEP_READ:
            if (g_msg_box_open != 0)
                break;
            switch (m_state_arg & TALK_ARG_FIELD_MASK) {
                case TALK_AFTER_END:
                    m_state_step = PLAYER_TALK_STEP_END;
                    break;
                case TALK_AFTER_HELD_BY_ACTOR:
                    m_state_step = PLAYER_TALK_STEP_HELD_BY_ACTOR;
                    break;
                case TALK_AFTER_FADE_MUSIC:
                    m_state_step = PLAYER_TALK_STEP_FADE_MUSIC;
                    break;
            }
            break;
        case PLAYER_TALK_STEP_FADE_MUSIC:
            if (daDoor_c::fade_out_kuppa_msg_bgm() != 0)
                m_state_step = PLAYER_TALK_STEP_END;
            break;
        case PLAYER_TALK_STEP_END:
        case PLAYER_TALK_STEP_END_DELAYED:
            if (approach_linear2(m_head_rot[0], 0, DEG(2.8125)) != 0) {
                if (m_state_step != PLAYER_TALK_STEP_END_DELAYED)
                    m_state_step = PLAYER_TALK_STEP_RELEASE;
                else
                    m_state_step = PLAYER_TALK_STEP_RELEASE_DELAYED;
                m_state_work = 0;
                m_prev_angle.y = m_angle.y;
                dCamera_c* cam = g_camera;
                cam->set_default_state(m_player_no);
                cam->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
                m_head_rot_mode = HEAD_ROT_EASE_BACK;
            }
            break;
        case PLAYER_TALK_STEP_RELEASE_DELAYED:
            if (m_state_wait_timer != 0)
                break;
        case PLAYER_TALK_STEP_RELEASE:
            if ((g_camera->m_flags & CAMERA_FLAG_TALK_RESTORE) != 0)
                break;
            if (m_is_opening_big_door != 0) {
                m_no_ctrl_kind = PLAYER_NOCTRL_WAIT_FOR_BIG_DOOR;
                this->change_state(st_no_control);
                m_state_step = PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR;
            } else if (this->is_anim(PLAYER_ANIM_CRAWL_START)) {
                this->change_state(st_crawl);
            } else {
                this->change_state(st_walk);
            }
            break;
    }

    advance_anims();
    return 1;
}

int daPly_c::st_talk_init()
{
    m_is_control_disabled = 1;
    disable_interaction();
    this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    m_angle_y_speed = 0;
    m_horz_speed = 0;
    m_no_ctrl_kind = 0;
    m_speed.y = 0;
    m_vert_accel = m_speed.y;
    m_skip_ground_update = 1;
    m_is_body_clsn_enabled = 0;
    m_pos = m_pre_clsn_pos;
    m_state_work = 0;
    m_is_opening_big_door = 0;
    return 1;
}

int daPly_c::show_message2(
        fBase_c& actor_, unsigned int msg, const FxVec3* pos, unsigned char d, unsigned char e
)
{
    extern dCamera_c* g_camera;
    fBase_c* actor = &actor_;
    int can_show;

    if (is_state(st_talk)) {
        u8 sub = m_state_step;
        if (!(sub == PLAYER_TALK_STEP_TURN || sub == PLAYER_TALK_STEP_HELD_BY_ACTOR))
            return 0;
    } else {
        can_show = 0;
        if (is_state(st_walk) || is_state(st_hold_light) || is_state(st_on_wall) || is_state(daPly_c::s_state_wait)
            || is_state(st_land) || is_state(st_crouch) || is_state(st_crawl)) {
            can_show = 1;
        }

        if (is_state(st_no_control)) {
            u8 v = m_no_ctrl_kind;
            if (!(v == PLAYER_NOCTRL_STAR_EXIT || v == PLAYER_NOCTRL_STAR_STAY || v == PLAYER_NOCTRL_KEY_EXIT
                  || v == PLAYER_NOCTRL_COLLECT || v == PLAYER_NOCTRL_MEGA_GROW)) {
                if (v != PLAYER_NOCTRL_CHANGE_CAP)
                    can_show = 1;
            }
        }

        if (!can_show)
            return 0;

        this->change_state(*&st_talk);
        m_talk_actor = actor;
    }
    m_state_work = 0;
    m_state_arg = d & TALK_ARG_FIELD_MASK;
    *(&m_state_arg) |= (e & TALK_ARG_FIELD_MASK) << TALK_ARG_CAMERA_SHIFT;

    static FxVec3 s_talk_off(0, FX32_CONST(100), FX32_CONST(100));

    vec3_rotate_y_and_translate(&m_state_target, &m_pos, m_angle.y, &s_talk_off);

    if (pos) {
        m_state_target = *pos;
    }

    m_horz_speed = 0;
    m_state_step = 1;
    m_attach_offset_y = msg;

    if (e == TALK_CAMERA_HOLD_SCRIPT) {
        g_camera->hold_for_script();
    }

    return 1;
}

int daPly_c::show_message(fBase_c& a_, unsigned int b, const FxVec3* v, unsigned char d_, unsigned char e_)
{
    if (this->show_message2(a_, b, v, d_, e_)) {
        m_state_work = 1;
        return 1;
    }
    return 0;
}

extern "C" {
extern daPly_c::MachineState st_talk;
}

int daPly_c::has_finished_talking()
{
    if (this->is_state(st_talk) && m_state_step == PLAYER_TALK_STEP_HELD_BY_ACTOR) {
        m_state_step = PLAYER_TALK_STEP_END;
        return 1;
    }
    return 0;
}

extern "C" {
extern daPly_c::MachineState st_talk;
}

int daPly_c::release_from_talk(unsigned short x)
{
    if (this->is_state(st_talk) && m_state_step == PLAYER_TALK_STEP_HELD_BY_ACTOR) {
        m_state_wait_timer = x;
        m_state_step = PLAYER_TALK_STEP_END_DELAYED;
        return 1;
    }
    return 0;
}

int daPly_c::start_talk(fBase_c& actor_, bool b_)
{
    extern u8 g_controller_inputs_pressed[];
    fBase_c* actor = &actor_;
    if (is_state(st_talk)) {
        if (actor == m_talk_actor && m_state_step == PLAYER_TALK_STEP_TURN)
            return 1;
        return 0;
    }

    if (!(is_state(st_walk) || is_state(daPly_c::s_state_wait) || is_state(st_crouch) || is_state(st_crawl)
          || is_state(st_hold_light) || is_state(st_land) || is_state(st_ground_pound)
          || is_state(st_on_wall)))
        return 0;

    if (b_ == 0) {
        if (((g_controller_inputs[g_active_player_slot].pressed) & (PLAYER_INPUT_ATTACK | PLAYER_INPUT_JUMP))
            && ((is_state(st_walk) && m_horz_speed < FX32_CONST(8)) || is_state(st_on_wall)
                || is_state(daPly_c::s_state_wait))) {
            m_state_step = PLAYER_TALK_STEP_TURN;
            change_state(st_talk);
            m_talk_actor = actor;
            return 1;
        }
    } else {
        if (is_state(st_land) || is_state(st_ground_pound)) {
            this->m_state_flags |= PLAYER_SF_TALK_PENDING;
            return 0;
        }

        m_state_step = PLAYER_TALK_STEP_TURN;
        change_state(st_talk);
        m_talk_actor = actor;
        return PLAYER_TALK_STATE_READING;
    }
    return PLAYER_TALK_STATE_TURNING;
}

int daPly_c::set_talk_look_target(FxVec3* st)
{
    if (!this->is_state(st_talk))
        return 0;
    if (this->m_state_step != PLAYER_TALK_STEP_TURN)
        return 0;
    this->m_state_target = *st;
    this->m_state_work = 1;
    return 1;
}

int daPly_c::try_unused_cancel()
{
    return 0;
}

extern "C" {
extern daPly_c::MachineState st_talk;
}

int daPly_c::get_talk_state()
{
    if (!this->is_state(st_talk))
        return -1;
    unsigned char v = m_state_step;
    if (v == PLAYER_TALK_STEP_TURN)
        return PLAYER_TALK_STATE_TURNING;
    if (v == PLAYER_TALK_STEP_HELD_BY_ACTOR)
        return PLAYER_TALK_STATE_HELD_BY_ACTOR;
    if (v == PLAYER_TALK_STEP_END_DELAYED || v == PLAYER_TALK_STEP_RELEASE_DELAYED)
        return PLAYER_TALK_STATE_ENDING;
    return PLAYER_TALK_STATE_READING;
}

int daPly_c::st_stuck_in_ground_main()
{
    extern PadInputState g_controller_inputs[];
    switch (m_state_work) {
        case STUCK_WORK_STRUGGLE:
            if (this->finished_anim()) {
                this->set_anim(
                        s_stuck_in_ground_wait_anims[m_state_step], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0
                );
                m_state_work++;
                return 1;
            }
            break;
        case STUCK_WORK_WAIT:
            if (this->finished_anim() == 0) {
                if ((g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_JUMP) == 0)
                    break;
            }
            this->set_anim(s_stuck_in_ground_end_anims[m_state_step], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            m_state_work++;
            break;
        case STUCK_WORK_POP_OUT: {
            dExtAnmModel_c* anim = m_models.m_body_models[this->get_body_model_id(
                    create_param & PLAYER_PARAM_CHAR_MASK, 0
            )];
            if (anim->will_hit_frame(s_stuck_in_ground_pop_out_frames[m_state_step])) {
                spawn_stuck_in_ground_particles();
                Audio::play_bank0(NCS_SE_PT_OUT_OF_GROUND, m_cam_space_pos);
            }
        }
            if (this->finished_anim()) {
                m_angle.y = m_prev_angle.y;
                this->change_state(st_walk);
            }
            break;
    }

    advance_anims();
    return 1;
}

void daPly_c::spawn_stuck_in_ground_particles()
{
    FxVec3 v;
    v.x = this->m_pos.x;
    v.y = this->m_pos.y;
    v.z = this->m_pos.z;
    v.y = this->m_pos.y + FX32_CONST(20);
    unsigned char b = m_state_arg;
    if (b == 0) {
        ParticleFx::EffectSystem::new_simple(PTCL_STUCK_IN_GROUND_DUST_A, v.x, v.y, v.z);
        ParticleFx::EffectSystem::new_simple(PTCL_STUCK_IN_GROUND_DUST_B, v.x, v.y, v.z);
        return;
    }
    if (b == 1) {
        ParticleFx::EffectSystem::new_simple(PTCL_STUCK_IN_GROUND_DUST_C, v.x, v.y, v.z);
        ParticleFx::EffectSystem::new_simple(PTCL_STUCK_IN_GROUND_DUST_D, v.x, v.y, v.z);
        return;
    }
    ParticleFx::EffectSystem::new_simple(PTCL_STUCK_IN_GROUND, v.x, v.y, v.z);
}

int daPly_c::st_stuck_in_ground_init()
{
    disable_interaction();
    release_held_actor();
    unsigned char idx_value = m_state_step;
    this->set_anim(s_stuck_in_ground_start_anims[idx_value], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    Audio::play_bank0(m_ground_sound_type + NCS_SE_PT_SINK_NOCODE, m_cam_space_pos);
    spawn_stuck_in_ground_particles();
    m_speed.y = 0;
    m_horz_speed = 0;
    m_state_work = 0;
    return 1;
}

int daPly_c::st_bowser_earthquake_main()
{
    if (m_state_step == 0) {
        approach_linear(m_horz_speed, 0, FX32_CONST(1.5));
        if (this->finished_anim()) {
            this->change_state(st_walk);
        }
    } else {
        int t = m_state_timer;
        int m = t % 16;
        int idx_value = (unsigned short)(short)(m << 12) >> 4;

        m_horz_speed = 0;

        int radius = FX32_CONST(4) + ((FX32_CONST(6) - ((t << 12) / 8)) << 3);

        m_speed.y = 0;

        int sinVal = FX_SinCosTable_[idx_value * 2];

        if (sinVal >= 0) {
            m_pos.y = m_ground_y + FX_MUL(radius, sinVal);
        } else {
            m_pos.y = m_ground_y - FX_MUL(radius, sinVal);
        }

        if (m_state_timer == 0) {
            this->change_state(st_walk);
        }
    }

    advance_anims();
    return 1;
}

int daPly_c::st_bowser_earthquake_init()
{
    if (m_state_step == 0) {
        this->set_anim(PLAYER_ANIM_SDOWN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    } else {
        this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        m_state_timer = BOWSER_QUAKE_WAIT_FRAMES;
    }
    return 1;
}

int daPly_c::hit_by_bowser_landing(unsigned char arg)
{
    if (this->is_vulnerable() == 0)
        return 0;
    this->m_state_step = arg;
    if (this->m_state_step == 0 && this->take_damage(3 * PLAYER_HEALTH_UNIT, 1) != 0) {
        this->change_state(st_dead_hit);
        return 1;
    }
    this->change_state(st_bowser_earthquake);
    return 1;
}

int daPly_c::st_dead_pit_main()
{
    switch (m_state_step) {
        case 0:
            break;
        case PLAYER_DEATH_FELL_OUT: {
            if (IsVsMode()) {
                if (m_state_wait_timer == 0) {
                    this->change_state(st_respawn);
                    return 1;
                }
            }
            return 1;
        }
        case PLAYER_DEATH_KNOCKED_DOWN:
        case PLAYER_DEATH_TOXIC_GAS:
            if (m_is_airborne == 0) {
                m_horz_speed = 0;
                m_speed.y = 0;
            }
            if (m_state_work == 0) {
                if (this->finished_anim() != 0) {
                    m_state_work = 1;
                    kill_player();
                }
            }
            break;
        case PLAYER_DEATH_QUICKSAND: {
            apply_floor_path_push(0);
            u32 snd = Audio::play_long(m_looping_sound_handle, 0, NCS_SE_PL_SANDSINK, m_cam_space_pos, 0);
            int* cursor = &m_sink_depth;
            m_looping_sound_handle = snd;
            *cursor += FX32_CONST(5);
            if (m_state_work == 0) {
                if (m_sink_depth >= FX32_CONST(180)) {
                    m_state_work = 1;
                    kill_player();
                } else {
                    *cursor += FX32_CONST(2);
                    if (m_state_arg == 0) {
                        if (m_sink_depth >= 0x64) {
                            Audio::play_char_voice(m_character, NCS_SE_VO_ARIJIGOKU, m_cam_space_pos);
                            m_state_arg = 1;
                        }
                    }
                }
            }
            break;
        }
        case PLAYER_DEATH_EATEN: {
            FxVec3 src;
            src.x = 0;
            src.y = -FX32_CONST(30);
            src.z = FX32_CONST(100);
            dActor_c* q = m_attached_actor;
            s16 angle = q->m_angle.y;
            vec3_rotate_y_and_translate(&m_pos, &q->m_pos, angle, &src);
            if (m_state_timer < DEATH_EATEN_INVISIBLE_FRAMES) {
                m_opacity = 0;
            }
        }
        case PLAYER_DEATH_ELECTROCUTED:
            if (m_state_timer == 1) {
                kill_player();
                m_opacity = 0;
            }
            break;
        case PLAYER_DEATH_OUT_OF_AIR:
        case PLAYER_DEATH_DROWNED:
            float_to_water_surface();
            if (m_state_work == 0) {
                if (this->finished_anim() != 0) {
                    m_state_work = 1;
                    kill_player();
                    m_is_underwater = 1;
                }
            }
            break;
        case PLAYER_DEATH_WHIRLPOOL:
            break;
    }

    advance_anims();
    return 1;
}

int daPly_c::st_dead_pit_init()
{
    release_held_actor();
    if (m_obj_in_mouth != 0) {
        if (is_player_actor(m_obj_in_mouth)) {
            ((daPly_c*)m_obj_in_mouth)->be_spit_out();
            m_state_flags &= ~PLAYER_SF_MOUTHFUL;
            m_obj_in_mouth->m_eating_player = 0;
        }
        m_use_alt_body_model = 0;
        m_obj_in_mouth->m_flags |= ACTOR_FLAG_SPAT_OUT;
        m_obj_in_mouth->m_flags &= ~MFLAG_YOSHI_MOUTH_B;
        m_obj_in_mouth->m_flags &= ~MFLAG_YOSHI_MOUTH_A;
        m_obj_in_mouth = 0;
    }
    disable_interaction();
    {
        int t = 0;
        m_is_body_clsn_enabled = t;
        m_state_work = t;
        switch (m_state_step) {
            case 0:
                break;
            case PLAYER_DEATH_FELL_OUT:
                if (g_game_mode == GAME_MODE_VS)
                    t = 1;
                if (t == 0) {
                    int a = HIT_DEATH_PLANE_DEATH;
                    if (m_surface_type == SURFACE_TYPE_SAFE_PIT)
                        a = HIT_DEATH_PLANE_NONE;
                    hit_death_plane(a);
                } else {
                    if (m_player_no == g_local_player_id)
                        close_circle_wipe();
                    m_state_wait_timer = DEATH_VS_RESPAWN_WAIT_FRAMES;
                }
                m_skip_ground_update = 1;
                break;
            case PLAYER_DEATH_KNOCKED_DOWN:
                this->set_anim(PLAYER_ANIM_FALL_DIE, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, t);
                m_speed.y = FX32_CONST(10);
                m_horz_speed >>= 1;
                m_is_airborne = 1;
                m_land_sound_played = 0;
                Audio::play_char_voice(m_character, NCS_SE_VO_DOWN, m_cam_space_pos);
                break;
            case PLAYER_DEATH_QUICKSAND:
                this->set_anim(PLAYER_ANIM_FALL_SAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, t);
                m_speed.y = 0;
                m_horz_speed = 0;
                m_state_arg = 0;
                break;
            case PLAYER_DEATH_ELECTROCUTED:
                this->set_anim(PLAYER_ANIM_E_DOWN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, t);
                m_state_timer = DEATH_SHOCK_FRAMES;
                m_speed.y = 0;
                m_horz_speed = 0;
                Audio::play_char_voice(m_character, NCS_SE_VO_DOWN, m_cam_space_pos);
                break;
            case PLAYER_DEATH_TOXIC_GAS:
                this->set_anim(PLAYER_ANIM_GAS_DIE, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, t);
                m_speed.y = 0;
                m_horz_speed = 0;
                Audio::play_char_voice(m_character, NCS_SE_VO_DOWN, m_cam_space_pos);
                break;
            case PLAYER_DEATH_EATEN:
                m_state_timer = DEATH_EATEN_FRAMES;
                m_speed.y = t;
                m_horz_speed = t;
                m_vert_accel = t;
                break;
            case PLAYER_DEATH_OUT_OF_AIR:
                this->set_anim(PLAYER_ANIM_DROWN_DIE, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, t);
                m_vert_accel = 0;
                m_terminal_velocity = -FX32_CONST(1.5);
                m_speed.y = 0;
                m_horz_speed = 0;
                Audio::play_char_voice(m_character, NCS_SE_VO_DROWN, m_cam_space_pos);
                break;
            case PLAYER_DEATH_DROWNED:
                this->set_anim(PLAYER_ANIM_SWIM_DIE, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, t);
                m_vert_accel = 0;
                m_terminal_velocity = -FX32_CONST(1.5);
                break;
            case PLAYER_DEATH_WHIRLPOOL:
                Audio::play_char_voice(m_character, NCS_SE_VO_UZUSHIO, m_cam_space_pos);
                break;
        }
    }
    return 1;
}

void daPly_c::enter_whirlpool()
{
    ((this))->die(PLAYER_DEATH_WHIRLPOOL);
}

int daPly_c::eaten_by_bubba(dActor_c* bubba)
{
    if (die(PLAYER_DEATH_EATEN)) {
        m_attached_actor = bubba;
        return 1;
    }
    return 0;
}

int daPly_c::check_death_barrier()
{
    u16* cursor;
    if (this->m_pos.y - m_ground_y >= FX32_CONST(256))
        return 0;
    cursor = &this->m_state_flags;
    *cursor |= PLAYER_SF_RELEASE_NO_CONTROL;
    return die(PLAYER_DEATH_FELL_OUT);
}

extern "C" {
extern daPly_c::MachineState st_dead_pit;
extern daPly_c::MachineState st_in_yoshi_mouth;
}

void daPly_c::check_fell_out_of_world()
{
    void* c = this;

    if (this->is_state(st_dead_pit)) {
        if (this->m_state_step == PLAYER_DEATH_FELL_OUT)
            return;
    }
    if (this->m_pos.y >= -FX32_CONST(30000))
        return;
    if (this->is_state(st_in_yoshi_mouth))
        return;
    (this->m_state_flags) |= PLAYER_SF_RELEASE_NO_CONTROL;
    this->die(PLAYER_DEATH_FELL_OUT);
}

extern "C" {
extern daPly_c::MachineState st_dead_pit;
}

int daPly_c::die(int kind)
{
    if (kind != PLAYER_DEATH_FELL_OUT) {
        if (this->m_is_no_control != 0)
            return 0;
    }
    this->m_state_step = (unsigned char)kind;
    this->change_state(st_dead_pit);
    return 1;
}

int daPly_c::st_dead_hit_main()
{
    u32 t;

    if (m_is_airborne == 0) {
        if (m_state_arg == 0) {
            if (m_prev_vert_speed < 0) {
                m_speed.y = -m_prev_vert_speed / 3;
                if (m_speed.y <= FX32_ONE)
                    m_speed.y = 0;
            }
            t = m_state_step & HURT_SOURCE_MASK;
            if (t == 0 || t == HURT_SOURCE_EFFECT)
                drop_star();
            Audio::play_bank0(m_ground_sound_type + NCS_SE_PT_BOUND_NOCODE, m_cam_space_pos);
            Audio::play_char_voice(m_character, NCS_SE_VO_FALL_BUT, m_cam_space_pos);
            m_state_arg = 1;
        }
        approach_linear(m_horz_speed, 0, FX32_CONST(1.5));
    }

    switch (m_state_work) {
        case DEAD_HIT_WORK_FALL:
            if (m_models.m_body_models[this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)]
                        ->will_hit_frame(s_dead_hit_fall_frames[m_state_step & 1])
                != 0)
                m_state_work = DEAD_HIT_WORK_LAND;
            break;
        case DEAD_HIT_WORK_LAND:
            if (m_is_airborne != 0)
                break;
            if (m_state_arg == 0)
                break;
            if (m_horz_speed != 0)
                break;
            this->set_anim(s_dead_hit_die_anims[m_state_step & 1], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            Audio::play_char_voice(m_character, NCS_SE_VO_DOWN, m_cam_space_pos);
            m_state_work = DEAD_HIT_WORK_DIE;
            break;
        case DEAD_HIT_WORK_DIE:
            if (this->finished_anim() != 0) {
                if (g_meter_shown_health == 0) {
                    kill_player();
                    m_state_work = DEAD_HIT_WORK_DEAD;
                }
            }
            break;
    }

    if (m_state_work != DEAD_HIT_WORK_LAND)
        advance_anims();
    m_prev_vert_speed = m_speed.y;
    return 1;
}

int daPly_c::st_dead_hit_init()
{
    extern dCamera_c* g_camera;
    disable_interaction();
    m_is_body_clsn_enabled = 0;
    int idx_value = m_state_step & 1;
    this->set_anim(s_dead_hit_fall_anims[idx_value], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_arg = 0;
    m_state_work = DEAD_HIT_WORK_FALL;
    g_camera->start_roll_shake();
    return 1;
}

int daPly_c::cast_vertical_line(int from_y, int to_y, int* outptr)
{
    m_line_clsn_actor = 0;
    *outptr = (int)PLY_NO_FLOOR_Y;

    dBgCh_Lin rc;

    FxVec3 a(this->m_pos.x, from_y, this->m_pos.z);
    FxVec3 b(this->m_pos.x, to_y, this->m_pos.z);
    rc.set_obj_and_line(a, b, this);
    if (rc.detect_clsn() != 0) {
        FxVec3 pos = rc.get_clsn_pos();
        *outptr = pos.y;
        if (rc.get_clsn_id() != -1) {
            dActor_c* found = dActor_c::find_with_id(rc.get_clsn_id());
            m_line_clsn_actor = found;
            if (found != 0) {
                if (is_flag_set(found, LINE_CLSN_ACTOR_FLAG_SQUISHES)) {
                    return 1;
                }
                if (is_flag_set(found, LINE_CLSN_ACTOR_FLAG_SQUISHING_NOW)) {
                    return 2;
                }
            }
        }
    }
    return 0;
}

int daPly_c::try_enter_squish_state()
{
    int out_a;
    int out_b;
    FxVec3 v;
    dActor_c* saved;
    int a;
    int b;

    if ((m_clsn_flags & (PLAYER_CLSN_GROUND | PLAYER_CLSN_CEILING)) == 0)
        return 0;
    if (this->is_state(st_squish) || this->is_state(st_climb) || this->is_state(st_headstand)
        || this->is_state(st_tornado_spin) || this->is_state(st_ledge_hang)
        || this->is_state(st_ceiling_grate) || m_is_underwater != 0)
        return 0;
    if ((m_clsn_flags & (PLAYER_CLSN_GROUND | PLAYER_CLSN_CEILING))
        == (PLAYER_CLSN_GROUND | PLAYER_CLSN_CEILING)) {
        if (m_is_balloon != 0 || m_is_mega != 0) {
            int d;
            int yv, zv, xv;
            zv = this->m_pos.z;
            d = FX32_CONST(200);
            if (m_is_balloon != 0)
                d = FX32_CONST(150);
            yv = this->m_pos.y + d;
            xv = this->m_pos.x;
            v.x = xv;
            v.y = yv;
            v.z = zv;
            dBgCh_Gnd obj;
            obj.start_detecting_water();
            obj.set_obj_and_pos(v, this);
            if (obj.detect_clsn()) {
                m_ground_y = obj.clsn_y;
                this->m_pos.y = m_ground_y;
            }
            if (m_is_balloon != 0) {
                end_balloon();
                this->change_state(st_fall);
            } else {
                end_mega();
                this->change_state(st_fall);
                return 1;
            }
        }
    }
    a = cast_vertical_line(this->m_pos.y - FX32_CONST(32), this->m_pos.y + FX32_CONST(160), &out_a);
    saved = m_line_clsn_actor;
    if (out_a == PLY_NO_FLOOR_Y)
        return 0;
    b = cast_vertical_line(this->m_pos.y + FX32_CONST(30), this->m_pos.y - FX32_CONST(40), &out_b);
    if (out_b == PLY_NO_FLOOR_Y)
        return 0;
    if (saved == m_line_clsn_actor)
        return 0;
    if (out_a + FX32_CONST(32) < out_b)
        return 0;
    {
        int t = out_a - out_b;
        if (t < 0)
            t = -t;
        if (t >= FX32_CONST(160))
            return 0;
    }
    if ((a | b) == 0)
        return 0;
    this->m_pos.y = out_b;
    m_scale_anim_step = 0;
    this->change_state(st_squish);
    if (a != 0) {
        m_state_work = SQUISH_WORK_ABOVE;
        m_state_phase = (unsigned char)a;
    } else if (b != 0) {
        m_state_work = SQUISH_WORK_BELOW;
        m_state_phase = (unsigned char)b;
    }
    return 1;
}

int daPly_c::get_ceiling_height(int y)
{
    FxVec3 v1;
    FxVec3 v2;
    dBgCh_Lin line;
    int z1 = this->m_pos.z;
    int x1 = this->m_pos.x;
    v1.x = x1;
    v1.y = y - FX32_CONST(30);
    v1.z = z1;
    int x2 = this->m_pos.x;
    int z2 = this->m_pos.z;
    v2.x = x2;
    v2.z = z2;
    v2.y = y + FX32_CONST(170);
    int scan_result = SQUISH_SCAN_NONE_ABOVE;
    line.set_obj_and_line(v1, v2, this);
    if (line.detect_clsn()) {
        ::FxVec3 clsn_pos = line.get_clsn_pos();
        int d = (clsn_pos.y - this->m_pos.y) / 0x1000;
        if (d > SQUISH_SCAN_MAX)
            d = SQUISH_SCAN_MAX;
        if (d < 0)
            d = 0;
        scan_result = d;
    }
    return scan_result;
}

int daPly_c::try_snap_to_ground()
{
    dBgCh_Gnd rg;
    FxVec3 v;
    int y;
    v.x = this->m_pos.x;
    y = this->m_pos.y;
    v.y = y;
    v.z = this->m_pos.z;
    v.y = y + FX32_CONST(50);
    rg.set_obj_and_pos(v, this);
    if (rg.detect_clsn() == 0) {
        return 0;
    }
    {
        int hit = rg.clsn_y;
        int d = hit - this->m_pos.y;
        if (d < 0)
            d = -d;
        if (d >= FX32_CONST(100)) {
            return 0;
        }
        this->m_pos.y = hit;
        m_attach_offset_y = this->m_pos.y;
        return 1;
    }
}

int daPly_c::st_squish_cleanup()
{
    int val = FX32_CONST(1);
    if (m_is_mega != 0)
        val = FX32_CONST(3);

    m_scale.x = val;
    m_scale.y = val;
    m_scale.z = val;

    md_cc_ac_pos_c.flags &= ~DCC_CHAR_PROJECTILE;
    return 1;
}

int daPly_c::st_squish_main()
{
    switch (m_state_step) {
        case SQUISH_STEP_PRESSING:
            if (check_squish_ground() != 0)
                return 1;
            {
                int r = get_ceiling_height(m_attach_offset_y);
                if (r >= 0) {
                    m_scale.y = (r << 12) / 160;
                    if (r >= SQUISH_FLATTEN_START)
                        break;
                    if (m_state_phase != 2)
                        break;
                    Audio::play_char_voice(m_character, NCS_SE_VO_DAMAGE_H, m_cam_space_pos);
                    m_scale.y = FX32_CONST(0.0625);
                    m_state_step = SQUISH_STEP_FLAT;
                    m_state_arg = 1;
                    if (m_is_metal == 0) {
                        if (take_damage(SQUISH_HURT_UNITS * PLAYER_HEALTH_UNIT, 1) != 0)
                            m_state_arg = 2;
                    }
                    {
                        dActor_c* a = m_attached_actor;
                        if (a != 0) {
                            if (is_actor_id(a, da_ply_actor_batan) || is_actor_id(a, da_ply_actor_batanking))
                                static_cast<daBtn_c*>(a)->m_player_squashed = 1;
                        }
                    }
                } else {
                    m_state_timer = SQUISH_RELEASE_WAIT_FRAMES;
                    m_state_step++;
                }
            }
            break;
        case SQUISH_STEP_RECOVER:
            if (m_state_timer != 0) {
                m_scale.y += FX32_CONST(0.0625);
                if (m_scale.y > FX32_ONE)
                    m_scale.y = FX32_ONE;
            } else {
                m_scale.y = FX32_ONE;
                this->change_state(st_walk);
            }
            break;
        case SQUISH_STEP_FLAT:
            if (check_squish_ground() != 0)
                return 1;
            if (get_ceiling_height(m_attach_offset_y) < 0) {
                if (m_state_arg == 1) {
                    start_scale_anim(1);
                    this->change_state(st_walk);
                } else {
                    m_state_step++;
                    m_state_arg = 0;
                }
            }
            break;
        case SQUISH_STEP_HURT:
            if (m_state_work == SQUISH_WORK_BELOW && try_snap_to_ground() == 0) {
                this->change_state(st_fall);
                return 1;
            }
            if (m_state_arg != 0)
                break;
            if (this->get_health() != 0) {
                start_scale_anim(1);
                this->change_state(st_walk);
            }
            if (g_meter_shown_health != 0)
                break;
            kill_player();
            m_state_arg++;
            break;
        case SQUISH_STEP_CRUSHED:
            if (m_state_timer != 0)
                break;
            if (m_state_arg != 1) {
                m_state_step = SQUISH_STEP_HURT;
                break;
            }
            start_scale_anim(1);
            this->change_state(st_walk);
            break;
    }
    return 1;
}

int daPly_c::check_squish_ground()
{
    if (m_state_work == 1) {
        int old;
        this->m_pos.y = m_attach_offset_y;
        old = this->m_pos.y;
        if (try_snap_to_ground() == 0) {
            this->change_state(st_fall);
            return 1;
        }
        this->m_pos.y = old;
    } else if (m_state_work == SQUISH_WORK_BELOW) {
        if (try_snap_to_ground() == 0) {
            this->change_state(st_fall);
            return 1;
        }
    }
    return 0;
}

int daPly_c::st_squish_init()
{
    release_held_actor();
    this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    m_state_work = 0;
    m_state_phase = 0;
    m_horz_speed = 0;
    m_speed.y = 0;
    m_vert_accel = 0;
    m_state_step = SQUISH_STEP_PRESSING;
    m_skip_ground_update = 1;
    m_attach_offset_y = m_pos.y;
    md_cc_ac_pos_c.flags |= DCC_CHAR_PROJECTILE;
    return 1;
}

int daPly_c::crush_from_above(unsigned int arg_)
{
    u32 arg = arg_;

    int flag;

    if (!(m_clsn_flags & PLAYER_CLSN_GROUND))
        return 0;
    if (this->is_state(st_squish))
        return 0;
    if (!is_vulnerable())
        return 0;

    flag = 1;
    if (m_is_metal == 0) {
        if (take_damage(arg << 8, 1))
            flag = 0;
    }

    Audio::play_char_voice(m_character, NCS_SE_VO_DAMAGE_H, m_cam_space_pos);
    this->change_state(st_squish);
    m_scale.y = FX32_CONST(0.0625);
    m_state_step = SQUISH_STEP_CRUSHED;
    m_state_timer = SQUISH_CRUSHED_FRAMES;
    m_state_arg = flag;
    m_scale_anim_step = 0;
    return 1;
}

extern "C" {
extern daPly_c::MachineState st_teleport;
}

int daPly_c::try_enter_teleport_state()
{
    unsigned short v = (unsigned short)(m_state_flags & PLAYER_SF_TELEPORT_REQUEST);
    if (v == 0)
        return 0;
    m_state_flags &= ~PLAYER_SF_TELEPORT_REQUEST;
    this->change_state(st_teleport);
    return 1;
}

int daPly_c::st_teleport_main()
{
    extern dCamera_c* g_camera;
    switch (m_state_step) {
        case TELEPORT_STEP_FADE_OUT:
            if (m_opacity > 1) {
                (this->m_opacity)--;
                break;
            }
            (this->m_state_work)++;
            if (m_state_work >= TELEPORT_FADE_FRAMES) {
                ObjTeleport* obj = get_teleport_dest_obj((u8)(m_teleport_id - 1));
                int tx = obj->x << 12;
                int tz = obj->z << 12;
                int ty = obj->y << 12;
                m_pos.x = tx;
                m_pos.y = ty;
                m_pos.z = tz;
                m_area_id = obj->param & 0xf;
                m_angle.y = ((obj->param >> 4) & 0xf) << 12;
                m_prev_angle.y = m_angle.y;
                m_ground_y = PLY_NO_FLOOR_Y;
                m_water_surface_y = PLY_NO_FLOOR_Y;
                d_bg_ch_actr_set_actor_pos(&m_mesh_clsn, &m_pos);
                m_opacity = 0;
                g_camera->snap_to_player();
                Audio::play_char_voice(m_character, NCS_SE_VO_PRESSED, m_cam_space_pos);
                Audio::play_bank0(NCS_SE_PT_WARP, m_cam_space_pos);
                m_state_step = TELEPORT_STEP_FADE_IN;
            }
            break;
        case TELEPORT_STEP_FADE_IN:
            if (m_state_work != 0) {
                if (m_state_work >= TELEPORT_FADE_FRAMES) {
                    if (g_water_height > m_pos.y + FX32_CONST(100))
                        m_is_underwater = 1;
                }
                (this->m_state_work)--;
                break;
            }
            (this->m_opacity)++;
            clear_player_warp(m_player_no);
            if (m_opacity >= PLAYER_OPACITY_MAX) {
                int hit = 0;
                m_opacity = PLAYER_OPACITY_MAX;
                if (g_water_height >= m_pos.y + FX32_CONST(100)) {
                    FxVec3 v;
                    dBgCh_Gnd rc;
                    {
                        int vz = m_pos.z;
                        int vy = g_water_height + FX32_CONST(100);
                        int vx = m_pos.x;
                        v.x = vx;
                        v.y = vy;
                        v.z = vz;
                    }
                    rc.set_obj_and_pos(v, this);
                    if (rc.detect_clsn())
                        hit = 1;
                }
                if (hit)
                    this->change_state(st_swim);
                else
                    this->change_state(st_walk);
                g_show_touch_screen_arrows = 1;
                m_teleport_timer = TELEPORT_COOLDOWN_FRAMES;
                sound_play_bank2_2_d(NCS_SE_SYS_WATCH_LOWER);
            }
            break;
    }
    G2_SetBlendBrightness(BLEND_BRIGHTNESS_ALL_PLANES, m_state_work);
    advance_anims();
    return 1;
}

int daPly_c::st_teleport_init()
{
    disable_interaction();
    m_state_work = 0;
    m_state_step = TELEPORT_STEP_FADE_OUT;
    m_horz_speed = 0;
    this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    Audio::play_bank0(NCS_SE_PT_WARP, m_cam_space_pos);
    return 1;
}

int daPly_c::show_star_count_message()
{
    extern dCamera_c* g_camera;
    int idx_value;

    if (g_new_star_collected != 0) {
        idx_value = -1;
        switch (count_stars()) {
            case 1:
                idx_value = 0;
                break;
            case 3:
                idx_value = 1;
                break;
            case 8:
                idx_value = 2;
                break;
            case 12:
                idx_value = 3;
                break;
            case 30:
                idx_value = 4;
                break;
            case 50:
                idx_value = 5;
                break;
            case 80:
                idx_value = 6;
                break;
        }

        if (idx_value == -1)
            return 0;

        if (show_message(
                    *this, s_star_count_messages[idx_value], 0, TALK_AFTER_END, TALK_CAMERA_HOLD_SCRIPT
            )) {
            g_camera->hold_for_script();
            return 1;
        }
    }

    return 0;
}

s32 daPly_c::st_level_enter_cleanup()
{
    return 1;
}

int daPly_c::st_level_enter_main()
{
    extern void (daPly_c::* s_level_enter_steps[])();
    extern dCamera_c* g_camera;
    switch (m_state_step) {
        case LEVEL_ENTER_RETURN:
        case LEVEL_ENTER_RETURN_LOST_LIFE:
        case LEVEL_ENTER_PAINTING:
        case LEVEL_ENTER_PAINTING_LOST_LIFE:
        case LEVEL_ENTER_RETURN_WITH_KEY:
        case LEVEL_ENTER_PAINTING_WITH_KEY:
            g_camera->m_focus_actor = this;
            break;
        case LEVEL_ENTER_FLY_ROLL:
        case LEVEL_ENTER_JUMP_OUT:
        case LEVEL_ENTER_UNUSED_E:
        case LEVEL_ENTER_FALL_WITH_STAR:
        case LEVEL_ENTER_JUMP_OUT_SHORT:
        default:
            break;
    }
    (this->*s_level_enter_steps[m_state_work])();
    if (m_state_arg == 0)
        advance_anims();
    return 1;
}

void daPly_c::update_level_enter_show_key()
{
    int id;

    id = this->get_body_model_id(this->create_param & PLAYER_PARAM_CHAR_MASK, 0);
    if (m_models.m_body_models[id]->will_hit_frame(ANIM_RETURN_VOICE_FRAME))
        Audio::play_char_voice(m_character, NCS_SE_VO_RETURN, m_cam_space_pos);

    id = this->get_body_model_id(this->create_param & PLAYER_PARAM_CHAR_MASK, 0);
    if (m_models.m_body_models[id]->will_hit_frame(ANIM_RETURN_CLEAR_SCREEN_FRAME))
        g_level_clear_screen_active = 1;

    if (this->finished_anim()) {
        this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        m_state_work = LEVEL_ENTER_PHASE_FINISH;
    }
}

void daPly_c::launch_level_enter()
{
    if (m_state_timer != 0) {
        this->m_speed.y = 0;
        this->m_horz_speed = 0;
        return;
    }
    m_state_wait_timer = 0;
    m_state_work = LEVEL_ENTER_PHASE_FALL;
    this->m_vert_accel = -FX32_CONST(4);
    switch (m_state_step) {
        case LEVEL_ENTER_PAINTING_LOST_LIFE:
            this->m_angle.y = this->m_angle.y + DEG(180);
        case LEVEL_ENTER_PAINTING:
        case LEVEL_ENTER_PAINTING_WITH_KEY:
            this->m_horz_speed = FX32_CONST(32);
            m_state_wait_timer = LEVEL_ENTER_PAINTING_WAIT_FRAMES;
            break;
        case LEVEL_ENTER_RETURN_LOST_LIFE:
            this->m_angle.y = this->m_angle.y + DEG(180);
        case LEVEL_ENTER_RETURN:
        case LEVEL_ENTER_RETURN_WITH_KEY:
            this->m_speed.y = FX32_CONST(64);
            this->m_horz_speed = FX32_CONST(24);
            break;
        case LEVEL_ENTER_JUMP_OUT:
            this->m_speed.y = FX32_CONST(54);
            this->m_horz_speed = FX32_CONST(10);
            m_state_arg = 0;
            break;
        case LEVEL_ENTER_JUMP_OUT_SHORT:
            this->m_speed.y = FX32_CONST(60);
            this->m_horz_speed = FX32_CONST(10);
            m_state_arg = 0;
            break;
    }
}

extern "C" {
extern daPly_c::MachineState st_fly;
}

void daPly_c::update_level_enter_fly_in()
{
    if (this->finished_anim() == 0)
        return;
    m_state_step = 1;
    if (try_start_level_entry_event() != 0)
        return;
    this->change_state(st_fly);
}

void daPly_c::finish_level_enter()
{
    extern unsigned char g_prev_return_state[];
    m_level_entry_done = 1;
    if (g_vs_countdown_number != 0)
        return;
    if (m_state_wait_timer == 0) {
        this->m_prev_angle.y = this->m_angle.y;
        if (m_state_step == LEVEL_ENTER_SWIM) {
            this->change_state(st_swim);
        } else {
            this->change_state(st_walk);
            if (m_key_model_id < 0 && g_prev_return_state[0] == 1) {
                if (show_star_count_message() != 0)
                    return;
            }
            if (try_start_level_entry_event() != 0)
                return;
        }
    }
    apply_pending_hat_character();
}

extern "C" {
void player_level_enter_find_water(daPly_c* player)
{
    dBgCh_Gnd rg;
    FxVec3 v;
    int z = player->m_pos.z;
    int d = g_level_max_y;
    int x = player->m_pos.x;
    v.x = x;
    v.y = d;
    v.z = z;
    rg.m_probe_height = d << 1;
    rg.set_obj_and_pos(v, player);
    rg.start_detecting_water();
    if (rg.detect_clsn()) {
        if (clps_is_water((int*)&rg.surface) != 0) {
            player->m_water_surface_y = rg.clsn_y;
            g_water_height = player->m_water_surface_y;
        }
    }
    rg.m_probe_height = FX32_CONST(500);
    player->finish_level_enter();
}
}

void daPly_c::update_level_enter_landing()
{
    typedef unsigned char u8;
    typedef unsigned short u16;
    typedef unsigned int u32;
    typedef signed char s8;
    int id;

    if (m_is_airborne != 0)
        return;

    if (this->is_anim(PLAYER_ANIM_RETURN_DOWN)) {
        id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        if (m_models.m_body_models[id]->will_hit_frame(ANIM_RETURN_DOWN_MAMMAMIA_FRAME)) {
            Audio::play_char_voice(m_character, NCS_SE_VO_MAMMAMIA, m_cam_space_pos);
        }
    }

    if (this->is_anim(PLAYER_ANIM_RETURN_STAR)) {
        id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        if (m_models.m_body_models[id]->will_hit_frame(ANIM_RETURN_STAR_VOICE_FRAME)) {
            Audio::play_char_voice(m_character, NCS_SE_VO_RETURN, m_cam_space_pos);
        }
    }

    if (this->is_anim(PLAYER_ANIM_RETURN_NOCAP)) {
        id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        if (m_models.m_body_models[id]->will_hit_frame(ANIM_RETURN_NOCAP_VOICE_FRAME)) {
            Audio::play_char_voice(m_character, NCS_SE_VO_RET_NOCAP, m_cam_space_pos);
        }
    }

    id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    if (m_models.m_body_models[id]->will_hit_frame(ANIM_RETURN_NOCAP_CLEAR_SCREEN_FRAME)) {
        if (this->is_anim(PLAYER_ANIM_RETURN_NOCAP)) {
            g_level_clear_screen_active = 1;
        }
    }

    if (!this->finished_anim())
        return;

    {
        u8 st = m_state_step;
        if (st == LEVEL_ENTER_RETURN_WITH_KEY || st == LEVEL_ENTER_PAINTING_WITH_KEY) {
            void* actor;
            this->set_anim(PLAYER_ANIM_KEY_GET, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            actor = spawn(da_ply_actor_obj_key, m_key_model_id, m_pos, &m_angle, this->m_area_id, -1);
            if (create_param == PLAYER_CHAR_WARIO) {
                ((daObjKey_c*)actor)->set_collect_anim(4);
            } else {
                ((daObjKey_c*)actor)->set_collect_anim(1);
            }
            m_state_work = LEVEL_ENTER_PHASE_SHOW_KEY;
            return;
        }
    }

    if (this->is_anim(PLAYER_ANIM_RETURN_STAR)) {
        g_level_clear_screen_active = 1;
    }

    if (IsVsMode()
        || ((g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) && !is_castle_fall_cutscene_running()))
        this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);

    m_state_work = LEVEL_ENTER_PHASE_FINISH;
}

void daPly_c::update_level_enter_fall()
{
    extern void play_bank3_sound_at_position(unsigned int id, const FxVec3*);
    extern u8 g_prev_return_state;
    if (this->is_anim(PLAYER_ANIM_ROLL)) {
        int model = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        if (m_models.m_body_models[model]->will_hit_frame(0)) {
            Audio::play_bank0(NCS_SE_PT_ROLL, m_cam_space_pos);
        }
    }

    if (m_is_airborne == 0) {
        play_landing_sound_once();
        m_state_arg = 0;
        m_state_work = LEVEL_ENTER_PHASE_LANDING;
        if (g_prev_return_state == PREV_RETURN_EXIT || g_prev_return_state == PREV_RETURN_DEATH) {
            this->heal(PLAYER_HEALTH_FULL);
        }
        switch (m_state_step) {
            case LEVEL_ENTER_ROLL:
            case LEVEL_ENTER_FLY_ROLL:
                this->set_anim(PLAYER_ANIM_2JMPED, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                break;
            case LEVEL_ENTER_FALL:
                this->m_horz_speed = 0;
                this->set_anim(PLAYER_ANIM_LAEND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                break;
            case LEVEL_ENTER_BOUNCE_BACK_A:
            case LEVEL_ENTER_BOUNCE_BACK_B:
                m_is_airborne = 1;
                m_land_sound_played = 0;
                this->m_horz_speed >>= 2;
                this->m_speed.y = -(this->m_speed.y >> 2);
                m_state_arg = 0;
                this->set_anim(PLAYER_ANIM_BKDWN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                break;
            case LEVEL_ENTER_FALL_LOST_LIFE:
            case LEVEL_ENTER_RETURN:
            case LEVEL_ENTER_RETURN_LOST_LIFE:
            case LEVEL_ENTER_PAINTING:
            case LEVEL_ENTER_PAINTING_LOST_LIFE:
            case LEVEL_ENTER_FALL_WITH_STAR:
                this->m_horz_speed = 0;
                break;
            case LEVEL_ENTER_JUMP_OUT:
            case LEVEL_ENTER_RETURN_WITH_KEY:
            case LEVEL_ENTER_JUMP_OUT_SHORT:
            case LEVEL_ENTER_PAINTING_WITH_KEY:
                this->m_horz_speed = 0;
                this->set_anim(PLAYER_ANIM_JMPED, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                break;
        }
        if (g_prev_return_state == PREV_RETURN_DEATH) {
            Audio::play_char_voice(m_character, NCS_SE_VO_OUT, m_cam_space_pos);
        }
    } else {
        u8 t = m_state_step;
        if (t == LEVEL_ENTER_PAINTING || t == LEVEL_ENTER_PAINTING_LOST_LIFE
            || t == LEVEL_ENTER_PAINTING_WITH_KEY) {
            if (m_state_wait_timer == 1) {
                play_bank3_sound_at_position(NCS_SE_SCT_OUTOFPICTURE, &m_cam_space_pos);
            }
        }
    }
}

int daPly_c::st_level_enter_init()
{
    extern u8 g_prev_return_state;

    u32 anim = s_level_enter_anims[m_state_step];
    if (SaveImage::has_player_lost_cap() != 0) {
        if (anim == PLAYER_ANIM_RETURN_STAR)
            anim = PLAYER_ANIM_RETURN_NOCAP;
    }
    this->set_anim(anim, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);

    u8 st = m_state_step;
    if (st != LEVEL_ENTER_ROLL && st != LEVEL_ENTER_FLY_ROLL && st != LEVEL_ENTER_STAND) {
        m_models.m_body_models[this->get_body_model_id((u8)create_param, 0)]->set_flags(PLAYER_ANIM_FLAG_ONCE
        );
        if (m_state_step == LEVEL_ENTER_FLY) {
            dExtFrameCtrl_c* cursor = &(dExtFrameCtrl_c&)*m_models
                                               .m_body_models[this->get_body_model_id((u8)create_param, 0)];
            cursor->curr_frame = FX32_CONST(20);
        }
    }

    m_key_model_id = -1;
    disable_interaction();
    m_jump_combo_stage = JUMP_COMBO_SINGLE;
    m_horz_speed = 0;
    m_state_arg = 0;
    m_prev_angle.y = m_angle.y;
    m_state_work = LEVEL_ENTER_PHASE_FALL;
    dBgCh_Gnd rg;

    switch (m_state_step) {
        case LEVEL_ENTER_STAND: {
            FxVec3 pos;
            int hit;
            int y = m_pos.y;
            int z = m_pos.z;
            int x = m_pos.x;
            int w = y + FX32_CONST(200);
            pos.x = x;
            pos.y = w;
            pos.z = z;
            rg.set_obj_and_pos(pos, this);
            hit = PLY_NO_FLOOR_Y;
            if (rg.detect_clsn() != 0)
                hit = rg.clsn_y;
            m_pos.y = hit;
            m_state_work = LEVEL_ENTER_PHASE_FINISH;
            {
                if (!is_castle_fall_cutscene_running())
                    m_state_wait_timer = LEVEL_ENTER_STAND_WAIT_FRAMES;
                else
                    m_state_wait_timer = 0;
            }
            break;
        }
        case LEVEL_ENTER_SWIM:
            m_vert_accel = 0;
            m_state_work = LEVEL_ENTER_PHASE_FIND_WATER;
            m_is_underwater = 1;
            break;
        case LEVEL_ENTER_FALL_LOST_LIFE:
        case LEVEL_ENTER_FALL_WITH_STAR:
            m_state_arg = 1;
            break;
        case LEVEL_ENTER_PAINTING:
        case LEVEL_ENTER_PAINTING_LOST_LIFE: {
            s32 idx_value;
            s16 cosv, sinv;
            if (try_load_returned_key_model() != 0)
                m_state_step = LEVEL_ENTER_PAINTING_WITH_KEY;
            m_pos.y += FX32_CONST(100);
            idx_value = ((u16)(s16)(m_angle.y + DEG(180)) >> 4) * 2;
            cosv = FX_SinCosTable_[idx_value];
            sinv = FX_SinCosTable_[idx_value + 1];
            m_pos.x += FX_MUL(FX32_CONST(160), cosv);
            m_pos.z += FX_MUL(FX32_CONST(160), sinv);
            m_state_timer = LEVEL_ENTER_LAUNCH_WAIT_FRAMES;
            m_state_arg = 1;
            m_vert_accel = 0;
            m_state_work = LEVEL_ENTER_PHASE_LAUNCH;
            break;
        }
        case LEVEL_ENTER_RETURN:
        case LEVEL_ENTER_RETURN_LOST_LIFE:
            if (try_load_returned_key_model() != 0)
                m_state_step = LEVEL_ENTER_RETURN_WITH_KEY;
            m_state_timer = LEVEL_ENTER_SHORT_LAUNCH_WAIT_FRAMES;
            m_state_arg = 1;
            m_vert_accel = 0;
            m_state_work = LEVEL_ENTER_PHASE_LAUNCH;
            break;
        case LEVEL_ENTER_JUMP_OUT:
        case LEVEL_ENTER_JUMP_OUT_SHORT: {
            u8 st2 = m_state_step;
            if (st2 == LEVEL_ENTER_JUMP_OUT_SHORT)
                m_state_timer = LEVEL_ENTER_SHORT_LAUNCH_WAIT_FRAMES;
            else
                m_state_timer = LEVEL_ENTER_LAUNCH_WAIT_FRAMES;
            m_state_arg = 1;
            m_vert_accel = 0;
            m_state_work = LEVEL_ENTER_PHASE_LAUNCH;
            if (g_current_sublevel == SUBLEVEL_TIBI_DEKA_D)
                sound_play_bank2_2_d(NCS_SE_SYS_DOKAN_IN);
            else if (g_current_sublevel == SUBLEVEL_TIBI_DEKA_T)
                sound_play_bank2_2_d(NCS_SE_SYS_POWER_UP);
            break;
        }
        case LEVEL_ENTER_FLY:
            if (create_param != PLAYER_CHAR_MARIO) {
                m_state_step = LEVEL_ENTER_FLY_ROLL;
                this->set_anim(s_level_enter_anims[m_state_step], PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            } else {
                this->init_wing_feathers(0);
                m_state_work = LEVEL_ENTER_PHASE_FLY_IN;
                m_speed.y = 0;
                m_vert_accel = 0;
            }
            break;
        default:
            break;
    }

    m_is_airborne = 1;
    m_land_sound_played = 0;
    {
        u8 c2 = g_current_entrance_id;
        if (g_current_sublevel == SUBLEVEL_CASTLE_1F) {
            if (c2 == 0 || (c2 == 0xe && g_prev_return_state != 1)) {
                sound_play_bank2_2_d(NCS_SE_SYS_RETURN_CASTLE);
            }
        } else if (g_current_sublevel == SUBLEVEL_MAIN_CASTLE && (c2 == 6 || c2 == 7 || (u32)(c2 - 9) <= 1)) {
            sound_play_bank2_2_d(NCS_SE_SYS_RETURN_CASTLE);
        }
    }

    return 1;
}

int daPly_c::try_load_returned_key_model()
{
    extern u8 g_prev_return_state;
    if (g_prev_return_state == 1) {
        switch (g_last_course_sublevel) {
            case SUBLEVEL_KOOPA1_BOSS:
                m_key_model_id = KEY_MODEL_KOOPA1;
                break;
            case SUBLEVEL_KOOPA2_BOSS:
                m_key_model_id = KEY_MODEL_KOOPA2;
                break;
            case SUBLEVEL_EX_MARIO:
                m_key_model_id = KEY_MODEL_EX_MARIO;
                break;
            case SUBLEVEL_EX_LUIGI:
                m_key_model_id = KEY_MODEL_EX_LUIGI;
                break;
            case SUBLEVEL_EX_WARIO:
                m_key_model_id = KEY_MODEL_EX_WARIO;
                break;
        }

        if (m_key_model_id >= 0) {
            load_key_models(m_key_model_id);
            m_loaded_resource_flags |= PLAYER_RES_KEY_MODELS;
            this->set_anim(PLAYER_ANIM_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            return 1;
        }
    }
    return 0;
}

void daPly_c::start_level_entry(int index)
{
    extern unsigned char g_prev_return_state;
    unsigned char g;
    m_state_step = s_level_enter_kind_by_entrance[index];
    g = g_prev_return_state;
    if (g == PREV_RETURN_DEATH) {
        unsigned char s = m_state_step;
        switch (s) {
            case LEVEL_ENTER_FALL:
                m_state_step = LEVEL_ENTER_FALL_LOST_LIFE;
                break;
            case LEVEL_ENTER_RETURN:
                m_state_step = LEVEL_ENTER_RETURN_LOST_LIFE;
                break;
            case LEVEL_ENTER_PAINTING:
                m_state_step = LEVEL_ENTER_PAINTING_LOST_LIFE;
                break;
        }
        heal(-PLAYER_HEALTH_FULL);
        heal(PLAYER_HEALTH_UNIT);
    } else if (g == PREV_RETURN_EXIT) {
        if (m_state_step == LEVEL_ENTER_FALL) {
            m_state_step = LEVEL_ENTER_FALL_WITH_STAR;
        }
    }
    change_state(st_level_enter);
}

int daPly_c::is_entering_level()
{
    if (this->is_state_entering_level() == 0)
        return 0;
    unsigned char s = m_state_step;
    if (s == LEVEL_ENTER_RETURN || s == LEVEL_ENTER_RETURN_LOST_LIFE || s == LEVEL_ENTER_RETURN_WITH_KEY)
        return 1;
    return 0;
}

int daPly_c::is_state_entering_level()
{
    if (this->is_state(st_level_enter))
        return 1;
    return this->is_state(st_debug_fly);
}

int daPly_c::try_no_control_splash()
{
    unsigned char v;
    if (this->is_state(st_no_control) && m_state_step == PLAYER_NOCTRL_STEP_LAND) {
        v = m_no_ctrl_kind;
        if (v == PLAYER_NOCTRL_STAR_EXIT || v == PLAYER_NOCTRL_STAR_STAY || v == PLAYER_NOCTRL_WHITE_DOOR_STAR
            || (unsigned char)(v + U8_BIAS(PLAYER_NOCTRL_COLLECT)) <= 1) {
            if (m_state_arg == 0) {
                spawn_water_splash();
                this->m_vert_accel = 0;
                m_is_underwater = 1;
                m_state_arg = 1;
                start_no_control_camera();
                return 1;
            }
        } else if (v == PLAYER_NOCTRL_CHANGE_CAP) {
            spawn_water_splash();
            this->m_vert_accel = 0;
            m_is_underwater = 1;
            this->set_anim(PLAYER_ANIM_PUTON_CAP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            m_state_step = PLAYER_NOCTRL_STEP_CHANGE_CAP;
        }
    }
    return 0;
}

void daPly_c::start_no_control_camera()
{
    extern dCamera_c* g_camera;
    u8 s = m_no_ctrl_kind;
    dCamera_c* g = g_camera;
    if (s == PLAYER_NOCTRL_STAR_EXIT || s == PLAYER_NOCTRL_STAR_STAY || s == PLAYER_NOCTRL_WHITE_DOOR_STAR) {
        g->start_dance_cutscene(m_player_no, -1);
    } else if (s == PLAYER_NOCTRL_KEY_EXIT) {
        g->start_dance_cutscene(m_player_no, 5);
    } else {
        g->set_no_control_state(m_player_no);
    }
    if (m_is_underwater != 0) {
        this->set_anim(PLAYER_ANIM_SWIM_STAR_GET, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        this->m_vert_accel = 0;
    } else {
        this->set_anim(PLAYER_ANIM_STAR_GET, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    }
    {
        u8 t = m_no_ctrl_kind;
        if (t == PLAYER_NOCTRL_STAR_EXIT || t == PLAYER_NOCTRL_KEY_EXIT) {
            m_state_step = PLAYER_NOCTRL_STEP_STAR_EXIT;
        } else {
            m_state_step = PLAYER_NOCTRL_STEP_COLLECT_END;
        }
    }
    this->m_speed.y = 0;
    this->m_vert_accel = this->m_speed.y;
    m_skip_ground_update = 1;
    m_is_body_clsn_enabled = 0;
    Audio::play_char_voice(m_character, NCS_SE_VO_JOY, m_cam_space_pos);
    if (m_state_phase != 0)
        return;
    sound_play_bank2_2_d(NCS_SE_SYS_GET_STAR);
}

int daPly_c::st_no_control_cleanup()
{
    int v = FX32_CONST(1);
    if (m_is_mega)
        v = FX32_CONST(3);
    m_scale.x = v;
    m_scale.y = v;
    m_scale.z = v;
    if (m_no_ctrl_kind == PLAYER_NOCTRL_WHITE_DOOR_STAR)
        CutsceneScript::wrap_up();
    return 1;
}

int daPly_c::st_no_control_main()
{
    u8 mode = m_no_ctrl_kind;
    if (mode == PLAYER_NOCTRL_STAR_EXIT || mode == PLAYER_NOCTRL_STAR_STAY
        || (mode == PLAYER_NOCTRL_WHITE_DOOR_STAR && m_state_step != PLAYER_NOCTRL_STEP_DOOR_REWARD)) {
        if (CutsceneScript::is_dance_rotate_cutscene_running() == 0) {
            m_angle.y = get_angle_to_camera(m_player_no);
            m_prev_angle.y = m_angle.y;
        }
    }

    switch (m_state_step) {
        case PLAYER_NOCTRL_STEP_LAND:
            wait_for_no_control_landing();
            break;
        case PLAYER_NOCTRL_STEP_STAR_EXIT:
            if (update_star_exit() != 0)
                return 1;
            break;
        case PLAYER_NOCTRL_STEP_COLLECT_END:
        case PLAYER_NOCTRL_STEP_CHANGE_CAP:
            update_collect_end();
            break;
        case PLAYER_NOCTRL_STEP_FIRST_CAP_EVENT:
            update_first_cap_event();
            break;
        case PLAYER_NOCTRL_STEP_OPEN_MESSAGE:
            open_no_control_message();
            return 1;
        case PLAYER_NOCTRL_STEP_WAIT_MESSAGE:
            if (wait_no_control_message() != 0)
                return 1;
            break;
        case PLAYER_NOCTRL_STEP_STAND_AFTER_LANDING:
        case PLAYER_NOCTRL_STEP_STAND:
            if (m_state_wait_timer == 0)
                m_horz_speed = 0;
            if (m_no_ctrl_kind == PLAYER_NOCTRL_WARP && m_is_underwater != 0) {
                m_vert_accel = 0;
                m_speed.y = 0;
            } else {
                float_to_water_surface();
            }
            if (m_no_ctrl_kind == PLAYER_NOCTRL_STAR_EXIT || m_no_ctrl_kind == PLAYER_NOCTRL_KEY_EXIT)
                return 1;
            break;
        case PLAYER_NOCTRL_STEP_HEAD_TURN:
        case PLAYER_NOCTRL_STEP_HEAD_TURN_END:
            if (update_no_control_head_turn() != 0)
                return 1;
            break;
        case PLAYER_NOCTRL_STEP_ENTER_DOOR_PUSH:
        case PLAYER_NOCTRL_STEP_ENTER_DOOR_PULL:
            update_enter_door();
            break;
        case PLAYER_NOCTRL_STEP_BOO_CAGE_RISE:
            update_boo_cage_rise();
            break;
        case PLAYER_NOCTRL_STEP_BOO_CAGE_SHRINK:
            update_boo_cage_shrink();
            break;
        case PLAYER_NOCTRL_STEP_BOO_CAGE_FALL:
            update_boo_cage_fall();
            break;
        case PLAYER_NOCTRL_STEP_WAIT_BEFORE_WALK:
            update_wait_before_walk();
            break;
        case PLAYER_NOCTRL_STEP_WALK_INTO_STAR_DOOR:
            update_walk_into_star_door();
            break;
        case PLAYER_NOCTRL_STEP_UNLOCK_KEY_DOOR:
            update_unlock_key_door();
            break;
        case PLAYER_NOCTRL_STEP_MEGA_GROW:
            update_mega_grow();
            break;
        case PLAYER_NOCTRL_STEP_UNLOCK_STAR_DOOR:
            update_unlock_star_door();
            break;
        case PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR:
            if (m_is_opening_big_door == 0)
                this->change_state(st_walk);
            break;
        case PLAYER_NOCTRL_STEP_PUT_CAP_ON_LAND:
            if (m_is_airborne == 0) {
                this->set_anim(PLAYER_ANIM_PUTON_T_CAP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                m_state_step = PLAYER_NOCTRL_STEP_PUT_CAP_ON;
            }
            break;
        case PLAYER_NOCTRL_STEP_PUT_CAP_ON: {
            int id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
            if (m_models.m_body_models[id]->will_hit_frame(ANIM_PUT_CAP_ON_FRAME))
                m_has_no_cap = 0;
            if (this->finished_anim())
                this->change_state(st_walk);
            break;
        }
        case PLAYER_NOCTRL_STEP_DOOR_REWARD:
            update_door_reward();
            break;
        case PLAYER_NOCTRL_STEP_FIRST_CHANGE:
            if (update_first_change() != 0)
                return 1;
            break;
        case PLAYER_NOCTRL_STEP_HEAD_TRACK:
            if (update_head_track_target() != 0)
                return 1;
            break;
    }

    advance_anims();
    return 1;
}

unsigned char daPly_c::update_head_track_target()
{
    FxVec3 v;
    short ang;
    v.x = this->m_pos.x;
    v.y = this->m_pos.y;
    v.z = this->m_pos.z;
    v.y += FX32_CONST(100);
    ang = vec3_vert_angle(&m_state_target, &v);
    approach_linear2(this->m_angle_y_speed, -ang, DEG(5.625));
    m_head_rot[0] = 0;
    m_head_rot[1] = 0;
    m_head_rot[0] = this->m_angle_y_speed;
    m_head_rot_mode = HEAD_ROT_SET_SWIZZLED;
    return 0;
}

int daPly_c::update_first_change()
{
    extern int g_next_actor_update_mask;
    u32 s8;
    int id;

    s8 = this->create_param;
    if (s8 <= 1) {
        id = this->get_body_model_id(s8 & PLAYER_PARAM_CHAR_MASK, 0);
        if (m_models.m_body_models[id]->will_hit_frame(s_first_change_cap_off_frames[s8])) {
            m_has_no_cap = 1;
        }
        s8 = this->create_param;
        id = this->get_body_model_id(s8 & PLAYER_PARAM_CHAR_MASK, 0);
        if (m_models.m_body_models[id]->will_hit_frame(s_first_change_cap_on_frames[s8])) {
            m_has_no_cap = 0;
        }
    }
    if (m_state_arg == 0) {
        s8 = this->create_param;
        id = this->get_body_model_id(s8 & PLAYER_PARAM_CHAR_MASK, 0);
        if (m_models.m_body_models[id]->will_hit_frame(s_first_change_message_frames[s8])) {
            char* o;
            m_flags |= ACTOR_UPDATE_MASK_TALK;
            o = (char*)m_talk_actor;
            if (o != 0) {
                ((dActor_c*)o)->m_flags &= ~ACTOR_UPDATE_MASK_TALK;
            }
            g_next_actor_update_mask |= ACTOR_UPDATE_MASK_TALK;
            DialogMessage::open_message(s_first_change_messages[this->create_param]);
            m_state_arg = 1;
            return 1;
        }
    } else {
        char* o;
        if (g_msg_box_open != 0)
            return 1;
        g_next_actor_update_mask &= ~ACTOR_UPDATE_MASK_TALK;
        m_flags &= ~ACTOR_UPDATE_MASK_TALK;
        o = (char*)m_talk_actor;
        if (o != 0) {
            ((dActor_c*)o)->m_flags |= ACTOR_UPDATE_MASK_TALK;
            m_talk_actor = 0;
        }
        if (this->finished_anim()) {
            this->change_state(st_walk);
        }
    }
    return 0;
}

int daPly_c::update_door_reward()
{
    if (m_state_arg == 0) {
        Audio::change_music_volume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
        if (m_state_timer == 0) {
            this->m_horz_speed = FX_MUL(this->m_horz_speed, FX32_CONST(0.9609));
            if (m_is_airborne == 0) {
                this->m_horz_speed = 0;
                this->m_speed.y = 0;
                this->set_anim(PLAYER_ANIM_2JMPED, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                m_state_arg = 1;
            }
        } else if (m_state_timer == 1) {
            this->set_anim(PLAYER_ANIM_ROLL, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            this->m_horz_speed = FX32_CONST(26);
            this->m_speed.y = FX32_CONST(56);
            m_is_airborne = 1;
            m_land_sound_played = 0;
        }
        FxVec3 v = m_pos;
        v.y = m_pos.y + FX32_CONST(60);
        m_particle1 = ParticleFx::EffectSystem::New(m_particle1, PTCL_DOOR_REWARD_ROLL, v.x, v.y, v.z, 0, 0);
    } else if (this->finished_anim() != 0) {
        if (m_no_ctrl_kind == PLAYER_NOCTRL_CHARACTER_INTRO) {
            m_state_step = PLAYER_NOCTRL_STEP_FIRST_CHANGE;
            this->set_anim(PLAYER_ANIM_FIRST_CHANGE, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            m_talk_actor = 0;
            if (this->create_param <= PLAYER_CHAR_LUIGI) {
                m_talk_actor
                        = spawn(da_ply_actor_obj_mario_cap,
                                (this->create_param << 8) | MARIO_CAP_KIND_DOOR_REWARD,
                                m_pos,
                                0,
                                this->m_area_id,
                                -1);
            }
            switch (this->create_param) {
                case PLAYER_CHAR_MARIO:
                    Audio::play_bank0(NCS_SE_PT_DEBUT_MARIO, m_cam_space_pos);
                    break;
                case PLAYER_CHAR_LUIGI:
                    Audio::play_bank0(NCS_SE_PT_DEBUT_LUIGI, m_cam_space_pos);
                    break;
                case PLAYER_CHAR_WARIO:
                    Audio::play_bank0(NCS_SE_PT_DEBUT_WARIO, m_cam_space_pos);
                    break;
            }
        } else {
            daStar_c* st;
            this->m_speed.y = 0;
            m_attach_offset_y = DOOR_REWARD_STAR_MESSAGE;
            start_no_control_camera();
            st = (daStar_c*)spawn(
                    da_ply_actor_star, DOOR_REWARD_STAR_SPAWN_PARAM, m_pos, &m_angle, this->m_area_id, -1
            );
            if (st != 0)
                st->collect_no_pose(this);
        }
        m_state_arg = 0;
    }
    return 0;
}

int daPly_c::update_unlock_key_door()
{
    extern void play_bank3_sound_at_position(unsigned int a, const FxVec3*);
    int id;

    id = this->get_body_model_id(this->create_param & PLAYER_PARAM_CHAR_MASK, 0);
    if (m_models.m_body_models[id]->will_hit_frame(ANIM_DOOR_UNLOCK_SOUND_FRAME)) {
        play_bank3_sound_at_position(NCS_SE_SCT_UNLOCK, &m_cam_space_pos);
    } else {
        id = this->get_body_model_id(this->create_param & PLAYER_PARAM_CHAR_MASK, 0);
        if (m_models.m_body_models[id]->will_hit_frame(ANIM_DOOR_KEY_SET_SOUND_FRAME)) {
            play_bank3_sound_at_position(NCS_SE_SCT_KEY_SET, &m_cam_space_pos);
        } else if (this->finished_anim()) {
            finish_door_sequence();
            this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            m_root_motion_mode = ROOT_MOTION_OFF;
        }
    }
    return 0;
}

int daPly_c::update_walk_into_star_door()
{
    int spd = this->m_horz_speed >> 3;
    if (spd < FX32_CONST(0.25))
        spd = FX32_CONST(0.25);
    this->set_anim(PLAYER_ANIM_WALK, PLAYER_ANIM_FLAG_LOOP, spd, 0);
    this->m_prev_angle.y = vec3_horz_angle(&m_pos, &m_state_target);
    this->m_angle.y = this->m_prev_angle.y;
    if (VEC_Distance(&m_pos, &m_state_target) < FX32_CONST(10)) {
        if (m_state_arg == 0) {
            m_state_arg = 1;
            static FxVec3 s_anchor_off(0, 0, FX32_CONST(300));
            vec3_rotate_y_and_translate(&m_state_target, &m_state_anchor, m_angle_x_speed, &s_anchor_off);
        } else {
            finish_door_sequence();
        }
    }
    return 0;
}

int daPly_c::update_wait_before_walk()
{
    if (m_state_timer == 0) {
        this->m_horz_speed = FX32_CONST(10);
        m_state_step = PLAYER_NOCTRL_STEP_WALK_INTO_STAR_DOOR;
    }
    return 0;
}

int daPly_c::update_unlock_star_door()
{
    FxVec3 v;
    Audio::change_music_volume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
    {
        int id = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, false);
        dExtAnmModel_c* model = m_models.m_body_models[id];
        dExtFrameCtrl_c* a = &static_cast<dExtFrameCtrl_c&>(*model);
        if (a->will_hit_frame(ANIM_STAR_DOOR_UNLOCK_SOUND_FRAME))
            sound_play_bank2_2_d(NCS_SE_SYS_STARDOOR_UNLOCK);
    }
    if (finished_anim() != 0) {
        static FxVec3 s_door_msg_off(0, FX32_CONST(150), FX32_CONST(100));
        vec3_rotate_y_and_translate(&v, &m_pos, this->m_angle.y, &s_door_msg_off);
        m_restore_music_volume = 1;
        {
            u16* fl = &this->m_state_flags;
            *fl |= PLAYER_SF_RELEASE_NO_CONTROL;
        }
        {
            u8 saved = m_is_opening_big_door;
            unsigned int msg = STAR_DOOR_UNLOCK_MESSAGE;
            if (m_state_arg)
                msg = STAR_DOOR_UNLOCK_MESSAGE_ALT;
            show_message(*this, msg, &v, TALK_AFTER_END, TALK_CAMERA_HOLD_SCRIPT);
            m_is_opening_big_door = saved;
        }
    }
    return 0;
}

int daPly_c::update_enter_door()
{
    if (this->finished_anim()) {
        if (g_next_sublevel >= 0)
            m_is_opening_big_door = 1;
        finish_door_sequence();
        m_root_motion_mode = ROOT_MOTION_OFF;
        this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    return 0;
}

int daPly_c::update_mega_grow()
{
    FxVec3 v;
    int val;
    int id;

    val = this->m_scale.y + FX32_CONST(0.0586);
    if (val >= FX32_CONST(3))
        val = FX32_CONST(3);
    this->m_scale.x = val;
    this->m_scale.y = val;
    this->m_scale.z = val;

    v.x = this->m_pos.x;
    v.y = this->m_pos.y;
    v.z = this->m_pos.z;
    v.y = this->m_pos.y + FX_MUL(this->m_scale.y, FX32_CONST(80));

    id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    if (m_models.m_body_models[id]->will_hit_frame(ANIM_MEGA_GROW_PARTICLE_A_FRAME)) {
        ParticleFx::EffectSystem::new_simple(PTCL_MEGA_GROW_A, v.x, v.y, v.z);
    } else {
        id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        if (m_models.m_body_models[id]->will_hit_frame(ANIM_MEGA_GROW_PARTICLE_B_FRAME)) {
            ParticleFx::EffectSystem::new_simple(PTCL_MEGA_GROW_B, v.x, v.y, v.z);
        }
    }

    id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    if (m_models.m_body_models[id]->will_hit_frame(ANIM_MEGA_GROW_END_FRAME)) {
        clear_no_control();
        m_mega_timer = POWERUP_DURATION;
    }

    dExtFrameCtrl_c& anim
            = *m_models.m_body_models[get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)];
    if ((unsigned int)(anim.curr_frame << 4) >> 0x10 >= ANIM_MEGA_GROW_END_FRAME) {
        if (m_is_underwater == 0) {
            if (check_wait_cancels(0))
                return 0;
        }
    }

    if (this->finished_anim()) {
        if (m_is_underwater != 0)
            this->change_state(st_metal_water_ground);
        else
            this->change_state(st_walk);
    }
    return 0;
}

int daPly_c::update_boo_cage_fall()
{
    int* p0 = &this->m_scale.x;
    int* p1 = &this->m_scale.y;
    int* scale_z = &this->m_scale.z;
    *p0 -= FX32_CONST(0.03125);
    *p1 -= FX32_CONST(0.03125);
    *scale_z -= FX32_CONST(0.03125);
    if (this->m_scale.x < 0) {
        this->m_scale.x = 0;
        this->m_scale.y = 0;
        this->m_scale.z = 0;
    }
    if (m_is_airborne == 0) {
        enter_big_boos_haunt();
        m_state_step = PLAYER_NOCTRL_STEP_STAND;
    }
    return 0;
}

int daPly_c::update_boo_cage_shrink()
{
    this->m_scale.x -= FX32_CONST(0.03125);
    this->m_scale.y -= FX32_CONST(0.03125);
    this->m_scale.z -= FX32_CONST(0.03125);

    unsigned int id = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, false);
    if (m_models.m_body_models[id]->will_hit_frame(1)) {
        if (this->m_state_arg == 0) {
            this->m_state_arg = 1;
        } else {
            this->set_anim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            this->m_state_step = PLAYER_NOCTRL_STEP_BOO_CAGE_FALL;
            this->m_vert_accel = -FX32_CONST(4);
            m_angle.x = DEG(90);
            Audio::play_bank0(NCS_SE_PT_KAGO, m_cam_space_pos);
        }
    }
    return 0;
}

int daPly_c::update_boo_cage_rise()
{
    typedef unsigned int u32;
    typedef int s32;
    typedef unsigned char u8;
    int mid;
    approach_linear(this->m_pos.x, this->m_state_target.x, FX32_CONST(8));
    approach_linear(this->m_pos.z, this->m_state_target.z, FX32_CONST(8));
    if (approach_asymptotic_min_step(
                &m_pos.y,
                (this->m_ground_y) + FX32_CONST(400),
                FX32_CONST(0.125),
                FX32_CONST(100),
                FX32_CONST(16)
        )
        == 0) {
        this->m_state_step = PLAYER_NOCTRL_STEP_BOO_CAGE_SHRINK;
        this->set_anim(PLAYER_ANIM_ROLL, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        this->m_state_arg = 0;
    }
    if (this->is_anim(PLAYER_ANIM_ROLL) != 0) {
        mid = this->get_body_model_id((create_param)&PLAYER_PARAM_CHAR_MASK, 0);
        if (m_models.m_body_models[mid]->will_hit_frame(0) != 0) {
            Audio::play_bank0(NCS_SE_PT_ROLL, m_cam_space_pos);
        }
    }
    return 0;
}

int daPly_c::update_no_control_head_turn()
{
    if (m_state_step == PLAYER_NOCTRL_STEP_HEAD_TURN) {
        approach_linear2(m_angle_y_speed, DEG(22.5), DEG(5.625));
    } else {
        if (approach_linear2(m_angle_y_speed, DEG(90), DEG(1.40625))) {
            this->change_state(st_walk);
            return 1;
        }
    }
    m_head_rot[0] = 0;
    m_head_rot[1] = 0;
    m_head_rot[2] = m_angle_y_speed;
    m_head_rot_mode = HEAD_ROT_SET;
    return 0;
}

int daPly_c::wait_no_control_message()
{
    extern int g_next_actor_update_mask;
    if (g_msg_box_open != 0)
        return 1;
    m_flags &= ~ACTOR_UPDATE_MASK_TALK;
    g_next_actor_update_mask &= ~ACTOR_UPDATE_MASK_TALK;
    if (this->finished_anim()) {
        if (m_is_underwater != 0)
            this->change_state(st_swim);
        else
            this->change_state(st_walk);
    }
    return 0;
}

int daPly_c::open_no_control_message()
{
    if (m_state_timer == 0) {
        DialogMessage::open_message((short)m_attach_offset_y);
        m_state_step = PLAYER_NOCTRL_STEP_WAIT_MESSAGE;
    }
    return 0;
}

int daPly_c::update_first_cap_event()
{
    if (!is_changing_cap()) {
        if (m_state_phase == 0) {
            start_event(PLAYER_EVENT_FIRST_CAP);
            m_state_phase = 1;
        } else if (m_is_underwater != 0) {
            this->change_state(st_swim);
        } else {
            this->change_state(st_walk);
        }
    }
    return 0;
}

int daPly_c::update_collect_end()
{
    extern int g_next_actor_update_mask;
    extern dCamera_c* g_camera;
    int flag = 0;
    this->m_speed.y = 0;

    if (m_attach_offset_y != -1) {
        if (m_is_underwater == 0) {
            int id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, flag);
            if (m_models.m_body_models[id]->will_hit_frame(0x20))
                flag = 1;
        } else {
            if (this->finished_anim())
                flag = 1;
        }
    }

    if (flag != 0) {
        m_state_timer = COLLECT_MESSAGE_DELAY_FRAMES;
        m_state_step = PLAYER_NOCTRL_STEP_OPEN_MESSAGE;
        this->m_speed.y = 0;
        m_flags |= ACTOR_UPDATE_MASK_TALK;
        g_next_actor_update_mask |= ACTOR_UPDATE_MASK_TALK;
        return 0;
    }

    if (this->finished_anim()) {
        if (m_state_step == PLAYER_NOCTRL_STEP_CHANGE_CAP) {
            if (!IsVsMode()) {
                if ((g_save_block.file.event_flags & FILE_EVENT_FIRST_CAP_EVENT_DONE) == 0
                    && SaveImage::is_character_unlocked(PLAYER_CHAR_MARIO) == 0
                    && m_hat_character == PLAYER_CHAR_MARIO && m_prev_character == PLAYER_CHAR_YOSHI) {
                    m_state_step = PLAYER_NOCTRL_STEP_FIRST_CAP_EVENT;
                    m_state_phase = 0;
                    g_camera->set_look_target_state(m_player_no, 0);
                    return 0;
                }
            }
        }
        if (m_is_underwater != 0)
            this->change_state(st_swim);
        else
            this->change_state(st_walk);
    }
    return 0;
}

int daPly_c::update_star_exit()
{
    extern s8 g_return_sublevel;
    unsigned short st;

    this->m_speed.y = 0;

    st = m_state_timer;
    if (st != 0) {
        unsigned char sub;
        if (st == 1) {
            sub = m_no_ctrl_kind;
            if (sub == 0) {
                if (g_current_sublevel == SUBLEVEL_METAL_SWITCH) {
                    g_return_sublevel = SUBLEVEL_CASTLE_B1;
                    g_return_entrance_id = RETURN_ENTRANCE_METAL_SWITCH_B1;
                }
                exit_level();
                m_state_step = PLAYER_NOCTRL_STEP_STAND;
            } else if (sub == PLAYER_NOCTRL_KEY_EXIT) {
                switch (g_current_sublevel) {
                    case SUBLEVEL_KOOPA1_BOSS:
                        g_return_sublevel = SUBLEVEL_CASTLE_1F;
                        g_return_entrance_id = RETURN_ENTRANCE_KOOPA1_1F;
                        break;
                    case SUBLEVEL_KOOPA2_BOSS:
                        g_return_sublevel = SUBLEVEL_CASTLE_B1;
                        g_return_entrance_id = RETURN_ENTRANCE_KOOPA2_B1;
                        break;
                    case SUBLEVEL_EX_MARIO:
                        g_return_sublevel = SUBLEVEL_PLAYROOM;
                        g_return_entrance_id = RETURN_ENTRANCE_EX_MARIO_PLAYROOM;
                        break;
                    case SUBLEVEL_EX_LUIGI:
                        g_return_sublevel = SUBLEVEL_MAIN_GARDEN;
                        g_return_entrance_id = 0;
                        break;
                    case SUBLEVEL_EX_WARIO:
                        g_return_sublevel = SUBLEVEL_CASTLE_2F;
                        g_return_entrance_id = RETURN_ENTRANCE_EX_WARIO_2F;
                        break;
                }
                exit_level();
                m_state_step = PLAYER_NOCTRL_STEP_STAND;
            }
        }
        return 1;
    }

    {
        int id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        if (m_models.m_body_models[id]->will_hit_frame(ANIM_STAR_DOOR_TIMER_START_FRAME))
            m_state_timer = STAR_EXIT_DELAY_FRAMES;
    }
    return 0;
}

int daPly_c::wait_for_no_control_landing()
{
    u8 st;

    if (m_is_airborne == 0 || m_is_underwater != 0) {
        this->m_speed.y = 0;
        st = m_no_ctrl_kind;
        if (st == PLAYER_NOCTRL_STAR_EXIT || st == PLAYER_NOCTRL_STAR_STAY
            || st == PLAYER_NOCTRL_WHITE_DOOR_STAR || (u8)(st + U8_BIAS(PLAYER_NOCTRL_COLLECT)) <= 1) {
            start_no_control_camera();
        } else if (st == PLAYER_NOCTRL_CHANGE_CAP) {
            this->set_anim(PLAYER_ANIM_PUTON_CAP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            m_state_step = PLAYER_NOCTRL_STEP_CHANGE_CAP;
        } else {
            this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            m_state_step = PLAYER_NOCTRL_STEP_STAND_AFTER_LANDING;
        }
    }
    return 0;
}

void daPly_c::float_to_water_surface()
{
    int min_y;
    if (m_is_underwater == 0)
        return;
    m_speed.y = get_water_idle_vert_speed();
    min_y = g_water_height - FX32_CONST(80);
    if (m_pos.y < min_y)
        return;
    if (m_speed.y >= 0)
        m_pos.y = min_y;
}

int daPly_c::st_no_control_init()
{
    extern void (daPly_c::* s_no_control_starts[])();
    m_is_control_disabled = 1;
    m_state_phase = 0;
    disable_interaction();
    release_held_actor();
    m_riding_shell = 0;
    m_held_obj = 0;
    m_grabbed_by_actor = 0;
    m_is_opening_big_door = 0;
    (this->*s_no_control_starts[m_no_ctrl_kind])();
    return 1;
}

void daPly_c::start_wait_for_big_door()
{
    m_state_step = PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR;
    this->m_horz_speed = 0;
    this->m_speed.y = 0;
}

void daPly_c::start_head_track_target()
{
    m_state_step = PLAYER_NOCTRL_STEP_HEAD_TRACK;
    m_angle_y_speed = 0;
    this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    this->m_horz_speed = 0;
    this->m_speed.y = 0;
}

void daPly_c::start_white_door_reward()
{
    m_has_no_cap = 0;
    m_state_step = PLAYER_NOCTRL_STEP_DOOR_REWARD;
    this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    m_state_timer = DOOR_REWARD_DELAY_FRAMES;
    this->m_horz_speed = 0;
    this->m_speed.y = 0;
    m_state_arg = 0;
    Audio::play_char_voice(m_character, NCS_SE_VO_JUMP_B0, m_cam_space_pos);
}

void daPly_c::start_character_intro()
{
    extern dCamera_c* g_camera;
    m_has_no_cap = 0;
    m_state_step = PLAYER_NOCTRL_STEP_DOOR_REWARD;
    this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    m_state_timer = DOOR_REWARD_DELAY_FRAMES;
    this->m_horz_speed = 0;
    this->m_speed.y = 0;
    m_state_arg = 0;
    g_camera->set_focus_player_state(m_player_no);
}

void daPly_c::start_put_on_cap()
{
    this->m_has_no_cap = 1;
    if (this->m_is_airborne) {
        this->m_state_step = PLAYER_NOCTRL_STEP_PUT_CAP_ON_LAND;
        this->set_anim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    } else {
        this->m_state_step = PLAYER_NOCTRL_STEP_PUT_CAP_ON;
        this->set_anim(PLAYER_ANIM_PUTON_T_CAP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    }
    this->m_horz_speed = 0;
    this->m_speed.y = 0;
    Audio::play_char_voice(this->m_character, NCS_SE_VO_GET_CAP, this->m_cam_space_pos);
}

void daPly_c::start_unlock_star_door()
{
    this->m_state_step = PLAYER_NOCTRL_STEP_UNLOCK_STAR_DOOR;
    this->set_anim(PLAYER_ANIM_STAR_OPEN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    dActor_c::spawn(da_ply_actor_star, 0xffff, this->m_pos, &this->m_angle, this->m_area_id, -1);
    this->m_horz_speed = 0;
    this->m_speed.y = 0;
}

void daPly_c::start_mega_grow()
{
    FxVec3 v;

    m_state_step = PLAYER_NOCTRL_STEP_MEGA_GROW;
    this->set_anim(PLAYER_ANIM_SCALE_UP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);

    this->m_horz_speed = 0;
    this->m_speed.y = 0;

    v.x = this->m_pos.x;
    v.y = this->m_pos.y;
    v.z = this->m_pos.z;
    v.y = this->m_pos.y + FX32_CONST(40);
    ParticleFx::EffectSystem::new_simple(PTCL_MEGA_GROW_START_A, v.x, v.y, v.z);

    v.y = this->m_pos.y + FX_MUL(this->m_scale.y, FX32_CONST(80));
    ParticleFx::EffectSystem::new_simple(PTCL_MEGA_GROW_START_B, v.x, v.y, v.z);
}

void daPly_c::start_unlock_key_door()
{
    m_root_motion_mode = ROOT_MOTION_HORZ_LATCH;
    m_skip_ground_update = 1;
    m_is_body_clsn_enabled = 0;
    this->m_vert_accel = 0;
    this->m_horz_speed = 0;
    this->m_speed.y = 0;
    m_state_step = PLAYER_NOCTRL_STEP_UNLOCK_KEY_DOOR;
    this->set_anim(PLAYER_ANIM_KEY_OPEN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
}

void daPly_c::start_wait_before_walk()
{
    m_state_step = PLAYER_NOCTRL_STEP_WAIT_BEFORE_WALK;
    this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    m_state_timer = WAIT_BEFORE_WALK_FRAMES;
    this->m_horz_speed = 0;
    this->m_speed.y = 0;
}

void daPly_c::start_enter_star_door()
{
    m_skip_ground_update = 1;
    m_is_body_clsn_enabled = 0;
    this->m_vert_accel = 0;
    start_wait_before_walk();
}

void daPly_c::start_boo_cage_jump()
{
    this->m_state_step = PLAYER_NOCTRL_STEP_BOO_CAGE_RISE;
    this->m_is_body_clsn_enabled = 0;
    if (this->m_is_airborne) {
        this->set_anim(PLAYER_ANIM_ROLL, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        Audio::play_bank0(NCS_SE_PT_ROLL, this->m_cam_space_pos);
    } else {
        this->set_anim(PLAYER_ANIM_2JMP1, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        this->play_jump_sound(0);
    }
    this->m_vert_accel = 0;
    this->m_horz_speed = 0;
    this->m_speed.y = 0;
}

void daPly_c::start_change_cap()
{
    if (m_is_airborne != 0) {
        this->set_anim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    }
    m_state_step = PLAYER_NOCTRL_STEP_LAND;
    this->m_horz_speed = 0;
    this->m_speed.y = 0;
}

void daPly_c::start_enter_door()
{
    this->set_anim(s_enter_door_anims[m_state_step], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    this->m_state_step += PLAYER_NOCTRL_STEP_ENTER_DOOR_PUSH;
    m_root_motion_mode = ROOT_MOTION_HORZ_LATCH;
    m_skip_ground_update = 1;
    m_is_body_clsn_enabled = 0;
    this->m_vert_accel = 0;
    this->m_horz_speed = 0;
    this->m_speed.y = 0;
}

void daPly_c::start_warp()
{
    m_state_wait_timer = WARP_WAIT_FRAMES;
    m_state_step = PLAYER_NOCTRL_STEP_STAND;
    m_skip_ground_update = 1;
    m_is_body_clsn_enabled = 0;
    if (this->m_speed.y >= FX32_CONST(20))
        this->m_speed.y = FX32_CONST(20);
    if (g_next_sublevel == SUBLEVEL_KOOPA2_BOSS || g_next_sublevel == SUBLEVEL_WATER_LAND)
        m_opacity = 0;
}

void daPly_c::start_watch_event()
{
    m_state_step = PLAYER_NOCTRL_STEP_HEAD_TURN;
    m_angle_y_speed = DEG(90);
    this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    this->m_horz_speed = 0;
    this->m_speed.y = 0;
}

void daPly_c::start_no_control_facing_camera()
{
    if (m_is_airborne != 0 || is_riding_shell(this)) {
        this->set_anim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    }
    this->m_angle.y = get_angle_to_camera(m_player_no);
    this->m_prev_angle.y = this->m_angle.y;
    m_state_step = PLAYER_NOCTRL_STEP_LAND;
    m_state_arg = 0;
    this->m_horz_speed = 0;
}

extern "C" {
void player_start_collect(daPly_c* player)
{
    player->end_metal();
    player->end_vanish();
    player->end_mega();
    player->end_fire();
    player->start_no_control_facing_camera();
}
}

void daPly_c::clear_no_control()
{
    if (m_is_no_control != 1)
        return;
    m_is_no_control = 0;
    this->md_cc_ac_pos_c.flags &= ~DCC_CHAR_PROJECTILE;
}

void daPly_c::disable_interaction()
{
    m_is_no_control = 1;
    md_cc_ac_pos_c.flags |= DCC_CHAR_PROJECTILE;
}

int daPly_c::is_in_no_control_kind(unsigned char h)
{
    if (!is_state(st_no_control))
        return 0;
    if (m_no_ctrl_kind != h)
        return 0;
    switch (h) {
        case PLAYER_NOCTRL_STAR_EXIT:
        case PLAYER_NOCTRL_KEY_EXIT: {
            unsigned char s = m_state_step;
            if (s == PLAYER_NOCTRL_STEP_STAR_EXIT)
                return 1;
        } break;
        case PLAYER_NOCTRL_WHITE_DOOR_STAR: {
            unsigned char s = m_state_step;
            if (s == PLAYER_NOCTRL_STEP_DOOR_REWARD)
                return 1;
        }
        case PLAYER_NOCTRL_STAR_STAY:
        case PLAYER_NOCTRL_COLLECT: {
            unsigned char s = m_state_step;
            if (s == PLAYER_NOCTRL_STEP_COLLECT_END
                || (unsigned char)(s + U8_BIAS(PLAYER_NOCTRL_STEP_OPEN_MESSAGE)) <= 1)
                return 1;
        } break;
        case PLAYER_NOCTRL_FACE_CAMERA: {
            unsigned char s = m_state_step;
            if (s == PLAYER_NOCTRL_STEP_STAND_AFTER_LANDING)
                return 1;
        } break;
        case PLAYER_NOCTRL_WATCH_EVENT: {
            unsigned char s = m_state_step;
            if ((unsigned char)(s + U8_BIAS(PLAYER_NOCTRL_STEP_HEAD_TURN)) <= 1)
                return 1;
        } break;
        case PLAYER_NOCTRL_WARP: {
            unsigned char s = m_state_step;
            if (s == PLAYER_NOCTRL_STEP_STAND)
                return 1;
        } break;
        case PLAYER_NOCTRL_ENTER_DOOR: {
            unsigned char s = m_state_step;
            if ((unsigned char)(s + U8_BIAS(PLAYER_NOCTRL_STEP_ENTER_DOOR_PUSH)) <= 1)
                return 1;
        } break;
        case PLAYER_NOCTRL_CHANGE_CAP: {
            unsigned char s = m_state_step;
            if (s == PLAYER_NOCTRL_STEP_CHANGE_CAP
                || (unsigned char)(s + U8_BIAS(PLAYER_NOCTRL_STEP_OPEN_MESSAGE)) <= 1)
                return 1;
        } break;
        case PLAYER_NOCTRL_BOO_CAGE: {
            unsigned char s = m_state_step;
            if ((unsigned char)(s + U8_BIAS(PLAYER_NOCTRL_STEP_BOO_CAGE_RISE)) <= 2)
                return 1;
        } break;
        case PLAYER_NOCTRL_ENTER_STAR_DOOR:
        case PLAYER_NOCTRL_WAIT_BEFORE_WALK: {
            unsigned char s = m_state_step;
            if ((unsigned char)(s + U8_BIAS(PLAYER_NOCTRL_STEP_WAIT_BEFORE_WALK)) <= 1)
                return 1;
        } break;
        case PLAYER_NOCTRL_UNLOCK_KEY_DOOR: {
            unsigned char s = m_state_step;
            if (s == PLAYER_NOCTRL_STEP_UNLOCK_KEY_DOOR)
                return 1;
        } break;
        case PLAYER_NOCTRL_MEGA_GROW: {
            unsigned char s = m_state_step;
            if (s == PLAYER_NOCTRL_STEP_MEGA_GROW)
                return 1;
        } break;
        case PLAYER_NOCTRL_UNLOCK_STAR_DOOR: {
            unsigned char s = m_state_step;
            if (s == PLAYER_NOCTRL_STEP_UNLOCK_STAR_DOOR)
                return 1;
        } break;
        case PLAYER_NOCTRL_PUT_CAP_BACK_ON: {
            unsigned char s = m_state_step;
            if ((unsigned char)(s + U8_BIAS(PLAYER_NOCTRL_STEP_PUT_CAP_ON_LAND)) <= 1)
                return 1;
        } break;
        case PLAYER_NOCTRL_CHARACTER_INTRO: {
            unsigned char s = m_state_step;
            if ((unsigned char)(s + U8_BIAS(PLAYER_NOCTRL_STEP_DOOR_REWARD)) <= 1)
                return 1;
        } break;
    }
    return 0;
}

int daPly_c::is_state_no_control()
{
    return this->is_state(st_no_control);
}

void daPly_c::finish_door_sequence()
{
    if (m_is_opening_big_door) {
        m_state_step = PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR;
        return;
    }
    this->change_state(st_walk);
}

void daPly_c::open_big_door()
{
    m_is_opening_big_door = 1;
}

int daPly_c::end_watch_event(unsigned char a)
{
    if (is_state(st_no_control)) {
        if (a == PLAYER_NOCTRL_FACE_CAMERA) {
            this->change_state(st_walk);
            return 1;
        }
        if (a == PLAYER_NOCTRL_WATCH_EVENT)
            m_state_step = PLAYER_NOCTRL_STEP_HEAD_TURN_END;
    }
    return 0;
}

int daPly_c::set_no_control_state(unsigned char a_, int b, unsigned char c_)
{
    int a = a_;
    u8 c = c_;

    u8 flag;

    if (this->is_state(st_dead_hit) || this->is_state(st_dead_pit))
        return 0;

    flag = 0;
    if (a <= PLAYER_NOCTRL_KEY_EXIT) {
        if (m_is_no_control != 0)
            return 0;
        flag = c;
    } else {
        if (m_is_no_control != 0) {
            if (c == 0)
                return 0;
        }
    }

    m_no_ctrl_kind = a;
    m_attach_offset_y = b;
    this->change_state(st_no_control);
    m_state_phase = flag;
    return 1;
}

int daPly_c::is_falling_out_of_level()
{
    if (is_state(st_dead_pit)) {
        if (m_state_step == PLAYER_DEATH_FELL_OUT)
            return 1;
    }
    return 0;
}

int daPly_c::jump_into_boo_cage(FxVec3& v_)
{
    FxVec3* v = &v_;
    if (m_is_airborne) {
        if (m_speed.y < 0)
            return 0;
    }
    if (!this->set_no_control_state(PLAYER_NOCTRL_BOO_CAGE, -1, 0))
        return 0;
    m_state_target = *v;
    m_angle.y = vec3_horz_angle(v, &m_pos) + DEG(180);
    return 1;
}

int daPly_c::try_talk_to_door(unsigned char a)
{
    if (this->is_state(st_walk) || this->is_state(s_state_wait) || this->is_state(st_on_wall)) {
        m_state_arg = a;
        this->set_no_control_state(PLAYER_NOCTRL_UNLOCK_STAR_DOOR, -1, 0);
        return 1;
    }
    return 0;
}

int daPly_c::is_opening_door_with_star()
{
    return this->is_in_no_control_kind(PLAYER_NOCTRL_UNLOCK_STAR_DOOR) || this->get_talk_state() > 0;
}

int daPly_c::try_talk_to_key_door()
{
    if (this->is_state(st_walk) || this->is_state(s_state_wait) || this->is_state(st_on_wall)) {
        this->set_no_control_state(PLAYER_NOCTRL_UNLOCK_KEY_DOOR, -1, 0);
        return 1;
    }
    return 0;
}

int daPly_c::is_unlocking_key_door()
{
    return this->is_in_no_control_kind(PLAYER_NOCTRL_UNLOCK_KEY_DOOR);
}

int daPly_c::try_enter_star_door(FxVec3& pos_, short kind)
{
    if (is_state(st_walk) || is_state(daPly_c::s_state_wait) || is_state(st_on_wall)) {
        if (this->set_no_control_state(PLAYER_NOCTRL_ENTER_STAR_DOOR, -1, 0)) {
            m_state_anchor = pos_;
            m_angle_x_speed = kind;
            m_state_arg = 0;
            static FxVec3 s_star_door_off(0, 0, FX32_CONST(100));
            vec3_rotate_y_and_translate(&m_state_target, &m_state_anchor, m_angle_x_speed, &s_star_door_off);
            m_angle.y = vec3_horz_angle(&pos_, &m_pos) + DEG(180);
            return 1;
        }
    }
    return 0;
}

int daPly_c::can_enter_door(unsigned char door)
{
    if (is_state(st_no_control)) {
        if (!(m_state_step == PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR && m_is_opening_big_door != 0))
            return 0;
    }
    if (is_state(st_walk) || is_state(daPly_c::s_state_wait) || is_state(st_no_control) || is_state(st_on_wall)) {
        if (m_obj_in_mouth != 0) {
            if (m_obj_in_mouth->on_yoshi_try_eat() == YOSHI_EAT_HOLD
                || m_obj_in_mouth->on_yoshi_try_eat() == YOSHI_EAT_PLAYER) {
                this->change_state(st_swallow);
            }
            return 0;
        }
        m_state_step = door;
        if (this->set_no_control_state(PLAYER_NOCTRL_ENTER_DOOR, -1, 1) != 0)
            return 1;
    }
    return 0;
}

void daPly_c::play_mamma_mia_sound()
{
    Audio::play_char_voice(m_character, NCS_SE_VO_MAMMAMIA, m_cam_space_pos);
}

int daPly_c::try_exit_white_door_with_star()
{
    if (is_state(st_no_control)) {
        if (m_state_step != PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR || m_is_opening_big_door == 0)
            return 0;
    }
    return this->set_no_control_state(PLAYER_NOCTRL_WHITE_DOOR_STAR, -1, 1) != 0;
}

int daPly_c::try_start_character_intro()
{
    if (this->is_state(st_no_control)) {
        if (this->m_state_step != PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR || this->m_is_opening_big_door == 0)
            return 0;
    }
    return this->set_no_control_state(PLAYER_NOCTRL_CHARACTER_INTRO, -1, 1) != 0;
}

int daPly_c::st_debug_fly_main()
{
    extern PadInputState g_controller_inputs[];
    extern PadSample g_pad_data[];
    u32 idx_value;
    u16 flags;

    m_horz_speed = 0;
    m_speed.y = 0;
    m_clsn_flags = 0;

    if (g_controller_inputs[g_active_player_slot].mag != 0) {
        m_prev_angle.y = m_desired_angle_y;
        m_horz_speed = scale_by_stick_mag(FX32_CONST(80), 0);
    }

    idx_value = g_active_player_slot;
    flags = g_controller_inputs[idx_value].held;
    if (flags & PLAYER_INPUT_JUMP) {
        m_pos.y += FX32_CONST(40);
    } else if (flags & PLAYER_INPUT_ATTACK) {
        m_pos.y -= FX32_CONST(40);
    }

    if (g_pad_data[idx_value].pressed & PAD_BUTTON_X) {
        this->change_state(st_walk);
    }

    advance_anims();
    return 1;
}

int daPly_c::st_debug_fly_init()
{
    disable_interaction();
    m_horz_speed = 0;
    m_speed.y = 0;
    m_vert_accel = 0;
    return 1;
}

extern "C" {
extern daPly_c::MachineState st_camera_zoom;
extern daPly_c::MachineState st_null;
}

int daPly_c::get_camera_zoom_state()
{
    if (is_state(st_camera_zoom))
        return CAMERA_ZOOM_STATE_ZOOM;
    if (is_state(st_null))
        return CAMERA_ZOOM_STATE_NULL;
    return 0;
}

void daPly_c::update_camera_mode()
{
    extern u8 g_controller_inputs_pressed[];
    extern dCamera_c* g_camera;
    u8 old;
    dCamera_c* h;

    if (m_is_no_control != 0)
        return;

    if (!IsVsMode() && !(g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE))
        return;

    if (g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_CAMERA_VIEW) {
        old = m_use_far_camera;
        h = g_camera;
        (m_use_far_camera)++;

        if (m_use_far_camera > CAMERA_VIEW_ZOOM) {
            m_use_far_camera = 0;
        }

        switch (m_use_far_camera) {
            case CAMERA_VIEW_FAR:
                if (h->zoom_out(m_player_no) != 0)
                    break;
                m_use_far_camera = CAMERA_VIEW_ZOOM;
            case CAMERA_VIEW_ZOOM:
                if (m_is_mega == 0) {
                    if (!IsVsMode()) {
                        if (is_state(st_walk) || is_state(st_on_wall) || is_state(daPly_c::s_state_wait)) {
                            m_state_flags |= PLAYER_SF_CAMERA_ZOOM;
                            break;
                        }
                    }
                }
                if (old == 0) {
                    sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
                    m_use_far_camera = old;
                    break;
                }
                m_use_far_camera = 0;
            case CAMERA_VIEW_NEAR:
                h->zoom_in(m_player_no);
                if ((u16)(m_state_flags & PLAYER_SF_CAMERA_ZOOM) || is_state(st_camera_zoom)) {
                    m_use_far_camera = CAMERA_VIEW_ZOOM;
                }
                break;
            default:
                m_use_far_camera = 0;
                h->zoom_in(m_player_no);
                break;
        }
    }

    if (is_state(st_walk))
        return;
    if (is_state(daPly_c::s_state_wait))
        return;
    if (is_state(st_on_wall))
        return;
    if (is_state(st_camera_zoom))
        return;
    if (is_state(st_null))
        return;

    if ((u16)(m_state_flags & PLAYER_SF_CAMERA_ZOOM)) {
        m_state_flags &= ~PLAYER_SF_CAMERA_ZOOM;
    }
}

void daPly_c::try_enter_camera_zoom_state()
{
    unsigned short v = (unsigned short)(m_state_flags & PLAYER_SF_CAMERA_ZOOM);
    if (v == 0)
        return;
    change_state(st_camera_zoom);
}

s32 daPly_c::st_null_cleanup()
{
    return 1;
}

s32 daPly_c::st_null_main()
{
    return 1;
}

int daPly_c::st_null_init()
{
    return 1;
}

int daPly_c::st_camera_zoom_cleanup()
{
    m_state_flags &= ~PLAYER_SF_CAMERA_ZOOM;
    m_use_far_camera = 0;
    return 1;
}

int daPly_c::try_enter_ending_from_zoom()
{
    short ang;
    short angle;
    if (m_surface_type == SURFACE_TYPE_LIGHT_BEAM && count_stars() >= LIGHT_BEAM_MIN_STARS) {
        ang = m_head_rot[2];
        angle = get_angle_to_camera(m_player_no);
        if (ang <= DEG(39.375) && angle >= -DEG(22.5) && angle <= DEG(22.5)) {
            load_level(SUBLEVEL_HABATAKE, 0, 1, 0, HABATAKE_RETURN_ENTRANCE);
            dScene_c::set_and_stop_color_fader();
            g_scene_color_fader.color = GX_RGB(31, 31, 31);
            sound_play_bank2_2_d(NCS_SE_SYS_DECIDE);
            return 1;
        }
    }
    return 0;
}

int daPly_c::st_camera_zoom_main()
{
    extern unsigned short g_controller_inputs_pressed;
    if (g_next_sublevel < 0) {
        if ((unsigned short)(m_state_flags & PLAYER_SF_CAMERA_ZOOM) == 0) {
            this->change_state(st_walk);
            dExtFrameCtrl_c& anim
                    = *m_models.m_body_models[get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)];
            anim.curr_frame = 0;
            m_prev_angle.y = m_angle.y;
            return 1;
        }
        if (m_is_airborne) {
            m_state_flags &= ~PLAYER_SF_CAMERA_ZOOM;
        }
        look_at_camera();
        if (g_controller_inputs[g_active_player_slot].pressed
            & (PLAYER_INPUT_CAMERA_VIEW | PLAYER_INPUT_DASH | PLAYER_INPUT_CROUCH | PLAYER_INPUT_CAM_LEFT
               | PLAYER_INPUT_CAM_RIGHT | PLAYER_INPUT_JUMP | PLAYER_INPUT_ATTACK)) {
            m_state_flags &= ~PLAYER_SF_CAMERA_ZOOM;
        }
        try_enter_ending_from_zoom();
    }
    advance_anims();
    return 1;
}

void daPly_c::look_at_camera()
{
    extern dCamera_c* g_camera;
    s16 head_pitch = DEG(90);
    int ang;
    int clamped_angle;
    if (m_player_no == g_local_player_id) {
        head_pitch -= g_camera->m_angle_x;
    }
    ang = (short)((m_angle.y - get_angle_to_camera(m_player_no)) + DEG(180));
    clamped_angle = ang;
    if (clamped_angle < -0x2aaa)
        clamped_angle = -0x2aaa;
    if (clamped_angle > 0x2aaa)
        clamped_angle = 0x2aaa;
    m_head_rot[1] = (short)FX_MUL(clamped_angle, FX32_CONST(0.75));
    m_head_rot[2] = (short)FX_MUL(head_pitch, FX32_CONST(0.75));
    m_head_rot_mode = HEAD_ROT_SET;
}

int daPly_c::st_camera_zoom_init()
{
    extern dCamera_c* g_camera;
    m_horz_speed = 0;
    m_speed.y = 0;
    dCamera_c* cam = g_camera;
    int pid = m_player_no;
    cam->zoom_in(pid);
    cam->set_camera_zoom_state(m_player_no);
    this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    g_camera_zoom_unused_flag = 0;
    return 1;
}

void daPly_c::clear_climb_collider()
{
    m_climb_clsn = 0;
    md_cc_ac_pos_c.flags &= ~DCC_CHAR_PROJECTILE;
    md_cc_ac_pos_c.flags |= DCC_CHAR_BODY;
    init_body_clsn();
}

int daPly_c::start_climb(dCc_c* clsn)
{
    if (is_state(st_walk) != 0 || m_climb_cooldown != 0 || is_riding_shell(this) || m_climb_clsn != 0
        || is_holding_object(this) || m_is_taking_damage != 0 || m_is_no_control != 0 || m_is_underwater != 0
        || m_is_mega != 0)
        return 0;

    if (is_in_air() != 0 || is_being_shot_out_of_cannon() != 0 || is_state(st_dive) != 0
        || is_state(st_stomach_slide) != 0 || is_flying() != 0) {
        if (is_state(st_fall) != 0) {
            if (was_state(&st_climb) != 0)
                return 0;
        }

        if (clsn->flags & DCC_PLAYER)
            return 0;

        {
            FxVec3& pos = clsn->get_pos();
            if (m_pos.y - pos.y < -FX32_CONST(100))
                m_pos.y = pos.y - FX32_CONST(100);
        }

        m_climb_clsn = clsn;
        change_state(st_climb);
        return 1;
    }
    return 0;
}

int daPly_c::st_headstand_main()
{
    extern PadInputState g_controller_inputs[];
    FxVec3& r = m_climb_clsn->get_pos();
    m_pos.x = r.x;
    m_pos.z = r.z;
    m_pos.y = r.y + m_climb_clsn->height;

    u8 st = m_state_step;
    switch (st) {
        case HEADSTAND_STEP_START:
            if (this->finished_anim()) {
                this->set_anim(PLAYER_ANIM_HANDSTAND_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                m_state_step = HEADSTAND_STEP_WAIT;
            }
            break;
        case HEADSTAND_STEP_WAIT: {
            s16 val = g_controller_inputs[g_active_player_slot].ny;
            u16 mag = g_controller_inputs[g_active_player_slot].held;
            if (val > FX32_CONST(0.125)) {
                this->set_anim(PLAYER_ANIM_HANDSTAND_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                m_state_step = HEADSTAND_STEP_END;
            }
            update_climb_turn(mag);
            m_angle.y += m_angle_y_speed;
            if (g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_JUMP) {
                m_prev_angle.y = m_angle.y;
                this->change_state(st_headstand_jump);
                return 1;
            }
            break;
        }
        case HEADSTAND_STEP_END:
            if (this->finished_anim()) {
                this->change_state(st_climb);
            }
            break;
    }

    advance_anims();
    return 1;
}

int daPly_c::st_headstand_init()
{
    extern dCamera_c* g_camera;
    this->set_anim(PLAYER_ANIM_HANDSTAND_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = HEADSTAND_STEP_START;
    m_vert_accel = 0;
    m_horz_speed = 0;
    m_speed.y = 0;
    g_camera->set_headstand_state(m_player_no);
    m_hide_shadow = 1;
    return 1;
}

int daPly_c::play_climb_step_sound()
{
    int a = is_anim(PLAYER_ANIM_TREE_CLIMB);
    if (a == 0)
        return a;
    dExtFrameCtrl_c& anim
            = *m_models.m_body_models[get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)];
    if ((int)((unsigned int)(anim.curr_frame << 4) >> 0x10) < 8) {
        unsigned char f = m_state_arg;
        if (f != 0)
            return f;
        if (m_climb_clsn->flags & DCC_TREE)
            Audio::play_bank0(NCS_SE_PT_TREE_UP, m_cam_space_pos);
        else
            Audio::play_bank0(NCS_SE_PT_POLE_UP, m_cam_space_pos);
        m_state_arg = 1;
        return 1;
    }
    m_state_arg = 0;
    return 0;
}

int daPly_c::play_climb_slide_sound()
{
    int v = m_angle_y_speed / 16;
    if (v >= 0x100)
        v = 0x100;
    int code = NCS_SE_PL_POLEDOWN;
    if (m_climb_clsn->flags & DCC_TREE)
        code = NCS_SE_PL_TREE_DOWN;
    int r = sound_keep_looping_at_with_pitch(
            m_looping_sound_handle, 0, code, NCS_SEQARC_SCENE, v, &m_cam_space_pos, 0
    );
    m_looping_sound_handle = r;
    return r;
}

void daPly_c::spawn_climb_slide_particle()
{
    dCc_c* r1 = m_climb_clsn;
    if ((r1->flags & DCC_TREE) == 0)
        return;
    if ((r1->height >> 2) > m_attach_offset_y)
        return;
    FxVec3 v(m_pos.x, m_pos.y + FX32_CONST(50), m_pos.z);
    unsigned int id;
    switch (g_current_sublevel) {
        case SUBLEVEL_SNOW_LAND:
        case SUBLEVEL_SNOW_MT:
            id = PTCL_CLIMB_TREE_SNOW;
            break;
        case SUBLEVEL_BOMBHEI_MAP:
            id = PTCL_CLIMB_TREE_BOMBHEI;
            break;
        case SUBLEVEL_DESERT_LAND:
            return;
        default:
            id = PTCL_CLIMB_TREE;
            break;
    }
    m_particle1 = ParticleFx::EffectSystem::New(m_particle1, id, v.x, v.y, v.z, 0, 0);
}

int daPly_c::st_climb_cleanup()
{
    if (m_requested_state != &st_climb && m_requested_state != &st_headstand) {
        clear_climb_collider();
        m_climb_cooldown = CLIMB_COOLDOWN_FRAMES;
    }
    m_jump_combo_timer = 0;
    return 1;
}

int daPly_c::st_climb_main()
{
    extern dCamera_c* g_camera;
    extern PadInputState g_controller_inputs[];
    FxVec3 pos;
    FxVec3 off;

    m_peak_y = m_pos.y;

    {
        FxVec3& cursor = m_climb_clsn->get_pos();
        pos.x = cursor.x;
        pos.y = cursor.y;
        pos.z = cursor.z;
    }
    if (create_param == PLAYER_CHAR_WARIO) {
        off.y = 0;
        off.x = 0;
        off.z = -FX32_CONST(16);
        vec3_rotate_y_and_translate(&pos, &m_climb_clsn->get_pos(), m_angle.y, &off);
    }
    m_pos.x = pos.x;
    m_pos.z = pos.z;

    {
        dCamera_c* cam = g_camera;
        if (m_climb_clsn->flags & DCC_TREE) {
            cam->set_climb_state(m_player_no);
        } else {
            s32 v = FX_MUL(m_climb_clsn->height, FX32_CONST(0.7));
            if (v <= m_attach_offset_y) {
                cam->set_climb_state(m_player_no);
            } else {
                cam->set_climb_low_state(m_player_no);
            }
        }
    }

    switch (m_state_step) {
        case PLAYER_CLIMB_STEP_GRAB:
            approach_angle(&this->m_angle_y_speed, 0, 8, DEG(45), DEG(2.8125));
            if (finished_anim()) {
                this->set_anim(PLAYER_ANIM_TREE_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                m_state_step = PLAYER_CLIMB_STEP_HOLD;
            }
            break;

        case PLAYER_CLIMB_STEP_HOLD: {
            s16 v;
            u16 flags_e = g_controller_inputs[g_active_player_slot].pressed;
            u16 flags_c = g_controller_inputs[g_active_player_slot].held;
            if (flags_e & PLAYER_INPUT_CROUCH) {
                s16 ang = (s16)(m_angle.y + DEG(180));
                s32 t = (u16)ang;
                s32 ti = (t >> 4) * 2;
                s16 cosv = FX_SinCosTable_[ti];
                m_pos.x += FX_MUL(cosv, FX32_CONST(100));
                s16 sinv = FX_SinCosTable_[ti + 1];
                m_pos.z += FX_MUL(sinv, FX32_CONST(100));
                this->change_state(st_fall);
                return 1;
            }

            {
                v = g_controller_inputs[g_active_player_slot].ny;
                if (v < -FX32_CONST(0.25)) {
                    play_climb_step_sound();
                    m_angle_y_speed = 0;
                    approach_linear(this->m_angle.y, get_angle_to_camera(m_player_no), DEG(2.8125));
                    if (m_climb_clsn->height <= m_attach_offset_y) {
                        if ((m_climb_clsn->flags & DCC_HANDSTAND) && m_speed.y == 0
                            && g_controller_inputs[g_active_player_slot].ny < -FX32_CONST(0.75)
                            && m_state_work == 1) {
                            this->change_state(st_headstand);
                        }
                        m_attach_offset_y = m_climb_clsn->height;
                        m_speed.y = 0;
                    } else {
                        s32 mag;
                        if (g_controller_inputs[g_active_player_slot].touching == 0) {
                            mag = (g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_DASH)
                                    ? FX32_CONST(12)
                                    : FX32_CONST(6.3984);
                        } else {
                            mag = FX32_CONST(12);
                        }
                        s16 av = g_controller_inputs[g_active_player_slot].ny;
                        if (av < 0)
                            av = -av;
                        s32 fx = FX_MUL(mag, av);
                        add_clamped(&this->m_speed.y, FX32_CONST(0.5), fx);
                        this->set_anim(PLAYER_ANIM_TREE_CLIMB, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                        s32 fx2 = FX_MUL(fx, FX32_CONST(0.3125));
                        if (fx2 >= FX32_CONST(4))
                            fx2 = FX32_CONST(4);
                        {
                            dExtFrameCtrl_c& anim
                                    = *m_models.m_body_models[get_body_model_id((u8)create_param, 0)];
                            anim.speed = fx2;
                        }
                        m_state_work = 0;
                    }
                } else if (v > FX32_CONST(0.125)) {
                    play_climb_slide_sound();
                    m_state_timer = CLIMB_TIMER_FRAMES;
                    {
                        s32 mag;
                        if (g_controller_inputs[g_active_player_slot].touching == 0) {
                            mag = (g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_DASH)
                                    ? FX32_CONST(30)
                                    : FX32_CONST(15.996);
                        } else {
                            mag = FX32_CONST(30);
                        }
                        s16 val = g_controller_inputs[g_active_player_slot].ny;
                        s32 fx = FX_MUL(mag, val);
                        add_clamped(&this->m_speed.y, -FX32_CONST(0.5), fx);
                    }
                    m_angle_y_speed -= 0x40;
                    {
                        s16 av = g_controller_inputs[g_active_player_slot].ny;
                        if (av < 0)
                            av = -av;
                        if (m_angle_y_speed <= av)
                            av = m_angle_y_speed;
                        m_angle_y_speed = av;
                    }
                    if (!is_anim(PLAYER_ANIM_TREE_POSE)) {
                        this->set_anim(PLAYER_ANIM_TREE_POSE, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                    }
                    if (m_attach_offset_y < -FX32_CONST(100)) {
                        this->change_state(st_fall);
                        return 1;
                    }
                } else {
                    m_state_timer = CLIMB_TIMER_FRAMES;
                    m_speed.y = 0;
                    update_climb_turn(flags_c);
                    if (!is_anim(PLAYER_ANIM_TREE_WAIT)) {
                        this->set_anim(PLAYER_ANIM_TREE_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                    }
                }
            }
            if (m_is_airborne == 0) {
                this->change_state(st_walk);
                return 1;
            }
            if (g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_JUMP) {
                m_prev_angle.y = m_angle.y;
                this->change_state(st_climb_jump);
                return 1;
            }
            break;
        }

        default:
            break;
    }

    {
        s32 y = m_climb_clsn->get_pos().y;
        if ((m_pos.y - y) < -FX32_CONST(100)) {
            m_pos.y = y - FX32_CONST(100);
        }
    }
    if (m_attach_offset_y < -FX32_CONST(100)) {
        m_attach_offset_y = -FX32_CONST(100);
    }
    {
        s32 t2 = m_climb_clsn->height;
        if (t2 <= m_attach_offset_y) {
            m_attach_offset_y = t2;
        }
    }
    if (m_jump_combo_timer != 0 || (m_speed.y != 0 && m_state_step == PLAYER_CLIMB_STEP_HOLD)) {
        spawn_climb_slide_particle();
    }
    {
        s16* angle_y = &this->m_angle.y;
        *angle_y = (s16)(*angle_y + m_angle_y_speed);
    }
    {
        s32* attach_offset_y = &this->m_attach_offset_y;
        *attach_offset_y += m_speed.y;
    }
    if (push_apart_climbing_players()) {
        return 1;
    }
    {
        m_pos.y = m_attach_offset_y + m_climb_clsn->get_pos().y;
    }
    if (g_controller_inputs[g_active_player_slot].ny == 0) {
        m_state_work = 1;
    }
    advance_anims();
    return 1;
}

int daPly_c::st_climb_init()
{
    release_held_actor();

    md_cc_ac_pos_c.flags |= DCC_CHAR_PROJECTILE;
    md_cc_ac_pos_c.flags &= ~DCC_CHAR_BODY;

    if (m_horz_speed <= FX32_CONST(10)) {
        m_angle_y_speed = 0;
        this->set_anim(PLAYER_ANIM_TREE_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        m_state_step = PLAYER_CLIMB_STEP_HOLD;
    } else {
        int val = m_horz_speed / 16;
        m_angle_y_speed = (short)val;
        if (m_angle_y_speed >= DEG(67.5))
            m_angle_y_speed = DEG(67.5);
        this->set_anim(PLAYER_ANIM_TREE_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        m_state_step = PLAYER_CLIMB_STEP_GRAB;
    }

    FxVec3& res = m_climb_clsn->get_pos();

    m_pos.x = res.x;
    m_pos.z = res.z;
    m_attach_offset_y = m_pos.y - res.y;
    m_vert_accel = 0;
    m_horz_speed = 0;
    m_speed.y = 0;

    Audio::play_char_voice(m_character, NCS_SE_VO_HOLD_TREE, m_cam_space_pos);

    m_state_work = 0;
    m_walk_timer = CLIMB_WALK_TIMER_FRAMES;
    this->md_cc_ac_pos_c.height = FX32_CONST(90);
    m_hide_shadow = 1;

    {
        dCc_c* b = m_climb_clsn;
        if (b->flags & DCC_TREE) {
            if ((b->height >> 2) <= this->m_attach_offset_y) {
                if (was_state(&st_headstand) == 0) {
                    m_jump_combo_timer = 15;
                }
            }
        }
    }
    return 1;
}

#define LA(cursor) ((int)(cursor))

int daPly_c::push_apart_climbing_players()
{
    daPly_c* o;
    int amt;
    int ca8;
    int* cursor;
    int t;

    if (md_cc_ac_pos_c.other_owner == 0)
        return 0;
    if ((md_cc_ac_pos_c.hit_flags & DCC_PLAYER) == 0)
        return 0;
    o = (daPly_c*)dActor_c::find_with_id(md_cc_ac_pos_c.other_owner);
    if (o == 0 || o == this)
        return 0;
    if (!is_player_actor(o))
        return 0;
    if (m_climb_clsn == 0 || o->m_climb_clsn == 0)
        return 0;
    if (try_fall_off_climb() != 0 || o->try_fall_off_climb() != 0)
        return 1;
    ca8 = m_speed.y;
    amt = md_cc_ac_pos_c.pushback.y;
    if (ca8 == 0 || o->m_speed.y == 0)
        amt = amt * 2;
    if (ca8 != 0) {
        cursor = &m_attach_offset_y;
        *cursor += amt * 2;
        m_angle_y_speed = 0;
        m_speed.y = 0;
    }
    if (o->m_speed.y != 0) {
        cursor = (int*)LA(&o->m_attach_offset_y);
        *cursor -= amt * 2;
        o->m_angle_y_speed = 0;
        t = o->m_speed.z;
        o->m_speed.y = 0;
        o->m_speed.z = t;
    }
    return 0;
}

#undef LA

int daPly_c::try_fall_off_climb()
{
    if (m_walk_timer == 0)
        return 0;
    change_state(st_fall);
    return 1;
}

void daPly_c::update_climb_turn(unsigned short)
{
    int idx_value = g_active_player_slot * CONTROLLER_INPUT_STRIDE;
    s16 curval = *(s16*)((int)&m_angle_y_speed);
    *(s16*)((int)&m_angle_y_speed)
            = curval + (s16)FX_MUL(*(s16*)((char*)&g_controller_inputs[0].nx + idx_value), FX32_CONST(0.03125));
    {
        s16 tv2 = *(s16*)((char*)&g_controller_inputs[0].nx + idx_value);
        {
            s16 av = tv2;
            if (av < 0)
                av = (s16)(-av);
            {
                int mag32 = FX_MUL(av, FX32_CONST(0.28125));
                s16 mag = (s16)mag32;
                s16 nmag = (s16)(-mag);
                s16 cur2 = m_angle_y_speed;
                s16 outcome;
                if (cur2 < nmag)
                    outcome = nmag;
                else {
                    if (cur2 <= mag)
                        mag = cur2;
                    outcome = mag;
                }
                m_angle_y_speed = outcome;
            }
        }
    }
}

extern "C" {
extern daPly_c::MachineState st_shell;
}

int daPly_c::is_on_shell()
{
    if (is_state(st_shell))
        return 1;
    m_riding_shell = 0;
    return 0;
}

int daPly_c::start_shell_ride(daShl_c* shell)
{
    if (this->m_riding_shell != 0)
        return 0;
    if (this->m_is_metal != 0 || this->m_is_vanish != 0) {
        this->end_vanish();
        this->end_metal();
    }
    if (this->m_is_fire != 0)
        this->end_fire();
    this->m_riding_shell = shell;
    this->change_state(st_shell);
    return 1;
}

void daPly_c::leave_shell_ride()
{
    if (m_riding_shell == 0)
        return;
    st_shell_cleanup();
    change_state(st_walk);
}

int daPly_c::st_shell_cleanup()
{
    daShl_c* cursor = m_riding_shell;
    if (cursor != 0) {
        cursor->m_carrier = 0;
        m_riding_shell = 0;
        m_pos.y += FX32_CONST(70);
        m_is_airborne = 1;
        m_land_sound_played = 0;
        end_state_music(NCS_BGM_MUTEKI);
    }
    return 1;
}

int daPly_c::st_shell_main()
{
    extern PadInputState g_controller_inputs[];
    int flag = 0;
    dBgPi* res;

    if (d_bg_ch_actr_is_on_ceiling(&m_mesh_clsn)) {
        flag = 1;
        res = (dBgPi*)d_bg_ch_actr_get_under_result(&m_mesh_clsn);
        if (res->get_clsn_id() != -1) {
            dActor_c* a = dActor_c::find_with_id(res->get_clsn_id());
            if (a) {
                if (is_actor_id(a, da_ply_actor_hatena_block) || is_actor_id(a, da_ply_actor_item_block)) {
                    ((TerrainContactEvent*)&m_mesh_clsn)->notify_ceiling_hit_from_underneath(this);
                    flag = 0;
                }
            }
        }
    }

    if (m_mesh_clsn.is_on_wall()) {
        int ang = CoreLib::atan2(m_wall_normal.x, m_wall_normal.z);
        if (angle_delta(ang, m_prev_angle.y) > DEG(135)) {
            if (m_mesh_clsn.get_wall_result()->surface.clps.get_floor_class() != FLOOR_CLASS_GRIPPY_A) {
                flag = 1;
            }
        }
    }

    if (flag) {
        start_wall_bonk((s16)(m_angle.y + DEG(180)));
        return 1;
    }

    if (m_state_step == 0) {
        s16 target;
        int accel;
        if (g_controller_inputs[g_active_player_slot].mag != 0) {
            target = m_desired_angle_y;
            accel = FX32_CONST(64);
        } else {
            target = m_angle.y;
            accel = FX32_CONST(24);
        }
        s16 angle_save = m_prev_angle.y;
        approach_angle(&m_prev_angle.y, target, 8, DEG(11.25), DEG(1.40625));
        m_angle.y = m_prev_angle.y;
        update_shell_lean(angle_save);
        {
            int spd = m_horz_speed;
            int step = FX32_CONST(1.0625);
            if (spd > 0)
                step = FX32_CONST(0.375);
            approach_linear(m_horz_speed, accel, step);
        }
        apply_slope_accel();
        if (m_is_airborne != 0) {
            m_state_step++;
            m_is_airborne = 1;
            m_land_sound_played = 0;
        }
        {
            if (g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_JUMP) {
                m_state_step++;
                m_speed.y = (m_horz_speed >> 2) + FX32_CONST(42);
                m_is_airborne = 1;
                m_land_sound_played = 0;
                play_jump_sound(0);
                return 1;
            } else if (g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_CROUCH) {
                if (has_swallowable_mouth_obj()) {
                    this->change_state(st_swallow);
                } else {
                    m_state_step = 0;
                    this->change_state(st_crouch);
                }
                return 1;
            }
        }
    } else {
        if (m_is_airborne == 0) {
            m_state_step = 0;
            m_head_rot[2] = DEG(22.5);
            m_spine_rot[2] = m_head_rot[2];
        } else {
            m_head_rot[2] = 0;
            m_spine_rot[2] = m_head_rot[2];
            update_air_movement(FX32_CONST(1.5), FX32_CONST(0.5));
            m_vert_accel = -FX32_CONST(4);
            m_terminal_velocity = -FX32_CONST(75);
            if (m_speed.y >= 0) {
                m_vert_accel = -FX32_CONST(8);
                if (g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_JUMP) {
                    m_vert_accel = -FX32_CONST(3.25);
                }
            } else {
                if ((g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_JUMP)
                    && m_has_wings != 0) {
                    m_vert_accel = -FX32_CONST(2);
                    m_terminal_velocity = -FX32_CONST(37.5);
                }
            }
        }
    }

    if (this->finished_anim() && this->is_anim(PLAYER_ANIM_RIDE_START)) {
        this->set_anim(PLAYER_ANIM_RIDE, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    advance_anims();
    return 1;
}

void daPly_c::update_shell_lean(int angle)
{
    s16 v, w;
    int delta;
    int third;
    delta = angle - m_prev_angle.y;
    third = m_horz_speed / 12;
    v = (s16)FX_MUL(delta, third);
    if (v < -DEG(33.75))
        v = -DEG(33.75);
    else if (v > DEG(33.75))
        v = DEG(33.75);
    approach_angle(&m_spine_rot[1], v, 8, DEG(2.8125), 0x20);
    m_head_rot[0] = -m_spine_rot[1];
    m_angle.z = m_spine_rot[1];
    w = (s16)FX_MUL(m_horz_speed, FX32_CONST(0.0415));
    if (w < 0)
        w = 0;
    else if (w > FX32_CONST(1))
        w = FX32_CONST(1);
    approach_angle(&m_spine_rot[2], w, 8, DEG(2.8125), 0x20);
    m_head_rot_mode = HEAD_ROT_ADD;
    m_model_offset_y = FX32_CONST(70);
}

int daPly_c::st_shell_init()
{
    release_held_actor();
    this->set_anim(PLAYER_ANIM_RIDE_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = 0;
    start_state_music(NCS_BGM_MUTEKI);
    return 1;
}

int daPly_c::st_hurt_water_main()
{
    if (update_swim_health())
        return 1;
    approach_linear(m_horz_speed, 0, FX32_CONST(0.5));
    int t = get_water_idle_vert_speed();
    approach_linear(m_speed.y, t, FX32_CONST(0.5));
    if (this->finished_anim()) {
        if ((m_state_step & 1) == 0) {
            m_prev_angle.y = m_prev_angle.y + DEG(180);
            m_angle.y = m_prev_angle.y;
        }
        if (this->get_health()) {
            if (m_is_metal == 0)
                this->change_state(st_swim);
            else
                this->change_state(st_metal_water_ground);
            m_is_taking_damage = 0;
            if (m_hurt_damage)
                m_invincible_timer = HURT_INVINCIBLE_FRAMES;
        } else {
            die(PLAYER_DEATH_DROWNED);
            return 1;
        }
    }
    int lim = g_water_height - FX32_CONST(80);
    if (m_pos.y >= lim && (m_clsn_flags & PLAYER_CLSN_GROUND) == 0) {
        if (m_speed.y >= 0) {
            m_pos.y = lim;
            m_speed.y = 0;
        }
    }
    update_water_camera();
    advance_anims();
    return 1;
}

int daPly_c::st_hurt_water_init()
{
    extern dCamera_c* g_camera;
    unsigned a = s_hurt_water_anims[m_state_step & 1];
    this->set_anim(a, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_work = 0;
    m_state_arg = 0;
    m_vert_accel = 0;
    m_terminal_velocity = -FX32_CONST(12);
    m_speed.y = FX32_CONST(16);
    m_is_taking_damage = 1;
    if (m_hurt_damage) {
        int b = m_state_step & HURT_SOURCE_MASK;
        if (b == 0 || b == HURT_SOURCE_EFFECT) {
            blow_off_cap();
            drop_star();
        }
    }
    g_camera->start_roll_shake();
    return 1;
}

int daPly_c::st_metal_water_water_main()
{
    extern struct StickWordsView g_controller_inputs_mag[];
    u32 f;
    int v;
    int lim;
    int py;

    if (update_swim_health() != 0)
        return 1;
    f = m_is_metal;
    if (f == 0 && m_is_mega == 0) {
        this->change_state(st_swim);
        return 1;
    }
    if (f != 0)
        ((TerrainContactEvent*)&m_mesh_clsn)->notify_ceiling_hit_from_underneath(this);

    if (m_state_work == 0) {
        v = 0;
        if (g_controller_inputs_mag[g_active_player_slot].magnitude != 0) {
            v = scale_by_stick_mag(FX32_CONST(20), FX32_CONST(1.0));
            approach_angle(&m_prev_angle.y, m_desired_angle_y, 0x20, DEG(22.5), 0x10);
        }
        m_angle.y = m_prev_angle.y;
        approach_linear(m_horz_speed, v, FX32_CONST(0.25));
        py = m_pos.y;
        lim = py + FX32_CONST(70);
        if (m_is_mega != 0)
            lim = py + FX32_CONST(210);
        if (g_water_height > lim) {
            m_vert_accel = -FX32_CONST(1.5);
            m_terminal_velocity = -FX32_CONST(20);
        } else {
            m_vert_accel = -FX32_CONST(4);
            m_terminal_velocity = -FX32_CONST(75);
        }
        if (m_is_airborne == 0) {
            Audio::play_bank0(NCS_SE_PT_METAL_LAND_W, m_cam_space_pos);
            FxVec3 pos = m_pos;
            if (m_is_mega != 0) {
                pos.y += FX32_CONST(25);
                ParticleFx::EffectSystem::new_simple(PTCL_MEGA_GROUND_PUFF_WATER, pos.x, pos.y, pos.z);
            } else {
                pos.y += FX32_CONST(50);
                ParticleFx::EffectSystem::new_simple(PTCL_METAL_LAND_PUFF, pos.x, pos.y, pos.z);
            }
            if (g_controller_inputs_mag[g_active_player_slot].magnitude != 0) {
                this->change_state(st_metal_water_ground);
            } else {
                m_horz_speed = 0;
                if (m_state_step != 0)
                    this->set_anim(PLAYER_ANIM_JMPED, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                else
                    this->set_anim(PLAYER_ANIM_LAEND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                m_state_work = 1;
            }
        }
    } else {
        if (finished_anim() != 0) {
            this->change_state(st_metal_water_ground);
            return 1;
        }
    }
    advance_anims();
    return 1;
}

int daPly_c::st_metal_water_water_init()
{
    m_is_in_air_state = 1;
    m_is_underwater = 1;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    if (m_state_step == 0) {
        set_vert_speed_by_char_factor(FX32_CONST(32));
        this->set_anim(PLAYER_ANIM_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    } else {
        this->set_anim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    }
    Audio::play_bank0(NCS_SE_PT_METAL_JUMP_W, m_cam_space_pos);
    m_state_work = 0;
    return 1;
}

int daPly_c::st_metal_water_ground_main()
{
    extern PadInputState g_controller_inputs[];
    if (update_swim_health())
        return 1;
    int is_mega = m_is_mega;
    if ((g_water_height - FX32_CONST(80)) < (m_pos.y - FX32_CONST(10))) {
        m_is_underwater = 0;
        this->change_state(st_walk);
        return 1;
    }
    if (g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_JUMP) {
        m_state_step = 0;
        this->change_state(st_metal_water_water);
        return 1;
    }
    if (m_is_airborne != 0 && (m_pos.y - m_ground_y) >= FX32_CONST(50)) {
        m_state_step = 1;
        this->change_state(st_metal_water_water);
        return 1;
    }
    if (m_is_metal == 0 && is_mega == 0) {
        this->change_state(st_swim);
        return 1;
    }
    (this)->update_mega_water_surface_effect();
    int approach = 0;
    if (g_controller_inputs[g_active_player_slot].mag != 0) {
        approach_angle(&m_prev_angle.y, m_desired_angle_y, 8, DEG(22.5), DEG(0.703125));
        approach = scale_by_stick_mag(FX32_CONST(20), FX32_CONST(1.0));
    }
    approach_linear(m_horz_speed, approach, FX32_ONE);
    m_angle.y = m_prev_angle.y;
    if (m_is_mega != 0) {
        if (m_horz_speed == 0) {
            this->set_anim(PLAYER_ANIM_SU_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        } else if (this->is_anim(PLAYER_ANIM_SU_WAIT) != 0) {
            this->set_anim(PLAYER_ANIM_SU_WALK_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        } else if (this->is_anim(PLAYER_ANIM_SU_WALK_START) != 0) {
            if (this->finished_anim() != 0) {
                this->set_anim(
                        PLAYER_ANIM_SU_WALK,
                        PLAYER_ANIM_FLAG_LOOP,
                        g_controller_inputs[g_active_player_slot].mag * 2,
                        0
                );
            }
        } else if (this->is_anim(PLAYER_ANIM_SU_WALK_START) == 0) {
            int v = g_controller_inputs[g_active_player_slot].mag;
            if (v != 0) {
                this->set_anim(PLAYER_ANIM_SU_WALK, PLAYER_ANIM_FLAG_LOOP, v * 2, 0);
                spawn_mega_footstep();
            } else {
                this->set_anim(PLAYER_ANIM_SU_WALK_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            }
        }
    } else if (m_horz_speed == 0) {
        this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    } else {
        this->set_anim(PLAYER_ANIM_WALK, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        int anim_speed = (int)((((long long)m_horz_speed << 9) + 0x800) >> 12);
        if (anim_speed < FX32_CONST(0.25))
            anim_speed = FX32_CONST(0.25);
        dExtFrameCtrl_c& anim
                = *m_models.m_body_models[this->get_body_model_id((unsigned char)create_param, 0)];
        anim.speed = anim_speed;
        if (m_models.m_body_models[this->get_body_model_id((unsigned char)create_param, 0)]->will_hit_frame(
                    PLY_FOOTSTEP_FRAME_A
            ) != 0
            || m_models.m_body_models[this->get_body_model_id((unsigned char)create_param, 0)]
                            ->will_hit_frame(PLY_FOOTSTEP_FRAME_B)
                    != 0) {
            sound_play_at_with_pitch(
                    NCS_SEQARC_PLAYER, NCS_SE_PT_METAL_WALK_W, &m_cam_space_pos, m_horz_speed
            );
        }
    }
    advance_anims();
    return 1;
}

int daPly_c::st_metal_water_ground_init()
{
    dActor_c* cursor = m_held_obj;
    if (is_holding_object(this)) {
        if (is_actor_id(cursor, da_ply_actor_monkey_star) || is_actor_id(cursor, da_ply_actor_monkey_thief)) {
            cursor->m_flags &= ~ACTOR_FLAG_CARRIED;
            m_held_obj->m_flags &= ~ACTOR_FLAG_HELD;
            m_held_obj = 0;
        }
    }
    Audio::play_char_voice(m_character, NCS_SE_VO_STOP, m_cam_space_pos);
    m_vert_accel = -FX32_CONST(1.5);
    m_terminal_velocity = -FX32_CONST(20);
    if (m_horz_speed >= FX32_CONST(20))
        m_horz_speed = FX32_CONST(20);
    m_is_underwater = 1;
    return 1;
}

void daPly_c::update_mega_water_surface_effect()
{
    if (this->m_is_mega == 0)
        return;
    if (this->m_pos.y + FX32_CONST(384) <= g_water_height)
        return;
    this->spawn_water_surface_effect(this->m_horz_speed);
}

int daPly_c::st_swim_cleanup()
{
    if (m_swim_music_pushed != 0) {
        m_swim_music_pushed = 0;
        end_state_music(NCS_BGM_MUTEKI);
    }
    return 1;
}

void daPly_c::split_speed_by_pitch(int v, int* out_horz, int* out_vert)
{
    *out_horz = FX_MUL(v, FX_SinCosTable_[((unsigned short)m_prev_angle.x >> 4) * 2 + 1]);
    *out_vert = -FX_MUL(v, FX_SinCosTable_[((unsigned short)m_prev_angle.x >> 4) * 2]);
}

int daPly_c::start_swim_carry()
{
    this->set_anim(PLAYER_ANIM_SWIM_CARRY, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    this->m_state_step = PLAYER_SWIM_STEP_GRAB;
    return PLAYER_SWIM_STEP_GRAB;
}

void daPly_c::start_paddle_end()
{
    set_anim(PLAYER_ANIM_PADDLE_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = PLAYER_SWIM_STEP_IDLE;
    m_state_timer = 0;
}

void daPly_c::start_swim_attack_anim()
{
    set_anim(PLAYER_ANIM_SWIM_ATTACK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = PLAYER_SWIM_STEP_ATTACK;
    m_state_timer = SWIM_ATTACK_FRAMES;
    m_state_work &= 0xa;
}

void daPly_c::start_swim_attack()
{
    set_punch_attack_clsn();
    m_attack_clsn.clear();
    m_attack_clsn.refresh_frame();
    m_state_timer = SWIM_ATTACK_START_FRAMES;
    m_state_step = PLAYER_SWIM_STEP_ATTACK_START;
}

void daPly_c::start_paddle_stroke2()
{
    set_anim(PLAYER_ANIM_PADDLE2, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = PLAYER_SWIM_STEP_STROKE2;
    m_state_timer = SWIM_STROKE2_FRAMES;
}

void daPly_c::start_paddle_stroke1()
{
    set_anim(PLAYER_ANIM_PADDLE1, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = PLAYER_SWIM_STEP_STROKE1;
    m_state_timer = SWIM_STROKE1_FRAMES;
    m_state_work &= 0xfe;
    Audio::play_bank0(NCS_SE_PT_SWIM_HAND, m_cam_space_pos);
}

void daPly_c::update_swim_tilt()
{
    extern PadInputState g_controller_inputs[];
    unsigned char fl;
    if (m_state_step >= PLAYER_SWIM_STEP_STROKE1) {
        fl = m_clsn_flags;
        if (fl & PLAYER_CLSN_GROUND) {
            short before;
            m_angle.x = m_prev_angle.x;
            before = m_angle.x;
            tilt_to_floor(0);
            if (before >= m_angle.x)
                approach_linear2(m_prev_angle.x, m_angle.x, DEG(2.8125));
        } else if (fl & PLAYER_CLSN_WALL) {
            if (g_controller_inputs[g_active_player_slot].ny == 0) {
                if (m_prev_angle.x > 0) {
                    short* q = &m_prev_angle.x;
                    *q += DEG(2.8125);
                    if (m_prev_angle.x > 0x3f00)
                        m_prev_angle.x = 0x3f00;
                } else {
                    short* q = &m_prev_angle.x;
                    *q -= DEG(2.8125);
                    if (m_prev_angle.x < -0x3f00)
                        m_prev_angle.x = -0x3f00;
                }
            }
        }
    }
    approach_linear2(m_angle_x_speed, m_angle.z, DEG(2.8125));
    m_angle.z = m_angle_x_speed;
}

void daPly_c::update_swim_pitch()
{
    short lim, v, w, a;
    int step, idx_value;

    lim = (short)FX_MUL(g_controller_inputs_ny[g_active_player_slot].ny, -0x3f00);
    lim &= 0xfff0;

    step = m_prev_angle.x > 0 ? DEG(1.40625) : DEG(2.8125);
    if (m_prev_angle.x < lim) {
        m_prev_angle.x += step;
        if (m_prev_angle.x > lim)
            m_prev_angle.x = lim;
    } else if (m_prev_angle.x > lim) {
        m_prev_angle.x -= step;
        if (m_prev_angle.x < lim)
            m_prev_angle.x = lim;
    }

    update_swim_tilt();

    v = m_prev_angle.x;
    if (v < 0)
        m_angle.x = v * 6 / 10;
    else
        m_angle.x = v * 10 / 8;

    m_model_offset_y = 0;
    w = m_angle.x;
    if (w >= 0)
        m_model_offset_y = FX_MUL(w, FX32_CONST(12));

    a = (short)(m_angle.x - DEG(45));
    if (a < -DEG(45))
        a = -DEG(45);
    if (a > 0)
        a = 0;
    idx_value = (u16)(short)(a * 2) >> 4;
    m_model_offset_z = FX_SinCosTable_[idx_value * 2 + 1] * -0x30;
}

void daPly_c::update_swim_turn()
{
    extern PadInputState g_controller_inputs[];
    typedef short s16;
    int ip = s_character_swim_turn_speeds[create_param];
    int a = FX_MUL(ip, 0x320);
    int c = (int)((((long long)ip << 7) + 0x800) >> 12);
    s16 step = (s16)((((long long)ip << 5) + 0x800) >> 12);
    int b = FX_MUL(ip, 0x240);
    int e = g_controller_inputs[g_active_player_slot].nx;
    s16 target = (s16)FX_MUL(-b, e);

    if (m_prev_vert_speed == 0) {
        step = (s16)((((long long)ip << 6) + 0x800) >> 12);
        target = (s16)FX_MUL(-a, e);
    }

    if (target > 0) {
        if (m_angle_y_speed < 0) {
            s16* q = &m_angle_y_speed;
            *q = *q + SWIM_TURN_ACCEL;
            if (m_angle_y_speed > c)
                m_angle_y_speed = c;
        } else {
            approach_linear2(m_angle_y_speed, target, step);
        }
    } else if (target < 0) {
        if (m_angle_y_speed > 0) {
            s16* q = &m_angle_y_speed;
            *q = *q - SWIM_TURN_ACCEL;
            if (m_angle_y_speed < -c)
                m_angle_y_speed = -c;
        } else {
            approach_linear2(m_angle_y_speed, target, step);
        }
    } else {
        approach_linear2(m_angle_y_speed, 0, SWIM_TURN_ACCEL);
    }

    {
        s16* q = &m_angle.y;
        *q = *q + m_angle_y_speed;
    }
    m_angle.z = -(m_angle_y_speed << 3);
    m_prev_angle.y = m_angle.y;
}

int daPly_c::st_swim_main()
{
    extern int* surface_info_get_normal(int);
    extern PadInputState g_controller_inputs[];
    extern char g_debug_settings[];
    int t4;
    FxVec3 pos;
    int* fr;
    int ang;
    FxVec3 output;
    FxVec3 vec;
    short yaw;
    int speed_step;
    unsigned short a4;
    int strokeStep;
    int target_speed;
    s32 t5;

    if (m_is_metal != 0) {
        this->change_state(st_metal_water_ground);
        return 1;
    }
    if (this->get_health() == 0) {
        die(PLAYER_DEATH_DROWNED);
        return 1;
    }
    if (this->is_water_below_surface() == 0) {
        m_is_underwater = 0;
        this->change_state(st_fall);
        return 1;
    }
    m_peak_y = m_pos.y;
    if (update_swim_health() != 0)
        return 1;

    t4 = (g_controller_inputs[g_active_player_slot].held) & (PLAYER_INPUT_DASH | PLAYER_INPUT_JUMP);
    m_angle_x_speed = m_angle.z;
    update_swim_turn();
    update_swim_pitch();

    if (m_jump_combo_timer != 0) {
        pos = m_pos;
        pos.y += FX32_CONST(50);
        m_particle3 = ParticleFx::EffectSystem::new_check_water(m_particle3, PTCL_SWIM_TRAIL, pos.x, pos.y, pos.z, 0);
    }

    if (m_prev_vert_speed == 0 && m_mesh_clsn.is_on_ground() != 0) {
        fr = surface_info_get_normal((int)&m_mesh_clsn.get_floor_result()->surface);
        ang = fr[1];
        if (ang < DEG(10.02) && ang > DEG(5.625) && m_pos.y >= m_water_surface_y - FX32_CONST(200)) {
            int at;
            m_pos.y = m_pre_clsn_pos.y - FX32_CONST(8);
            at = CoreLib::atan2(fr[0], fr[2]);
            vec.x = 0;
            vec.y = 0;
            at = at + DEG(180);
            yaw = (short)at;
            vec.z = (*(int*)((char*)g_debug_settings + DEBUG_SETTING_SLOPE_PUSH)) << 0xc;
            vec3_rotate_y_and_translate(&output, &m_pos, yaw, &vec);
            m_pos.x = output.x;
            m_pos.y = output.y;
            m_pos.z = output.z;
        }
    }

    switch (m_state_step) {
        case PLAYER_SWIM_STEP_ENTER:
            m_prev_angle.x = -DEG(90);
            m_prev_angle.z = 0;
            m_angle.x = 0;
            m_angle.z = 0;
            m_angle_y_speed = 0;
            approach_linear(m_prev_vert_speed, 0, FX32_CONST(5));
            if (this->is_anim(PLAYER_ANIM_SWIM_WAIT) == 0 && this->finished_anim() != 0) {
                this->set_anim(PLAYER_ANIM_SWIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            }
            if (m_prev_vert_speed == 0) {
                m_state_step = PLAYER_SWIM_STEP_IDLE;
                m_prev_angle.x = 0;
                m_state_timer = SWIM_IDLE_GRACE_FRAMES;
            }
            break;
        case PLAYER_SWIM_STEP_IDLE:
            speed_step = FX32_CONST(0.5);
            if (m_state_timer != 0)
                speed_step = FX32_CONST(0.125);
            approach_linear(m_prev_vert_speed, 0, speed_step);
            if (this->is_anim(PLAYER_ANIM_SWIM_WAIT) == 0) {
                if (this->finished_anim() != 0) {
                    this->set_anim(PLAYER_ANIM_SWIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                }
            } else if (m_angle.x >= DEG(22.5)) {
                dExtFrameCtrl_c& anim
                        = *m_models.m_body_models[this->get_body_model_id((unsigned char)create_param, 0)];
                if (anim.speed != FX32_CONST(3)) {
                    dExtFrameCtrl_c& again = *m_models.m_body_models[this->get_body_model_id(
                            (unsigned char)create_param, 0
                    )];
                    again.speed = FX32_CONST(3);
                }
            } else if (m_angle_y_speed != 0) {
                dExtFrameCtrl_c& anim
                        = *m_models.m_body_models[this->get_body_model_id((unsigned char)create_param, 0)];
                if (anim.speed != FX32_CONST(2)) {
                    dExtFrameCtrl_c& again = *m_models.m_body_models[this->get_body_model_id(
                            (unsigned char)create_param, 0
                    )];
                    again.speed = FX32_CONST(2);
                }
            } else {
                dExtFrameCtrl_c& anim
                        = *m_models.m_body_models[this->get_body_model_id((unsigned char)create_param, 0)];
                if (anim.speed != FX32_ONE) {
                    dExtFrameCtrl_c& again = *m_models.m_body_models[this->get_body_model_id(
                            (unsigned char)create_param, 0
                    )];
                    again.speed = FX32_ONE;
                }
            }
            if (try_enter_water_jump_state() != 0)
                return 1;
            if ((g_controller_inputs[g_active_player_slot].pressed) & PLAYER_INPUT_ATTACK) {
                start_swim_attack();
            } else if (t4 != 0) {
                start_paddle_stroke1();
            }
            break;
        case PLAYER_SWIM_STEP_STROKE1:
            a4 = m_state_timer;
            if (a4 >= 0xa)
                strokeStep = FX32_CONST(0.5);
            else if (a4 <= 4)
                strokeStep = FX32_CONST(1.5);
            else
                strokeStep = 0;
            approach_linear(m_prev_vert_speed, scale_swim_speed(FX32_CONST(16)), strokeStep);
            if (m_state_timer < 10 && t4 == 0) {
                m_state_work |= 1;
            }
            if (m_state_timer == 0 && this->is_anim(PLAYER_ANIM_PADDLE1) != 0 && this->finished_anim() != 0) {
                if (!(m_state_work & 1)) {
                    m_state_step = PLAYER_SWIM_STEP_KICK;
                } else {
                    start_paddle_stroke2();
                }
            }
            break;
        case PLAYER_SWIM_STEP_KICK:
            approach_linear(m_prev_vert_speed, scale_swim_speed(FX32_CONST(12)), FX32_CONST(0.125));
            if (try_enter_water_jump_state() != 0)
                return 1;
            if (t4 != 0) {
                this->set_anim(PLAYER_ANIM_SWIM, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                if (m_models.m_body_models[this->get_body_model_id((unsigned char)create_param, 0)]
                            ->will_hit_frame(0)
                    != 0) {
                    Audio::play_bank0(NCS_SE_PT_SWIM_FOOT, m_cam_space_pos);
                }
            } else {
                start_paddle_stroke2();
            }
            break;
        case PLAYER_SWIM_STEP_STROKE2:
            approach_linear(m_prev_vert_speed, 0, FX32_CONST(0.25));
            if (try_enter_water_jump_state() != 0)
                return 1;
            if (m_state_timer == 0 && t4 != 0) {
                start_paddle_stroke1();
            }
            if (this->finished_anim() != 0 && this->is_anim(PLAYER_ANIM_PADDLE2) != 0) {
                start_paddle_end();
            }
            break;
        case PLAYER_SWIM_STEP_ATTACK_START:
            if (m_state_timer == 0) {
                start_swim_attack_anim();
            }
            break;
        case PLAYER_SWIM_STEP_ATTACK:
            set_first_punch_attack_clsn();
            target_speed = scale_swim_speed(FX32_CONST(16));
            a4 = m_state_timer;
            if (a4 >= 5)
                speed_step = FX32_CONST(1.0);
            else if (a4 == 0) {
                speed_step = FX32_CONST(0.5);
                target_speed = 0;
            } else
                speed_step = 0;
            approach_linear(m_prev_vert_speed, target_speed, speed_step);
            if (this->finished_anim() != 0) {
                if (is_holding_object(this)) {
                    m_state_step = PLAYER_SWIM_STEP_CARRY;
                    m_state_timer = SWIM_CARRY_FRAMES;
                    m_held_obj->m_flags |= ACTOR_FLAG_CARRIED;
                    this->set_anim(PLAYER_ANIM_PADDLE_CARRY, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                } else {
                    start_paddle_end();
                }
            }
            m_attack_clsn.clear();
            {
                dExtFrameCtrl_c& anim
                        = *m_models.m_body_models[this->get_body_model_id((unsigned char)create_param, 0)];
                t5 = ((unsigned int)anim.curr_frame << 4) >> 0x10;
            }
            if (t5 >= SWIM_ATTACK_CLSN_FIRST_FRAME && t5 <= SWIM_ATTACK_CLSN_LAST_FRAME) {
                m_attack_clsn.refresh_frame();
            }
            break;
        case PLAYER_SWIM_STEP_GRAB:
            if (this->finished_anim() != 0) {
                m_state_step = PLAYER_SWIM_STEP_CARRY;
                m_state_timer = SWIM_CARRY_FRAMES;
                this->set_anim(PLAYER_ANIM_PADDLE_CARRY, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                m_held_obj->m_flags |= ACTOR_FLAG_CARRIED;
                start_state_music(NCS_BGM_MUTEKI);
                m_swim_music_pushed = 1;
            }
            break;
        case PLAYER_SWIM_STEP_CARRY:
            approach_linear(m_prev_vert_speed, scale_swim_speed(FX32_CONST(30)), FX32_CONST(0.25));
            if ((g_controller_inputs[g_active_player_slot].pressed) & PLAYER_INPUT_ATTACK) {
                this->set_anim(PLAYER_ANIM_SWIM_THROW, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                m_state_step = PLAYER_SWIM_STEP_THROW;
                end_state_music(NCS_BGM_MUTEKI);
            }
            if (m_state_timer == 0 || !is_holding_object(this)) {
                release_held_actor();
                start_paddle_end();
                end_state_music(NCS_BGM_MUTEKI);
                m_swim_music_pushed = 0;
            }
            if (m_models.m_body_models[this->get_body_model_id((unsigned char)create_param, 0)]
                        ->will_hit_frame(0)
                != 0) {
                Audio::play_bank0(NCS_SE_PT_SWIM_FOOT, m_cam_space_pos);
            }
            break;
        case PLAYER_SWIM_STEP_THROW:
            if (m_models.m_body_models[this->get_body_model_id((unsigned char)create_param, 0)]
                        ->will_hit_frame(SWIM_THROW_RELEASE_FRAME)
                != 0) {
                throw_held_obj();
            }
            if (this->finished_anim() != 0) {
                start_paddle_end();
            }
            break;
    }

    split_speed_by_pitch(m_prev_vert_speed, &m_horz_speed, &m_speed.y);
    {
        int* pa8 = (int*)((unsigned int)(&m_speed.y));
        *pa8 = *pa8 + get_water_idle_vert_speed();
    }
    if (update_swim_water_surface() != 0)
        return 1;
    advance_anims();
    return 1;
}

int daPly_c::try_enter_water_jump_state()
{
    typedef unsigned char u8;
    typedef unsigned short u16;
    extern struct PressedView g_controller_inputs_pressed[];
    FxVec3 line_a_start, line_a_end, line_b_start, line_b_end, nrm;
    int ok;

    if (!(g_controller_inputs_pressed[g_active_player_slot].pressed & PLAYER_INPUT_JUMP))
        return 0;
    if (is_head_underwater())
        return 0;

    dBgCh_Lin rl1;
    line_a_start.x = m_pos.x;
    line_a_start.y = m_pos.y;
    line_a_start.z = m_pos.z;
    line_a_end.x = m_pos.x;
    line_a_end.y = m_pos.y;
    line_a_end.z = m_pos.z;
    line_a_start.y += FX32_CONST(80);
    line_a_end.y += FX32_CONST(150);
    rl1.set_obj_and_line(line_a_start, line_a_end, this);
    if (rl1.detect_clsn()) {
        return 0;
    }

    ok = 0;
    if (g_controller_inputs_ny[g_active_player_slot].ny >= FX32_CONST(0.625)) {
        ok = 1;
    } else {
        int ax, bz, bx, az, by, ay;
        u16 ang = m_angle.y;

        dBgCh_Lin rl2;
        ax = m_pos.x;
        az = m_pos.z;
        ay = m_pos.y + FX32_CONST(50);
        line_b_start.x = ax;
        line_b_start.y = ay;
        line_b_start.z = az;
        bz = m_pos.z + FX_SinCosTable_[(ang >> 4) * 2 + 1] * 0x64;
        bx = m_pos.x + FX_SinCosTable_[(ang >> 4) * 2] * 0x64;
        by = m_pos.y + FX32_CONST(50);
        line_b_end.x = bx;
        line_b_end.y = by;
        line_b_end.z = bz;
        rl2.set_obj_and_line(line_b_start, line_b_end, this);
        if (rl2.detect_clsn()) {
            rl2.surface.copy_normal_to(nrm);
            if (nrm.y == 0) {
                if (angle_delta(CoreLib::atan2(nrm.x, nrm.z), m_angle.y) >= DEG(112.5))
                    ok = 1;
            }
        }
    }

    if (ok == 1) {
        m_is_underwater = 0;
        change_state(st_water_jump);
        return 1;
    }
    return 0;
}

int daPly_c::st_swim_init()
{
    extern dCamera_c* g_camera;
    release_held_actor();
    Audio::play_char_voice(m_character, NCS_SE_VO_STOP, m_cam_space_pos);
    this->set_anim(PLAYER_ANIM_SWIM_IN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = PLAYER_SWIM_STEP_ENTER;
    m_vert_accel = 0;
    m_terminal_velocity = -FX32_CONST(12);
    m_is_underwater = 1;
    g_camera->set_water_surface_state(m_player_no);
    m_prev_vert_speed = m_speed.y;
    m_horz_speed = 0;
    m_speed.y = 0;
    m_angle_y_speed = 0;
    m_state_work = 0;
    m_state_arg = 0;
    m_jump_combo_timer = 0;
    return 1;
}

inline u32 ParticleFx::EffectSystem::new_bubble(const FxVec3& pos)
{
    return new_bubble(pos.x, pos.y, pos.z);
}

int daPly_c::update_swim_water_surface()
{
    int y, threshold;
    FxVec3 pos;

    threshold = g_water_height - FX32_CONST(80);
    y = m_pos.y;
    if (y >= threshold) {
        if ((m_clsn_flags & PLAYER_CLSN_GROUND) == 0) {
            if (m_speed.y >= 0) {
                m_pos.y = threshold;
                m_speed.y = 0;
            }
        } else {
            if (threshold < y - FX32_CONST(10)) {
                m_is_underwater = 0;
                change_state(st_walk);
                return 1;
            }
        }
    }

    if (is_head_underwater() == 0) {
        if (m_state_arg == 0) {
            m_state_arg |= 1;
            Audio::play_bank0(NCS_SE_PT_FACE_UP, m_cam_space_pos);
            m_particle1 = 0;
        }
        spawn_water_surface_effect(m_prev_vert_speed);
    } else {
        m_state_arg = 0;
    }
    update_water_camera();

    {
        u32 idx_value = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        dExtAnmModel_c* body_model = m_models.m_body_models[idx_value];
        Mat4x3* base;
        u32 idx2;
        dExtAnmModel_c* m2;
        base = &body_model->data.transforms[PLY_BONE_HEAD];
        idx2 = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        m2 = m_models.m_body_models[idx2];
        MTX_MultVec43(&base->t, &m2->mat4x3, &pos);
    }
    vec3_lsl_in_place(&pos, 3);

    if (pos.y < g_water_height - FX32_CONST(30)) {
        ParticleFx::EffectSystem::new_bubble(pos);
        if (m_state_wait_timer == 0) {
            Audio::play_bank3(NCS_SE_SCT_BIGBUBBLE, m_cam_space_pos);
            m_state_wait_timer = BUBBLE_SOUND_COOLDOWN_FRAMES;
        }
    }
    return 0;
}

void daPly_c::clamp_swim_height()
{
    FxVec3 v1, v2;

    if (!is_state(st_swim))
        return;

    if (m_pos.y >= g_water_height - FX32_CONST(80)) {
        if (!m_mesh_clsn.is_on_ground())
            m_pos.y = g_water_height - FX32_CONST(80);
    }

    dBgCh_Lin rl;
    v1.x = m_pos.x;
    v1.y = m_pos.y;
    v1.z = m_pos.z;
    v2.x = m_pos.x;
    v2.y = m_pos.y;
    v2.z = m_pos.z;
    v1.y += FX32_CONST(80);
    v2.y += FX32_CONST(150);
    rl.set_obj_and_line(v1, v2, this);
    if (rl.detect_clsn()) {
        ::FxVec3 cp = rl.get_clsn_pos();
        if (m_pos.y >= cp.y - FX32_CONST(130)) {
            m_pos.y -= FX32_CONST(4);
            if (m_pos.y < cp.y - FX32_CONST(130))
                m_pos.y = cp.y - FX32_CONST(130);
        }
    }
}

void daPly_c::spawn_water_surface_effect(int moving)
{
    FxVec3 pos(m_pos.x, g_water_height + FX32_CONST(3), m_pos.z);

    if (m_is_mega != 0) {
        if (moving != 0) {
            m_water_move_particle = ParticleFx::EffectSystem::new_fit_water(
                    m_water_move_particle, PTCL_MEGA_WATER_SURFACE_MOVE, pos.x, pos.y, pos.z, 0
            );
        } else {
            m_water_still_particle = ParticleFx::EffectSystem::new_fit_water(
                    m_water_still_particle, PTCL_MEGA_WATER_SURFACE_STILL, pos.x, pos.y, pos.z, 0
            );
        }
    } else {
        if (moving != 0) {
            m_water_move_particle = ParticleFx::EffectSystem::new_fit_water(
                    m_water_move_particle, PTCL_WATER_SURFACE_MOVE, pos.x, pos.y, pos.z, 0
            );
        } else {
            m_water_still_particle = ParticleFx::EffectSystem::new_fit_water(
                    m_water_still_particle, PTCL_WATER_SURFACE_STILL, pos.x, pos.y, pos.z, 0
            );
        }
    }
}

void daPly_c::spawn_water_splash()
{
    FxVec3 v = m_pos;
    int effect_id;

    v.y = g_water_height + FX32_CONST(75);
    effect_id = PTCL_WATER_ENTRY_RAISED;
    if (m_is_mega)
        effect_id = PTCL_MEGA_WATER_ENTRY_RAISED;
    ParticleFx::EffectSystem::new_fit_water_raised(0, effect_id, v.x, v.y, v.z, 0);

    v.y = g_water_height + FX32_CONST(3);
    effect_id = PTCL_WATER_ENTRY_SURFACE;
    if (m_is_mega)
        effect_id = PTCL_MEGA_WATER_ENTRY_SURFACE;
    ParticleFx::EffectSystem::new_fit_water(0, effect_id, v.x, v.y, v.z, 0);

    if (m_is_mega)
        m_particle1 = ParticleFx::EffectSystem::new_check_water_ripple(
                m_particle1, PTCL_MEGA_SPLASH, m_pos.x, g_water_height, m_pos.z, 0
        );
    else
        ParticleFx::EffectSystem::new_big_splash(m_pos.x, g_water_height, m_pos.z);

    if (m_is_mega)
        Audio::play_bank0(NCS_SE_PT_BIG_DIVE, m_cam_space_pos);
    else
        Audio::play_bank0(NCS_SE_PT_DIVE_WATER, m_cam_space_pos);
}

int daPly_c::get_water_idle_vert_speed()
{
    int v;
    if (g_water_height - FX32_CONST(80) - m_pos.y < FX32_CONST(500))
        return FX32_CONST(1.5);
    v = s_character_water_sink_speeds[create_param];
    return -(int)((((long long)v << 13) + 0x800) >> 12);
}

int daPly_c::is_head_underwater()
{
    return g_water_height - FX32_CONST(80) >= m_pos.y + FX32_CONST(60);
}

void daPly_c::update_water_camera()
{
    extern dCamera_c* g_camera;
    dCamera_c* g = g_camera;

    if (m_state_work & WATER_CAMERA_UNDERWATER) {
        if (g_water_height - FX32_CONST(80) - m_pos.y >= FX32_CONST(100))
            return;
        g->set_water_surface_state(m_player_no);
        m_state_work ^= WATER_CAMERA_UNDERWATER;
    } else {
        if (g_water_height - FX32_CONST(80) - m_pos.y <= FX32_CONST(300))
            return;
        g->set_underwater_state(m_player_no);
        m_state_work |= WATER_CAMERA_UNDERWATER;
    }
}

int daPly_c::update_swim_health()
{
    int snow_water;
    int drain_period;

    if (m_is_no_control != 0 || m_is_metal != 0 || m_is_mega != 0 || m_is_taking_damage != 0)
        return 0;

    snow_water = 0;
    if (g_current_sublevel == SUBLEVEL_SNOW_LAND || g_current_sublevel == SUBLEVEL_SNOW_KAMA
        || g_current_sublevel == SUBLEVEL_EX_W_MAP)
        snow_water = 1;

    if (is_head_underwater() == 0 && snow_water == 0) {
        m_air_drain_counter = 0;
        if (m_walk_timer == 0) {
            heal(PLAYER_HEALTH_UNIT);
            m_walk_timer = AIR_REFILL_TIMER_FRAMES;
        }
        return 0;
    }

    drain_period = AIR_DRAIN_PERIOD_FRAMES;
    if (snow_water != 0)
        drain_period = AIR_DRAIN_PERIOD_SNOW_WATER_FRAMES;

    if (get_health() <= LOW_HEALTH_ALARM_MAX) {
        m_surface_sound_handle = Audio::play_long(
                m_surface_sound_handle, NCS_SEQARC_SYSTEM, NCS_SE_SYS_ALARM_LV, m_cam_space_pos, 0
        );
    }

    {
        u16* cursor = &m_air_drain_counter;
        *cursor = *cursor + 1;
    }

    if (m_air_drain_counter >= drain_period) {
        m_air_drain_counter = 0;
        if (take_damage(PLAYER_HEALTH_UNIT, 0) != 0) {
            drop_held_obj();
            die(PLAYER_DEATH_OUT_OF_AIR);
            return 1;
        }
    }
    return 0;
}

fx32 daPly_c::scale_swim_speed(fx32 a)
{
    fx32 t = s_character_swim_speed_factors[create_param];
    return FX_MUL(a, t);
}

int daPly_c::is_water_below_surface()
{
    FxVec3 v;
    int y = m_pos.y;
    int g = g_water_height;
    if (g < y - FX32_CONST(100))
        return 0;
    {
        int d = g - y;
        if (d < 0)
            d = -d;
        if (d >= FX32_CONST(200))
            return 1;
    }
    dBgCh_Gnd rg;
    {
        int z = m_pos.z;
        int yy = g_water_height + FX32_CONST(200);
        int x = m_pos.x;
        v.x = x;
        v.y = yy;
        v.z = z;
    }
    rg.start_detecting_water();
    rg.stop_detecting_ordinary();
    rg.set_obj_and_pos(v, this);
    if (rg.detect_clsn() != 0 && clps_is_water((int*)&rg.surface) != 0) {
        return 1;
    }
    v.y = g_level_max_y;
    rg.start_detecting_water();
    rg.stop_detecting_ordinary();
    rg.set_obj_and_pos(v, this);
    if (rg.detect_clsn() != 0 && clps_is_water((int*)&rg.surface) != 0) {
        m_water_surface_y = rg.clsn_y;
        g_water_height = m_water_surface_y;
        return 1;
    }
    if (g_current_sublevel == SUBLEVEL_METAL_SWITCH) {
        m_water_surface_y = PLY_NO_FLOOR_Y;
        g_water_height = m_water_surface_y;
        return 0;
    }
    return 1;
}

int daPly_c::check_ceiling_hit()
{
    FxVec3 v1, v2;
    int lim;

    dBgCh_Lin line;
    if (!is_in_air() || m_is_underwater != 0 || m_speed.y <= 0 || is_state(st_ceiling_grate) || m_is_mega != 0
        || m_is_taking_damage != 0 || m_is_no_control != 0) {
        return 0;
    }

    v1.x = m_pos.x;
    int y_end = m_pos.y;
    v1.y = y_end;
    v1.z = m_pos.z;
    v2.x = m_pos.x;
    int y2 = m_pos.y;
    v2.y = y2;
    v2.z = m_pos.z;
    v1.y = y_end + FX32_CONST(100);
    v2.y = y2 + FX32_CONST(150);
    lim = FX32_CONST(140);
    if (is_holding_object(this)) {
        if (create_param == PLAYER_CHAR_WARIO) {
            v2.y += FX32_CONST(50);
            lim = FX32_CONST(180);
        }
    }
    line.stop_ignoring_vanish_surfaces();
    if (m_is_vanish != 0)
        line.start_ignoring_vanish_surfaces();
    line.set_obj_and_line(v1, v2, this);
    if (line.detect_clsn()) {
        ::FxVec3 cp = line.get_clsn_pos();
        if (line.surface.clps.get_surface_type() == SURFACE_TYPE_HANG_CEILING) {
            if (!is_holding_object(this)) {
                change_state(st_ceiling_grate);
                m_pos.y = cp.y - FX32_CONST(120);
                return 1;
            }
        }
        {
            int d = cp.y - m_pos.y;
            if (d < 0)
                d = -d;
            if (d < lim) {
                m_speed.y = -FX32_ONE;
                m_clsn_flags |= PLAYER_CLSN_HEAD_BONK;
                dBgPi hit(line);
                dActor_c* a = dActor_c::find_with_id(hit.get_clsn_id());
                if (a)
                    a->on_hit_from_underneath(*this);
            }
        }
    }
    return 0;
}

int daPly_c::get_ceiling_grate_y()
{
    extern dCamera_c* g_camera;
    FxVec3 v1;
    FxVec3 v2;
    dBgCh_Lin line;
    v1.x = m_pos.x;
    int y_end = m_pos.y;
    v1.y = y_end;
    v1.z = m_pos.z;
    v2.x = m_pos.x;
    int y2 = m_pos.y;
    v2.y = y2;
    v2.z = m_pos.z;
    v1.y = y_end + FX32_CONST(100);
    v2.y = y2 + FX32_CONST(180);
    line.set_obj_and_line(v1, v2, this);
    if (line.detect_clsn()) {
        if (line.surface.clps.get_surface_type() == SURFACE_TYPE_HANG_CEILING) {
            ::FxVec3 clsn_pos = line.get_clsn_pos();
            dCamera_c* cam = g_camera;
            int t = line.surface.clps.get_camera_behavior();
            cam->set_rise_slope_flag(m_player_no, t);
            int ret = clsn_pos.y;
            return ret;
        }
    }
    return (int)PLY_NO_FLOOR_Y;
}

void daPly_c::update_ceiling_grate_move()
{
    extern PadInputState g_controller_inputs[];
    if (g_controller_inputs[g_active_player_slot].mag == 0)
        return;
    approach_linear(m_horz_speed, scale_by_stick_mag(FX32_CONST(8), FX32_CONST(2)), FX32_ONE);
    approach_angle(&m_prev_angle.y, m_desired_angle_y, 0x10, DEG(22.5), DEG(2.8125));
    m_angle.y = m_prev_angle.y;
}

void daPly_c::stop_moving()
{
    m_vert_accel = 0;
    m_speed.y = 0;
    m_horz_speed = 0;
}

int daPly_c::st_ceiling_grate_main()
{
    extern PadInputState g_controller_inputs[];
    int ceiling_y;
    int spd;

    ceiling_y = get_ceiling_grate_y();
    if (ceiling_y == PLY_NO_FLOOR_Y) {
        m_pos = m_pre_clsn_pos;
        ceiling_y = m_pos.y + FX32_CONST(144);
    }

    {
        if ((g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_JUMP) == 0) {
            this->change_state(st_walk);
            return 1;
        }
        if (g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_CROUCH) {
            if (has_swallowable_mouth_obj() != 0)
                this->change_state(st_swallow);
            else
                this->change_state(st_ground_pound);
            return 1;
        }
        if (g_controller_inputs[g_active_player_slot].cnt != 0)
            g_controller_inputs[g_active_player_slot].cnt = 5;
    }

    switch (m_state_step) {
        case CEILING_GRATE_STEP_GRAB:
            stop_moving();
            if (this->finished_anim() != 0) {
                m_state_step = CEILING_GRATE_STEP_HANG;
                this->set_anim(s_ceiling_grate_anims[m_state_work & 1], PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            }
            {
                dExtFrameCtrl_c& anim = *m_models.m_body_models[this->get_body_model_id(
                        create_param & PLAYER_PARAM_CHAR_MASK, 0
                )];
                if ((u32)(anim.curr_frame << 4) >> 0x10 < 0x21)
                    break;
            }
        case CEILING_GRATE_STEP_HANG:
            stop_moving();
            if (g_controller_inputs[g_active_player_slot].mag != 0) {
                m_state_work ^= 1;
                m_state_step = CEILING_GRATE_STEP_MOVE;
                spd = m_horz_speed >> 3;
                if (spd < FX32_CONST(0.5))
                    spd = FX32_CONST(0.5);
                this->set_anim(s_ceiling_grate_anims[(m_state_work & 1) + 2], PLAYER_ANIM_FLAG_ONCE, spd, 0);
            }
            break;
        case CEILING_GRATE_STEP_MOVE:
            update_ceiling_grate_move();
            spd = m_horz_speed >> 3;
            if (spd < FX32_CONST(0.5))
                spd = FX32_CONST(0.5);
            {
                dExtFrameCtrl_c& anim = *m_models.m_body_models[this->get_body_model_id(
                        create_param & PLAYER_PARAM_CHAR_MASK, 0
                )];
                anim.speed = spd;
            }
            if (this->finished_anim() != 0) {
                Audio::play_bank0(NCS_SE_PT_UNTEI, m_cam_space_pos);
                if (g_controller_inputs[g_active_player_slot].mag != 0) {
                    m_state_work ^= 1;
                    this->set_anim(
                            s_ceiling_grate_anims[(m_state_work & 1) + 2], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0
                    );
                } else {
                    m_state_step = CEILING_GRATE_STEP_HANG;
                    this->set_anim(
                            s_ceiling_grate_anims[m_state_work & 1], PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0
                    );
                }
            }
            break;
    }

    m_pos.y = ceiling_y - FX32_CONST(144);
    advance_anims();
    return 1;
}

int daPly_c::st_ceiling_grate_init()
{
    stop_moving();
    m_state_step = CEILING_GRATE_STEP_GRAB;
    m_state_work = 0;
    this->set_anim(PLAYER_ANIM_MONKEY_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    return 1;
}

int daPly_c::is_hanging_from_ceiling()
{
    return this->is_state(st_ceiling_grate);
}

int daPly_c::st_on_wall_main()
{
    extern PadInputState g_controller_inputs[];
    u16 f = m_state_flags;
    u16 b0 = f & PLAYER_SF_ON_SLIPPERY_FLOOR;
    if (b0 != 0) {
        begin_sliding(SLIDE_BY_FACING);
        return 1;
    }
    u16 b1 = f & PLAYER_SF_CAMERA_ZOOM;
    if (b1 != 0) {
        try_enter_camera_zoom_state();
        return 1;
    }
    if (try_unused_cancel() != 0)
        return 1;
    if (check_ground_cancels(0) != 0) {
        m_prev_angle.y = m_angle.y;
        return 1;
    }
    if ((m_clsn_flags & PLAYER_CLSN_WALL) == 0) {
        this->change_state(st_walk);
        return 1;
    }
    if (m_state_step == ON_WALL_STEP_PUSH) {
        if (g_controller_inputs[g_active_player_slot].mag == 0) {
            this->change_state(st_walk);
            return 1;
        }
        int a = CoreLib::atan2(m_wall_normal.x, m_wall_normal.z) + DEG(180);
        int d = angle_delta((s16)a, m_desired_angle_y);
        if (d >= DEG(90)) {
            this->change_state(st_walk);
            return 1;
        }
        if (d >= DEG(30)) {
            m_state_step = ON_WALL_STEP_SIDLE_LEFT;
            if ((s16)a == (s16)(m_desired_angle_y + d))
                m_state_step = ON_WALL_STEP_SIDLE_RIGHT;
            this->st_on_wall_init();
            return 1;
        }
        approach_linear(m_angle.y, (s16)a, DEG(11.25));
        m_prev_angle.y = a;
        m_horz_speed = scale_by_stick_mag(FX32_CONST(10), FX32_CONST(2));
        ((TerrainContactEvent*)&m_mesh_clsn)->notify_wall_pushed(this);
    } else {
        if (g_controller_inputs[g_active_player_slot].mag != 0) {
            int ang = CoreLib::atan2(m_wall_normal.x, m_wall_normal.z);
            int d = angle_delta((s16)(ang + DEG(180)), m_desired_angle_y);
            if (d >= DEG(90)) {
                this->change_state(st_walk);
                return 1;
            }
            if (d < DEG(30)) {
                m_state_step = ON_WALL_STEP_PUSH;
                this->st_on_wall_init();
                return 1;
            }
            int a2 = ang + DEG(180);
            approach_linear(m_angle.y, (s16)a2, DEG(11.25));
            u32 anim;
            if ((s16)a2 == (s16)(m_desired_angle_y + d)) {
                m_prev_angle.y = ang + DEG(90);
                anim = PLAYER_ANIM_WALL_WALK_R;
            } else {
                m_prev_angle.y = ang - DEG(90);
                anim = PLAYER_ANIM_WALL_WALK_L;
            }
            fx32 spd = FX_MUL(m_horz_speed, FX32_CONST(0.375));
            if (spd < FX32_CONST(0.25))
                spd = FX32_CONST(0.25);
            this->set_anim(anim, PLAYER_ANIM_FLAG_LOOP, spd, 0);
            update_ground_speed(scale_by_stick_mag(FX32_CONST(6), FX32_CONST(1.0)), FX32_CONST(1));
        } else {
            m_horz_speed = 0;
            this->set_anim(PLAYER_ANIM_WALL_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        }
    }
    advance_anims();
    return 1;
}

int daPly_c::st_on_wall_init()
{
    int r3 = FX32_CONST(1);
    if (create_param == PLAYER_CHAR_WARIO) {
        if (m_state_step == ON_WALL_STEP_PUSH)
            r3 = FX32_CONST(2);
    }
    this->set_anim(s_on_wall_anims[m_state_step], PLAYER_ANIM_FLAG_LOOP, r3, 0);
    m_horz_speed = 0;
    return 1;
}

int daPly_c::has_ledge_wall()
{
    dBgCh_Lin line;
    FxVec3 v1;
    FxVec3 v2;
    {
        int ang = m_angle.y;
        int j = 2 * (((unsigned short)(short)(ang + DEG(180))) >> 4);
        int s = FX_SinCosTable_[j] * 32;
        int t = FX_SinCosTable_[j + 1] * 32;
        int ax = m_pos.x + s;
        int az = m_pos.z + t;
        int ay = m_pos.y - FX32_CONST(32);
        v1.x = ax;
        v1.y = ay;
        v1.z = az;
        int bx = m_pos.x + s;
        int bz = m_pos.z + t;
        int by = m_pos.y + FX32_CONST(32);
        v2.x = bx;
        v2.y = by;
        v2.z = bz;
    }
    line.set_obj_and_line(v1, v2, this);
    if (line.detect_clsn()) {
        return 1;
    }
    return 0;
}

int daPly_c::check_ledge_hang_fall()
{
    FxVec3 pts[3];
    int idx_value = (unsigned short)(short)(m_angle.y + DEG(180)) >> 4;
    int sin_value = FX_SinCosTable_[idx_value * 2];
    int cos_value = FX_SinCosTable_[idx_value * 2 + 1];

    if (m_state_wait_timer == 0) {
        if ((m_clsn_flags & PLAYER_CLSN_WALL) != 0) {
            if (m_mesh_clsn.is_on_ground() != 0) {
                dBgPi* fr = m_mesh_clsn.get_floor_result();
                if (fr->get_clsn_id() != -1) {
                    if (dActor_c::find_with_id(fr->get_clsn_id()) != 0) {
                        drop_from_ledge();
                        return 1;
                    }
                }
            }
        }
    }

    {
        int az = m_pos.z + (cos_value << 5);
        int ay = m_pos.y - FX32_CONST(10);
        int ax = m_pos.x + (sin_value << 5);
        pts[1].x = ax;
        pts[1].y = ay;
        pts[1].z = az;
    }
    {
        int bx = m_pos.x + sin_value * 0x60;
        int bz = m_pos.z + cos_value * 0x60;
        int by = m_pos.y - FX32_CONST(10);
        pts[2].x = bx;
        pts[2].y = by;
        pts[2].z = bz;
    }

    dBgCh_Lin line;
    line.set_obj_and_line(pts[1], pts[2], this);
    if (line.detect_clsn()) {
        m_pos.x += cos_value * 0x60;
        m_pos.y -= FX32_CONST(128);
        m_pos.z += cos_value * 0x60;
        change_state(st_fall);
        return 1;
    }
    return 0;
}

int daPly_c::line_hits_actor_collider(FxVec3* a, FxVec3* b)
{
    dBgCh_Lin line;
    dBgPi outcome;
    line.set_obj_and_line(*a, *b, this);
    if (line.detect_clsn()) {
        outcome.surface = line.surface;
        outcome.triangle_id = line.triangle_id;
        outcome.collider_idx = line.collider_idx;
        outcome.clsn_id = line.clsn_id;
        outcome.owner = line.owner;
        outcome.collider = line.collider;
        if (outcome.get_clsn_id() != -1) {
            void* act = dActor_c::find_with_id(outcome.get_clsn_id());
            if (act != 0) {
                if (!is_actor_id((dActor_c*)act, da_ply_actor_dokan)) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

int daPly_c::is_ledge_unstable()
{
    FxVec3 pts[8];
    dBgPi* fr;
    void* other;
    int idx_value, delta_x, dz;
    if (m_state_wait_timer == 0 && (m_clsn_flags & PLAYER_CLSN_WALL) != 0) {
        if (m_mesh_clsn.is_on_ground() != 0) {
            fr = m_mesh_clsn.get_floor_result();
            if (fr->get_clsn_id() != -1) {
                other = dActor_c::find_with_id(fr->get_clsn_id());
                if (other != 0) {
                    if (angle_delta(m_angle.y, ((dActor_c*)other)->m_angle.y) >= DEG(90))
                        return 1;
                }
            }
        }
        if (m_mesh_clsn.is_on_wall() != 0) {
            fr = m_mesh_clsn.get_wall_result();
            if (fr->get_clsn_id() != -1) {
                other = dActor_c::find_with_id(fr->get_clsn_id());
                if (other != 0)
                    return 1;
            }
        }
    }
    dBgCh_Gnd rg;
    {
        int y;
        const short* tbl;
        int ang = m_angle.y;
        tbl = FX_SinCosTable_;
        y = m_pos.y;
        idx_value = (unsigned short)(short)(ang + DEG(180)) >> 4;
        dz = tbl[(idx_value << 1) + 1];
        delta_x = tbl[idx_value << 1];
        {
            int z = m_pos.z;
            int x = m_pos.x;
            int pz = z + (dz << 5);
            int px = x + (delta_x << 5);
            int py = y + FX32_CONST(20);
            pts[1].x = px;
            pts[1].y = py;
            pts[1].z = pz;
        }
    }
    rg.set_obj_and_pos(pts[1], this);
    if (rg.detect_clsn() != 0) {
        if (rg.clsn_y >= m_pos.y - FX32_CONST(80)) {
            return 1;
        }
    }
    {
        int y = m_pos.y;
        int yl = y - FX32_CONST(10);
        int px = pts[1].x;
        int pz = pts[1].z;
        pts[2].x = px;
        pts[2].y = yl;
        pts[2].z = pz;
        {
            const short* tbl;
            int y2;
            int ang = m_angle.y;
            y2 = m_pos.y;
            tbl = FX_SinCosTable_;
            idx_value = (unsigned short)(short)(ang + DEG(90)) >> 4;
            {
                int t = idx_value << 1;
                int yl2;
                delta_x = tbl[t] * 60;
                dz = tbl[t + 1] * 60;
                yl2 = y2 - FX32_CONST(10);
                pts[3].x = px + delta_x;
                pts[3].y = yl2;
                pts[3].z = pz + dz;
            }
        }
    }
    pts[4] = pts[2];
    pts[5] = pts[3];
    if (line_hits_actor_collider(&pts[4], &pts[5]) != 0) {
        return 1;
    }
    pts[3].x = pts[1].x - delta_x;
    pts[3].z = pts[1].z - dz;
    pts[6] = pts[2];
    pts[7] = pts[3];
    if (line_hits_actor_collider(&pts[6], &pts[7]) != 0) {
        return 1;
    }
    return 0;
}

int daPly_c::find_ledge(int y, int flag)
{
    FxVec3 normal;
    FxVec3 pos1;
    FxVec3 line_start;
    dBgCh_Gnd rg;
    int ang;
    int gy;
    int res;

    if (flag != 0)
        ang = (s16)(m_angle.y + DEG(180));
    else
        ang = m_angle.y;
    {
        u8 b7 = m_is_mega;
        int d = LEDGE_REACH;
        int index;
        int s, csn;
        int xoff, zoff;
        int h;
        if (b7 != 0)
            d = LEDGE_REACH_MEGA;
        index = (((u16)ang) >> 4) * 2;
        d <<= 12;
        s = FX_SinCosTable_[index];
        csn = FX_SinCosTable_[index + 1];
        xoff = FX_MUL(d, s);
        zoff = FX_MUL(d, csn);
        h = LEDGE_PROBE_HEIGHT;
        if (b7 != 0)
            h = LEDGE_PROBE_HEIGHT_MEGA;
        {
            int tz = m_pos.z + zoff;
            int ty = m_pos.y + (h << 12);
            int tx = m_pos.x + xoff;
            pos1.x = tx;
            pos1.y = ty;
            pos1.z = tz;
        }
    }
    rg.set_obj_and_pos(pos1, this);
    if (!rg.detect_clsn()) {
        return 0;
    }
    gy = rg.clsn_y;
    if (flag != 0) {
        if (gy > m_pos.y + FX32_CONST(100) || gy < m_pos.y) {
            return 0;
        }
    } else {
        int lo = LEDGE_TOP_MIN_HEIGHT;
        if (m_is_mega != 0)
            lo = LEDGE_TOP_MIN_HEIGHT_MEGA;
        if (gy > m_pos.y + ((lo + LEDGE_TOP_WINDOW) << 12) || gy < m_pos.y + (lo << 12)) {
            return 0;
        }
    }
    rg.surface.copy_normal_to(normal);
    if (normal.y < FX32_CONST(0.9385)) {
        return 0;
    }
    dBgCh_Lin rl;
    pos1.y = gy;
    {
        int tz = m_pos.z;
        int tx = m_pos.x;
        line_start.x = tx;
        line_start.y = y;
        line_start.z = tz;
    }
    rl.set_obj_and_line(line_start, pos1, this);
    if (!rl.detect_clsn()) {
        return 0;
    }
    rl.surface.copy_normal_to(normal);
    if (normal.y >= FX32_CONST(0.1736)) {
        return 0;
    }
    res = CoreLib::atan2(normal.x, normal.z);
    {
        int difference = angle_delta(res, m_angle.y);
        if (flag != 0) {
            if (difference < 0)
                difference = -difference;
            if (difference > DEG(90)) {
                return 0;
            }
        } else {
            if (difference < 0)
                difference = -difference;
            if (difference < DEG(90)) {
                return 0;
            }
        }
    }
    ::FxVec3 clsn_pos = rl.get_clsn_pos();
    line_start.y += FX32_CONST(100);
    pos1.y += FX32_CONST(100);
    rl.set_obj_and_line(line_start, pos1, this);
    if (rl.detect_clsn()) {
        return 0;
    }
    line_start.y = m_pos.y;
    FxVec3 line2;
    line2.x = m_pos.x;
    line2.y = m_pos.y;
    line2.z = m_pos.z;
    line2.y = gy + FX32_CONST(10);
    rl.set_obj_and_line(line_start, line2, this);
    if (rl.detect_clsn()) {
        return 0;
    }
    m_pos.x = clsn_pos.x - normal.x;
    m_pos.z = clsn_pos.z - normal.z;
    m_pos.y = gy;
    m_angle.y = (u16)(res + DEG(180));
    return 1;
}

int daPly_c::try_grab_ledge()
{
    if (get_health() == 0 || m_is_no_control != 0 || m_is_underwater != 0 || is_riding_shell(this)
        || m_climb_clsn != 0 || is_holding_object(this) || m_is_taking_damage != 0 || m_is_balloon != 0
        || is_in_air() == 0 || is_hanging_from_ledge() != 0)
        return 0;

    if (is_state(st_ground_pound)) {
        if (m_state_step != 0)
            return 0;
    }
    if (m_is_airborne == 0 || m_speed.y > 0)
        return 0;
    if (find_ledge(m_pos.y, 0) == 0)
        return 0;
    m_state_step = 1;
    change_state(st_ledge_hang);
    return 1;
}

int daPly_c::try_grab_ledge_behind()
{
    int thresh;

    if (!is_state(st_fall))
        return 0;

    if (get_health() == 0 || m_hold_heavy_timer != 0 || m_is_underwater != 0 || is_riding_shell(this)
        || m_climb_clsn != 0 || is_holding_object(this) || m_is_taking_damage != 0 || m_is_balloon != 0
        || is_state(st_ceiling_grate) != 0 || m_is_airborne == 0)
        return 0;

    if (m_horz_speed > scale_by_char_factor(FX32_CONST(20)))
        return 0;

    thresh = 0xa0;
    if (m_is_mega != 0)
        thresh = 0x1c2;

    if (m_ground_y > m_pos.y - thresh * 0x1000)
        return 0;

    if (find_ledge(m_pos.y, 1) == 0)
        return 0;

    m_state_step = 0;
    change_state(st_ledge_hang);
    return 1;
}

int daPly_c::st_ledge_grab_main()
{
    if (this->finished_anim())
        this->change_state(st_walk);
    if (this->is_anim(PLAYER_ANIM_HANG_JUMP_UP)) {
        int id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        dExtAnmModel_c* anim = m_models.m_body_models[id];
        if (anim->will_hit_frame(ANIM_HANG_JUMP_UP_LAND_SOUND_FRAME))
            Audio::play_bank0(m_ground_sound_type + NCS_SE_PT_LAND_NOCODE, m_cam_space_pos);
    }
    advance_anims();
    return 1;
}

int daPly_c::st_ledge_grab_init()
{
    if (m_state_step) {
        this->set_anim(PLAYER_ANIM_HANG_JUMP_UP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        Audio::play_char_voice(m_character, NCS_SE_VO_CLIMB_S, m_cam_space_pos);
    } else {
        this->set_anim(PLAYER_ANIM_HANG_UP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        Audio::play_char_voice(m_character, NCS_SE_VO_CLIMB, m_cam_space_pos);
    }
    return 1;
}

int daPly_c::st_ledge_hang_cleanup()
{
    init_body_clsn();
    return 1;
}

void daPly_c::drop_from_ledge()
{
    int base = (short)(m_angle.y + DEG(180));
    if (m_is_mega != 0) {
        int idx_value = (unsigned short)base >> 4;
        int* pos_x = (&m_pos.x);
        int* pos_y = (&m_pos.y);
        int* pos_z = (&m_pos.z);
        *pos_x = FX_SinCosTable_[idx_value * 2] * 0x110 + *pos_x;
        *pos_y = *pos_y - FX32_CONST(300);
        *pos_z = FX_SinCosTable_[idx_value * 2 + 1] * 0x110 + *pos_z;
    } else {
        int idx_value = (unsigned short)base >> 4;
        int* pos_x = (&m_pos.x);
        int* pos_y = (&m_pos.y);
        int* pos_z = (&m_pos.z);
        *pos_x = *pos_x + (FX_SinCosTable_[idx_value * 2] << 6);
        *pos_y = *pos_y - FX32_CONST(100);
        *pos_z = *pos_z + (FX_SinCosTable_[idx_value * 2 + 1] << 6);
    }
    m_horz_speed = -FX32_CONST(8);
    change_state(st_fall);
}

int daPly_c::st_ledge_hang_main()
{
    extern PadInputState g_controller_inputs[];

    int v = m_ground_y;
    if (v != (int)PLY_NO_FLOOR_Y) {
        int d = v - m_pos.y;
        if (d < 0)
            d = -d;
        if (d < FX32_CONST(40)) {
            m_pos.y = v;
            m_is_airborne = 0;
            if (m_floor_normal.y < FX32_CONST(0.866)) {
                drop_from_ledge();
                return 1;
            }
        }
    }

    if (m_is_airborne != 0) {
        drop_from_ledge();
        return 1;
    }

    if (m_state_step == 0) {
        if (this->finished_anim()) {
            this->set_anim(PLAYER_ANIM_HANG_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            m_state_step++;
        }
    } else {
        if ((!has_ledge_wall() && (g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_JUMP))
            || is_ledge_unstable()) {
            m_state_step = 1;
            this->change_state(st_ledge_grab);
        } else {
            if (check_ledge_hang_fall())
                return 1;
            if (g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_CROUCH) {
                drop_from_ledge();
                return 1;
            }
            {
                if (m_state_timer == 0 && g_controller_inputs[g_active_player_slot].mag != 0) {
                    if (angle_delta(m_desired_angle_y, m_angle.y) >= DEG(90)) {
                        drop_from_ledge();
                    } else if (!has_ledge_wall()) {
                        m_state_step = 0;
                        this->change_state(st_ledge_grab);
                    }
                }
            }
        }
    }

    advance_anims();
    return 1;
}

int daPly_c::st_ledge_hang_init()
{
    m_state_wait_timer = 0;
    if (m_state_step == 0) {
        this->set_anim(PLAYER_ANIM_HANG_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    } else {
        this->set_anim(PLAYER_ANIM_HANG_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    m_state_wait_timer = LEDGE_HANG_WAIT_FRAMES;
    m_prev_angle.y = m_angle.y;
    m_speed.y = 0;
    m_horz_speed = 0;
    m_is_airborne = 0;
    Audio::play_char_voice(m_character, NCS_SE_VO_HOLD_GRD, m_cam_space_pos);
    {
        VecFx32 z3 = { 0, 0, 0 };
        FxVec3 off;
        z3.y = -FX32_CONST(100);
        off.x = z3.x;
        off.y = z3.y;
        off.z = z3.z;
        md_cc_ac_pos_c.set_pos_relative_to_actor(off);
    }
    m_state_phase = 0;
    return 1;
}

int daPly_c::is_hanging_from_ledge()
{
    if (is_state(st_ledge_hang) || is_state(st_ledge_grab))
        return 1;
    return 0;
}

int daPly_c::st_wall_slide_main()
{
    extern unsigned char g_controller_inputs_pressed[];

    m_peak_y = m_pos.y;
    if ((m_is_airborne) == 0) {
        play_landing_sound_once();
        this->change_state(st_walk);
    } else {
        if ((m_is_mega) != 0) {
            ParticleFx::mega_running_sliding_dust_at(m_pos.x, m_pos.y, m_pos.z);
        } else {
            ParticleFx::running_sliding_dust_at(m_pos.x, m_pos.y, m_pos.z);
        }
        m_looping_sound_handle = sound_keep_looping_at_scaled(
                m_looping_sound_handle,
                NCS_SEQARC_PLAYER,
                m_ground_sound_type + NCS_SE_PL_SLIP_NOCODE,
                &m_cam_space_pos,
                m_horz_speed,
                0
        );
        if ((g_controller_inputs[g_active_player_slot].pressed) & PLAYER_INPUT_JUMP) {
            if (m_state_timer) {
                m_angle.y = m_angle_y_speed;
            }
            this->change_state(st_wall_jump);
        } else {
            if (((m_clsn_flags)&PLAYER_CLSN_WALL) == 0) {
                this->change_state(st_fall);
            }
        }
    }
    advance_anims();
    return 1;
}

int daPly_c::st_wall_slide_init()
{
    this->set_anim(PLAYER_ANIM_WSLD, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_horz_speed = 0;
    if (m_speed.y >= 0)
        m_speed.y = 0;
    m_state_timer = WALL_SLIDE_TIMER_FRAMES;
    return 1;
}

int daPly_c::st_crawl_main()
{
    extern PadInputState g_controller_inputs[];

    int a = 0;
    int b = 0;

    switch (m_state_step) {
        case CRAWL_STEP_START:
            if (this->finished_anim()) {
                m_state_step = CRAWL_STEP_MOVE;
                this->set_anim(PLAYER_ANIM_CRAWL, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            }
            break;
        case CRAWL_STEP_MOVE: {
            s16 stick_mag = g_controller_inputs[g_active_player_slot].mag;
            if (stick_mag >= FX32_CONST(0.125)
                && ((g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_CROUCH) != 0
                    || has_low_ceiling() != 0)) {
                int id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
                dExtAnmModel_c* anim = m_models.m_body_models[id];
                if (anim->will_hit_frame(PLY_CRAWL_STEP_FRAME_A)
                    || m_models.m_body_models
                               [this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)]
                                       ->will_hit_frame(PLY_CRAWL_STEP_FRAME_B)) {
                    Audio::play_bank0(m_ground_sound_type + NCS_SE_PT_CRAWL_NOCODE, m_cam_space_pos);
                }
                int shifted = m_horz_speed >> 2;
                dExtFrameCtrl_c& anim3 = *m_models.m_body_models[get_body_model_id(
                        create_param & PLAYER_PARAM_CHAR_MASK, 0
                )];
                anim3.speed = shifted;
                if (check_ground_cancels(1))
                    return 1;
                int r4v = scale_by_char_factor(FX32_CONST(8));
                int r2v = scale_by_char_factor(FX32_ONE);
                a = scale_by_stick_mag(r4v, r2v);
                b = FX32_CONST(1);
                approach_angle(&m_prev_angle.y, m_desired_angle_y, 0x10, DEG(45), DEG(1.40625));
                m_angle.y = m_prev_angle.y;
                tilt_to_floor(0);
            } else {
                m_horz_speed = 0;
                m_state_step = CRAWL_STEP_END;
                this->set_anim(PLAYER_ANIM_CRAWL_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            }
            break;
        }
        case CRAWL_STEP_END:
            if (this->finished_anim()) {
                m_state_step = CROUCH_STEP_WAIT;
                this->change_state(st_crouch);
            }
            break;
    }

    update_ground_speed(a, b);
    advance_anims();
    return 1;
}

int daPly_c::st_crawl_init()
{
    m_state_step = CRAWL_STEP_START;
    this->set_anim(PLAYER_ANIM_CRAWL_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    return 1;
}

int daPly_c::has_low_ceiling()
{
    dBgCh_Lin ray;
    FxVec3 from;
    FxVec3 to;
    int y;
    from.x = m_pos.x;
    from.y = m_pos.y;
    from.z = m_pos.z;
    to.x = m_pos.x;
    y = m_pos.y;
    to.y = y;
    to.z = m_pos.z;
    to.y = y + FX32_CONST(150);
    ray.set_obj_and_line(from, to, this);
    if (ray.detect_clsn()) {
        return 1;
    }
    return 0;
}

int daPly_c::check_crouch_jump()
{
    extern unsigned char g_controller_inputs_pressed[];

    if (g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_JUMP) {
        int speed = m_horz_speed;
        if (speed == 0) {
            change_state(st_back_flip);
        } else if (m_state_timer != 0 && speed > FX32_CONST(10)) {
            change_state(st_long_jump);
            return 1;
        } else {
            change_state(st_jump);
        }
        return 1;
    }
    return 0;
}

int daPly_c::try_crouch_attack()
{
    extern u8 g_controller_inputs_pressed[];

    if ((g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_ATTACK) != 0) {
        if (m_is_mega != 0) {
            m_punch_kick_step = PUNCH_KICK_STEP_KICK;
            change_state(st_punch_kick);
        } else {
            if (m_horz_speed >= scale_by_char_factor(FX32_CONST(10))) {
                change_state(st_slide_kick);
            } else {
                change_state(st_sweep_kick);
            }
        }
        return 1;
    }
    return 0;
}

int daPly_c::st_crouch_main()
{
    extern PadInputState g_controller_inputs[];
    play_slide_sound_and_dust();

    if (m_is_airborne != 0) {
        int d = m_pos.y - m_ground_y;
        if (d >= FX32_CONST(50)) {
            this->change_state(st_fall);
            return 1;
        }
    }

    switch (m_state_step) {
        case CROUCH_STEP_START:
            if (this->is_anim(PLAYER_ANIM_SQUAT_START) && this->finished_anim()) {
                this->set_anim(PLAYER_ANIM_SQUAT_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                m_state_step = CROUCH_STEP_WAIT;
            }
            if (try_crouch_attack())
                return 1;
            check_crouch_jump();
            break;
        case CROUCH_STEP_WAIT:
            if ((g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_CROUCH) != 0
                || m_horz_speed != 0 || has_low_ceiling() != 0) {
                if (m_horz_speed != 0) {
                    update_sliding(FX32_CONST(4));
                    deflect_slide_off_wall();
                } else {
                    if (m_is_mega == 0) {
                        if (g_controller_inputs[g_active_player_slot].mag >= FX32_CONST(0.125)) {
                            this->change_state(st_crawl);
                            return 1;
                        }
                    }
                }
                u16 bit = m_state_flags & PLAYER_SF_ON_SLIPPERY_FLOOR;
                if (bit != 0) {
                    begin_sliding(1);
                    return 1;
                }
            } else {
                this->set_anim(PLAYER_ANIM_SQUAT_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                m_state_step = CROUCH_STEP_END;
            }
            if (try_crouch_attack())
                return 1;
            if (check_crouch_jump() != 0)
                return 1;
            break;
        case CROUCH_STEP_END:
            if (this->is_anim(PLAYER_ANIM_SQUAT_END) && this->finished_anim()) {
                this->change_state(st_walk);
                m_crouch_timer = CROUCH_TIMER_FRAMES;
            } else {
                check_crouch_jump();
            }
            break;
    }

    advance_anims();
    return 1;
}

int daPly_c::st_crouch_init()
{
    extern unsigned char g_controller_inputs_held[];

    if (m_dash_boost_timer) {
        Audio::play_char_voice(m_character, NCS_SE_VO_STOP, m_cam_space_pos);
    }
    m_state_timer = CROUCH_ENTER_TIMER_FRAMES;
    if (g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_JUMP) {
        if (check_crouch_jump())
            return 1;
    }
    if (m_state_step == CROUCH_STEP_START) {
        this->set_anim(PLAYER_ANIM_SQUAT_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        m_prev_angle.y = m_angle.y;
    } else if (m_state_step == CROUCH_STEP_WAIT) {
        this->set_anim(PLAYER_ANIM_SQUAT_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    return 1;
}

int daPly_c::st_hold_heavy_main()
{
    extern u16 g_controller_inputs_pressed[];
    extern s16 g_controller_inputs_mag[];
    extern u8 g_controller_inputs_touching[];
    extern u16 g_controller_inputs_held[];

    int target_speed = 0;

    if (m_held_obj == 0) {
        this->change_state(st_walk);
        return 1;
    }

    if (m_state_step == 0) {
        u32 anim = s_hold_heavy_anims[m_state_work];
        if (this->is_anim(anim)) {
            if (this->finished_anim()) {
                m_state_step = 1;
            } else {
                u32 arg = (u8)create_param;
                int model_idx = this->get_body_model_id(arg, 0);
                if (m_models.m_body_models[model_idx]->will_hit_frame(PLY_LIFT_GRAB_FRAME)) {
                    dActor_c* heavy = m_held_obj;
                    if (heavy != 0) {
                        heavy->m_flags |= ACTOR_FLAG_CARRIED;
                    }
                }
            }
        }
        approach_linear(m_horz_speed, 0, FX32_ONE);
    } else {
        {
            u16 flags = g_controller_inputs[g_active_player_slot].pressed;
            if (flags & PLAYER_INPUT_ATTACK) {
                this->change_state(st_throw);
                return 1;
            }

            if (m_is_airborne != 0) {
                drop_held_obj();
                this->change_state(st_fall);
                m_hold_heavy_timer = HOLD_HEAVY_TIMER_FRAMES;
                return 1;
            }

            {
                s16 t = g_controller_inputs[g_active_player_slot].mag;
                if (t != 0) {
                    approach_angle(&m_prev_angle.y, m_desired_angle_y, 8, DEG(22.5), DEG(5.625));
                    target_speed = s_character_hold_heavy_speeds[create_param];
                }
            }
        }

        {
            if (g_controller_inputs[g_active_player_slot].touching == 0) {
                if (!(g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_DASH)) {
                    target_speed >>= 1;
                }
            } else {
                target_speed = scale_by_stick_mag(target_speed, 0);
            }
            update_ground_speed(target_speed, FX32_CONST(1));
        }

        if (m_horz_speed == 0) {
            m_angle.y = m_prev_angle.y;
        } else if (create_param == PLAYER_CHAR_LUIGI) {
            approach_angle(&m_angle.y, m_prev_angle.y, 0x10, DEG(22.5), DEG(1.40625));
        } else {
            approach_angle(&m_angle.y, m_prev_angle.y, 8, DEG(45), DEG(5.625));
        }

        if (m_horz_speed == 0) {
            if (this->finished_anim()
                || !m_models.m_body_models[this->get_body_model_id((u8)create_param, 0)]->get_flags()) {
                this->set_anim(
                        s_hold_heavy_anims[m_state_work + HEAVY_CARRY_ANIM_WAIT_OFFSET],
                        PLAYER_ANIM_FLAG_LOOP,
                        FX32_ONE,
                        0
                );
            }
        } else {
            update_carry_walk_anim(s_hold_heavy_anims[m_state_work + HEAVY_CARRY_ANIM_WALK_OFFSET]);
        }
    }
    advance_anims();
    return 1;
}

int daPly_c::st_hold_heavy_init()
{
    m_state_work = 0;
    this->set_anim(s_hold_heavy_anims[m_state_work], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    Audio::play_char_voice(m_character, NCS_SE_VO_GRASP, m_cam_space_pos);
    return 1;
}

int daPly_c::st_hold_light_cleanup()
{
    if (m_held_obj) {
        m_held_obj->m_flags |= ACTOR_FLAG_CARRIED;
    }
    return 1;
}

int daPly_c::st_hold_light_main()
{
    extern s16 g_controller_inputs_mag[];
    extern u8 g_controller_inputs_touching[];
    extern u16 g_controller_inputs_held[];
    extern u16 g_controller_inputs_pressed[];

    if (m_held_obj == 0) {
        this->change_state(st_walk);
        return 1;
    }
    if (should_begin_sliding()) {
        begin_sliding(SLIDE_BY_FACING);
        return 1;
    }

    if (m_state_step == 0) {
        approach_linear(m_horz_speed, 0, FX32_CONST(0.5));
        if (this->is_anim(PLAYER_ANIM_CARRY_START) || this->is_anim(PLAYER_ANIM_N_CARRY_START)) {
            if (this->finished_anim()) {
                if (try_enter_crazed_crate_state(m_held_obj)) {
                    return 1;
                }
                m_prev_angle.y = m_angle.y;
                m_horz_speed = 0;
                m_state_step = 1;
            } else {
                u32 arg = (u8)create_param;
                int model_idx = this->get_body_model_id(arg, 0);
                if (m_models.m_body_models[model_idx]->will_hit_frame(PLY_LIFT_GRAB_FRAME)) {
                    dActor_c* light = m_held_obj;
                    if (light != 0) {
                        u32* cursor = &light->m_flags;
                        *cursor |= ACTOR_FLAG_CARRIED;
                    }
                }
            }
        }
    } else {
        if (try_unused_cancel()) {
            return 1;
        }

        if (m_sink_depth > FX32_CONST(25)) {
            release_held_actor();
            this->change_state(st_walk);
            return 1;
        }

        int target_speed = 0;
        if (g_controller_inputs[g_active_player_slot].mag != 0) {
            s16 t = m_desired_angle_y;
            if (m_state_arg != 0) {
                m_prev_angle.y = t;
                m_state_arg = 0;
            }
            approach_angle(&m_prev_angle.y, t, 4, DEG(45), DEG(11.25));
            target_speed = s_character_hold_light_speeds[create_param];
        }

        if (g_controller_inputs[g_active_player_slot].touching == 0) {
            if (!(g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_DASH)) {
                target_speed = FX_MUL(target_speed, FX32_CONST(0.625));
            }
        } else {
            target_speed = scale_by_stick_mag(target_speed, 0);
        }

        m_state_arg = 0;
        if (m_horz_speed == 0) {
            m_state_arg = 1;
            m_angle.y = m_prev_angle.y;
        } else {
            approach_angle(&m_angle.y, m_prev_angle.y, 8, DEG(45), DEG(11.25));
        }

        update_ground_speed(target_speed, FX32_CONST(1));

        {
            u16 flags = g_controller_inputs[g_active_player_slot].pressed;
            if (flags & PLAYER_INPUT_ATTACK) {
                this->change_state(st_throw);
                return 1;
            }
            if (flags & PLAYER_INPUT_JUMP) {
                m_jump_combo_timer = 0;
                this->change_state(st_jump);
                return 1;
            }
            if (flags & PLAYER_INPUT_CROUCH) {
                if (release_held_actor()) {
                    this->change_state(st_walk);
                }
                return 1;
            }
        }

        if (m_is_airborne != 0) {
            this->change_state(st_fall);
            return 1;
        }
        if (try_start_swing_player()) {
            return 1;
        }

        if (m_horz_speed == 0) {
            if (this->finished_anim()
                || !m_models.m_body_models[this->get_body_model_id((u8)create_param, 0)]->get_flags()) {
                dActor_c* light = m_held_obj;
                u32 animId = PLAYER_ANIM_CARRY_WAIT;
                if (light != 0) {
                    if (is_flag_set(light, ACTOR_FLAG_CARRY_HIGH)) {
                        animId = PLAYER_ANIM_N_CARRY_WAIT;
                        if (create_param == PLAYER_CHAR_WARIO) {
                            if (is_actor_id(light, da_ply_actor_bombhei)) {
                                animId = PLAYER_ANIM_CARRY_WAIT;
                            }
                        }
                    }
                }
                this->set_anim(animId, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            }
        } else {
            update_carry_walk_anim(0x48);
        }
    }
    advance_anims();
    return 1;
}

int daPly_c::st_hold_light_init()
{
    if (m_horz_speed >= scale_by_char_factor(FX32_CONST(28))) {
        m_horz_speed = scale_by_char_factor(FX32_CONST(28));
    }
    if (m_state_step == 0) {
        dActor_c* held = m_held_obj;
        unsigned int anim = PLAYER_ANIM_CARRY_START;
        if (held != 0) {
            if (is_flag_set(held, ACTOR_FLAG_CARRY_HIGH)) {
                anim = PLAYER_ANIM_N_CARRY_START;
                if (create_param == PLAYER_CHAR_WARIO) {
                    if (is_actor_id(held, da_ply_actor_bombhei))
                        anim = PLAYER_ANIM_CARRY_START;
                }
            }
        }
        this->set_anim(anim, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        Audio::play_char_voice(m_character, NCS_SE_VO_GRASP, m_cam_space_pos);
    }
    m_state_work = 0;
    m_angle_y_speed = 0;
    m_state_arg = 0;
    return 1;
}

void daPly_c::update_carry_walk_anim(u32 param)
{
    typedef struct {
        u8 pad[CONTROLLER_INPUT_STRIDE];
    } InputSlotView;
    extern InputSlotView g_controller_inputs_touching[];
    extern InputSlotView g_controller_inputs_held[];
    extern InputSlotView g_controller_inputs_mag[];

    int idx_value;
    int flag;
    int id;
    u32 w;
    int state;
    int target;

    idx_value = g_active_player_slot;
    flag = 0;
    if (g_controller_inputs[idx_value].touching == 0) {
        if ((g_controller_inputs[idx_value].held & PLAYER_INPUT_DASH) == 0)
            flag = 1;
    } else {
        if (g_controller_inputs[idx_value].mag < FX32_CONST(0.7))
            flag = 1;
    }

    if (create_param == PLAYER_CHAR_WARIO && flag == 0) {
        dExtFrameCtrl_c& anim
                = *m_models.m_body_models[get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)];
        w = anim.curr_frame;

        set_anim(PLAYER_ANIM_RUN, PLAYER_ANIM_FLAG_LOOP, FX32_CONST(2.5), w >> 12);
    } else {
        int v = m_horz_speed;
        int shift = v >> 3;
        if (shift < FX32_CONST(0.25))
            shift = FX32_CONST(0.25);
        set_anim(param, PLAYER_ANIM_FLAG_LOOP, shift, 0);
    }

    id = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    if (!m_models.m_body_models[id]->will_hit_frame(PLY_FOOTSTEP_FRAME_A)) {
        id = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        if (!m_models.m_body_models[id]->will_hit_frame(PLY_FOOTSTEP_FRAME_B))
            return;
    }

    if (m_is_in_shallow_water != 0) {
        u32 new_id = ParticleFx::EffectSystem::new_check_water_ripple(
                m_particle1, PTCL_SHALLOW_WATER_LAND, m_pos.x, g_water_height, m_pos.z, 0
        );
        m_particle1 = new_id;
        return;
    }

    sound_play_at_with_pitch(
            NCS_SEQARC_PLAYER, m_ground_sound_type + NCS_SE_PT_WALK_NOCODE, &m_cam_space_pos, m_horz_speed
    );

    state = m_ground_sound_type;
    target = -1;
    if (state != GROUND_SOUND_SNOW) {
        if (state != GROUND_SOUND_SAND) {
            if (state == GROUND_SOUND_FLOWER)
                target = PTCL_MEGA_FOOTSTEP_FLOWER;
        } else
            target = PTCL_MEGA_FOOTSTEP_SAND;
    } else
        target = PTCL_MEGA_FOOTSTEP_SNOW;
    if (target == -1)
        return;

    ParticleFx::EffectSystem::new_simple(target, m_pos.x, m_pos.y, m_pos.z);
}

int daPly_c::st_wait_quicksand_main()
{
    int v = m_sink_depth;
    if (v < FX32_CONST(30)) {
        this->change_state(s_state_wait);
        return 1;
    }
    if (v >= FX32_CONST(70)) {
        this->set_anim(PLAYER_ANIM_FALL_SAND, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    if (m_sink_depth >= FX32_CONST(180)) {
        if (die(PLAYER_DEATH_QUICKSAND))
            return 1;
    }
    check_wait_cancels(0);
    advance_anims();
    return 1;
}

int daPly_c::st_wait_quicksand_init()
{
    this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    m_state_work = 0;
    return 1;
}

int daPly_c::has_sleep_bubble()
{
    if (create_param == PLAYER_CHAR_YOSHI && m_sleep_stage == YOSHI_SLEEP_STAGE_BUBBLE && m_state_phase == 0)
        return 1;
    return 0;
}

void daPly_c::fall_asleep()
{
    change_state(daPly_c::s_state_wait);
    set_anim(PLAYER_ANIM_LIE_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    m_state_step = PLAYER_WAIT_STEP_LYING;
    m_sleep_bubble_scale.x = 0;
    m_sleep_bubble_scale.y = 0;
    m_sleep_bubble_scale.z = 0;
    m_sleep_stage = YOSHI_SLEEP_STAGE_BUBBLE;
    m_state_arg = 0;
}

int daPly_c::check_wait_cancels(int arg)
{
    extern char g_controller_inputs_mag[];

    if (g_controller_inputs[g_active_player_slot].mag > arg) {
        change_state(st_walk);
        return 1;
    }
    if ((unsigned short)(m_state_flags & PLAYER_SF_CAMERA_ZOOM)) {
        try_enter_camera_zoom_state();
        return 1;
    }
    return check_ground_cancels(0);
}

int daPly_c::st_wait_cleanup()
{
    extern dCamera_c* g_camera;

    dCamera_c* camera = g_camera;
    camera->m_flags &= ~ACTOR_FLAG_DROPPED;
    m_sleep_stage = 0;
    if (!IsVsMode()
        && ((g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) == 0 || is_castle_fall_cutscene_running()
        )) {
        if (m_anim_script_id == ANIM_SCRIPT_ED_FLY)
            m_root_motion_mode = ROOT_MOTION_OFF;
        m_anim_script_id = ANIM_SCRIPT_NONE;
        m_anim_script_step = 0;
    }
    return 1;
}

int daPly_c::st_wait_main()
{
    extern dCamera_c* g_camera;
    extern unsigned char g_controller_inputs_held[];
    extern unsigned char g_controller_inputs_pressed[];
    if ((unsigned short)(m_state_flags & PLAYER_SF_ON_SLIPPERY_FLOOR)) {
        begin_sliding(SLIDE_BY_FACING);
        return 1;
    }
    if (try_unused_cancel()) {
        return 1;
    }
    if (try_enter_teleport_state()) {
        return 1;
    }
    if (m_sink_depth >= FX32_CONST(30)) {
        this->change_state(st_wait_quicksand);
        return 1;
    }

    {
        unsigned char st = m_state_step;
        dCamera_c* camera = g_camera;
        switch (st) {
            default:
                break;

            case PLAYER_WAIT_STEP_TIRED: {
                if (!(g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_DASH)
                    && m_models.m_body_models
                               [this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)]
                                       ->will_hit_frame(0)) {
                    Audio::play_char_voice(m_character, NCS_SE_VO_TIRED, m_cam_space_pos);
                }
            }
            case PLAYER_WAIT_STEP_STAND: {
                if (!IsVsMode()
                    && (!(g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE)
                        || is_castle_fall_cutscene_running()))
                    (this)->update_anim_script();
                else if (update_wait_anim() != 0)
                    break;
                {
                    short lvl0 = g_controller_inputs[g_active_player_slot].mag;
                    if (lvl0 != 0) {
                        int thr0 = (g_controller_inputs[g_active_player_slot].mode
                                    != CONTROLLER_MODE_DUAL_HAND)
                                ? STICK_LOW_SINGLE
                                : STICK_LOW_DUAL;
                        if (lvl0 < thr0) {
                            m_prev_angle.y = m_desired_angle_y;
                            m_angle.y = m_prev_angle.y;
                        }
                    }
                    {
                        int stick_threshold = (g_controller_inputs[g_active_player_slot].mode
                                     != CONTROLLER_MODE_DUAL_HAND)
                                ? STICK_LOW_SINGLE
                                : STICK_LOW_DUAL;
                        check_wait_cancels(stick_threshold);
                    }
                }
                break;
            }

            case PLAYER_WAIT_STEP_IN_GAS: {
                if (m_is_metal != 0 || m_is_vanish != 0) {
                    m_state_step = PLAYER_WAIT_STEP_STAND;
                    this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                    m_state_timer = SLEEP_IDLE_FRAMES;
                }
                {
                    short lvl10 = g_controller_inputs[g_active_player_slot].mag;
                    if (lvl10 != 0) {
                        int thr10 = (g_controller_inputs[g_active_player_slot].mode
                                     != CONTROLLER_MODE_DUAL_HAND)
                                ? STICK_LOW_SINGLE
                                : STICK_LOW_DUAL;
                        if (lvl10 < thr10) {
                            m_prev_angle.y = m_desired_angle_y;
                            m_angle.y = m_prev_angle.y;
                        }
                    }
                    {
                        int stick_threshold = (g_controller_inputs[g_active_player_slot].mode
                                      != CONTROLLER_MODE_DUAL_HAND)
                                ? STICK_LOW_SINGLE
                                : STICK_LOW_DUAL;
                        check_wait_cancels(stick_threshold);
                    }
                }
                break;
            }

            case PLAYER_WAIT_STEP_FALL_ASLEEP: {
                if (this->finished_anim()) {
                    this->set_anim(PLAYER_ANIM_SLEEP_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                    m_state_step = PLAYER_WAIT_STEP_ASLEEP;
                }
                {
                    unsigned int x1 = create_param;
                    switch (x1) {
                        default:
                            break;
                        case PLAYER_CHAR_MARIO: {
                            int id_a = this->get_body_model_id(x1 & PLAYER_PARAM_CHAR_MASK, 0);
                            dExtAnmModel_c* anim_a = m_models.m_body_models[id_a];
                            if (anim_a->will_hit_frame(ANIM_MARIO_YAWN_VOICE_FRAME)) {
                                Audio::play_char_voice(m_character, NCS_SE_VO_AKUBI, m_cam_space_pos);
                            } else if (m_models.m_body_models[this->get_body_model_id(
                                                                      create_param & PLAYER_PARAM_CHAR_MASK, 0
                                                              )]
                                               ->will_hit_frame(ANIM_MARIO_TAPWAIST_FRAME_A)
                                       || m_models
                                                  .m_body_models[this->get_body_model_id(
                                                          create_param & PLAYER_PARAM_CHAR_MASK, 0
                                                  )]
                                                  ->will_hit_frame(ANIM_MARIO_TAPWAIST_FRAME_B)) {
                                Audio::play_bank0(NCS_SE_PT_MARIO_TAPWAIST, m_cam_space_pos);
                            }
                            break;
                        }
                        case PLAYER_CHAR_LUIGI: {
                            int id_d = this->get_body_model_id(x1 & PLAYER_PARAM_CHAR_MASK, 0);
                            dExtAnmModel_c* anim_d = m_models.m_body_models[id_d];
                            if (anim_d->will_hit_frame(ANIM_LUIGI_YAWN_VOICE_FRAME)) {
                                Audio::play_char_voice(m_character, NCS_SE_VO_AKUBI, m_cam_space_pos);
                            } else {
                                int id_e = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
                                dExtAnmModel_c* anim_e = m_models.m_body_models[id_e];
                                if (anim_e->will_hit_frame(ANIM_LUIGI_HANDRUB_FRAME)) {
                                    Audio::play_bank0(NCS_SE_PT_HANDRUB, m_cam_space_pos);
                                }
                            }
                            break;
                        }
                        case PLAYER_CHAR_WARIO: {
                            int id_f = this->get_body_model_id(x1 & PLAYER_PARAM_CHAR_MASK, 0);
                            dExtAnmModel_c* anim_f = m_models.m_body_models[id_f];
                            if (anim_f->will_hit_frame(ANIM_WARIO_NECK_FRAME)) {
                                Audio::play_bank0(NCS_SE_PT_WARIO_NECK, m_cam_space_pos);
                            } else if (m_models.m_body_models[this->get_body_model_id(
                                                                      create_param & PLAYER_PARAM_CHAR_MASK, 0
                                                              )]
                                               ->will_hit_frame(ANIM_WARIO_SHOULDER_FRAME_A)
                                       || m_models
                                                  .m_body_models[this->get_body_model_id(
                                                          create_param & PLAYER_PARAM_CHAR_MASK, 0
                                                  )]
                                                  ->will_hit_frame(ANIM_WARIO_SHOULDER_FRAME_B)) {
                                Audio::play_bank0(NCS_SE_PT_WARIO_SHOULDER, m_cam_space_pos);
                            }
                            break;
                        }
                        case PLAYER_CHAR_YOSHI: {
                            int id_i = this->get_body_model_id(x1 & PLAYER_PARAM_CHAR_MASK, 0);
                            dExtAnmModel_c* anim_i = m_models.m_body_models[id_i];
                            if (anim_i->will_hit_frame(ANIM_YOSHI_BOUND_FRAME)) {
                                Audio::play_bank0(NCS_SE_PT_BOUND_NOCODE, m_cam_space_pos);
                            }
                            break;
                        }
                    }
                }
                if (check_wait_cancels(0)) {
                    camera->m_flags &= ~ACTOR_FLAG_DROPPED;
                    Audio::play_char_voice(m_character, NCS_SE_VO_STOP, m_cam_space_pos);
                }
                break;
            }

            case PLAYER_WAIT_STEP_ASLEEP: {
                if (m_mute_sleep_voice == 0
                    && m_models.m_body_models
                               [this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)]
                                       ->will_hit_frame(1)) {
                    Audio::play_char_voice(m_character, NCS_SE_VO_SLEEP0, m_cam_space_pos);
                }
                if (!IsVsMode()
                    && ((g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) == 0
                        || is_castle_fall_cutscene_running()))
                    break;
                if (m_state_timer == 0) {
                    Audio::play_char_voice(m_character, NCS_SE_VO_STOP, m_cam_space_pos);
                    this->set_anim(PLAYER_ANIM_SLEEP_TO_LIE, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                    m_state_step = PLAYER_WAIT_STEP_LIE_DOWN;
                    m_sleep_stage = 1;
                }
                if (g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_JUMP) {
                    this->change_state(st_jump);
                    camera->m_flags &= ~ACTOR_FLAG_DROPPED;
                    Audio::play_char_voice(m_character, NCS_SE_VO_STOP, m_cam_space_pos);
                    return 1;
                }
                if (check_wake_up_input() == 1
                    || (unsigned short)(m_state_flags & PLAYER_SF_CAMERA_ZOOM) != 0) {
                    this->set_anim(PLAYER_ANIM_SLEEP_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                    m_state_step = PLAYER_WAIT_STEP_END;
                }
                break;
            }

            case PLAYER_WAIT_STEP_LIE_DOWN: {
                if (this->finished_anim()) {
                    this->set_anim(PLAYER_ANIM_LIE_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                    m_state_step = PLAYER_WAIT_STEP_LYING;
                    m_sleep_bubble_scale.x = 0;
                    m_sleep_bubble_scale.y = 0;
                    m_sleep_bubble_scale.z = 0;
                    m_sleep_stage = YOSHI_SLEEP_STAGE_BUBBLE;
                    m_state_arg = 1;
                }
                if ((unsigned short)(m_state_flags & PLAYER_SF_CAMERA_ZOOM) != 0) {
                    try_enter_camera_zoom_state();
                    return 1;
                }
                break;
            }

            case PLAYER_WAIT_STEP_SHIVER_START: {
                if (this->finished_anim()) {
                    m_state_step = PLAYER_WAIT_STEP_SHIVER;
                    this->set_anim(PLAYER_ANIM_COLD_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                }
                check_wait_cancels(0);
                break;
            }

            case PLAYER_WAIT_STEP_LYING: {
                if (m_state_phase == 0) {
                    update_sleep_bubble();
                    if (m_mute_sleep_voice == 0
                        && m_models.m_body_models
                                   [this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)]
                                           ->will_hit_frame(SLEEP_VOICE_FRAME)) {
                        Audio::play_char_voice(m_character, NCS_SE_VO_SLEEP1, m_cam_space_pos);
                    }
                }
                {
                    if (!IsVsMode()
                        && ((g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) == 0
                            || is_castle_fall_cutscene_running()))
                        break;
                    if (check_wake_up_input() == 1 || m_sleep_bubble_scale.x >= FX32_CONST(3)
                        || m_is_in_shallow_water != 0
                        || (unsigned short)(m_state_flags & PLAYER_SF_CAMERA_ZOOM)) {
                        (this)->play_yoshi_wake_up_effect();
                        m_sleep_stage = 0;
                        this->set_anim(PLAYER_ANIM_LIE_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                        m_state_step = PLAYER_WAIT_STEP_END;
                    }
                }
                break;
            }

            case PLAYER_WAIT_STEP_SHIVER: {
                if (check_wake_up_input() == 1) {
                    this->set_anim(PLAYER_ANIM_COLD_WAIT_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                    m_state_step = PLAYER_WAIT_STEP_END;
                }
                break;
            }

            case PLAYER_WAIT_STEP_TIRED_START: {
                if (this->finished_anim()) {
                    this->set_anim(PLAYER_ANIM_DAMAGE_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                    m_state_step = PLAYER_WAIT_STEP_TIRED;
                }
                if ((unsigned short)(m_state_flags & PLAYER_SF_HELD_BY_MESSAGE) == 0) {
                    check_wait_cancels(0);
                }
                break;
            }

            case PLAYER_WAIT_STEP_END: {
                if (this->finished_anim()) {
                    this->change_state(st_walk);
                }
                break;
            }
        }
    }

    advance_anims();
    return 1;
}

int daPly_c::check_wake_up_input()
{
    struct InputHalfView {
        short value;
        char pad[CONTROLLER_INPUT_STRIDE - sizeof(short)];
    };
    extern struct InputHalfView g_controller_inputs_mag[];
    extern struct InputHalfView g_controller_inputs_pressed[];
    extern dCamera_c* g_camera;

    unsigned char idx_value = g_active_player_slot;
    dCamera_c* cursor = g_camera;
    int cond = (g_controller_inputs_mag[idx_value].value >= FX32_CONST(0.125));
    if (cond
        | (((unsigned short)g_controller_inputs_pressed[idx_value].value)
           & (PLAYER_INPUT_ATTACK | PLAYER_INPUT_JUMP | PLAYER_INPUT_CROUCH | PLAYER_INPUT_DASH))) {
        cursor->m_flags &= ~ACTOR_FLAG_DROPPED;
        Audio::play_char_voice(m_character, NCS_SE_VO_STOP, m_cam_space_pos);
        return 1;
    }
    if (m_is_airborne == 0)
        return 0;
    cursor->m_flags &= ~ACTOR_FLAG_DROPPED;
    change_state(st_fall);
    return WAKE_UP_AIRBORNE;
}

void daPly_c::play_yoshi_wake_up_effect()
{
    FxVec3 v;
    FxVec3 off;
    if (this->m_is_in_shallow_water != 0)
        return;
    if (this->create_param != PLAYER_CHAR_YOSHI)
        return;
    Audio::play_bank0(NCS_SE_PT_YOSSY_BUBBLE, this->m_cam_space_pos);
    Audio::play_char_voice(this->m_character, NCS_SE_VO_SLEEP_STOP, this->m_cam_space_pos);
    off.x = 0;
    off.y = FX32_CONST(30);
    off.z = FX32_CONST(100);
    vec3_rotate_y_and_translate(&v, &this->m_pos, this->m_angle.y, &off);
    ParticleFx::EffectSystem::new_simple(PTCL_PIRANHA_WAKE_A, v.x, v.y, v.z);
    ParticleFx::EffectSystem::new_simple(PTCL_PIRANHA_WAKE_B, v.x, v.y, v.z);
}

void daPly_c::update_sleep_bubble()
{
    int v;
    int bubble_scale;
    u32 id;

    id = create_param;
    if (id != PLAYER_CHAR_YOSHI)
        return;

    bubble_scale = m_sleep_bubble_scale.x;
    {
        dExtFrameCtrl_c& anim = *m_models.m_body_models[get_body_model_id(id & PLAYER_PARAM_CHAR_MASK, 0)];
        v = (u32)(anim.curr_frame << 4) >> 0x10;
    }

    if (v >= SLEEP_BUBBLE_SHRINK_FIRST_FRAME && v <= SLEEP_BUBBLE_SHRINK_LAST_FRAME) {
        bubble_scale -= SLEEP_BUBBLE_STEP;
    } else if (v >= SLEEP_BUBBLE_GROW_FIRST_FRAME && v <= SLEEP_BUBBLE_GROW_LAST_FRAME) {
        if (bubble_scale < SLEEP_BUBBLE_FAST_FROM)
            bubble_scale += SLEEP_BUBBLE_STEP;
        else
            bubble_scale += SLEEP_BUBBLE_FAST_STEP;
    } else if (v == SLEEP_BUBBLE_POP_FRAME) {
        if (m_state_arg != 0)
            bubble_scale += SLEEP_BUBBLE_POP_STEP;
    }

    if (bubble_scale < DEG(5.625))
        bubble_scale = DEG(5.625);
    if (bubble_scale > DEG(90))
        bubble_scale = DEG(90);
    m_sleep_bubble_scale.x = bubble_scale;
    m_sleep_bubble_scale.y = bubble_scale;
    m_sleep_bubble_scale.z = bubble_scale;
}

int daPly_c::update_wait_anim()
{
    typedef struct {
        u16 flags;
        char pad[CONTROLLER_INPUT_STRIDE - sizeof(u16)];
    } HeldInputView;
    extern HeldInputView g_controller_inputs_held[];
    extern dCamera_c* g_camera;

    int anim_speed;
    int id;

    m_dash_boost_timer = 0;
    if (m_is_mega != 0) {
        return 0;
    }

    if ((unsigned short)(m_state_flags & PLAYER_SF_HELD_BY_MESSAGE)) {
        return 1;
    }

    if (g_controller_inputs_held[g_active_player_slot].flags & PLAYER_INPUT_DASH) {
        if (m_state_work < DASH_CHARGE_FRAMES) {
            m_state_work += 1;
            anim_speed = m_state_work * DASH_ANIM_SPEED_STEP + FX32_CONST(1);
        } else {
            m_dash_boost_timer = DASH_BOOST_TIMER_FRAMES;
            anim_speed = FX32_CONST(3);
            if (m_is_in_shallow_water == 0) {
                ParticleFx::running_sliding_dust_at(m_pos.x, m_pos.y, m_pos.z);
            }
        }

        set_anim(PLAYER_ANIM_RUN, PLAYER_ANIM_FLAG_LOOP, anim_speed, 0);

        id = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        if (m_models.m_body_models[id]->will_hit_frame(PLY_FOOTSTEP_FRAME_A)
            || (id = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0),
                m_models.m_body_models[id]->will_hit_frame(PLY_FOOTSTEP_FRAME_B))) {
            play_landing_effects();
        }
        return 0;
    }

    m_state_work = 0;
    {
        int flag = 0;
        if (g_game_mode == GAME_MODE_VS)
            flag = 1;
        if (flag != 0) {
            set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            return 0;
        }
    }

    if (m_sink_depth > FX32_CONST(50)) {
        set_anim(PLAYER_ANIM_SDROP_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        return 0;
    }

    if (m_state_step == PLAYER_WAIT_STEP_STAND) {
        set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        if (m_state_timer == 0) {
            char v = g_current_sublevel;
            if (v == SUBLEVEL_SNOW_LAND || v == SUBLEVEL_SNOW_MT || (unsigned)(v - SUBLEVEL_EX_W_MAP) <= 1) {
                set_anim(PLAYER_ANIM_COLD_WAIT_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                m_state_step = PLAYER_WAIT_STEP_SHIVER_START;
            } else {
                m_state_timer = WAIT_SLEEP_TIMER_FRAMES;
                set_anim(PLAYER_ANIM_SLEEP_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                m_state_step = PLAYER_WAIT_STEP_FALL_ASLEEP;
            }
            g_camera->m_flags |= CAMERA_FLAG_FOV_BLEND;
        }
    } else {
        set_anim(PLAYER_ANIM_DAMAGE_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    return 0;
}

int daPly_c::st_wait_init()
{
    m_state_phase = 0;
    if (!IsVsMode()
        && ((g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) == 0 || is_castle_fall_cutscene_running()
        )) {
        this->set_anim(PLAYER_ANIM_OP_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        m_state_step = PLAYER_WAIT_STEP_STAND;
        return 1;
    }

    if (m_is_mega != 0) {
        if (!IsVsMode() && !(g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE))
            this->set_anim(PLAYER_ANIM_SU_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        m_state_timer = SLEEP_IDLE_FRAMES;
        return 1;
    }

    if (m_toxic_surface_y != PLY_NO_FLOOR_Y && m_pos.y < m_toxic_surface_y - FX32_CONST(100)
        && m_is_metal == 0 && m_is_vanish == 0) {
        m_state_step = PLAYER_WAIT_STEP_IN_GAS;
        this->set_anim(PLAYER_ANIM_GAS_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        return 1;
    }

    m_state_step = PLAYER_WAIT_STEP_STAND;
    if (m_sink_depth > FX32_CONST(50)) {
        this->set_anim(PLAYER_ANIM_SDROP_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    } else if (this->get_health() <= LOW_HEALTH_TIRED_MAX) {
        m_state_step = PLAYER_WAIT_STEP_TIRED_START;
        this->set_anim(PLAYER_ANIM_DAMAGE_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    } else {
        this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    m_state_timer = SLEEP_IDLE_FRAMES;
    return 1;
}

void daPly_c::reverse_heading()
{
    m_horz_speed = -m_horz_speed;
    m_angle.y = m_angle.y + DEG(180);
    m_prev_angle.y = m_angle.y;
}

int daPly_c::st_turn_around_main()
{
    extern u16 g_controller_inputs_pressed[];
    extern s16 g_controller_inputs_mag[];
    int r5v;
    s16 angle;
    int sel;
    int raw;
    int speed;

    raw = m_desired_angle_y;
    if (g_controller_inputs[g_active_player_slot].mag != 0) {
        angle = (s16)(raw + DEG(180));
        sel = (m_horz_speed < 0) ? FX32_CONST(1.5) : FX32_CONST(8);
        r5v = get_slope_decel(sel);
        approach_angle(&m_prev_angle.y, angle, 0x10, DEG(22.5), DEG(2.8125));
        speed = scale_by_char_factor(FX32_CONST(40));
        approach_linear(m_horz_speed, -speed, r5v);
    } else {
        this->change_state(st_walk);
        return 1;
    }

    approach_angle(&m_angle.y, m_prev_angle.y, 8, DEG(45), DEG(11.25));

    if ((g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_JUMP) != 0) {
        this->change_state(st_side_flip);
    } else if (m_is_airborne != 0) {
        this->change_state(st_fall);
    } else if (m_horz_speed <= FX32_CONST(18)) {
        if (!this->is_anim(PLAYER_ANIM_TRNED))
            this->set_anim(PLAYER_ANIM_TRNED, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        if (this->finished_anim()) {
            reverse_heading();
            this->change_state(st_walk);
        }
    } else {
        spawn_ground_dust();
        m_looping_sound_handle = sound_keep_looping_at_scaled(
                m_looping_sound_handle,
                NCS_SEQARC_PLAYER,
                m_ground_sound_type + NCS_SE_PL_SLIP_NOCODE,
                &m_cam_space_pos,
                m_horz_speed,
                0
        );
    }

    advance_anims();
    return 1;
}

int daPly_c::st_turn_around_init()
{
    this->set_anim(PLAYER_ANIM_TURN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = 0;
    return 1;
}

int daPly_c::check_ground_cancels(int arg)
{
    extern unsigned char g_controller_inputs_pressed[];
    extern unsigned char g_controller_inputs_held[];

    if ((unsigned short)(m_state_flags & PLAYER_SF_TALK_PENDING))
        return 0;

    if (should_begin_sliding() != 0) {
        begin_sliding(SLIDE_BY_FACING);
        return 1;
    }
    if (try_enter_dizzy_stars_state() != 0)
        return 1;
    if (try_resume_mouthful() != 0)
        return 1;

    {
        unsigned short buttons = g_controller_inputs[g_active_player_slot].pressed;
        if (buttons & PLAYER_INPUT_ATTACK) {
            return begin_attack() != 0;
        }
        if ((g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_CROUCH) && (arg & 1) == 0) {
            if (has_swallowable_mouth_obj() != 0) {
                change_state(st_swallow);
            } else {
                m_state_step = 0;
                change_state(st_crouch);
            }
            return 1;
        }
        if (buttons & PLAYER_INPUT_JUMP) {
            if (m_crouch_timer == 0) {
                change_state(st_jump);
                return 1;
            }
            if (check_crouch_jump() != 0)
                return 1;
        }
    }

    if (m_is_airborne != 0) {
        if (m_pos.y - m_ground_y >= FX32_CONST(40)) {
            change_state(st_fall);
            return 1;
        }
    }
    return 0;
}

int daPly_c::st_walk_main()
{
    if ((u16)(m_state_flags & PLAYER_SF_HELD_BY_MESSAGE)) {
        this->change_state(daPly_c::s_state_wait);
        return 1;
    }
    if (try_unused_cancel())
        return 1;
    if (check_ground_cancels(0))
        return 1;

    update_run_dust();
    short start_yaw = m_prev_angle.y;
    if (update_walking_speed())
        return 1;

    tilt_body_walking(start_yaw);

    if (m_horz_speed == 0) {
        m_angle.y = m_prev_angle.y;
    } else {
        approach_angle(&m_angle.y, m_prev_angle.y, 4, DEG(45), DEG(11.25));
    }

    if (m_is_braking != 0) {
        if (!this->is_anim(PLAYER_ANIM_BREND)) {
            int outcome = sound_keep_looping_at_scaled(
                    m_looping_sound_handle,
                    NCS_SEQARC_PLAYER,
                    m_ground_sound_type + NCS_SE_PL_SLIP_NOCODE,
                    &m_cam_space_pos,
                    m_horz_speed,
                    0
            );
            m_looping_sound_handle = outcome;
        }
        if (this->finished_anim()) {
            if (this->is_anim(PLAYER_ANIM_BRAKE)) {
                if (m_horz_speed == 0) {
                    this->set_anim(PLAYER_ANIM_BREND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                }
            } else {
                if (this->is_anim(PLAYER_ANIM_BREND)) {
                    clear_braking();
                }
            }
        }
    } else if (m_horz_speed == 0
               && (g_controller_inputs[g_active_player_slot].mag
                           < ((g_controller_inputs[g_active_player_slot].mode != CONTROLLER_MODE_DUAL_HAND)
                                      ? STICK_LOW_SINGLE
                                      : STICK_LOW_DUAL)
                                   - (m_is_walk_pace << 7)
                   || (u16)(m_state_flags & (PLAYER_SF_CAMERA_ZOOM | PLAYER_SF_TELEPORT_REQUEST)) != 0)) {
        if (m_is_mega != 0) {
            if (this->finished_anim() && this->is_anim(PLAYER_ANIM_SU_WALK_END)) {
                this->change_state(daPly_c::s_state_wait);
                m_state_work = 1;
                try_enter_camera_zoom_state();
            }
        } else if (this->finished_anim()
                   || !m_models.m_body_models[this->get_body_model_id((u8)create_param, 0)]->get_flags()) {
            this->change_state(daPly_c::s_state_wait);
            m_state_work = 1;
            try_enter_camera_zoom_state();
        }
    } else {
        update_walk_anim();
        m_state_work = 1;
    }
    advance_anims();
    return 1;
}

extern "C" {
static inline s16 get_stick(void)
{
    extern short g_controller_inputs_mag[];
    return *((s16*)(((char*)g_controller_inputs_mag) + g_active_player_slot * CONTROLLER_INPUT_STRIDE));
}
static inline u8 get_mode(void)
{
    return g_controller_inputs[g_active_player_slot].mode;
}
static inline u8 get_touching(void)
{
    extern unsigned char g_controller_inputs_touching[];
    return g_controller_inputs[g_active_player_slot].touching;
}
static inline int stick_lo(void)
{
    return (get_mode() != CONTROLLER_MODE_DUAL_HAND) ? STICK_LOW_SINGLE : STICK_LOW_DUAL;
}
static inline int stick_hi(void)
{
    return (get_mode() != CONTROLLER_MODE_DUAL_HAND) ? STICK_HIGH_SINGLE : STICK_HIGH_DUAL;
}
static inline int stick_scale(void)
{
    return (get_mode() != CONTROLLER_MODE_DUAL_HAND) ? STICK_SCALE_SINGLE : STICK_SCALE_DUAL;
}
static inline int stick_lo_spd(void)
{
    return (get_mode() != CONTROLLER_MODE_DUAL_HAND) ? STICK_LOSPD_SINGLE : STICK_LOSPD_DUAL;
}
static inline int stick_hi_spd(void)
{
    return (get_mode() != CONTROLLER_MODE_DUAL_HAND) ? STICK_HISPD_SINGLE : STICK_HISPD_DUAL;
}
}

int daPly_c::update_walking_speed()
{
    extern short g_controller_inputs_mag[];
    extern char g_controller_inputs_held[];
    extern unsigned char g_controller_inputs_touching[];
    int target_speed;
    int acc;
    s16 stick;
    s16 target_yaw;
    int yaw_diff;
    target_speed = 0;
    stick = *((s16*)(((char*)g_controller_inputs_mag) + (g_active_player_slot * CONTROLLER_INPUT_STRIDE)));
    acc = target_speed;
    if ((stick != 0)
        && (((u16)(m_state_flags & (PLAYER_SF_CAMERA_ZOOM | PLAYER_SF_TELEPORT_REQUEST))) == 0)) {
        m_stick_grace_timer = STICK_GRACE_TIMER_FRAMES;
        if ((*((u8*)(g_controller_inputs_touching + (g_active_player_slot * CONTROLLER_INPUT_STRIDE))))
            == 0) {
            target_speed = scale_by_char_factor(FX32_CONST(20));
            acc = FX32_CONST(1);
            if (((g_controller_inputs[g_active_player_slot].held) & PLAYER_INPUT_DASH) == 0) {
                if (m_state_timer != 0) {
                    target_speed = scale_by_char_factor(FX32_CONST(10));
                }
            } else {
                target_speed = scale_by_char_factor(FX32_CONST(40));
            }
        } else {
            if (get_stick() <= stick_lo()) {
                target_speed = 0;
            } else if (get_stick() <= stick_hi()) {
                int t = (get_stick() * stick_scale()) >> 12;
                target_speed = (t - stick_lo_spd()) << 15;
                target_speed = target_speed / (stick_hi_spd() - stick_lo_spd());
            } else {
                int a = scale_by_char_factor(FX32_CONST(40));
                int b = scale_by_char_factor(FX32_CONST(10));
                target_speed = scale_by_stick_mag(a, b);
            }
            acc = FX32_CONST(1);
            if ((*((s16*)(((char*)g_controller_inputs_mag) + (g_active_player_slot * CONTROLLER_INPUT_STRIDE))
                ))
                >= FX32_CONST(0.9375)) {
                acc = FX32_CONST(1);
            }
        }
        if (m_dash_boost_timer != 0) {
            if (((g_controller_inputs[g_active_player_slot].held) & PLAYER_INPUT_DASH) != 0) {
                u8* cursor = &m_dash_boost_timer;
                *cursor = (u8)((*cursor) - 1);
                target_speed = FX_MUL(target_speed, FX32_CONST(1.2));
                acc = FX32_CONST(30);
                spawn_ground_dust();
            } else {
                m_dash_boost_timer = 0;
            }
        }
        {
            int v = m_sink_depth;
            if (v > FX32_CONST(10)) {
                int q = FX32_CONST(6.25) / (v >> 12);
                target_speed = FX_MUL(target_speed, q);
            }
        }
        m_model_offset_y = 0;
        if ((create_param) == PLAYER_CHAR_LUIGI) {
            u16 h = m_water_run_timer;
            if (((h != 0) && (m_water_run_latch != 0)) && (h < WATER_RUN_TIMER_SLOW_FRAMES)) {
                int a = scale_by_char_factor(FX32_CONST(40));
                int prod = h * a;
                {
                    int cap = prod / WATER_RUN_TIMER_SLOW_FRAMES;
                    if (target_speed > cap) {
                        target_speed = cap;
                    }
                }
                {
                    int offset_y = -((WATER_RUN_TIMER_SLOW_FRAMES - h) << 12);
                    offset_y = offset_y * 2;
                    m_model_offset_y = offset_y;
                }
            }
        }
        if (slope_is_steep(get_floor_class(), m_floor_normal.y) != 0) {
            acc = FX32_CONST(1);
        }
        target_yaw = m_desired_angle_y;
        yaw_diff = angle_delta(m_prev_angle.y, target_yaw);
        if (yaw_diff < 0) {
            yaw_diff = -yaw_diff;
        }
        if (yaw_diff > DEG(135)) {
            int cur = m_horz_speed;
            if ((cur >= scale_by_char_factor(FX32_CONST(28))) && (m_is_mega == 0)) {
                change_state(st_turn_around);
                advance_anims();
                return 1;
            }
            if (cur == 0) {
                m_prev_angle.y = target_yaw;
            } else {
                approach_angle(&m_prev_angle.y, target_yaw, 4, DEG(45), DEG(11.25));
            }
        } else {
            int turn_divisor;
            int max_turn_step;
            int slot;
            max_turn_step = DEG(11.25);
            slot = g_active_player_slot * CONTROLLER_INPUT_STRIDE;
            turn_divisor = TURN_DIVISOR_MIN;
            if ((*((g_controller_inputs_touching + slot))) == 0) {
                if ((*((s16*)(((char*)g_controller_inputs_mag) + slot))) >= FX32_CONST(0.625)) {
                    if (angle_delta(m_prev_angle.y, target_yaw) >= DEG(22.5)) {
                        if (m_turn_ramp < TURN_RAMP_MAX) {
                            m_turn_ramp++;
                            turn_divisor = (s16)(TURN_DIVISOR_MAX - (m_turn_ramp >> 1));
                        }
                    } else {
                        turn_divisor = TURN_DIVISOR_MAX;
                        if (m_turn_ramp >= TURN_RAMP_DECAY) {
                            m_turn_ramp -= TURN_RAMP_DECAY;
                        }
                    }
                    max_turn_step = (s16)((TURN_DIVISOR_MAX - (turn_divisor - TURN_DIVISOR_MIN)) << 3);
                } else if (m_turn_ramp >= TURN_RAMP_DECAY) {
                    m_turn_ramp -= TURN_RAMP_DECAY;
                }
            }
            approach_angle(&m_prev_angle.y, target_yaw, turn_divisor, DEG(45), max_turn_step);
        }
        if (m_is_braking != 0) {
            clear_braking();
        }
    } else {
        m_dash_boost_timer = 0;
        if (m_is_braking != 0) {
            acc = get_slope_decel(FX32_CONST(2));
            spawn_ground_dust();
        } else if (m_stick_grace_timer == 0) {
            if (m_is_mega == 0)
                acc = FX32_CONST(1);
            else
                acc = FX32_CONST(4);
            if (m_horz_speed < (-FX32_CONST(10))) {
                m_horz_speed = -FX32_CONST(10);
            }
            if (m_is_mega == 0) {
                if (m_horz_speed > scale_by_char_factor(FX32_CONST(16))) {
                    start_braking();
                }
            }
        }
        if (m_horz_speed < scale_by_char_factor(FX32_CONST(10))) {
            m_state_timer = WALK_TIMER_FRAMES;
        }
    }
    update_ground_speed(target_speed, acc);
    tilt_to_floor(1);
    m_angle.z = 0;
    return 0;
}

void daPly_c::tilt_body_walking(int start_yaw)
{
    int threshold;
    int speed;
    short pitch;
    if (m_is_mega)
        return;
    threshold = scale_by_char_factor(FX32_CONST(28));
    speed = m_horz_speed;
    if (speed < threshold) {
        m_spine_rot[1] = 0;
        m_spine_rot[2] = m_spine_rot[1];
        return;
    }
    pitch = (short)(FX_MUL(((speed - threshold) / 12), 0x1c71));
    {
        short t = pitch;
        if (t >= FX32_CONST(2))
            t = FX32_CONST(2);
        approach_angle(&m_spine_rot[2], t, 4, DEG(45), DEG(1.40625));
    }
    {
        short t = (short)((start_yaw - m_prev_angle.y) * 6);
        if (t < -DEG(30))
            t = -DEG(30);
        else if (t > DEG(30))
            t = DEG(30);
        approach_angle(&m_spine_rot[1], t, 8, DEG(1.40625), 0x10);
    }
}

int daPly_c::st_walk_init()
{
    extern short g_controller_inputs_mag;
    extern unsigned char g_controller_inputs_touching;
    extern CourseRandom s_player_rng;
    if (this->get_health() == 0) {
        m_state_step = 1;
        this->change_state(st_dead_hit);
        return 1;
    }

    if (m_horz_speed > scale_by_char_factor(FX32_CONST(40))) {
        m_horz_speed = scale_by_char_factor(FX32_CONST(40));
    }
    if (m_horz_speed < -FX32_CONST(14)) {
        m_horz_speed = -FX32_CONST(14);
    }

    if (g_controller_inputs[g_active_player_slot].mag == 0) {
        if (IsVsMode()
            || ((g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) && !is_castle_fall_cutscene_running()
            )) {
            if (m_is_mega != 0) {
                this->set_anim(PLAYER_ANIM_SU_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            } else {
                this->set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            }
        }
    } else {
        update_walk_anim();
    }
    m_state_timer = 0;
    if (g_controller_inputs[g_active_player_slot].touching == 0) {
        if (m_horz_speed == 0) {
            m_state_timer = WALK_TIMER_FRAMES;
        }
    }

    m_peak_y = m_pos.y;
    m_state_work = 0;
    m_state_arg = 0;
    if (m_horz_speed > scale_by_char_factor(FX32_CONST(36))) {
        m_state_arg = 1;
    }
    m_state_flags &= ~PLAYER_SF_JUMP_BUFFERED;
    m_is_underwater = 0;
    clear_braking();

    clear_climb_collider();

    m_riding_shell = 0;
    m_held_obj = 0;
    m_grabbed_by_actor = 0;
    m_state_step = 0;
    m_eating_player = 0;
    if (was_state(&daPly_c::s_state_wait) != 0) {
        m_walk_timer = WALK_START_TIMER_FRAMES;
        if (g_controller_inputs[g_active_player_slot].mag != 0) {
            m_prev_angle.y = m_desired_angle_y;
            m_angle.y = m_prev_angle.y;
        }
        if (m_dash_boost_timer != 0) {
            unsigned int rnd = random_int_internal(&s_player_rng.value);
            int idx_value = (rnd >> 6) & (NUM_DASH_VOICES - 1);
            int voice_id = s_dash_voices[idx_value];
            Audio::play_char_voice(m_character, voice_id, m_cam_space_pos);
        }
    }

    if (create_param == PLAYER_CHAR_LUIGI) {
        if (m_is_in_shallow_water == 0) {
            m_detect_water = 1;
        }
    }

    if (m_is_mega != 0 && m_scale.x != FX32_CONST(3)) {
        this->set_no_control_state(PLAYER_NOCTRL_MEGA_GROW, -1, 0);
    }
    return 1;
}

void daPly_c::clear_braking()
{
    m_is_braking = 0;
}

void daPly_c::start_braking()
{
    if (m_is_airborne != 0)
        return;
    if (m_horz_speed > scale_by_char_factor(FX32_CONST(16)))
        m_horz_speed = scale_by_char_factor(FX32_CONST(16));
    m_is_braking = 1;
    set_anim(PLAYER_ANIM_BRAKE, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
}

void daPly_c::update_run_dust()
{
    extern s16 g_controller_inputs_mag[];
    extern u8 g_controller_inputs_touching[];
    extern u16 g_controller_inputs_held[];
    if (m_is_in_shallow_water != 0)
        return;
    if (g_sub_sound_id == NCS_BGM_MUGEN)
        return;

    if (m_horz_speed < scale_by_char_factor(FX32_CONST(36))) {
        if (g_controller_inputs[g_active_player_slot].mag >= FX32_CONST(0.875)) {
            if (g_controller_inputs[g_active_player_slot].touching != 0
                || (g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_DASH)) {
                if (m_is_mega != 0)
                    ParticleFx::mega_running_sliding_dust_at(m_pos.x, m_pos.y, m_pos.z);
                else
                    ParticleFx::running_sliding_dust_at(m_pos.x, m_pos.y, m_pos.z);
            }
        }
    }

    if (g_controller_inputs[g_active_player_slot].touching == 0)
        return;

    if (m_state_arg != 0) {
        if (m_state_wait_timer != 0) {
            if (m_is_mega != 0)
                ParticleFx::mega_running_sliding_dust_at(m_pos.x, m_pos.y, m_pos.z);
            else
                ParticleFx::running_sliding_dust_at(m_pos.x, m_pos.y, m_pos.z);
        }
        if (m_horz_speed < scale_by_char_factor(FX32_CONST(28)))
            m_state_arg = 0;
    } else {
        if (m_horz_speed > scale_by_char_factor(FX32_CONST(38))) {
            m_state_wait_timer = WALK_FAST_WAIT_FRAMES;
            m_state_arg = 1;
        }
    }
}

static inline dExtFrameCtrl_c& body_anim(daPly_c* player)
{
    return *player->m_models.m_body_models[player->get_body_model_id((unsigned char)player->create_param, 0)];
}
static inline u16 body_anim_frame(daPly_c* player)
{
    return body_anim(player).curr_frame >> 12;
}

void daPly_c::update_walk_anim()
{
    int flag = 0;

    if (g_controller_inputs[g_active_player_slot].touching == 0) {
        if (!(g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_DASH))
            flag = 1;
    } else {
        int k = (g_controller_inputs[g_active_player_slot].mode != CONTROLLER_MODE_DUAL_HAND)
                ? STICK_FULL_SINGLE
                : STICK_FULL_DUAL;
        if (g_controller_inputs[g_active_player_slot].mag < k + (this->m_is_walk_pace << 7))
            flag = 1;
    }
    this->m_is_walk_pace = flag;

    if (this->m_is_mega != 0) {
        short v;
        this->spawn_mega_footstep();
        if (this->is_anim(PLAYER_ANIM_SU_WALK_START) != 0)
            return;
        v = g_controller_inputs[g_active_player_slot].mag;
        if (v != 0) {
            if (flag != 0) {
                int spd;
                if (g_controller_inputs[g_active_player_slot].touching == 0) {
                    spd = (this->m_state_timer != 0) ? FX32_CONST(1) : FX32_CONST(2);
                } else {
                    spd = v * 3;
                }
                set_anim(PLAYER_ANIM_SU_WALK, PLAYER_ANIM_FLAG_LOOP, spd, 0);
                return;
            } else {
                set_anim(PLAYER_ANIM_SU_RUN, PLAYER_ANIM_FLAG_LOOP, FX32_CONST(2), 0);
                return;
            }
        } else {
            set_anim(PLAYER_ANIM_SU_WALK_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            return;
        }
    } else {
        if (g_controller_inputs[g_active_player_slot].touching != 0) {
            int thr;
            m_state_step++;
            thr = (g_controller_inputs[g_active_player_slot].mode != CONTROLLER_MODE_DUAL_HAND)
                    ? STICK_HIGH_SINGLE
                    : STICK_HIGH_DUAL;
            if (g_controller_inputs[g_active_player_slot].mag > thr)
                this->m_state_step = 0;
            if (!IsVsMode()
                && (!(g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE)
                    || is_castle_fall_cutscene_running()))
                this->m_state_step = 0;
        } else {
            this->m_state_step = 0;
        }

        if (this->m_sink_depth > FX32_CONST(50)) {
            set_anim(
                    PLAYER_ANIM_SDROP_WALK,
                    PLAYER_ANIM_FLAG_LOOP,
                    g_controller_inputs[g_active_player_slot].mag,
                    body_anim_frame(this)
            );
        } else if (this->m_state_step >= WALK_SOFT_STEP_FRAMES) {
            this->m_state_step = WALK_SOFT_STEP_FRAMES;
            set_anim(PLAYER_ANIM_SOFT_STEP, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, body_anim_frame(this));
        } else if (this->m_floor_class == FLOOR_CLASS_VERY_SLIPPERY_A
                   && g_controller_inputs[g_active_player_slot].mag == 0) {
            ParticleFx::running_sliding_dust_at(this->m_pos.x, this->m_pos.y, this->m_pos.z);
            set_anim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        } else if (this->m_is_walk_pace != 0) {
            u16 s5 = body_anim_frame(this);
            int spd = this->m_horz_speed >> 3;
            if (spd < FX32_CONST(0.25))
                spd = FX32_CONST(0.25);
            set_anim(PLAYER_ANIM_WALK, PLAYER_ANIM_FLAG_LOOP, spd, s5);
        } else {
            int t = FX32_ONE - this->m_floor_normal.y;
            int f = (int)((((long long)t << 10) + 0x800) >> 12);
            int v;
            int difference = scale_by_char_factor(FX32_CONST(28)) - this->m_horz_speed;
            v = FX_MUL(difference, f);
            if (v < 0)
                v = 0;
            set_anim(PLAYER_ANIM_RUN, PLAYER_ANIM_FLAG_LOOP, v + FX32_CONST(2.5), body_anim_frame(this));
        }

        if (body_anim(this).will_hit_frame(PLY_FOOTSTEP_FRAME_A) != 0
            || body_anim(this).will_hit_frame(PLY_FOOTSTEP_FRAME_B) != 0) {
            play_landing_effects();
        }
    }
}

void daPly_c::play_landing_effects()
{
    int id;
    if (m_is_in_shallow_water) {
        m_particle1 = ParticleFx::EffectSystem::new_check_water_ripple(
                m_particle1, PTCL_SHALLOW_WATER_LAND, m_pos.x, g_water_height, m_pos.z, 0
        );
    }
    if (m_sink_depth > FX32_CONST(50)) {
        Audio::play_bank0(NCS_SE_PT_DEEPSANDWALK, m_cam_space_pos);
    } else if (m_state_step >= WALK_SLOW_SOUND_FRAMES) {
        if (m_is_metal == 0) {
            Audio::play_bank0(m_ground_sound_type + NCS_SE_PT_SLOWWALK_NOCODE, m_cam_space_pos);
        } else {
            Audio::play_bank0(NCS_SE_PT_METAL_SLOWWALK, m_cam_space_pos);
        }
    } else {
        if (m_is_metal == 0) {
            sound_play_at_with_pitch(
                    NCS_SEQARC_PLAYER,
                    m_ground_sound_type + NCS_SE_PT_WALK_NOCODE,
                    &m_cam_space_pos,
                    m_horz_speed
            );
        } else {
            sound_play_at_with_pitch(
                    NCS_SEQARC_PLAYER, NCS_SE_PT_METAL_WALK_W, &m_cam_space_pos, m_horz_speed
            );
        }
    }
    if (g_sub_sound_id == NCS_BGM_MUGEN)
        return;
    id = -1;
    if (m_ground_sound_type != GROUND_SOUND_SNOW) {
        if (m_ground_sound_type != GROUND_SOUND_SAND) {
            if (m_ground_sound_type == GROUND_SOUND_FLOWER)
                id = PTCL_MEGA_FOOTSTEP_FLOWER;
        } else
            id = PTCL_MEGA_FOOTSTEP_SAND;
    } else
        id = PTCL_MEGA_FOOTSTEP_SNOW;
    if (id == -1)
        return;
    ParticleFx::EffectSystem::new_simple(id, m_pos.x, m_pos.y, m_pos.z);
}

int daPly_c::update_ground_speed(int target_speed, int accel)
{
    approach_linear(m_horz_speed, target_speed, accel);
    if (target_speed != 0 || (unsigned short)(m_state_flags & PLAYER_SF_ON_SLIPPERY_FLOOR)) {
        apply_slope_accel();
        return 1;
    }
    return 0;
}

int daPly_c::st_bonk_main()
{
    extern dCamera_c* g_camera;
    int rate;

    if (m_state_timer != 0) {
        m_horz_speed = FX32_CONST(64);
        m_speed.y = FX32_CONST(8);
    } else {
        rate = FX32_CONST(1);
        if (m_is_airborne == 0) {
            int v = m_prev_vert_speed;
            if (v < 0) {
                m_speed.y = (-v) / 3;
                if (m_speed.y <= FX32_ONE) {
                    m_speed.y = 0;
                }
            }

            if (m_state_arg == 0) {
                Audio::play_bank0(m_ground_sound_type + NCS_SE_PT_BOUND_NOCODE, m_cam_space_pos);
                Audio::play_char_voice(m_character, NCS_SE_VO_FALL_BUT, m_cam_space_pos);
                m_state_arg = 1;
            }

            if (m_peak_y - m_pos.y > FX32_CONST(3000)) {
                g_camera->shake_from_point(&m_pos, FX32_CONST(2000));
            }

            rate = FX32_CONST(1.5);
        }

        approach_linear(m_horz_speed, 0, rate);

        if (m_horz_speed != 0 || m_is_airborne != 0) {
            u32 arg = (u8)create_param;
            int model_idx = this->get_body_model_id(arg, 0);
            if (m_models.m_body_models[model_idx]->will_hit_frame(0x2e) != 0) {
                m_state_work = 1;
            }
        } else {
            m_state_work = 0;
            if (this->finished_anim() != 0) {
                m_prev_angle.y = m_prev_angle.y + DEG(180);
                m_angle.y = m_prev_angle.y;
                this->change_state(st_walk);
                return 1;
            }
        }
        if (m_state_work == 0) {
            advance_anims();
        }
        m_prev_vert_speed = m_speed.y;
    }
    return 1;
}

int daPly_c::st_bonk_init()
{
    this->set_anim(PLAYER_ANIM_BKDWN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_timer = BONK_TIMER_FRAMES;
    m_horz_speed = FX32_CONST(0.015625);
    m_speed.y = FX32_CONST(10);
    m_state_work = 0;
    return 1;
}

extern "C" {
extern daPly_c::MachineState st_bonk;
}

void daPly_c::blow_away(short v)
{
    if (m_is_metal)
        return;
    if (m_is_balloon)
        return;
    m_prev_angle.y = v;
    m_angle.y = (short)(v + DEG(180));
    this->change_state(st_bonk);
}

int daPly_c::st_burn_lava_main()
{
    if (g_meter_shown_health == 0 && m_state_arg == 0) {
        kill_player();
        m_state_arg = 1;
        m_is_body_clsn_enabled = 0;
    }

    {
        s8 lv = g_current_sublevel;
        if (lv != SUBLEVEL_SNOW_LAND && lv != SUBLEVEL_EX_WARIO && m_speed.y >= 0) {
            Vector316f dir;
            FxVec3 pos(m_pos.x, m_pos.y, m_pos.z - FX32_CONST(30));

            dir.x = FX_SinCosTable_[((u16)m_angle.y >> 4) * 2];
            dir.y = 0;
            dir.z = FX_SinCosTable_[((u16)m_angle.y >> 4) * 2 + 1];
            m_particle1
                    = ParticleFx::EffectSystem::New(m_particle1, PTCL_PLAYER_BURN_A, pos.x, pos.y, pos.z, &dir, 0);
            m_particle2
                    = ParticleFx::EffectSystem::New(m_particle2, PTCL_PLAYER_BURN_B, pos.x, pos.y, pos.z, &dir, 0);
            m_looping_sound_handle
                    = Audio::play_long(m_looping_sound_handle, 0, NCS_SE_PL_SMOKE, m_cam_space_pos, 0);
        }
    }

    if (m_state_step == 0) {
        update_air_movement(FX32_CONST(1), FX32_CONST(1));
        if (m_is_airborne == 0) {
            m_state_work++;
            if (m_state_work >= 3) {
                this->set_anim(PLAYER_ANIM_FJPEND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                m_horz_speed = 0;
                m_state_step++;
            } else {
                m_horz_speed >>= 1;
                m_is_airborne = 1;
                m_land_sound_played = 0;
                if (m_state_work == 1)
                    m_speed.y = FX32_CONST(20);
                else
                    m_speed.y = FX32_CONST(10);
            }
        }
    } else {
        if (finished_anim() != 0) {
            m_prev_angle.y = m_angle.y;
            if (get_health() == 0)
                die(PLAYER_DEATH_KNOCKED_DOWN);
            else
                this->change_state(st_walk);
        }
    }

    advance_anims();
    return 1;
}

int daPly_c::st_burn_lava_init()
{
    m_is_in_air_state = 1;
    m_jump_combo_stage = JUMP_COMBO_SINGLE;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    m_is_taking_damage = 1;
    this->set_anim(PLAYER_ANIM_FIREJMP, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    m_horz_speed = 0;
    m_speed.y = FX32_CONST(100);
    m_state_work = 0;
    m_state_step = 0;
    if (was_state(&st_burn_lava) == 0) {
        m_state_arg = 0;
    }
    take_damage(3 * PLAYER_HEALTH_UNIT, 1);
    Audio::play_char_voice(m_character, NCS_SE_VO_FIRE, m_cam_space_pos);
    return 1;
}

int daPly_c::try_enter_burn_lava_state()
{
    if (this->is_state(st_shell) || this->is_state(st_crazed_crate) || this->m_is_metal != 0
        || this->m_is_no_control != 0)
        return 0;
    this->change_state(st_burn_lava);
    return 1;
}

int daPly_c::st_burn_fire_main()
{
    extern u16 g_controller_inputs_pressed[];
    extern s16 g_controller_inputs_mag[];
    extern void play_bank3_sound_at_position(unsigned int id, const FxVec3* v);
    int speed = 0;

    if (m_state_work >= BURN_WORK_END || m_is_metal != 0) {
        this->change_state(st_walk);
        return 1;
    }

    if (m_is_in_shallow_water != 0) {
        play_bank3_sound_at_position(NCS_SE_SCT_FIRE_GO_OUT, &m_cam_space_pos);
        this->change_state(st_walk);
        return 1;
    }

    {
        u16 lvl = m_state_timer;
        if (lvl == 80 || lvl == 50 || lvl == 20) {
            if (take_damage(PLAYER_HEALTH_UNIT, 1) != 0) {
                die(PLAYER_DEATH_KNOCKED_DOWN);
                return 1;
            }
        }
    }

    *(&m_state_work) += BURN_WORK_STEP;

    {
        Vector316f dir;
        FxVec3 pos(m_pos.x, m_pos.y + FX32_CONST(50), m_pos.z - FX32_CONST(30));

        dir.x = FX_SinCosTable_[((u16)m_angle.y >> 4) * 2];
        dir.y = 0;
        dir.z = FX_SinCosTable_[((u16)m_angle.y >> 4) * 2 + 1];

        m_particle1 = ParticleFx::EffectSystem::New(m_particle1, PTCL_PLAYER_BURN_A, pos.x, pos.y, pos.z, &dir, 0);
        m_particle2 = ParticleFx::EffectSystem::New(m_particle2, PTCL_PLAYER_BURN_B, pos.x, pos.y, pos.z, &dir, 0);
        m_looping_sound_handle
                = Audio::play_long(m_looping_sound_handle, 0, NCS_SE_PL_SMOKE, m_cam_space_pos, 0);
    }

    switch (m_state_step) {
        case BURN_STEP_JUMP:
            if (this->is_anim(PLAYER_ANIM_JUMP) != 0) {
                this->m_state_work += 1;
            }
            if (m_is_airborne == 0) {
                m_state_step = BURN_STEP_RUN;
                this->set_anim(PLAYER_ANIM_RUN, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                dExtFrameCtrl_c& anim = *m_models.m_body_models[this->get_body_model_id(
                        create_param & PLAYER_PARAM_CHAR_MASK, 0
                )];
                anim.speed = FX32_CONST(4);
            }
            break;
        case BURN_STEP_RUN: {
            if ((g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_JUMP) != 0) {
                m_state_step = BURN_STEP_JUMP;
                this->set_anim(PLAYER_ANIM_JUMP, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                m_is_airborne = 1;
                m_land_sound_played = 0;
                m_speed.y = FX32_CONST(30);
                break;
            }
        }
            if (m_is_airborne != 0) {
                m_state_step = BURN_STEP_JUMP;
                this->set_anim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                m_is_airborne = 1;
                m_land_sound_played = 0;
                break;
            }
            this->set_anim(PLAYER_ANIM_RUN, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            {
                dExtFrameCtrl_c& anim = *m_models.m_body_models[this->get_body_model_id(
                        create_param & PLAYER_PARAM_CHAR_MASK, 0
                )];
                anim.speed = FX32_CONST(4);
            }
            {
                speed = FX32_CONST(40);
                if (g_controller_inputs[g_active_player_slot].mag != 0) {
                    approach_angle(&m_angle.y, m_desired_angle_y, 8, DEG(90), 0x10);
                }
                m_prev_angle.y = m_angle.y;
            }
            break;
    }

    approach_linear(m_horz_speed, speed, FX32_ONE);
    advance_anims();
    return 1;
}

int daPly_c::st_burn_fire_init()
{
    m_is_taking_damage = 1;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    this->set_anim(PLAYER_ANIM_FIREJMP, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    m_state_step = BURN_STEP_JUMP;
    m_state_timer = BURN_TIMER_FRAMES;

    if (m_floor_class != FLOOR_CLASS_GRIPPY_A) {
        m_speed.y = FX32_CONST(30);
    } else {
        m_pos.y = m_ground_y;
    }
    m_horz_speed = 0;
    m_state_work = 0;
    Audio::play_char_voice(m_character, NCS_SE_VO_FIRE, m_cam_space_pos);
    return 1;
}

int daPly_c::burn()
{
    if (is_vulnerable() == 0)
        return 0;
    if (m_is_metal || m_is_underwater)
        return 0;
    this->change_state(st_burn_fire);
    return 1;
}

int daPly_c::st_electrocute_main()
{
    FxVec3 pos;

    m_looping_sound_handle = Audio::play_long(m_looping_sound_handle, 0, NCS_SE_PL_SPARK, m_cam_space_pos, 0);

    pos = m_pos;
    pos.y += FX32_CONST(50);
    m_particle1 = ParticleFx::EffectSystem::New(m_particle1, PTCL_ELECTROCUTE_A, pos.x, pos.y, pos.z, 0, 0);
    m_particle2 = ParticleFx::EffectSystem::New(m_particle2, PTCL_ELECTROCUTE_B, pos.x, pos.y, pos.z, 0, 0);
    m_particle3 = ParticleFx::EffectSystem::New(m_particle3, PTCL_ELECTROCUTE_C, pos.x, pos.y, pos.z, 0, 0);

    if (m_state_timer == 0) {
        u8 flags = m_state_work;
        if ((flags & 1) == 0) {
            m_invincible_timer = HURT_INVINCIBLE_FRAMES;
            flags = m_state_work;
            if ((flags & ELECTROCUTE_WORK_UNDERWATER) == 0) {
                this->change_state(st_walk);
            } else {
                this->change_state(st_swim);
            }
        } else {
            if ((flags & ELECTROCUTE_WORK_UNDERWATER) != 0) {
                die(PLAYER_DEATH_DROWNED);
            } else {
                m_invincible_timer = HURT_INVINCIBLE_FRAMES;
                if (die(PLAYER_DEATH_ELECTROCUTED) == 0) {
                    this->change_state(st_walk);
                }
            }
        }
    }

    advance_anims();
    return 1;
}

int daPly_c::st_electrocute_init()
{
    drop_held_obj();
    m_is_taking_damage = 1;
    m_state_timer = ELECTROCUTE_FRAMES;
    m_invincible_timer = ELECTROCUTE_INVINCIBLE_FRAMES;
    m_horz_speed = 0;
    m_speed.y = 0;
    m_vert_accel = 0;
    this->set_anim(PLAYER_ANIM_E_SHOCK, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    Audio::play_char_voice(m_character, NCS_SE_VO_DAMAGE_H, m_cam_space_pos);
    return 1;
}

int daPly_c::shock(unsigned int j)
{
    if (is_vulnerable() == 0)
        return 0;
    if (m_is_metal)
        j = 0;
    m_state_work = 0;
    if (take_damage(j << 8, 1))
        m_state_work = 1;
    if (m_is_underwater) {
        unsigned char* cursor = &this->m_state_work;
        *cursor |= ELECTROCUTE_WORK_UNDERWATER;
    }
    this->change_state(st_electrocute);
    return 1;
}

int daPly_c::turn_into_yoshi_egg()
{
    typedef long long s64;
    FxVec3 pos;
    void* spawned;
    short* rp;
    int* pp;
    int a;

    if (this->is_state(st_in_yoshi_mouth) == 0) {
        return 0;
    }

    rp = &this->m_eating_player->m_angle.x;
    this->m_angle.x = rp[0];
    this->m_angle.y = rp[1];
    this->m_angle.z = rp[2];
    this->m_prev_angle.x = this->m_angle.x;
    this->m_prev_angle.y = this->m_angle.y;
    this->m_prev_angle.z = this->m_angle.z;

    pp = &this->m_eating_player->m_pos.x;
    pos.x = pp[0];
    pos.y = pp[1];
    pos.z = pp[2];

    a = (unsigned short)(short)(this->m_angle.y + DEG(180)) >> 4;
    pos.x = pos.x + FX_MUL(FX_SinCosTable_[a * 2], FX32_CONST(100));
    a = (unsigned short)(short)(this->m_angle.y + DEG(180)) >> 4;
    pos.z = pos.z + FX_MUL(FX_SinCosTable_[a * 2 + 1], FX32_CONST(100));

    this->m_pos.x = pos.x;
    this->m_pos.y = pos.y;
    this->m_pos.z = pos.z;

    spawned = dActor_c::spawn(da_ply_actor_yoshi_egg, 2, pos, 0, this->m_area_id, -1);
    ((daYegg_c*)spawned)->m_player = this;
    this->m_opacity = 0;
    this->m_state_timer = YOSHI_EGG_FRAMES;
    this->md_cc_ac_pos_c.flags &= ~DCC_CHAR_MOVEMENT;
    this->m_state_step = PLAYER_MOUTH_STEP_IN_EGG;
    this->m_prev_vert_speed = 0;
    this->m_eating_player = 0;
    return 1;
}

int daPly_c::try_resume_mouthful()
{
    void* cursor;
    u16 f = m_state_flags & PLAYER_SF_MOUTHFUL;
    if (f == 0)
        return 0;
    cursor = (void*)m_obj_in_mouth;
    if (cursor == 0 || ((daPly_c*)cursor)->is_hidden_in_yoshi_mouth() == 0) {
        *(u16*)(void*)(int)(&m_state_flags) &= ~PLAYER_SF_MOUTHFUL;
        return 0;
    }
    change_state(st_yoshi_power);
    return 1;
}

int daPly_c::be_spit_out()
{
    daPly_c* player = (daPly_c*)this;
    FxVec3 v1;
    FxVec3 v2;
    daPly_c* d0;
    short* m;
    FxVec3* cursor;
    int y_end;
    int shifted;

    if (player->is_state(st_in_yoshi_mouth) == 0)
        return 0;
    player->set_anim(PLAYER_ANIM_ROLL, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);

    d0 = player->m_eating_player;
    m = &d0->m_angle.x;
    player->m_prev_angle.x = m[0];
    player->m_prev_angle.y = m[1];
    player->m_prev_angle.z = m[2];
    player->m_angle.y = player->m_prev_angle.y;
    player->m_horz_speed = FX32_CONST(24);
    player->m_speed.y = FX32_CONST(24);

    cursor = &player->m_eating_player->m_pos;
    v1.x = cursor->x;
    y_end = cursor->y;
    v1.y = y_end;
    v1.z = cursor->z;
    v1.y = y_end + FX32_CONST(50);

    shifted = (unsigned short)player->m_angle.y >> 4;
    v2.x = v1.x + FX_MUL(FX_SinCosTable_[shifted * 2], FX32_CONST(80));
    v2.y = v1.y;
    v2.z = v1.z + FX_MUL(FX_SinCosTable_[shifted * 2 + 1], FX32_CONST(80));

    dBgCh_Lin line;
    line.set_obj_and_line(v1, v2, player);
    if (line.detect_clsn()) {
        player->m_pos.x = v1.x;
        player->m_pos.y = v1.y;
        player->m_pos.z = v1.z;
        player->m_horz_speed = FX32_CONST(8);
    } else {
        player->m_pos.x = v2.x;
        player->m_pos.y = v2.y;
        player->m_pos.z = v2.z;
    }
    player->m_opacity = PLAYER_OPACITY_MAX;
    player->md_cc_ac_pos_c.flags &= ~DCC_CHAR_MOVEMENT;
    player->m_state_step = PLAYER_MOUTH_STEP_SPAT_OUT;
    player->m_state_timer = SPAT_OUT_FRAMES;
    player->m_is_taking_damage = 1;
    player->m_eating_player = 0;
    return 1;
}

int daPly_c::hide_in_yoshi_mouth()
{
    if (!this->is_state(st_in_yoshi_mouth)) {
        this->m_eating_player = 0;
        this->change_state(st_walk);
        return 0;
    }
    this->m_state_step = PLAYER_MOUTH_STEP_HIDDEN;
    this->m_state_timer = YOSHI_MOUTH_HOLD_FRAMES;
    this->m_opacity = 0;
    return 1;
}

int daPly_c::eaten_by_yoshi(daPly_c* yoshi)
{
    if (m_eating_player != 0)
        return 0;
    m_eating_player = yoshi;
    set_anim(PLAYER_ANIM_RUN, PLAYER_ANIM_FLAG_LOOP, FX32_CONST(3), 0);
    m_state_step = PLAYER_MOUTH_STEP_EATEN;
    change_state(st_in_yoshi_mouth);
    return 1;
}

int daPly_c::get_egg_wobble(unsigned char* a, unsigned char* b)
{
    extern CourseRandom s_player_rng;

    if (this->is_state(st_in_yoshi_mouth) && this->m_state_step == PLAYER_MOUTH_STEP_IN_EGG
        && this->m_state_work != 0) {
        *a = ((unsigned)random_int_internal(&s_player_rng.value) >> 4) & 3;
        *b = this->m_state_work;
        return 1;
    }
    return 0;
}

int daPly_c::is_hidden_in_yoshi_mouth()
{
    if (this->is_state(st_in_yoshi_mouth)) {
        if (this->m_state_step == PLAYER_MOUTH_STEP_HIDDEN)
            return 1;
    }
    return 0;
}

extern "C" {
extern daPly_c::MachineState st_in_yoshi_mouth;
}

int daPly_c::is_inside_egg()
{
    if (this->is_state(st_in_yoshi_mouth)) {
        if (this->m_state_step == PLAYER_MOUTH_STEP_IN_EGG)
            return 1;
    }
    return 0;
}

int daPly_c::st_in_yoshi_mouth_cleanup()
{
    unsigned int* cursor = &md_cc_ac_pos_c.flags;
    *cursor &= ~DCC_EGG;
    *cursor &= ~DCC_CHAR_MOVEMENT;
    m_is_body_clsn_enabled = 1;
    m_opacity = PLAYER_OPACITY_MAX;
    return 1;
}

int daPly_c::st_in_yoshi_mouth_main()
{
    switch (m_state_step) {
        case PLAYER_MOUTH_STEP_EATEN:
            break;
        case PLAYER_MOUTH_STEP_HIDDEN: {
            daPly_c* eating_player = m_eating_player;
            daPly_c* eater = eating_player;
            u32 t;
            int d;
            if (eating_player != 0 && eater->m_obj_in_mouth != this) {
                if ((this)->be_spit_out())
                    return 1;
            }
            {
                int* cursor = &eater->m_pos.x;
                m_pos.x = cursor[0];
                m_pos.y = cursor[1];
                m_pos.z = cursor[2];
            }
            d = count_mash_inputs();
            t = eater->m_mouth_hold_timer;
            if (eater->m_is_no_control == 0 && eater->m_is_taking_damage == 0) {
                t = (u16)(t - d);
                m_state_phase += d;
                if ((s16)t < 0)
                    t = 0;
            }
            if (t <= 1 && m_state_phase >= 0x1e) {
                FxVec3 res;
                FxVec3 addv;
                FxVec3 hv;
                addv.x = 0;
                addv.y = FX32_CONST(100);
                addv.z = FX32_CONST(100);
                vec3_rotate_y_and_translate(&res, &eater->m_pos, eater->m_angle.y, &addv);
                hv.x = res.x;
                hv.y = res.y;
                hv.z = res.z;
                eating_player->hurt(hv, 1, 0, 0, (eater->create_param + 1) & 0xff, 1);
                this->change_state(st_jump);
                eater->m_obj_in_mouth = 0;
                m_eating_player = 0;
                return 1;
            }
            eater->m_mouth_hold_timer = (s16)t;
            break;
        }
        case PLAYER_MOUTH_STEP_SPAT_OUT:
            if (m_state_timer == 0)
                md_cc_ac_pos_c.flags |= DCC_EGG;
            if (this->finished_anim()) {
                m_state_step = 3;
                m_hurt_damage = 1;
                this->change_state(st_hurt);
            }
            break;
        case PLAYER_MOUTH_STEP_IN_EGG: {
            int d = count_mash_inputs();
            m_state_timer -= (d << 2);
            m_state_work = d;
            if ((s16)m_state_timer <= 0) {
                m_state_timer = 0;
                m_opacity = PLAYER_OPACITY_MAX;
                this->change_state(st_small_launch_up);
            }
        } break;
    }
    advance_anims();
    return 1;
}

int daPly_c::st_in_yoshi_mouth_init()
{
    unsigned int r3;

    release_held_and_mouth_objs(0);
    r3 = 0;
    m_state_work = (unsigned char)r3;
    m_state_phase = (unsigned char)r3;
    md_cc_ac_pos_c.flags |= DCC_CHAR_MOVEMENT;
    m_is_body_clsn_enabled = (unsigned char)r3;
    return 1;
}

int daPly_c::add_to_held_obj_queue(dActor_c* val)
{
    int index;
    dActor_c** arr;
    arr = m_held_obj_queue;
    for (index = 0; index < HELD_OBJ_QUEUE_SIZE; index++) {
        if (arr[index] == 0) {
            arr[index] = val;
            return 1;
        }
    }
    return 0;
}

void daPly_c::spawn_egg()
{
    Vector316 rot;
    FxVec3 pos;

    pos = m_pos;
    pos.x -= FX_MUL(FX_SinIdx((u16)m_angle.y >> 4), FX32_CONST(20));
    pos.y -= FX_MUL(FX_CosIdx((u16)m_angle.y >> 4), FX32_CONST(20));

    short rot_y = m_angle.y;
    rot.x = 0;
    rot.z = 0;
    rot.y = rot_y;

    daYegg_c* spawned
            = (daYegg_c*)dActor_c::spawn(da_ply_actor_yoshi_egg, m_egg_params << 4, pos, &rot, m_area_id, -1);
    spawned->m_player = this;
    add_to_held_obj_queue(spawned);
    m_egg_params = 0;
}

int daPly_c::st_swallow_main()
{
    extern int g_debug_settings[];
    dActor_c* mouth_obj;

    if (m_models.m_body_models[this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)]
                ->will_hit_frame(YOSHI_MOUTH_ANIM_RESET_FRAME)) {
        reset_yoshi_mouth_anim();
    } else if (m_models.m_body_models[this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)]
                       ->will_hit_frame(YOSHI_EGG_LAY_FRAME)
               != 0) {
        mouth_obj = m_obj_in_mouth;
        if (mouth_obj != 0) {
            if (is_player_actor(mouth_obj)) {
                mouth_obj->m_angle.x = m_angle.x;
                mouth_obj->m_angle.y = m_angle.y;
                mouth_obj->m_angle.z = m_angle.z;
                ((daPly_c*)(void*)m_obj_in_mouth)->turn_into_yoshi_egg();
                Audio::play_char_voice(0, NCS_SE_PT_YOSSY_EGG, m_cam_space_pos);
            } else {
                mouth_obj->on_turn_into_egg(*this);
                void* q = m_obj_in_mouth;
                if (((dActor_c*)q)->on_yoshi_try_eat() != YOSHI_EAT_PLAYER
                    && (unsigned short)(m_state_flags & PLAYER_SF_FIRE_IN_MOUTH) == 0) {
                    unsigned char flag = 0;
                    if (is_actor_id(m_obj_in_mouth, da_ply_actor_block_s)
                        || *(int*)((char*)g_debug_settings + DEBUG_SETTING_EGG_FLAG) != 0) {
                        flag |= 1;
                    }
                    m_egg_params |= (flag + 1);
                    spawn_egg();
                    Audio::play_char_voice(0, NCS_SE_PT_YOSSY_EGG, m_cam_space_pos);
                }
            }
        }
        m_obj_in_mouth = 0;
    }
    if (m_is_underwater != 0) {
        m_speed.y += get_water_idle_vert_speed();
    }
    if (this->finished_anim()) {
        if (m_is_underwater != 0) {
            this->change_state(st_swim);
        } else {
            this->change_state(st_walk);
        }
    }
    advance_anims();
    return 1;
}

int daPly_c::st_swallow_init()
{
    if (m_obj_in_mouth) {
        void* o = m_obj_in_mouth;
        if (((dActor_c*)o)->on_yoshi_try_eat() == YOSHI_EAT_SWALLOW) {
            disable_interaction();
        }
        if (is_player_actor(m_obj_in_mouth)) {
            this->change_state(st_yoshi_power);
            return 1;
        }
    }
    this->set_anim(PLAYER_ANIM_Y_LAY_EGG, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    return 1;
}

void daPly_c::register_egg_coin_count(unsigned int count, bool b2, bool b3)
{
    m_egg_params = (count & EGG_PARAM_COUNT_MASK) << EGG_PARAM_COUNT_SHIFT;
    if (b3)
        m_egg_params |= 0x40;
    if (b2)
        m_egg_params |= 0x80;
}

int daPly_c::has_swallowable_mouth_obj()
{
    dActor_c* o = m_obj_in_mouth;
    if (o == 0)
        return 0;
    return o->on_yoshi_try_eat() == YOSHI_EAT_HOLD;
}

int daPly_c::release_mouthful()
{
    if (m_mouth_hold_timer != 0)
        return 0;

    dActor_c* o = m_obj_in_mouth;
    if (o == 0)
        return 0;

    if (is_player_actor(o)) {
        if (m_is_no_control == 0 && m_is_taking_damage == 0) {
            change_state(st_yoshi_power);
            disable_interaction();
            return 1;
        }
        return 0;
    }

    if (!is_state(st_walk)) {
        if (!is_state(daPly_c::s_state_wait)) {
            if (!is_state(st_swim))
                return 0;
        }
    }

    o = m_obj_in_mouth;
    switch (o->on_yoshi_try_eat()) {
        case YOSHI_EAT_HURTS:
        case YOSHI_EAT_SWALLOW:
            player_turn_mouthful_into_egg(*this);
            break;
        case YOSHI_EAT_FIRE: {
            if (is_actor_id(m_obj_in_mouth, da_ply_actor_power_up_item)) {
                init_fire();
            }
            m_obj_in_mouth->on_turn_into_egg(*this);
            m_obj_in_mouth = 0;
            m_fire_breaths = 1;
            break;
        }
        case YOSHI_EAT_POWER:
            change_state(st_yoshi_power);
            return 1;
        case YOSHI_EAT_PLAYER:
        case YOSHI_EAT_HOLD:
            change_state(st_swallow);
            return 1;
        case YOSHI_EAT_CARRY:
            if (m_use_alt_body_model == 0) {
                m_obj_in_mouth->m_flags |= MFLAG_YOSHI_MOUTH_B;
                m_obj_in_mouth->m_flags &= ~MFLAG_YOSHI_MOUTH_A;
                m_use_alt_body_model = 1;
            }
            return 1;
    }
    return 0;
}

int daPly_c::check_tongue_hit()
{
    typedef int (*VFunc)(void*);
    s16 saved;
    dActor_c* other;
    u32 id;

    if (is_changing_cap()) {
        if (is_collecting_cap() != 0)
            return 0;
        if (this->m_hat_character != PLAYER_CHAR_YOSHI)
            return 0;
    }
    {
        u16 flag = (u16)(this->m_state_flags & PLAYER_SF_FIRE_IN_MOUTH);
        if (flag)
            return 0;
    }
    {
        s16* cursor = &this->m_angle.y;
        s16 difference = *cursor - m_head_rot[1];
        saved = this->m_angle.y;
        *cursor = difference;
    }
    if (tongue_wall_probe() != 0) {
        end_tongue(TONGUE_END_REWIND);
        this->m_angle.y = saved;
        return 1;
    }
    this->m_angle.y = saved;

    if (m_obj_in_mouth == 0) {
        id = this->m_attack_clsn.other_owner;
        if (id != 0) {
            other = dActor_c::find_with_id(id);
            if (other != 0 && other != this) {
                if (is_collecting_cap() == 0 && other->on_yoshi_try_eat() != YOSHI_EAT_NONE) {
                    if (is_player_actor(other)) {
                        if (other->create_param == PLAYER_CHAR_YOSHI) {
                            if (try_swallow_player((daPly_c*)other) != 0)
                                return 1;
                        } else {
                            FxVec3 output;
                            Vector316 pos16;
                            FxVec3 rot_src;
                            s16 angle;
                            int idx_value;

                            angle = vec3_horz_angle(&other->m_pos, &m_pos);
                            idx_value = ((u16)angle >> 4) * 2;

                            pos16.x = FX_SinCosTable_[idx_value];
                            pos16.y = 0;
                            pos16.z = FX_SinCosTable_[idx_value + 1];

                            rot_src.x = 0;
                            rot_src.y = FX32_CONST(50);
                            rot_src.z = FX32_CONST(50);

                            vec3_rotate_y_and_translate(&output, &other->m_pos, angle, &rot_src);

                            ParticleFx::EffectSystem::New(
                                    0, PTCL_TONGUE_HIT_A, output.x, output.y, output.z, (const Vector316f*)(&pos16), 0
                            );
                            ParticleFx::EffectSystem::New(
                                    0, PTCL_TONGUE_HIT_B, output.x, output.y, output.z, (const Vector316f*)(&pos16), 0
                            );
                        }
                    } else {
                        int r;
                        if (take_into_mouth(other) != 0) {
                            r = other->on_yoshi_try_eat();
                            if (r == YOSHI_EAT_SWALLOW)
                                disable_interaction();
                            return 1;
                        }
                    }
                }
                if ((this->m_attack_clsn.hit_flags & DCC_CHAR_MOVEMENT) == 0) {
                    end_tongue(TONGUE_END_REWIND);
                    Audio::play_char_voice(0, NCS_SE_PT_YOSSY_PACHIN, m_cam_space_pos);
                    return 1;
                }
            }
        }
    }
    set_tongue_attack_clsn();
    m_attack_clsn.clear();
    m_attack_clsn.refresh_frame();
    return 0;
}

int daPly_c::try_swallow_player(daPly_c* other)
{
    FxVec3 v;
    int b;
    int y;
    dActor_c* sp;
    if (other->is_vulnerable() == 0 || has_obj_in_mouth(other))
        return 0;
    b = (other->m_character != other->create_param);
    if (b != 0) {
        v.x = m_pos.x;
        y = m_pos.y;
        v.y = y;
        v.z = m_pos.z;
        v.y = y + FX32_CONST(100);
        sp = dActor_c::spawn(
                da_ply_actor_obj_mario_cap,
                (other->create_param << 8) | MARIO_CAP_KIND_DROPPED,
                v,
                &m_angle,
                m_area_id,
                -1
        );
        if (sp != 0) {
            take_into_mouth(sp);
            other->set_new_hat_character(m_character, 0, 0);
            disable_interaction();
            return 1;
        }
    } else if (other->eaten_by_yoshi(this) != 0) {
        m_obj_in_mouth = other;
        other->m_flags = other->m_flags | MFLAG_YOSHI_MOUTH_A;
        end_tongue(TONGUE_END_CATCH);
        disable_interaction();
        return 1;
    }
    return 0;
}

int daPly_c::tongue_wall_probe()
{
    Vector316f dir;
    FxVec3 ray_start;
    FxVec3 ray_end;
    dBgCh_Lin rl;
    dActor_c* actor;
    s16 ang;
    int idx_value;

    {
        u8 b = m_use_alt_body_model;
        int model;
        Mat4x3* head_bones = m_models.m_head_models[(b << 2) + PLAYER_CHAR_YOSHI]->data.transforms;
        model = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        MTX_MultVec43(&head_bones->t, &m_models.m_body_models[model]->mat4x3, &ray_start);
        vec3_mul_scalar_in_place(&ray_start, FX32_CONST(8));
    }

    {
        u8 b2 = m_use_alt_body_model;
        Mat4x3* m2i = &m_models.m_head_models[(b2 << 2) + PLAYER_CHAR_YOSHI]->data.transforms[3];
        int model2 = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        void *src_vec, *matrix, *dst_vec;
        matrix = m_models.m_body_models[model2];
        src_vec = &m2i->t;
        matrix = &((dExtAnmModel_c*)matrix)->mat4x3;
        dst_vec = &ray_end;
        MTX_MultVec43((FxVec3*)src_vec, (Mat4x3*)matrix, (FxVec3*)dst_vec);
        vec3_mul_scalar_in_place(&ray_end, FX32_CONST(8));
    }

    rl.set_obj_and_line(ray_start, ray_end, this);

    if (rl.detect_clsn() == 0) {
        return 0;
    }

    dBgPi res(rl);
    actor = dActor_c::find_with_id(res.get_clsn_id());
    if (actor != 0 && is_actor_id(actor, da_ply_actor_block_s)) {
        return 0;
    }

    ::FxVec3 clsn_pos = rl.get_clsn_pos();
    m_tongue_hit_dist = VEC_Distance(&ray_start, &clsn_pos);
    FxVec3 normal;
    rl.surface.copy_normal_to(normal);
    ang = CoreLib::atan2(normal.x, normal.z);
    idx_value = (u16)ang >> 4;
    dir.x = FX_SinCosTable_[idx_value * 2];
    dir.y = 0;
    dir.z = FX_SinCosTable_[idx_value * 2 + 1];
    ParticleFx::EffectSystem::New(0, PTCL_TONGUE_HIT_A, clsn_pos.x, clsn_pos.y, clsn_pos.z, &dir, 0);
    ParticleFx::EffectSystem::New(0, PTCL_TONGUE_HIT_B, clsn_pos.x, clsn_pos.y, clsn_pos.z, &dir, 0);

    return 1;
}

int daPly_c::take_into_mouth(dActor_c* b)
{
    if (is_flag_set(b, (MFLAG_YOSHI_MOUTH_A | MFLAG_YOSHI_MOUTH_B)))
        return 0;
    b->m_flags |= MFLAG_YOSHI_MOUTH_A;
    b->m_eating_player = this;
    m_obj_in_mouth = b;
    end_tongue(TONGUE_END_CATCH);
    return 1;
}

dActor_c* daPly_c::find_eat_target()
{
    dActor_c* a;
    dActor_c* best = 0;
    int best_ang = FIND_EAT_TARGET_ANGLE;
    a = next_after(best);
    if (a) {
        int thresh = best_ang;
        do {
            if (a != this) {
                if (a->on_yoshi_try_eat()) {
                    if (vec3_dist(&m_pos, &a->m_pos) < FX32_CONST(350)) {
                        int difference = (short)(this->m_angle.y - vec3_horz_angle(&m_pos, &a->m_pos));
                        int ad = difference < 0 ? -difference : difference;
                        if (ad <= thresh) {
                            int ad2 = difference < 0 ? (short)(-difference) : difference;
                            if (ad2 < best_ang) {
                                best_ang = difference;
                                best = a;
                            }
                        }
                    }
                }
            }
            a = next_after(a);
        } while (a);
    }
    if (best) {
        short v = vec3_vert_angle(&m_pos, &best->m_pos);
        this->m_head_rot[0] = 0;
        this->m_head_rot[1] = (short)best_ang;
        this->m_head_rot[2] = v;
        this->m_head_rot_mode = HEAD_ROT_ADD;
    }
    return best;
}

void daPly_c::clear_mouth_object()
{
    this->m_obj_in_mouth = 0;
    reset_yoshi_mouth_anim();
}

void daPly_c::reset_yoshi_mouth_anim()
{
    struct wfs_state {
        int w[2];
    };
    extern struct wfs_state g_y_head_eat_animation_file;
    this->m_use_alt_body_model = 0;
    ((dExtAnmModel_c*)m_models.m_head_models[3])
            ->set_anim(
                    (BCAFile*)((void*)g_y_head_eat_animation_file.w[1]),
                    PLAYER_ANIM_FLAG_ONCE,
                    FX32_ONE,
                    0
            );
    ((dExtAnmModel_c*)m_models.m_head_models[3])->curr_frame = 0;
}

void daPly_c::end_tongue(int anim_idx)
{
    extern struct EatAnimPair g_y_head_eat_animation_file;
    EatAnimPair slot[2];
    u32 shifted;
    u32 val;

    if (anim_idx != TONGUE_END_REWIND) {
        dExtFrameCtrl_c& anim
                = *m_models.m_body_models[get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)];
        shifted = ((u32)anim.curr_frame << 4) >> 0x10;
        slot[0] = s_tongue_end_anims;
        slot[1] = s_tongue_end_head_anims;
        set_anim((int)slot[0].by_result[anim_idx], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);

        if (m_use_alt_body_model == 0) {
            SharedFileRef* file = (SharedFileRef*)slot[1].by_result[anim_idx];
            ((dExtAnmModel_c*)m_models.m_head_models[3])
                    ->set_anim((BCAFile*)file->file_ptr, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        }

        if (anim_idx == TONGUE_END_CATCH) {
            val = s_eat_success_start_frames[shifted];
            dExtFrameCtrl_c& body
                    = *m_models.m_body_models[get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)];
            val = (val << 0x10) >> 4;
            body.curr_frame = val;
            ((dExtAnmModel_c*)m_models.m_head_models[3])->curr_frame = val;
        }

        m_state_step = PLAYER_YOSHI_STEP_TONGUE_BACK;
        return;
    }

    set_anim(PLAYER_ANIM_Y_EAT, PLAYER_ANIM_FLAG_ONCE, -FX32_ONE, 0);
    ((dExtAnmModel_c*)m_models.m_head_models[3])
            ->set_anim(
                    (BCAFile*)g_y_head_eat_animation_file.by_result[1], PLAYER_ANIM_FLAG_ONCE, -FX32_ONE, 0
            );
    m_state_step = PLAYER_YOSHI_STEP_TONGUE_REWIND;
    m_state_timer = YOSHI_TONGUE_REWIND_FRAMES;
}

int daPly_c::st_yoshi_power_cleanup()
{
    dActor_c* eaten = m_obj_in_mouth;
    if (eaten != 0) {
        if (is_being_eaten(eaten)) {
            eaten->m_flags &= ~(MFLAG_YOSHI_MOUTH_A | MFLAG_YOSHI_MOUTH_B | ACTOR_FLAG_SPAT_OUT);
            clear_mouth_object();
            return 1;
        }
        eaten->m_flags &= ~MFLAG_YOSHI_MOUTH_A;
    }
    if (m_use_alt_body_model == 0) {
        if (m_obj_in_mouth != 0 && !is_player_actor(m_obj_in_mouth)) {
            release_mouthful();
        } else {
            clear_mouth_object();
        }
    } else {
        if (m_obj_in_mouth == 0 && m_fire_breaths == 0)
            reset_yoshi_mouth_anim();
    }
    return 1;
}

extern "C" {
void player_turn_mouthful_into_egg(daPly_c& player)
{
    dActor_c* mouth_actor = player.m_obj_in_mouth;
    if (mouth_actor->on_yoshi_try_eat() == YOSHI_EAT_HURTS) {
        FxVec3 pos;
        pos.x = player.m_pos.x;
        pos.y = player.m_pos.y;
        pos.z = player.m_pos.z;
        player.hurt(pos, 1, FX32_CONST(12), 1, 0, 0);
        return;
    }
    player.clear_no_control();
    mouth_actor = player.m_obj_in_mouth;
    mouth_actor->on_turn_into_egg(player);
    if (player.is_state(st_yoshi_power)) {
        player.change_state(st_walk);
    }
    player.clear_mouth_object();
    Audio::play_char_voice(0, NCS_SE_PT_YOSSY_GOKUN, player.m_cam_space_pos);
}
}

int daPly_c::st_yoshi_power_main()
{
    extern int g_y_head_eat_out_animation_file[];
    Vector316f dir;
    FxVec3 joint_pos;
    FxVec3 pos;
    dActor_c* mouth_obj;
    dActor_c* dp;

    if (m_is_airborne == 0) {
        approach_linear(m_horz_speed, 0, FX32_ONE);
        this->play_landing_sound_once();
    }

    switch (m_state_step) {
        case PLAYER_YOSHI_STEP_TONGUE_OUT: {
            if (m_state_arg == 0) {
                u32 t4 = (((dExtAnmModel_c*)m_models.m_head_models[3])->curr_frame >> 0xc) << 0x10;
                dExtFrameCtrl_c& anim0 = *m_models.m_body_models[get_body_model_id(
                        this->create_param & PLAYER_PARAM_CHAR_MASK, 0
                )];
                anim0.curr_frame = t4 >> 4;
                m_state_arg = 1;
            }
            if (this->check_tongue_hit() != 0) {
                return 1;
            }
            if (this->finished_anim() != 0) {
                end_tongue(TONGUE_END_PLAIN);
            }
            break;
        }

        case PLAYER_YOSHI_STEP_TONGUE_BACK: {
            approach_linear2(m_head_rot[1], 0, DEG(2.8125));
            approach_linear2(m_head_rot[2], 0, DEG(2.8125));
            int flag = HEAD_ROT_ADD;
            m_head_rot_mode = flag;
            if (m_obj_in_mouth != 0) {
                int b = m_use_alt_body_model;
                Mat4x3* t4 = &m_models.m_head_models[(b << 2) + PLAYER_CHAR_YOSHI]->data.transforms[3];
                if (m_obj_in_mouth != 0) {
                    if (!(m_obj_in_mouth->m_flags & MFLAG_YOSHI_MOUTH_A))
                        flag = 0;
                    if (flag != 0) {
                        int id1 = this->get_body_model_id(this->create_param & PLAYER_PARAM_CHAR_MASK, 0);
                        MTX_MultVec43(&t4->t, &m_models.m_body_models[id1]->mat4x3, &joint_pos);
                        vec3_mul_scalar_in_place(&joint_pos, FX32_CONST(8));
                        dp = m_obj_in_mouth;
                        dp->m_pos.x = joint_pos.x;
                        dp->m_pos.y = joint_pos.y;
                        dp->m_pos.z = joint_pos.z;
                    }
                }
                int id2 = this->get_body_model_id(this->create_param & PLAYER_PARAM_CHAR_MASK, 0);
                if (m_models.m_body_models[id2]->will_hit_frame(YOSHI_EAT_OBJ_TO_BODY_FRAME) != 0) {
                    FxVec3* src = &m_pos;
                    dp = m_obj_in_mouth;
                    dp->m_pos.x = src->x;
                    dp->m_pos.y = src->y;
                    dp->m_pos.z = src->z;
                    dActor_c* o = m_obj_in_mouth;
                    if (is_player_actor(o)) {
                        o->m_flags &= ~MFLAG_YOSHI_MOUTH_A;
                        if (((daPly_c*)m_obj_in_mouth)->hide_in_yoshi_mouth() == 0) {
                            clear_mouth_object();
                        }
                    } else {
                        (o)->m_flags |= MFLAG_YOSHI_MOUTH_B;
                        m_obj_in_mouth->m_flags &= ~MFLAG_YOSHI_MOUTH_A;
                        if (m_obj_in_mouth->on_yoshi_try_eat() == YOSHI_EAT_SWALLOW
                            || m_obj_in_mouth->on_yoshi_try_eat() == YOSHI_EAT_HURTS) {
                            m_state_step = PLAYER_YOSHI_STEP_SWALLOW;
                            int swallowed_cap = 1;
                            m_use_alt_body_model = swallowed_cap;
                            m_state_timer = YOSHI_SWALLOW_FRAMES;
                            if (m_obj_in_mouth->actor_id_value != da_ply_actor_obj_mario_cap)
                                swallowed_cap = 0;
                            if (swallowed_cap != 0)
                                m_state_timer = YOSHI_SWALLOW_CAP_FRAMES;
                            m_unused_yoshi_power_flag = 1;
                            break;
                        }
                    }
                } else {
                    int id3 = this->get_body_model_id(this->create_param & PLAYER_PARAM_CHAR_MASK, 0);
                    if (m_models.m_body_models[id3]->will_hit_frame(YOSHI_EAT_TRY_FRAME) != 0) {
                        m_use_alt_body_model = 1;
                        if (m_obj_in_mouth->on_yoshi_try_eat() == YOSHI_EAT_FIRE) {
                            if (is_actor_id(m_obj_in_mouth, da_ply_actor_power_up_item)) {
                                init_fire();
                            }
                            m_obj_in_mouth->on_turn_into_egg(*this);
                            m_obj_in_mouth = 0;
                            m_fire_breaths = 1;
                        }
                    }
                }
            }
            if (this->finished_anim() != 0) {
                mouth_obj = m_obj_in_mouth;
                if (mouth_obj != 0) {
                    if (mouth_obj->on_yoshi_try_eat() == YOSHI_EAT_POWER) {
                        this->change_state(st_yoshi_power);
                        return 1;
                    }
                    if (try_enter_crazed_crate_state(m_obj_in_mouth) != 0) {
                        return 1;
                    }
                    m_mouth_hold_timer = YOSHI_MOUTH_HOLD_FRAMES;
                }
                if (m_is_airborne != 0) {
                    this->change_state(st_fall);
                } else {
                    this->change_state(st_walk);
                }
                return 1;
            }
            break;
        }

        case PLAYER_YOSHI_STEP_TONGUE_REWIND: {
            approach_linear2(m_head_rot[1], 0, DEG(2.8125));
            approach_linear2(m_head_rot[2], 0, DEG(2.8125));
            m_head_rot_mode = HEAD_ROT_ADD;
            if (m_state_timer != 0) {
                return 1;
            }
            dExtFrameCtrl_c& anim4 = *m_models.m_body_models[get_body_model_id(
                    this->create_param & PLAYER_PARAM_CHAR_MASK, 0
            )];
            if ((unsigned short)(anim4.curr_frame >> 0xc) == 0) {
                if (m_is_airborne != 0) {
                    this->change_state(st_fall);
                } else {
                    this->change_state(st_walk);
                }
                return 1;
            }
            break;
        }

        case PLAYER_YOSHI_STEP_SWALLOW:
            if (m_state_timer == 0) {
                if (m_obj_in_mouth == 0) {
                    if (m_is_underwater != 0) {
                        this->change_state(st_swim);
                    } else {
                        this->change_state(st_walk);
                    }
                } else {
                    player_turn_mouthful_into_egg(*this);
                }
                return 1;
            }
            break;

        case PLAYER_YOSHI_STEP_SPIT: {
            int id5 = this->get_body_model_id(this->create_param & PLAYER_PARAM_CHAR_MASK, 0);
            if (m_models.m_body_models[id5]->will_hit_frame(YOSHI_SPIT_START_FRAME) != 0) {
                int z = 0;
                m_use_alt_body_model = z;
                if (m_use_alt_body_model == 0) {
                    dExtFrameCtrl_c& anim6 = *m_models.m_body_models[get_body_model_id(
                            this->create_param & PLAYER_PARAM_CHAR_MASK, z
                    )];

                    ((dExtAnmModel_c*)m_models.m_head_models[3])
                            ->set_anim(
                                    (BCAFile*)g_y_head_eat_out_animation_file[1],
                                    PLAYER_ANIM_FLAG_ONCE,
                                    FX32_ONE,
                                    anim6.curr_frame >> 12
                            );
                }
            }
            int id7 = this->get_body_model_id(this->create_param & PLAYER_PARAM_CHAR_MASK, 0);
            if (m_models.m_body_models[id7]->will_hit_frame(YOSHI_SPIT_RELEASE_FRAME) != 0) {
                mouth_obj = m_obj_in_mouth;
                if (mouth_obj != 0) {
                    if (is_player_actor(mouth_obj)) {
                        ((daPly_c*)mouth_obj)->be_spit_out();
                        m_state_flags &= ~PLAYER_SF_MOUTHFUL;
                    } else {
                        (mouth_obj)->m_flags |= ACTOR_FLAG_SPAT_OUT;
                        m_obj_in_mouth->m_flags &= ~MFLAG_YOSHI_MOUTH_B;
                    }
                }
                m_obj_in_mouth = 0;
                Audio::play_char_voice(0, NCS_SE_PT_YOSSY_HAKU, m_cam_space_pos);
            }
            if (this->finished_anim() != 0) {
                this->change_state(st_walk);
                return 1;
            }
            break;
        }

        case PLAYER_YOSHI_STEP_BREATHE_FIRE: {
            if (m_state_timer != 0) {
                dExtFrameCtrl_c& anim8 = *m_models.m_body_models[get_body_model_id(
                        this->create_param & PLAYER_PARAM_CHAR_MASK, 0
                )];
                if (((unsigned int)(anim8.curr_frame << 4) >> 0x10) >= FIRE_BREATH_FIRST_FRAME) {
                    int i2 = ((u16)m_angle.y >> 4) * 2;
                    const short* tbl = FX_SinCosTable_;
                    int zv = m_pos.z + (int)(((((long long)tbl[i2 + 1]) << 18) + 0x800) >> 12);
                    int yv = m_pos.y + FX32_CONST(55);
                    pos.x = m_pos.x + (int)(((((long long)tbl[i2]) << 18) + 0x800) >> 12);
                    pos.z = zv;
                    pos.y = yv;
                    dir.x = FX_SinCosTable_[((u16)m_angle.y >> 4) * 2];
                    dir.y = 0;
                    dir.z = FX_SinCosTable_[((u16)m_angle.y >> 4) * 2 + 1];
                    m_particle1 = ParticleFx::EffectSystem::New(
                            m_particle1, PTCL_YOSHI_FIRE_A, pos.x, pos.y, pos.z, &dir, 0
                    );
                    m_particle2 = ParticleFx::EffectSystem::New(
                            m_particle2, PTCL_YOSHI_FIRE_B, pos.x, pos.y, pos.z, &dir, 0
                    );
                    (this)->set_fire_breath_attack_clsn();
                    m_attack_clsn.clear();
                    m_attack_clsn.refresh_frame();
                    if (m_state_timer == 1 && m_fire_breaths == 0) {
                        m_use_alt_body_model = 0;
                        dExtFrameCtrl_c& anim9 = *m_models.m_body_models[get_body_model_id(
                                this->create_param & PLAYER_PARAM_CHAR_MASK, 0
                        )];
                        ((dExtAnmModel_c*)m_models.m_head_models[3])
                                ->set_anim(
                                        (BCAFile*)g_y_head_eat_out_animation_file[1],
                                        PLAYER_ANIM_FLAG_ONCE,
                                        FX32_ONE,
                                        anim9.curr_frame >> 12
                                );
                    }
                    return 1;
                }
            }
            if (this->finished_anim() != 0) {
                this->change_state(st_walk);
                return 1;
            }
            break;
        }

        case PLAYER_YOSHI_STEP_THROW_EGG: {
            dActor_c* cursor = m_held_obj;
            if (cursor != 0) {
                approach_angle(&m_angle.y, cursor->m_angle.y, 4, DEG(45), 0x10);
            }
            m_prev_angle.y = m_angle.y;
            int body_model = this->get_body_model_id(this->create_param & PLAYER_PARAM_CHAR_MASK, 0);
            if (m_models.m_body_models[body_model]->will_hit_frame(YOSHI_EGG_THROW_FRAME) != 0) {
                this->throw_held_obj();
                Audio::play_char_voice(0, NCS_SE_PT_YOSSY_THROW_EGG, m_cam_space_pos);
                break;
            }
            if (this->finished_anim() != 0) {
                this->change_state(st_walk);
                return 1;
            }
            break;
        }

        default:
            break;
    }

    advance_anims();
    if (m_use_alt_body_model == 0 && m_state_step != PLAYER_YOSHI_STEP_THROW_EGG) {
        ((dExtAnmModel_c*)m_models.m_head_models[3])->advance();
    }
    return 1;
}

int daPly_c::st_yoshi_power_init()
{
    m_state_flags |= PLAYER_SF_NO_WALL_SLIDE;
    m_unused_yoshi_power_flag = 0;
    m_egg_params = 0;
    if (m_fire_timer != 0) {
        m_fire_breaths = YOSHI_FIRE_BREATHS;
    }
    if (m_horz_speed >= FX32_CONST(28)) {
        m_horz_speed = FX32_CONST(28);
    }
    if (m_held_obj_queue[0] == 0) {
        if (m_fire_breaths != 0) {
            this->set_anim(PLAYER_ANIM_Y_EAT_OUT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            m_state_step = PLAYER_YOSHI_STEP_BREATHE_FIRE;
            m_state_timer = FIRE_BREATH_FRAMES;
            m_fire_breaths -= 1;
            Audio::play_char_voice(0, NCS_SE_PT_YOSSY_FIRE, m_cam_space_pos);
        } else if (m_obj_in_mouth == 0) {
            this->set_anim(PLAYER_ANIM_Y_EAT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            if (m_use_alt_body_model != 0) {
                reset_yoshi_mouth_anim();
            }
            m_state_step = PLAYER_YOSHI_STEP_TONGUE_OUT;
            m_state_arg = 0;
            m_attack_clsn.clear();
            find_eat_target();
            Audio::play_char_voice(0, NCS_SE_PT_YOSSY_PERON, m_cam_space_pos);
        } else {
            this->set_anim(PLAYER_ANIM_Y_EAT_OUT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            m_state_step = PLAYER_YOSHI_STEP_SPIT;
        }
    } else {
        int index;
        this->set_anim(PLAYER_ANIM_CARRY_THROW, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        m_state_step = PLAYER_YOSHI_STEP_THROW_EGG;
        m_held_obj = m_held_obj_queue[0];
        m_held_obj->m_flags |= ACTOR_FLAG_HELD;
        ((daYegg_c*)m_held_obj)->change_yegg_state(1);
        m_held_obj_queue[0] = 0;
        for (index = 1; index < HELD_OBJ_QUEUE_SIZE; index++) {
            dActor_c** cursor = m_held_obj_queue;
            dActor_c* v = cursor[index];
            if (v != 0) {
                (cursor + index)[-1] = v;
                m_held_obj_queue[index] = 0;
            }
        }
    }
    return 1;
}

void daPly_c::end_fire()
{
    if (m_is_fire != 1)
        return;
    m_fire_timer = 0;
    m_is_fire = 0;
    m_fire_breaths = 0;
    m_use_alt_body_model = 0;
    end_powerup_music(NCS_BGM_FIRE);
}

void daPly_c::init_fire()
{
    end_all_powerups();
    m_fire_timer = POWERUP_DURATION;
    start_powerup_music(NCS_BGM_FIRE);
    start_event(PLAYER_EVENT_FIRE);
    m_is_fire = 1;
}

void daPly_c::try_become_fire_yoshi()
{
    if (create_param != PLAYER_CHAR_YOSHI) {
        m_state_flags &= ~PLAYER_SF_FIRE_IN_MOUTH;
        return;
    }
    if (is_state(st_yoshi_power))
        return;
    if (is_state(st_swallow))
        return;
    if (m_is_no_control != 0)
        return;
    if ((u16)(m_state_flags & PLAYER_SF_FIRE_IN_MOUTH) == 0)
        return;
    init_fire();
    m_fire_breaths = 1;
    clear_held_obj_queue();
    m_state_flags &= ~PLAYER_SF_FIRE_IN_MOUTH;
    m_use_alt_body_model = 1;
}

extern "C" {
extern daPly_c::MachineState st_swallow;
}

void daPly_c::init_fire_yoshi()
{
    u16* cursor = &this->m_state_flags;
    *cursor |= PLAYER_SF_FIRE_IN_MOUTH;
    if (m_obj_in_mouth == 0)
        return;
    this->change_state(st_swallow);
}

int daPly_c::st_dizzy_stars_cleanup()
{
    m_flags &= ~ACTOR_FLAG_GRABBABLE;
    return 1;
}

int daPly_c::st_dizzy_stars_main()
{
    update_dizzy_stars();

    if ((s16)m_state_timer > 0)
        return 1;
    this->change_state(st_walk);
    return 1;
}

int daPly_c::st_dizzy_stars_init()
{
    m_state_timer = DIZZY_FRAMES;
    m_flags |= ACTOR_FLAG_GRABBABLE;
    return 1;
}

int daPly_c::is_vulnerable()
{
    if (m_invincible_timer != 0)
        return 0;
    if (m_is_mega != 0)
        return 0;
    if (m_cap_flags != 0)
        return 0;
    if (m_is_vanish != 0)
        return 0;
    if (m_is_taking_damage != 0 || m_is_no_control != 0)
        return 0;
    return 1;
}

int daPly_c::take_player_attack(daPly_c* other, unsigned int flags)
{
    {
        int r = is_vulnerable();
        if (!r)
            return r;
    }

    {
        unsigned char t = other->m_attack_clashed;
        if (t)
            return t;
    }

    if (is_open_to_attack_from(other) == 0) {
        unsigned int m = md_cc_ac_pos_c.hit_flags & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK);
        if (m == 0)
            return m;

        {
            int r = clash_attacks(other, this);
            if (r != 0) {
                r = 1;
                other->m_attack_clashed = r;
                m_attack_clashed = r;
            }
            return r;
        }
    }

    {
        int flag = flags & (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK);
        if (flag != 0) {
            m_is_airborne = 1;
            m_land_sound_played = 0;
        }
        {
            FxVec3 output, tr, v, cp;
            int* cursor = &other->m_pos.x;
            v.x = cursor[0];
            v.y = cursor[1];
            v.z = cursor[2];
            {
                int hr = hurt(v, 1, 0, 0, (other->create_param + 1) & 0xff, 1);
                if (!hr)
                    return hr;
            }
            tr.x = 0;
            tr.y = FX32_CONST(80);
            tr.z = FX32_CONST(100);
            vec3_rotate_y_and_translate(&output, &m_pos, m_angle.y, &tr);
            cp.x = output.x;
            cp.y = output.y;
            cp.z = output.z;
            spawn_attack_hit_effect(&cp);
        }
        play_landing_sound(flags);
        {
            unsigned char is_metal = m_is_metal;
            unsigned short idx_value = (unsigned short)(create_param + (other->create_param << 2));
            int knockback_speed;
            if (is_metal != 0)
                idx_value = 0x11;
            knockback_speed = s_player_vs_player_knockback[idx_value] << 3;
            m_horz_speed = knockback_speed;
            m_is_airborne = 1;
            m_land_sound_played = 0;
            if (flag != 0) {
                m_speed.y = knockback_speed + FX32_CONST(32);
                {
                    int* hp = (int*)(int)(&m_horz_speed);
                    int half = *hp >> 1;
                    *hp = half;
                    return half;
                }
            }
            m_speed.y = FX32_CONST(24);
            return FX32_CONST(24);
        }
    }
}

int daPly_c::is_open_to_attack_from(dActor_c* o)
{
    if (is_state(st_punch_kick)) {
        int j = (m_punch_kick_step << 1) & 0xff;
        dExtFrameCtrl_c& anim
                = *m_models.m_body_models[get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)];
        int v = anim.curr_frame;
        int k = (unsigned short)(v >> 12);
        if (k < s_punch_kick_guard_frames[j] || k > s_punch_kick_guard_frames[j + 1])
            return 1;
        if (angle_delta(vec3_horz_angle(&m_pos, &o->m_pos), m_angle.y) < DEG(90))
            return 0;
    }
    return 1;
}

int daPly_c::try_grabbed_by_wario(daPly_c* arg, int flags)
{
    if ((flags & DCC_GRAB) && arg->create_param == PLAYER_CHAR_WARIO
        && (this->is_state(st_dizzy_stars) || (this->is_state(st_hurt) && this->m_state_timer != 0))
        && arg->try_grab(*this)) {
        (this)->grabbed_by(arg);
        return 1;
    }
    return 0;
}

int daPly_c::update_player_contact()
{
    daPly_c* other;
    u32 flags;
    u32 attack_flags;
    FxVec3 cursor;
    s32 x;
    s32 y;
    s32 z;

    if (m_eating_player != 0 || m_is_body_clsn_enabled == 0)
        return 0;
    if (md_cc_ac_pos_c.other_owner == 0)
        return 0;
    other = (daPly_c*)dActor_c::find_with_id(md_cc_ac_pos_c.other_owner);
    if (other == 0 || other == this)
        return 0;
    if (!is_player_actor(other))
        return 0;

    flags = md_cc_ac_pos_c.hit_flags & PLAYER_ATTACK_HIT_MASK;
    if (flags != 0) {
        if ((this)->try_grabbed_by_wario(other, flags) == 1)
            return 0;
        attack_flags = flags & ~DCC_GRAB;
        if (attack_flags != 0)
            take_player_attack(other, attack_flags);
    } else {
        if (m_is_no_control != 0)
            return 0;
        if (jumped_on_by_player(md_cc_ac_pos_c, *other) != 0) {
            if (other->is_in_air() == 0)
                return 0;
            if ((other)->bounce_off_player() != 0) {
                start_scale_anim(0);
                x = m_pos.x;
                y = m_pos.y + FX32_CONST(130);
                z = m_pos.z;
                cursor.x = x;
                cursor.y = y;
                cursor.z = z;
                ParticleFx::EffectSystem::new_simple(PTCL_LANDING_DUST, cursor.x, cursor.y, cursor.z);
                Audio::play_bank0(NCS_SE_PT_PRESSED_PLAYER, m_cam_space_pos);
                Audio::play_char_voice(m_character, NCS_SE_VO_PRESSED, m_cam_space_pos);
            }
        }
    }
    return 1;
}

void daPly_c::mark_hit_level_object()
{
    this->m_state_flags |= PLAYER_SF_HIT_LEVEL_OBJECT;
}

void daPly_c::handle_attack_hit()
{
    daPly_c* other = (daPly_c*)dActor_c::find_with_id(m_attack_clsn.other_owner);
    if (other == 0)
        return;
    {
        if (is_player_actor(other)) {
            if (other->m_player_no <= m_player_no)
                return;
            if ((m_attack_clsn.hit_flags & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK)) == 0)
                return;
            if (clash_attacks(this, other) != 0) {
                other->m_attack_clashed = 1;
                m_attack_clashed = 1;
            }
            return;
        }
    }
    {
        FxVec3 output;
        FxVec3 tr;
        FxVec3 cp;
        tr.x = 0;
        tr.y = FX32_CONST(80);
        tr.z = FX32_CONST(100);
        vec3_rotate_y_and_translate(&output, &m_pos, m_angle.y, &tr);
        cp = output;
        spawn_attack_hit_effect(&cp);
    }
}

int daPly_c::clash_attacks(daPly_c* enemy, daPly_c* v1)
{
    FxVec3 cursor;
    FxVec3 sum;
    FxVec3 asr;
    if (is_player_actor(v1)) {
        s16 ang = vec3_horz_angle(&(enemy)->m_pos, &(v1)->m_pos);
        if (angle_delta(ang, (enemy)->m_angle.y) >= DEG(90))
            return 0;
        (enemy)->m_horz_speed = FX32_CONST(10);
        (v1)->m_horz_speed = FX32_CONST(10);
        (enemy)->m_prev_angle.x = 0;
        (enemy)->m_prev_angle.y = ang + DEG(180);
        (enemy)->m_prev_angle.z = 0;
        (v1)->m_prev_angle.x = 0;
        (v1)->m_prev_angle.y = ang;
        (v1)->m_prev_angle.z = 0;
        vec3_add(&sum, &(enemy)->m_pos, &(v1)->m_pos);
        vec3_asr(&asr, &sum, 1);
        cursor.x = asr.x;
        cursor.y = asr.y;
        cursor.z = asr.z;
        cursor.y += FX32_CONST(80);
        ParticleFx::EffectSystem::new_simple(PTCL_ATTACK_CLASH_A, cursor.x, cursor.y, cursor.z);
        ParticleFx::EffectSystem::new_simple(PTCL_ATTACK_CLASH_B, cursor.x, cursor.y, cursor.z);
        enemy->m_attack_clashed = 1;
        v1->m_attack_clashed = 1;
        return 1;
    }
    return 0;
}

void daPly_c::update_punch_kick_attack(int which)
{
    int flag = 1;
    u32 i2 = (u8)(which << 1);
    dExtAnmModel_c* model;
    int frame;

    dExtFrameCtrl_c& anim
            = *m_models.m_body_models[get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)];
    frame = (u16)(anim.curr_frame >> 12);
    if (frame < s_punch_kick_hit_frames[i2] || frame > s_punch_kick_hit_frames[i2 + 1]) {
        flag = 0;
        m_attack_clsn.clear();
    }

    if (m_attack_clashed != 0)
        return;

    switch (which) {
        case 0:
            set_first_punch_attack_clsn();
            break;
        case 1:
            set_second_punch_attack_clsn();
            break;
        case PUNCH_KICK_ATTACK_KICK:
            set_kick_attack_clsn();
            break;
        case PUNCH_KICK_ATTACK_SWEEP_KICK:
            set_sweep_kick_attack_clsn();
            break;
    }

    if (m_attack_clsn.other_owner != 0) {
        m_horz_speed = FX32_CONST(10);
        m_prev_angle.y = m_angle.y + DEG(180);
        handle_attack_hit();
    }

    m_attack_clsn.clear();
    if (flag == 1)
        m_attack_clsn.refresh_frame();

    model = m_models.m_body_models[get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)];
    if (!model->will_hit_frame(s_punch_kick_hit_frames[i2]))
        return;

    switch (which) {
        case 0:
        case 1:
            ((TerrainContactEvent*)&m_mesh_clsn)->notify_front_attacked2(this);
            break;
        case PUNCH_KICK_ATTACK_KICK:
        case PUNCH_KICK_ATTACK_SWEEP_KICK:
            ((TerrainContactEvent*)&m_mesh_clsn)->notify_front_kicked(this);
            break;
    }

    {
        u16 t = m_state_flags & PLAYER_SF_HIT_LEVEL_OBJECT;
        if (t == 0)
            return;
    }

    m_state_flags &= ~PLAYER_SF_HIT_LEVEL_OBJECT;
    Audio::play_bank0(NCS_SE_PT_ENEMY_HIT, m_cam_space_pos);

    {
        u16 ang = m_angle.y;
        dBgCh_Lin ray;
        FxVec3 v1;
        FxVec3 v2;
        FxVec3 normal;
        int idx_value;

        idx_value = ang >> 4;
        v1.x = m_pos.x;
        v1.y = m_pos.y;
        v1.z = m_pos.z;
        v1.y += FX32_CONST(50);
        v2.x = v1.x;
        v2.y = v1.y;
        v2.z = v1.z;
        v2.x += FX_SinCosTable_[idx_value * 2] * 0x64;
        v2.z += FX_SinCosTable_[idx_value * 2 + 1] * 0x64;
        ray.set_obj_and_line(v1, v2, this);
        if (ray.detect_clsn()) {
            ray.surface.copy_normal_to(normal);
            if (normal.y == 0) {
                m_horz_speed = FX32_CONST(10);
                m_prev_angle.y = m_angle.y + DEG(180);
                ::FxVec3 clsn_pos = ray.get_clsn_pos();
                spawn_attack_hit_effect(&clsn_pos);
            }
        }
    }
}

void daPly_c::spawn_attack_hit_effect(FxVec3* pos)
{
    struct Callback;
    Vector316 vec;

    vec.x = FX_SinCosTable_[((unsigned short)(short)(m_angle.y + DEG(180)) >> 4) * 2];
    vec.y = 0;
    vec.z = FX_SinCosTable_[(((unsigned short)(short)(m_angle.y + DEG(180)) >> 4) * 2) + 1];

    if (create_param != PLAYER_CHAR_WARIO) {
        ParticleFx::EffectSystem::New(0, PTCL_ATTACK_HIT_A, pos->x, pos->y, pos->z, (const Vector316f*)(&vec), 0);
        ParticleFx::EffectSystem::New(0, PTCL_ATTACK_HIT_B, pos->x, pos->y, pos->z, 0, 0);
    } else {
        ParticleFx::EffectSystem::New(
                0, PTCL_WARIO_ATTACK_HIT_A, pos->x, pos->y, pos->z, (const Vector316f*)(&vec), 0
        );
        ParticleFx::EffectSystem::New(
                0, PTCL_WARIO_ATTACK_HIT_B, pos->x, pos->y, pos->z, (const Vector316f*)(&vec), 0
        );
        ParticleFx::EffectSystem::New(0, PTCL_WARIO_ATTACK_HIT_C, pos->x, pos->y, pos->z, 0, 0);
    }
}

int daPly_c::hurt(const FxVec3& a, u32 b, fx32 dmg, u8 scale_by_char, u8 effect_source, u8 spawnParticles)
{
    s16 ang;
    dActor_c* eaten;
    int has_cap;

    if (is_vulnerable() == 0) {
        return 0;
    }

    if (effect_source != 0) {
        if ((int)b < HURT_KIND_BIG) {
            b += HURT_KIND_BIG;
        }
    }

    has_cap = this->has_no_cap();
    if (has_cap == 0 && this->m_character != this->create_param && this->m_is_metal == 0 && b != 0) {
        Audio::play_char_voice(this->m_character, NCS_SE_VO_DAMAGE_CHG, this->m_cam_space_pos);
    } else {
        int t = 0;
        if ((int)b > 1)
            t = 1;
        play_hurt_voice(t);
    }

    if (this->m_is_metal != 0) {
        b = 0;
    }
    eaten = this->m_obj_in_mouth;
    if (eaten != 0) {
        if (is_player_actor(eaten)) {
            ((daPly_c*)eaten)->be_spit_out();
            this->m_state_flags &= ~PLAYER_SF_MOUTHFUL;
        }
        this->m_use_alt_body_model = 0;
        {
            this->m_obj_in_mouth->m_flags |= ACTOR_FLAG_SPAT_OUT;
        }
        {
            this->m_obj_in_mouth->m_flags &= ~MFLAG_YOSHI_MOUTH_B;
        }
        {
            this->m_obj_in_mouth->m_flags &= ~MFLAG_YOSHI_MOUTH_A;
        }
        this->m_obj_in_mouth = 0;
    }

    this->m_state_step = HURT_KIND_SMALL;

    if (b != 0) {
        int neq = 0;
        if (this->m_character != this->create_param)
            neq = 1;
        if (neq)
            this->m_state_step = HURT_KIND_BIG;
    }
    if ((int)b > 1) {
        this->m_state_step = HURT_KIND_BIG;
    }
    if (this->m_is_airborne != 0) {
        this->m_state_step = HURT_KIND_AIR;
    }

    ang = vec3_horz_angle(&this->m_pos, &a);
    if (angle_delta(this->m_angle.y, ang) > DEG(90)) {
        this->m_state_step += 1;
    }
    this->m_prev_angle.y = ang + DEG(180);
    if (this->m_state_step & 1) {
        this->m_angle.y = this->m_prev_angle.y;
    } else {
        this->m_angle.y = ang;
    }

    if (scale_by_char == 1) {
        u16 tv = s_character_damage_percents[this->create_param];
        dmg = (dmg * tv) / 100;
    }
    this->m_horz_speed = dmg;

    if (effect_source != 0) {
        u8 t = effect_source - 1;
        this->m_state_step |= HURT_SOURCE_EFFECT;
        this->m_state_work = t;
    }

    this->m_attack_clsn.unlink();
    this->m_hurt_damage = b;

    if (this->m_is_underwater == 0) {
        if (this->m_hurt_damage != 0) {
            if (spawnParticles != 0) {
                FxVec3 v(this->m_pos.x, this->m_pos.y + FX32_CONST(80), this->m_pos.z);
                if (this->m_hurt_damage == 1) {
                    ParticleFx::EffectSystem::new_simple(PTCL_PLAYER_HURT_ONE_A, v.x, v.y, v.z);
                    ParticleFx::EffectSystem::new_simple(PTCL_PLAYER_HURT_ONE_B, v.x, v.y, v.z);
                } else {
                    ParticleFx::EffectSystem::new_simple(PTCL_PLAYER_HURT_A, v.x, v.y, v.z);
                    ParticleFx::EffectSystem::new_simple(PTCL_PLAYER_HURT_B, v.x, v.y, v.z);
                }
            }
        }

        this->change_state(st_hurt);
        if (take_damage(b << 8, 1) != 0) {
            this->m_state_step &= 1;
            this->change_state(st_dead_hit);
        }
    } else {
        this->change_state(st_hurt_water);
        take_damage(b << 8, 1);
    }

    return 1;
}

void daPly_c::play_hurt_voice(int a)
{
    Audio::play_char_voice(m_character, s_hurt_voices[a & 1], m_cam_space_pos);
}

int daPly_c::take_damage(int damage, int do_pre)
{
    extern char g_debug_settings[];
    if (do_pre != 0)
        drop_held_obj();

    if (SaveImage::has_player_lost_cap()) {
        if (m_has_wings == 0)
            damage = damage + (damage >> 1);
    }

    {
        if (IsVsMode())
            return 0;
    }

    if (*(int*)(g_debug_settings + DEBUG_SETTING_NO_DAMAGE) == 0) {
        heal(-damage);
    }
    if (get_health() != 0)
        return 0;

    heal(-PLAYER_HEALTH_UNIT);
    return 1;
}

int daPly_c::bounce_off_player()
{
    if (this->is_state(st_ground_pound))
        return 0;
    Audio::play_char_voice(this->m_character, NCS_SE_VO_STEP, this->m_cam_space_pos);
    if (this->is_state(st_burn_lava)) {
        this->m_speed.y = FX32_CONST(64);
        return 1;
    }
    if (this->is_state(st_jump)) {
        this->m_jump_combo_timer = BOUNCE_JUMP_COMBO_FRAMES;
    }
    this->change_state(st_jump);
    return 1;
}

void daPly_c::bounce_off(fx32 f)
{
    if (this->is_state(st_ground_pound))
        return;
    if (this->get_health() == 0)
        return;
    this->change_state(st_jump);
    this->m_speed.y = f;
    Audio::play_char_voice(this->m_character, NCS_SE_VO_STEP, this->m_cam_space_pos);
    Audio::play_bank0(NCS_SE_PT_STEP_HIT, this->m_cam_space_pos);
}

int daPly_c::blow_off_cap()
{
    FxVec3 pos;
    dActor_c* spawned;
    u32 chr;
    int xv, yv, sum, zv;
    int ang, xx, zz;

    if (!this->has_no_cap()) {
        chr = this->create_param & PLAYER_PARAM_CHAR_MASK;
        if (this->m_character != chr && chr != PLAYER_CHAR_YOSHI) {
            this->set_new_hat_character(this->m_character, 0, false);
            this->m_has_no_cap = 1;

            yv = this->m_pos.y;
            zv = this->m_pos.z;
            xv = this->m_pos.x;
            sum = yv + FX32_CONST(130);
            pos.x = xv;
            pos.y = sum;
            pos.z = zv;
            spawned
                    = spawn(da_ply_actor_obj_mario_cap,
                            (chr << 8) | MARIO_CAP_KIND_DROPPED,
                            pos,
                            0,
                            this->m_area_id,
                            -1);
            if (spawned != 0) {
                if (!IsVsMode()) {
                    ang = get_angle_to_camera(this->m_player_no);
                    zz = this->m_prev_angle.z;
                    xx = this->m_prev_angle.x;
                    ang += DEG(180);
                    spawned->m_prev_angle.x = xx;
                    spawned->m_prev_angle.y = ang;
                    spawned->m_prev_angle.z = zz;
                } else {
                    spawned->m_prev_angle.x = this->m_prev_angle.x;
                    spawned->m_prev_angle.y = this->m_prev_angle.y;
                    spawned->m_prev_angle.z = this->m_prev_angle.z;
                }
                spawned->m_horz_speed = FX32_CONST(11);
                return 1;
            }
        }
    }
    return 0;
}

int daPly_c::drop_star()
{
    void give_vs_stars(int idx_value, int delta);
    extern s8 g_num_stage_stars;
    FxVec3 pos;
    dActor_c* sndobj;
    dActor_c* spawned;
    int ang, xx, zz;
    int xv, yv, sum, zv;

    if ((&g_num_stage_stars)[this->m_player_no] > 0) {
        sndobj = spawn_sound_obj(DROP_STAR_SOUND_OBJ_TYPE);
        if (IsVsMode()) {
            if (sndobj != 0)
                ((daSoundObj_c*)sndobj)->m_sound_id = NCS_BGM_VSDROPSTAR;
        }

        give_vs_stars(this->m_player_no, -1);

        yv = this->m_pos.y;
        zv = this->m_pos.z;
        xv = this->m_pos.x;
        sum = yv + FX32_CONST(130);
        pos.x = xv;
        pos.y = sum;
        pos.z = zv;

        if (IsVsMode())
            spawned = spawn(da_ply_actor_star, STAR_DROP_SPAWN_PARAM, pos, 0, this->m_area_id, -1);
        else
            spawned = spawn(da_ply_actor_silver_star, STAR_DROP_SPAWN_PARAM, pos, 0, this->m_area_id, -1);

        if (spawned != 0) {
            ((daStar_c*)spawned)->seek_new_marker(this, 0);

            if (!IsVsMode()) {
                ang = get_angle_to_camera(this->m_player_no);
                zz = this->m_prev_angle.z;
                xx = this->m_prev_angle.x;
                ang += DEG(180);
                spawned->m_prev_angle.x = xx;
                spawned->m_prev_angle.y = ang;
                spawned->m_prev_angle.z = zz;
            } else {
                spawned->m_prev_angle.x = this->m_prev_angle.x;
                spawned->m_prev_angle.y = this->m_prev_angle.y;
                spawned->m_prev_angle.z = this->m_prev_angle.z;
            }
            spawned->m_horz_speed = this->m_horz_speed;
            return 1;
        }
    }
    return 0;
}

int daPly_c::st_hurt_cleanup()
{
    m_flags &= ~ACTOR_FLAG_GRABBABLE;
    return 1;
}

int daPly_c::st_hurt_main()
{
    m_is_body_clsn_enabled = 1;
    if (m_jump_combo_timer != 0) {
        m_is_body_clsn_enabled = 0;
    }

    switch (m_state_phase) {
        case HURT_PHASE_LAND:
            check_hurt_land_frame();
            start_hurt_fall_anim();
            if (m_is_airborne != 0)
                break;
            update_hurt_knockback();
            m_state_timer = 0;
            if ((m_state_step & HURT_KIND_MASK) >= HURT_KIND_BIG) {
                Audio::play_bank0((u32)m_ground_sound_type + NCS_SE_PT_BOUND_NOCODE, m_cam_space_pos);
                Audio::play_char_voice(m_character, NCS_SE_VO_FALL_BUT, m_cam_space_pos);
            }
            if (m_hurt_damage != 0) {
                u32 masked = m_state_step & HURT_SOURCE_MASK;
                if (masked == 0 || masked == HURT_SOURCE_EFFECT) {
                    drop_star();
                }
                m_hurt_damage = 0;
            }
            if (m_is_in_shallow_water == 0) {
                spawn_mega_landing_puff();
            }
            m_state_phase = HURT_PHASE_SLOW_DOWN;
            break;

        case HURT_PHASE_SLOW_DOWN:
            check_hurt_land_frame();
            start_hurt_fall_anim();
            if (m_is_airborne != 0)
                break;
            update_hurt_knockback();
            if (m_horz_speed != 0)
                break;
            m_state_phase = HURT_PHASE_TIMER;
            if ((m_state_work >> 4) == HURT_VARIANT_DIZZY) {
                m_state_timer = HURT_DIZZY_FRAMES;
            }
            break;

        case HURT_PHASE_TIMER:
            if (m_state_timer != 0) {
                update_dizzy_stars();
                return 1;
            }
            m_flags &= ~ACTOR_FLAG_GRABBABLE;
            m_state_work &= HURT_WORK_VARIANT_MASK;
            if (finished_anim()) {
                if ((m_state_step & 1) == 0) {
                    m_prev_angle.y = m_prev_angle.y + DEG(180);
                    m_angle.y = m_prev_angle.y;
                }
                m_is_taking_damage = 0;
                if (m_state_arg & HURT_ARG_INVINCIBLE) {
                    m_invincible_timer = HURT_INVINCIBLE_FRAMES;
                }
                if (m_is_underwater != 0) {
                    this->change_state(st_swim);
                } else {
                    this->change_state(st_walk);
                }
            }
            break;

        default:
            break;
    }

    if ((m_state_work & HURT_WORK_ANIM_MASK) == 0) {
        advance_anims();
    }
    m_prev_vert_speed = m_speed.y;
    if (m_is_airborne == 0) {
        check_fall_damage();
    }
    return 1;
}

void daPly_c::update_dizzy_stars()
{
    int t = this->count_mash_inputs();
    this->m_state_timer -= t;
    {
        if ((s16)m_state_timer < 0)
            m_state_timer = 0;
    }
    {
        unsigned int id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        Mat4x3* bone = &m_models.m_body_models[id]->data.transforms[PLY_BONE_HEAD];
        unsigned int id2 = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        FxVec3 v;
        FxVec3 s;
        MTX_MultVec43(&bone->t, &m_models.m_body_models[id2]->mat4x3, &v);
        vec3_mul_scalar(&s, &v, FX32_CONST(8));
        s.y += FX32_CONST(80);
        m_particle1 = (s32)ParticleFx::EffectSystem::New(m_particle1, PTCL_DIZZY_STARS, s.x, s.y, s.z, 0, 0);
    }
    m_flags |= ACTOR_FLAG_GRABBABLE;
}

void daPly_c::start_hurt_fall_anim()
{
    u8 idx_value;
    if (m_is_airborne == 0)
        return;
    idx_value = m_state_step;
    if (idx_value > 1)
        return;
    set_anim(
            s_hurt_fall_anims[idx_value & HURT_KIND_MASK],
            PLAYER_ANIM_FLAG_ONCE,
            FX32_ONE,
            (u16)(s_hurt_fall_start_frames[idx_value] + 1)
    );
    m_state_step += HURT_KIND_BIG;
    m_state_work |= 1;
}

void daPly_c::check_hurt_land_frame()
{
    int idx_value = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    dExtAnmModel_c* anim = m_models.m_body_models[idx_value];
    if (anim->will_hit_frame(s_hurt_land_frames[m_state_step & HURT_KIND_MASK]) != 0)
        m_state_work |= 1;
}

void daPly_c::update_hurt_knockback()
{
    int v;

    if ((m_state_step & HURT_KIND_MASK) >= HURT_KIND_BIG) {
        if (m_prev_vert_speed < 0) {
            m_speed.y = -(m_prev_vert_speed >> 2);
            v = m_speed.y;
            if (v <= FX32_CONST(1)) {
                m_speed.y = 0;
            } else if (v >= FX32_CONST(10)) {
                m_speed.y = FX32_CONST(10);
            }
            if (m_horz_speed >= FX32_CONST(10))
                m_horz_speed = FX32_CONST(10);
        }
    } else {
        if (m_horz_speed >= FX32_CONST(18))
            m_horz_speed = FX32_CONST(18);
    }

    if ((m_state_step & HURT_KIND_MASK) < HURT_KIND_BIG) {
        approach_linear(m_horz_speed, 0, FX32_CONST(0.5));
    } else {
        approach_linear(m_horz_speed, 0, FX32_CONST(1.5));
    }
}

int daPly_c::st_hurt_init()
{
    extern dCamera_c* g_camera;
    int mid;
    char* m;
    u8 old;
    this->set_anim(s_hurt_anims[m_state_step & HURT_KIND_MASK], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mid = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    m = (char*)m_models.m_body_models[mid];

    m = (char*)((unsigned int)&(dExtFrameCtrl_c&)*(dExtAnmModel_c*)m & 0xFFFFFFFFU);
    ((dExtFrameCtrl_c*)m)->curr_frame = 0;
    m_state_phase = 0;
    old = m_state_work;
    m_state_work = 0;
    if ((m_state_step & HURT_SOURCE_MASK) == HURT_SOURCE_EFFECT)
        m_state_work = old << 4;
    m_state_arg = 0;
    if (m_hurt_damage != 0) {
        m_state_arg = HURT_ARG_INVINCIBLE;
        blow_off_cap();
    }
    m_is_taking_damage = 1;
    m_prev_vert_speed = m_speed.y;
    g_camera->start_roll_shake();
    m_jump_combo_timer = HURT_JUMP_COMBO_FRAMES;
    return 1;
}

extern "C" {
extern daPly_c::MachineState st_hurt;
}

int daPly_c::get_hurt_state()
{
    if (this->is_state(st_hurt))
        return m_state_step & HURT_KIND_MASK;
    return -1;
}

void daPly_c::throw_swung_obj()
{
    short v = m_angle_y_speed;
    int absv;
    int A, braw;
    short bnarrow, bresult;
    dActor_c* cursor;

    absv = (v < 0) ? (short)(-v) : v;
    A = FX_MUL(absv, FX32_CONST(40));

    absv = (v < 0) ? (short)(-v) : v;
    braw = FX_MUL(absv, 0x1c71);
    bnarrow = (short)braw;

    bresult = (v < 0) ? (short)(m_angle.y - bnarrow) : (short)(m_angle.y + bnarrow);

    cursor = m_held_obj;
    if (cursor == 0)
        return;

    if (is_player_actor(cursor)) {
        ((daPly_c*)cursor)->be_thrown(A, FX32_CONST(32), bresult);
        return;
    }

    cursor->m_prev_angle.x = 0;
    cursor->m_prev_angle.y = bresult;
    cursor->m_prev_angle.z = 0;
    {
        dActor_c* q = m_held_obj;
        Vector316* prev = &q->m_prev_angle;
        q->m_angle.x = prev->x;
        q->m_angle.y = prev->y;
        q->m_angle.z = prev->z;
    }
    m_held_obj->m_horz_speed = A;
    {
        dActor_c* q = m_held_obj;
        q->m_speed.x = 0;
        q->m_speed.y = FX32_CONST(32);
        q->m_speed.z = 0;
    }
}

int daPly_c::try_start_swing_player()
{
    extern s16 g_controller_inputs_mag[];
    dActor_c* cursor;

    if (create_param != PLAYER_CHAR_WARIO)
        return 0;

    cursor = m_held_obj;
    if (cursor == 0 || !is_player_actor(cursor))
        return 0;

    if (g_controller_inputs[g_active_player_slot].mag == 0 || m_is_airborne != 0) {
        m_state_timer = 0;
        return 0;
    }

    if (m_state_timer == 0) {
        m_state_timer = SWING_START_FRAMES;
        m_angle_y_speed = m_angle.y;
        m_state_work = 0;
        return 0;
    }

    if (m_state_work == 0) {
        if (m_angle.y < m_angle_y_speed)
            m_state_work = 0xff;
        else
            m_state_work = 1;
    }

    s16 difference = m_angle.y - m_pre_clsn_angle_y;
    if ((s8)m_state_work >= 0) {
        if (difference < 0) {
            m_state_timer = 0;
            return 0;
        }
        if (angle_delta(m_angle.y, m_angle_y_speed) >= DEG(90)) {
            m_state_work += 1;
            m_angle_y_speed += DEG(90);
        }
    } else {
        if (difference > 0) {
            m_state_timer = 0;
            return 0;
        }
        if (angle_delta(m_angle.y, m_angle_y_speed) >= DEG(90)) {
            m_state_work -= 1;
            m_angle_y_speed -= DEG(90);
        }
    }

    s8 v = m_state_work;
    if (v < 0)
        v = -v;
    if (v < SWING_START_QUARTER_TURNS)
        return 0;

    change_state(st_swing_player);
    return 1;
}

int daPly_c::st_swing_player_cleanup()
{
    if (m_held_obj) {
        m_held_obj->m_flags &= ~ACTOR_FLAG_SWUNG;
    }
    m_prev_angle.y = m_angle.y;
    return 1;
}

int daPly_c::st_swing_player_main()
{
    extern u16 g_controller_inputs_pressed[];
    extern s16 g_controller_inputs_mag[];
    switch (this->m_state_step) {
        case SWING_STEP_EAT_OUT:
            if (this->finished_anim()) {
                set_anim(PLAYER_ANIM_Y_EAT_OUT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                this->m_state_step = SWING_STEP_PULL;
            }
            this->m_angle.y += this->m_angle_y_speed;
            break;
        case SWING_STEP_PULL: {
            FxVec3 offset;
            FxVec3 v;
            if ((g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_ATTACK) != 0) {
                dActor_c* cursor = m_held_obj;
                if (cursor != 0) {
                    if (!is_flag_set(cursor, ACTOR_FLAG_NOT_THROWABLE)) {
                        throw_swung_obj();
                        drop_held_object();
                        set_anim(PLAYER_ANIM_Y_EAT_FAIL, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                        this->m_state_step = SWING_STEP_FAIL;
                    } else {
                        drop_held_obj();
                    }
                }
                return 1;
            }
            if (g_controller_inputs[g_active_player_slot].mag != 0) {
                s16 av = this->m_angle_y_speed;
                s16 difference = this->m_desired_angle_y - this->m_prev_desired_angle_y;
                if (av < 0)
                    av = -av;
                if (av < SWING_SLOW_SPIN_SPEED)
                    difference >>= 6;
                else
                    difference >>= 7;
                if (difference != 0) {
                    this->m_angle_y_speed += difference;
                    if (this->m_angle_y_speed >= DEG(33.75))
                        this->m_angle_y_speed = DEG(33.75);
                    else if (this->m_angle_y_speed <= -DEG(33.75))
                        this->m_angle_y_speed = -DEG(33.75);
                } else {
                    approach_linear2(this->m_angle_y_speed, 0, 0x20);
                }
            } else {
                approach_linear2(this->m_angle_y_speed, 0, 0x80);
            }
            {
                s16 a2 = this->m_angle_y_speed;
                if (a2 < 0)
                    a2 = -a2;
                if (a2 >= SWING_FAST_SPIN_SPEED) {
                    u32 id = PTCL_SWING_SPIN_NEG;
                    v.x = this->m_pos.x;
                    v.y = this->m_pos.y;
                    v.z = this->m_pos.z;
                    v.y = this->m_pos.y + FX32_CONST(60);
                    if (this->m_angle_y_speed > 0)
                        id = PTCL_SWING_SPIN_POS;
                    m_particle1 = ParticleFx::EffectSystem::New(m_particle1, id, *&v.x, *&v.y, *&v.z, 0, 0);
                    m_looping_sound_handle = Audio::play_long(
                            m_looping_sound_handle, 0, NCS_SE_PT_WARIO_SWING_LV, m_cam_space_pos, 0
                    );
                }
                if (this->m_angle_y_speed != 0)
                    this->m_state_timer = SWING_SPIN_TIMER_FRAMES;
            }
            if (this->m_state_timer == 0) {
                set_anim(PLAYER_ANIM_Y_EAT_SUCCESS, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                this->m_state_step = SWING_STEP_SUCCESS;
            }
            {
                s16 before = this->m_angle.y;
                this->m_angle.y += this->m_angle_y_speed;
                if ((this->m_angle_y_speed <= -DEG(1.40625) && before < this->m_angle.y)
                    || (this->m_angle_y_speed >= DEG(1.40625) && before > this->m_angle.y))
                    Audio::play_bank0(NCS_SE_PT_WARIO_SWING, m_cam_space_pos);
            }
            offset.x = 0;
            offset.y = FX32_CONST(50);
            offset.z = FX32_CONST(100);
            set_attack_clsn(&offset, FX32_CONST(50), FX32_CONST(50), DCC_KICK, 0);
            m_attack_clsn.clear();
            m_attack_clsn.refresh_frame();
            break;
        }
        case SWING_STEP_SUCCESS:
            if (this->finished_anim())
                this->change_state(st_walk);
            break;
        case SWING_STEP_FAIL:
            if (this->finished_anim())
                this->change_state(st_walk);
            break;
    }

    advance_anims();
    return 1;
}

int daPly_c::st_swing_player_init()
{
    m_horz_speed = 0;
    this->set_anim(PLAYER_ANIM_Y_EAT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = SWING_STEP_EAT_OUT;
    m_angle_y_speed = m_angle.y - m_pre_clsn_angle_y;
    {
        dActor_c* obj = m_held_obj;
        if (obj != 0)
            obj->m_flags |= ACTOR_FLAG_SWUNG;
    }
    return 1;
}

int daPly_c::st_grab_bowser_tail_cleanup()
{
    throw_held_obj();
    return 1;
}

int daPly_c::st_grab_bowser_tail_main()
{
    extern void play_bank3_sound_at_position(unsigned int id, const FxVec3* v);
    extern u16 g_controller_inputs_pressed[];
    extern s16 g_controller_inputs_mag[];
    extern char g_debug_settings[];
    switch (m_state_step) {
        case PLAYER_KOOPA_STEP_GRAB:
            if (this->finished_anim()) {
                m_state_step = PLAYER_KOOPA_STEP_SWING;
                this->set_anim(PLAYER_ANIM_P_KOOPA_H_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            }
            break;
        case PLAYER_KOOPA_STEP_SWING:
            if ((g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_ATTACK) != 0) {
                s16 x = m_angle_y_speed;
                if (x < 0)
                    x = -x;
                if (x > BOWSER_TAIL_FAST_SPIN_SPEED)
                    Audio::play_char_voice(m_character, NCS_SE_VO_KP_THROW_0, m_cam_space_pos);
                else
                    Audio::play_char_voice(m_character, NCS_SE_VO_KP_THROW_1, m_cam_space_pos);
                m_state_step = PLAYER_KOOPA_STEP_THROW;
                this->set_anim(PLAYER_ANIM_P_KOOPA_THROW, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                throw_held_obj();
                return 1;
            }
            if (*(int*)(g_debug_settings + DEBUG_SETTING_RESET_STATE_WORK) != 0)
                m_state_work = 0;
            if (g_controller_inputs[g_active_player_slot].mag == 0) {
                u8 v = m_state_work;
                (this->m_state_work)++;
                if (v > BOWSER_TAIL_IDLE_FRAMES) {
                    m_state_step = PLAYER_KOOPA_STEP_THROW;
                    this->set_anim(PLAYER_ANIM_P_KOOPA_THROW, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                    throw_held_obj();
                    return 1;
                }
            } else {
                m_state_work = 0;
            }
            if (g_controller_inputs[g_active_player_slot].mag > FX32_CONST(0.125)) {
                if (m_state_arg == 0) {
                    m_state_arg = 1;
                    m_prev_desired_angle_y = m_desired_angle_y;
                } else {
                    s16 xv = m_angle_y_speed;
                    if (xv < 0)
                        xv = -xv;
                    s32 r3;
                    if (xv < SWING_SLOW_SPIN_SPEED)
                        r3 = ((m_desired_angle_y - m_prev_desired_angle_y) << 10) >> 16;
                    else
                        r3 = ((m_desired_angle_y - m_prev_desired_angle_y) << 9) >> 16;
                    if (r3 < -0x80)
                        r3 = -0x80;
                    if (r3 > 0x80)
                        r3 = 0x80;
                    m_angle_y_speed += r3;
                    if (m_angle_y_speed > DEG(22.5))
                        m_angle_y_speed = DEG(22.5);
                    if (m_angle_y_speed < -DEG(22.5))
                        m_angle_y_speed = -DEG(22.5);
                }
            } else {
                m_state_arg = 0;
                approach_linear2(this->m_angle_y_speed, 0, 0x40);
            }
            {
                s16 before = m_angle.y;
                m_angle.y += m_angle_y_speed;
                if ((m_angle_y_speed <= -DEG(1.40625) && before < m_angle.y)
                    || (m_angle_y_speed >= DEG(1.40625) && before > m_angle.y))
                    play_bank3_sound_at_position(NCS_SE_SCT_KPP_BUUN, &m_cam_space_pos);
                s16 sp = m_angle_y_speed;
                if (sp >= 0)
                    m_angle.x = -sp;
                else
                    m_angle.x = sp;
            }
            break;
        case PLAYER_KOOPA_STEP_THROW:
            if (this->finished_anim())
                this->change_state(daPly_c::s_state_wait);
            break;
    }

    advance_anims();
    return 1;
}

int daPly_c::st_grab_bowser_tail_init()
{
    extern dCamera_c* g_camera;
    this->set_anim(PLAYER_ANIM_P_KOOPA_HOLD, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = PLAYER_KOOPA_STEP_GRAB;
    m_angle_y_speed = 0;
    m_state_work = 0;
    m_state_arg = 0;
    g_camera->set_grab_bowser_tail_state(m_player_no);
    return 1;
}

int daPly_c::drop_actor()
{
    u32* s = (u32*)m_held_obj;
    if (is_holding_object(this)) {
        if (!is_flag_set((dActor_c*)s, ACTOR_FLAG_NOT_THROWABLE)) {
            u32* carried_flags = &((dActor_c*)s)->m_flags;
            *carried_flags &= ~ACTOR_FLAG_CARRIED;

            u32* held2 = (u32*)m_held_obj;
            u32* field_ptr2 = &((dActor_c*)held2)->m_flags;
            *field_ptr2 &= ~ACTOR_FLAG_HELD;

            u32* held3 = (u32*)m_held_obj;
            u32* field_ptr3 = &((dActor_c*)held3)->m_flags;
            *field_ptr3 &= ~ACTOR_FLAG_THROWN;

            u32* held4 = (u32*)m_held_obj;
            u32* field_ptr4 = &((dActor_c*)held4)->m_flags;
            *field_ptr4 &= ~ACTOR_FLAG_DROPPED;

            u32* held5 = (u32*)m_held_obj;
            u32* field_ptr5 = &((dActor_c*)held5)->m_flags;
            *field_ptr5 &= ~ACTOR_FLAG_SWUNG;

            u32* held6 = (u32*)m_held_obj;
            u32* field_ptr6 = &((dActor_c*)held6)->m_flags;
            *field_ptr6 &= ~ACTOR_FLAG_LET_GO;

            m_held_obj = 0;

            if (this->is_state(st_hold_light) || this->is_state(st_hold_heavy)
                || this->is_state(st_swing_player)) {
                this->change_state(st_walk);
            }
        } else {
            this->change_state(st_throw);
        }
        return 1;
    }
    if (!has_obj_in_mouth(this)) {
        return 0;
    }
    this->change_state(st_yoshi_power);
    return 1;
}

int daPly_c::drop_held_object()
{
    dActor_c* cursor = m_held_obj;
    if (!is_holding_object(this))
        return 0;
    cursor->m_flags &= ~ACTOR_FLAG_SWUNG;
    m_held_obj->m_flags &= ~ACTOR_FLAG_CARRIED;
    m_held_obj->m_flags |= ACTOR_FLAG_LET_GO;
    m_held_obj->m_flags &= ~ACTOR_FLAG_HELD;
    m_held_obj = 0;
    return 1;
}

int daPly_c::drop_held_obj()
{
    dActor_c* s = m_held_obj;
    if (!is_holding_object(this))
        return 0;
    {
        if (is_player_actor(s))
            ((daPly_c*)s)->be_thrown(FX32_CONST(16), FX32_CONST(16), m_angle.y);
    }
    m_held_obj->m_flags &= ~ACTOR_FLAG_CARRIED;
    m_held_obj->m_flags |= ACTOR_FLAG_DROPPED;
    m_held_obj->m_flags &= ~ACTOR_FLAG_HELD;
    m_held_obj = 0;
    return 1;
}

int daPly_c::throw_held_obj()
{
    dActor_c* s = m_held_obj;
    if (!is_holding_object(this))
        return 0;
    s->m_flags &= ~ACTOR_FLAG_CARRIED;
    m_held_obj->m_flags |= ACTOR_FLAG_THROWN;
    m_held_obj->m_flags &= ~ACTOR_FLAG_HELD;
    {
        dActor_c* s2 = m_held_obj;
        if (is_player_actor(s2)) {
            int c_val = this->m_angle.y;
            ((daPly_c*)s2)->be_thrown(FX32_CONST(48), FX32_CONST(16), c_val);
        }
    }
    m_held_obj = 0;
    return 1;
}

int daPly_c::release_held_actor()
{
    dActor_c* cursor = m_held_obj;
    if (!is_holding_object(this))
        return 0;
    if (is_player_actor(cursor)) {
        ((daPly_c*)cursor)->be_thrown(FX32_CONST(16), FX32_CONST(16), m_angle.y);
    }
    m_held_obj->m_flags &= ~ACTOR_FLAG_CARRIED;
    m_held_obj->m_flags &= ~ACTOR_FLAG_HELD;
    m_held_obj = 0;
    return 1;
}

int daPly_c::try_grab(dActor_c& actor_)
{
    dActor_c* actor = &actor_;
    if (is_holding_object(this))
        return 0;
    if ((actor->m_flags & ACTOR_FLAG_GRABBABLE) == 0)
        return 0;
    if ((is_state(st_punch_kick) && m_punch_kick_step != PUNCH_KICK_STEP_KICK) || is_state(st_swim)) {
        start_holding(actor);
        return 1;
    }
    {
        if (!is_actor_id(actor, da_ply_actor_bombking)) {
            if (!is_actor_id(actor, da_ply_actor_holhei)) {
                if (is_state(st_dive)) {
                    start_holding(actor);
                    return 1;
                }
            }
        }
    }
    return 0;
}

int daPly_c::start_holding(dActor_c* actor)
{
    m_held_obj = actor;
    m_held_obj->m_flags &= ~ACTOR_FLAG_THROWN;
    m_held_obj->m_flags &= ~ACTOR_FLAG_DROPPED;
    m_held_obj->m_flags |= ACTOR_FLAG_HELD;
    m_horz_speed = 0;

    if (m_is_underwater != 0) {
        (this)->start_swim_carry();
    } else {
        if (is_actor_id(m_held_obj, da_ply_actor_koopatail)) {
            m_state_step = 0;
            change_state(st_grab_bowser_tail);
            return 1;
        }
        if (!is_state(st_dive)) {
            m_state_step = 0;
            if (is_actor_id(m_held_obj, da_ply_actor_bombking)
                || is_actor_id(m_held_obj, da_ply_actor_holhei))
                change_state(st_hold_heavy);
            else
                change_state(st_hold_light);
        }
    }

    {
        dActor_c* a2 = m_held_obj;
        int offset = PLAYER_ANIM_CARRY_POSE_FILE;
        if (is_flag_set(a2, ACTOR_FLAG_CARRY_HIGH)) {
            offset = PLAYER_ANIM_N_CARRY_POSE_FILE;
            if (create_param == PLAYER_CHAR_WARIO) {
                if (is_actor_id(a2, da_ply_actor_bombhei))
                    offset = PLAYER_ANIM_CARRY_POSE_FILE;
            }
        }
        {
            int player_var = create_param;
            int model_idx_value = get_body_model_id(player_var & PLAYER_PARAM_CHAR_MASK, 0);
            dExtAnm2Model_c* model = m_models.m_body_models[model_idx_value];
            BCAFile* j = (BCAFile*)g_player_anim_files[offset + player_var]->file_ptr;
            model->set_other_anim(j, 0, FX32_ONE, 0);
        }
    }
    return 1;
}

int daPly_c::st_throw_main()
{
    if (m_is_airborne == 0) {
        approach_linear(m_horz_speed, 0, FX32_ONE);
    }
    if (m_held_obj) {
        int release_frame = THROW_RELEASE_FRAME;
        int id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        dExtAnmModel_c* anim = m_models.m_body_models[id];
        if (anim->will_hit_frame(0)) {
            if (is_wall_ahead(0x40, 0x32))
                release_frame = 0;
        }
        dActor_c* q = m_held_obj;
        if (is_actor_id(q, da_ply_actor_bombking) || is_actor_id(q, da_ply_actor_holhei)) {
            release_frame = THROW_HEAVY_RELEASE_FRAME;
        } else if (is_flag_set(q, ACTOR_FLAG_NOT_THROWABLE)) {
            release_frame = THROW_PUT_DOWN_FRAME;
        }
        int id2 = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        dExtAnmModel_c* anim2 = m_models.m_body_models[id2];
        if (anim2->will_hit_frame(release_frame)) {
            if (!is_flag_set(m_held_obj, ACTOR_FLAG_NOT_THROWABLE))
                throw_held_obj();
            else
                drop_held_obj();
        }
    }
    if (this->finished_anim())
        this->change_state(st_walk);
    advance_anims();
    return 1;
}

int daPly_c::st_throw_init()
{
    dActor_c* held = m_held_obj;
    if (!is_flag_set(held, ACTOR_FLAG_NOT_THROWABLE)) {
        if (is_actor_id(held, da_ply_actor_bombking) || is_actor_id(held, da_ply_actor_holhei)) {
            this->set_anim(PLAYER_ANIM_H_CARRY_THROW, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        } else {
            this->set_anim(PLAYER_ANIM_CARRY_THROW, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        }
        Audio::play_char_voice(m_character, NCS_SE_VO_THROW, m_cam_space_pos);
    } else {
        this->set_anim(PLAYER_ANIM_N_CARRY_PUT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    }
    return 1;
}

int daPly_c::st_thrown_cleanup()
{
    md_cc_ac_pos_c.flags &= ~DCC_EGG;
    return 1;
}

int daPly_c::st_thrown_main()
{
    if (m_state_timer == 1) {
        md_cc_ac_pos_c.flags |= DCC_EGG;
    }
    play_slide_sound_and_dust();

    u8 state = m_state_step;
    switch (state) {
        case 0:
            if (m_is_airborne == 0) {
                m_angle.x = 0;
                md_cc_ac_pos_c.flags &= ~DCC_EGG;
                update_sliding(FX32_CONST(8));
                if (m_state_arg == 0) {
                    m_state_arg = 1;
                    Audio::play_char_voice(m_character, NCS_SE_VO_DAMAGE_S, m_cam_space_pos);
                }
                int fall_check = check_fall_damage();
                if (fall_check != FALL_CHECK_BIG_LANDING && m_is_in_shallow_water == 0) {
                    spawn_mega_landing_puff();
                }
                if (fall_check != 0) {
                    return 1;
                }
                if (m_floor_normal.y == FX32_ONE) {
                    if (m_horz_speed == 0) {
                        m_state_step = 1;
                        break;
                    }
                } else {
                    this->change_state(st_stomach_slide);
                    return 1;
                }
            }
            m_angle.y = m_prev_angle.y;
            m_horz_speed = FX_MUL(m_horz_speed, FX32_CONST(0.98));
            if (m_is_airborne != 0) {
                int a = CoreLib::atan2(m_horz_speed, m_speed.y);
                s16 b = a - DEG(90);
                if (b > 0x3000)
                    b = 0x3000;
                m_angle.x = b;
            } else {
                approach_linear2(m_angle.x, 0, DEG(5.625));
            }
            break;
        case 1:
            if (this->get_health() == 0) {
                m_state_step = 1;
                this->change_state(st_dead_hit);
                return 1;
            }
            if (this->finished_anim() != 0) {
                this->change_state(st_walk);
                m_prev_angle.y = m_angle.y;
            }
            advance_anims();
            break;
    }

    if (m_is_airborne == 0) {
        check_fall_damage();
    }
    return 1;
}

int daPly_c::st_thrown_init()
{
    if (is_flag_set(this, ACTOR_FLAG_THROWN))
        m_state_timer = THROWN_TIMER_FRAMES;
    Audio::play_char_voice(m_character, NCS_SE_VO_FALL, m_cam_space_pos);
    this->set_anim(PLAYER_ANIM_JFDWN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0x12);
    m_state_step = 0;
    m_state_work = 0;
    m_angle.y = m_prev_angle.y;
    m_state_arg = 0;
    return 1;
}

int daPly_c::st_grabbed_cleanup()
{
    daPly_c* a;
    *&md_cc_ac_pos_c.flags &= ~DCC_CHAR_MOVEMENT;
    a = (daPly_c*)m_grabbed_by_actor;
    if (a) {
        if (is_player_actor(a)) {
            a->drop_actor();
            m_grabbed_by_actor = 0;
        }
    }
    return 1;
}

int daPly_c::st_grabbed_main()
{
    dActor_c* grab;
    u8* cursor;
    unsigned int id;
    int ret;
    int* p_rate;
    char* model;

    m_peak_y = m_pos.y;
    grab = m_grabbed_by_actor;
    if (grab != 0) {
        if (is_player_actor(grab)) {
            ret = count_mash_inputs();
            if (ret != 0) {
                cursor = &m_state_step;
                *cursor = (u8)(*cursor + ret);
                m_state_timer = GRABBED_MASH_TIMER_FRAMES;
                if ((s16)(m_state_step - ret) < 0) {
                    ((daPly_c*)m_grabbed_by_actor)->drop_actor();
                    (this)->be_thrown(FX32_CONST(16), FX32_CONST(16), m_angle.y);
                    return 1;
                }
            }
        }
    }

    if (m_state_timer != 0) {
        id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        model = (char*)m_models.m_body_models[id];
        p_rate = (int*)&(dExtFrameCtrl_c&)*(dExtAnmModel_c*)model;
        p_rate = (int*)&((dExtFrameCtrl_c*)p_rate)->speed;
        *p_rate = FX32_CONST(4);
    } else {
        id = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
        model = (char*)m_models.m_body_models[id];
        p_rate = (int*)&(dExtFrameCtrl_c&)*(dExtAnmModel_c*)model;
        p_rate = (int*)&((dExtFrameCtrl_c*)p_rate)->speed;
        *p_rate = FX32_CONST(1);
    }
    advance_anims();
    return 1;
}

int daPly_c::st_grabbed_init()
{
    drop_held_obj();
    md_cc_ac_pos_c.flags |= DCC_CHAR_MOVEMENT;
    m_is_body_clsn_enabled = 0;
    m_skip_ground_update = 1;
    Audio::play_char_voice(m_character, NCS_SE_VO_DAMAGE_S, m_cam_space_pos);
    this->set_anim(PLAYER_ANIM_STRUGGLE, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    m_hide_shadow = 1;
    m_state_step = 0;
    return 1;
}

void daPly_c::be_thrown(int a, int b, short c)
{
    daPly_c* cursor = (daPly_c*)this;
    void* node;
    cursor->m_prev_angle.y = c;
    cursor->m_horz_speed = a;
    cursor->m_speed.y = b;
    node = cursor->m_grabbed_by_actor;
    if (node != 0) {
        if (is_player_actor((dActor_c*)node)) {
            FxVec3* src = &((dActor_c*)node)->m_pos;
            FxVec3 v;
            int ty;
            v.x = src->x;
            ty = src->y;
            v.y = ty;
            v.z = src->z;
            v.y = ty + FX32_CONST(100);
            d_bg_ch_actr_set_actor_pos(&cursor->m_mesh_clsn, &v);
            cursor->m_prev_pos.x = v.x;
            cursor->m_prev_pos.y = v.y;
            cursor->m_prev_pos.z = v.z;
        }
    }
    cursor->m_grabbed_by_actor = 0;
    cursor->change_state(st_thrown);
}

int daPly_c::grabbed_by(dActor_c* arg)
{
    daPly_c* player = this;
    if (!is_player_actor(arg)) {
        if (this->is_vulnerable() == 0)
            return 0;
    }
    if (player->m_grabbed_by_actor != 0)
        return 0;
    player->m_grabbed_by_actor = arg;
    (this)->change_state(st_grabbed);
    return 1;
}

int daPly_c::knock_back(int horz_speed, int vert_speed, int from_angle)
{
    if (this->is_vulnerable() == 0)
        return 0;
    Audio::play_char_voice(this->m_character, NCS_SE_VO_FALL, this->m_cam_space_pos);
    this->m_prev_angle.y = from_angle;
    this->m_angle.y = from_angle + DEG(180);
    this->m_horz_speed = horz_speed;
    this->m_speed.y = vert_speed;
    this->m_hurt_damage = 0;
    this->m_state_step = HURT_KIND_AIR;
    this->m_is_airborne = 1;
    this->m_land_sound_played = 0;
    this->change_state(st_hurt);
    return 1;
}

void daPly_c::refresh_scale_anim()
{
    int s;
    u8 index;
    int j;

    s = m_scale_anim_step;
    if (s == 0)
        return;

    index = 0;
    j = 0;
    switch (m_scale_anim_kind) {
        case 1:
            index = 2;
            j = 6;
        case 0:
            if (m_scale_anim_timer == 0) {
                if (s == 1)
                    index++;
                if (approach_linear(m_scale.y, s_scale_anim_targets[s - 1 + j], s_scale_anim_rates[index])) {
                    if (m_scale_anim_step == 1 || m_scale_anim_step == 6) {
                        m_scale_anim_timer = SCALE_ANIM_HOLD_FRAMES;
                    } else {
                        m_scale_anim_step++;
                    }
                }
            } else if (m_scale_anim_timer == 1) {
                if (s == 1) {
                    m_scale_anim_step++;
                } else {
                    m_scale_anim_step = 0;
                    m_scale_anim_timer = 0;
                    if (m_is_mega) {
                        m_scale.x = FX32_CONST(3);
                        m_scale.y = FX32_CONST(3);
                        m_scale.z = FX32_CONST(3);
                        return;
                    }
                }
            }
            m_scale.z = (FX32_ONE - m_scale.y) / 2 + FX32_CONST(1);
            m_scale.x = m_scale.z;
            return;
        case 2:
            if (approach_linear(m_scale.y, FX32_CONST(3), FX32_CONST(0.125))) {
                m_scale_anim_step = 0;
            }
            m_scale.z = m_scale.y;
            m_scale.x = m_scale.z;
            return;
        case 3:
            if (approach_linear(m_scale.y, FX32_ONE, FX32_CONST(0.125))) {
                m_scale_anim_step = 0;
            }
            m_scale.z = m_scale.y;
            m_scale.x = m_scale.z;
            return;
    }
}

void daPly_c::start_scale_anim(unsigned char kind)
{
    m_scale_anim_step = 1;
    m_scale_anim_timer = 0;
    m_scale_anim_kind = kind;
}

void daPly_c::set_tongue_attack_clsn()
{
    FxVec3 backup;
    FxVec3 joint_pos;
    FxVec3 dir;
    FxVec3 scaled;
    int model;
    Mat4x3* m;
    int b;
    backup = m_pos;
    b = this->m_use_alt_body_model;
    m = &m_models.m_head_models[(b << 2) + PLAYER_CHAR_YOSHI]->data.transforms[3];
    model = this->get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    MTX_MultVec43(&m->t, &m_models.m_body_models[model]->mat4x3, &joint_pos);
    vec3_mul_scalar(&scaled, &joint_pos, FX32_CONST(8));
    m_pos = scaled;
    dir.x = 0;
    dir.z = 0;
    dir.y = -FX32_CONST(50);
    if (IsVsMode()) {
        set_attack_clsn(&dir, FX32_CONST(70), FX32_CONST(150), DCC_YOSHI_TONGUE, 0);
    } else {
        set_attack_clsn(&dir, FX32_CONST(50), FX32_CONST(100), DCC_YOSHI_TONGUE, 0);
    }
    m_pos = backup;
}

void daPly_c::set_stomach_slide_attack_clsn()
{
    FxVec3 v;
    int reach, height;
    unsigned int hit_flags;
    if (IsVsMode()) {
        v.z = FX32_CONST(160);
        v.x = 0;
        reach = FX32_CONST(120);
        v.y = 0;
        v.z = FX32_CONST(120);
        height = FX32_CONST(80);
    } else if (m_is_mega == 0) {
        reach = FX32_CONST(120);
        v.z = FX32_CONST(120);
        height = FX32_CONST(80);
        v.x = 0;
        v.y = 0;
        reach = height;
        if (create_param == PLAYER_CHAR_WARIO) {
            v.z = FX32_CONST(160);
            reach = FX32_CONST(120);
        }
    } else {
        v.x = 0;
        v.y = -FX32_CONST(64);
        v.z = FX32_CONST(128);
        height = FX32_CONST(256);
        reach = FX32_CONST(192);
    }
    hit_flags = DCC_DIVE | DCC_GRAB;
    if (create_param == PLAYER_CHAR_YOSHI)
        hit_flags = DCC_DIVE;
    set_attack_clsn(&v, reach, height, hit_flags, 0);
}

void daPly_c::set_slide_kick_attack_clsn()
{
    FxVec3 v;
    int reach, height;
    if (IsVsMode()) {
        v.z = FX32_CONST(160);
        v.x = 0;
        reach = FX32_CONST(120);
        v.y = 0;
        v.z = FX32_CONST(120);
        height = FX32_CONST(80);
    } else if (m_is_mega == 0) {
        reach = FX32_CONST(120);
        v.z = FX32_CONST(120);
        height = FX32_CONST(80);
        v.x = 0;
        v.y = 0;
        reach = height;
        if (create_param == PLAYER_CHAR_WARIO) {
            v.z = FX32_CONST(160);
            reach = FX32_CONST(120);
        }
    } else {
        v.x = 0;
        v.y = -FX32_CONST(64);
        v.z = FX32_CONST(128);
        height = FX32_CONST(256);
        reach = FX32_CONST(192);
    }
    set_attack_clsn(&v, reach, height, DCC_SLIDE_KICK, 0);
}

void daPly_c::set_sweep_kick_attack_clsn()
{
    FxVec3 v;
    int reach, height;
    if (IsVsMode()) {
        v.z = FX32_CONST(160);
        v.x = 0;
        reach = FX32_CONST(120);
        v.y = 0;
        v.z = FX32_CONST(120);
        height = FX32_CONST(80);
    } else if (m_is_mega == 0) {
        reach = FX32_CONST(120);
        v.z = FX32_CONST(120);
        height = FX32_CONST(80);
        v.x = 0;
        v.y = 0;
        reach = height;
        if (create_param == PLAYER_CHAR_WARIO) {
            v.z = FX32_CONST(160);
            reach = FX32_CONST(120);
        }
    } else {
        v.x = 0;
        v.y = -FX32_CONST(64);
        v.z = FX32_CONST(128);
        height = FX32_CONST(256);
        reach = FX32_CONST(192);
    }
    set_attack_clsn(&v, reach, height, DCC_BREAKDANCE, 0);
}

void daPly_c::set_ground_pound_attack_clsn()
{
    FxVec3 v;
    if (IsVsMode()) {
        int reach = FX32_CONST(130);
        v.x = 0;
        v.y = -FX32_CONST(50);
        v.z = 0;
        if (create_param == PLAYER_CHAR_WARIO)
            reach = FX32_CONST(200);
        set_attack_clsn(&v, reach, FX32_CONST(90), DCC_GROUND_POUND, 0);
    } else if (m_is_mega == 0) {
        v.x = 0;
        v.y = -FX32_CONST(50);
        v.z = 0;
        set_attack_clsn(&v, FX32_CONST(50), FX32_CONST(90), DCC_GROUND_POUND, 0);
    } else {
        v.x = 0;
        v.y = -FX32_CONST(64);
        v.z = 0;
        set_attack_clsn(&v, FX32_CONST(192), FX32_CONST(128), DCC_GROUND_POUND, 0);
    }
}

void daPly_c::set_kick_attack_clsn()
{
    FxVec3 v;
    int reach, height;
    if (IsVsMode()) {
        v.z = FX32_CONST(140);
        v.x = 0;
        v.y = FX32_CONST(10);
        v.z = FX32_CONST(100);
        height = FX32_CONST(190);
        reach = FX32_CONST(120);
    } else if (m_is_mega == 0) {
        v.x = 0;
        v.y = FX32_CONST(10);
        v.z = FX32_CONST(100);
        reach = FX32_CONST(80);
        height = FX32_CONST(190);
        if (create_param == PLAYER_CHAR_WARIO) {
            v.z = FX32_CONST(140);
            reach = FX32_CONST(120);
        }
    } else {
        v.x = 0;
        v.y = FX32_CONST(64);
        v.z = FX32_CONST(208);
        height = FX32_CONST(512);
        reach = FX32_CONST(144);
    }
    set_attack_clsn(&v, reach, height, DCC_KICK, DCC_PUNCH | DCC_KICK);
}

void daPly_c::set_second_punch_attack_clsn()
{
    FxVec3 v;
    int reach, height;
    if (IsVsMode()) {
        v.z = FX32_CONST(120);
        v.x = 0;
        v.y = FX32_CONST(10);
        v.z = FX32_CONST(90);
        height = FX32_CONST(130);
        reach = FX32_CONST(100);
    } else if (m_is_mega == 0) {
        v.x = 0;
        v.y = FX32_CONST(10);
        v.z = FX32_CONST(90);
        reach = FX32_CONST(70);
        height = FX32_CONST(130);
        if (create_param == PLAYER_CHAR_WARIO) {
            v.z = FX32_CONST(120);
            reach = FX32_CONST(100);
        }
    } else {
        v.x = 0;
        v.y = FX32_CONST(64);
        v.z = FX32_CONST(224);
        height = FX32_CONST(320);
        reach = FX32_CONST(160);
    }
    set_attack_clsn(&v, reach, height, DCC_PUNCH, DCC_PUNCH | DCC_KICK);
}

void daPly_c::set_first_punch_attack_clsn()
{
    FxVec3 v;
    int reach, height;
    if (IsVsMode()) {
        v.x = 0;
        v.y = FX32_CONST(10);
        v.z = FX32_CONST(80);
        height = FX32_CONST(110);
        reach = FX32_CONST(90);
    } else if (m_is_mega == 0) {
        v.x = 0;
        v.y = FX32_CONST(10);
        v.z = FX32_CONST(80);
        reach = FX32_CONST(60);
        height = FX32_CONST(70);
        if (create_param == PLAYER_CHAR_WARIO) {
            v.z = FX32_CONST(110);
            reach = FX32_CONST(90);
        }
    } else {
        v.x = 0;
        v.y = FX32_CONST(64);
        v.z = FX32_CONST(192);
        height = FX32_CONST(256);
        reach = FX32_CONST(128);
    }
    set_attack_clsn(&v, reach, height, DCC_PUNCH, DCC_PUNCH | DCC_KICK);
}

void daPly_c::set_punch_attack_clsn()
{
    FxVec3 v;
    int reach, height;
    if (m_is_mega == 0) {
        v.x = 0;
        v.y = FX32_CONST(10);
        v.z = FX32_CONST(60);
        height = FX32_CONST(70);
        reach = FX32_CONST(40);
    } else {
        v.x = 0;
        v.y = FX32_CONST(64);
        v.z = FX32_CONST(192);
        height = FX32_CONST(256);
        reach = FX32_CONST(128);
    }
    set_attack_clsn(&v, reach, height, DCC_GRAB, 0);
}

void daPly_c::set_fire_breath_attack_clsn()
{
    FxVec3 v;
    int reach, height;
    if (this->m_is_mega == 0) {
        if (this->m_state_timer & 1) {
            height = FX32_CONST(40);
            v.x = 0;
            v.y = FX32_CONST(40);
            v.z = FX32_CONST(135);
            reach = FX32_CONST(60);
        } else {
            height = FX32_CONST(80);
            v.x = 0;
            v.y = FX32_CONST(40);
            v.z = FX32_CONST(270);
            reach = FX32_CONST(80);
        }
    } else {
        reach = FX32_CONST(128);
        if (this->m_state_timer & 1) {
            v.x = 0;
            v.y = FX32_CONST(128);
            v.z = FX32_CONST(192);
            height = FX32_CONST(128);
        } else {
            v.x = 0;
            v.y = FX32_CONST(128);
            v.z = FX32_CONST(448);
            height = FX32_CONST(256);
        }
    }
    this->set_attack_clsn(&v, reach, height, DCC_FIRE, 0);
}

void daPly_c::set_attack_clsn(const FxVec3* pos, fx32 reach, fx32 height, u32 flags, u32 vuln_flags)
{
    int mega_flag = m_is_mega ? DCC_MEGA_CHARACTER : 0;
    m_attack_clsn.init(this, *pos, reach, height, flags | DCC_CHAR_MOVEMENT | mega_flag, vuln_flags);
}

int daPly_c::st_slide_kick_main()
{
    extern u16 g_controller_inputs_pressed[];
    play_slide_sound_and_dust();
    if (m_is_airborne == 0) {
        m_is_sliding_on_ground = 1;
        update_sliding(FX32_CONST(4));
        deflect_slide_off_wall();
    }

    if (m_horz_speed == 0) {
        if (this->finished_anim() != 0) {
            if (this->is_anim(PLAYER_ANIM_SLIDING_KICK) != 0) {
                this->set_anim(PLAYER_ANIM_SLIDING_KICK_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            } else {
                m_prev_angle.y = m_angle.y;
                m_state_step = 1;
                this->change_state(st_crouch);
            }
        }
    } else {
        if (snap_to_slide_ground() != 0) {
            if (m_state_work == 0) {
                if (m_prev_vert_speed < 0) {
                    u16 bit = m_state_flags & PLAYER_SF_ON_SLIPPERY_FLOOR;
                    if (bit == 0) {
                        int t = -m_prev_vert_speed;
                        if (t > FX32_CONST(20))
                            t = FX32_CONST(20);
                        m_speed.y = t;
                        m_state_work = 1;
                    }
                }
            }

            {
                u16 r1 = g_controller_inputs[g_active_player_slot].pressed;
                if ((r1 & PLAYER_INPUT_ATTACK) || (r1 & PLAYER_INPUT_JUMP)) {
                    if (m_slide_type == 0) {
                        this->change_state(st_slide_kick_recover);
                    }
                }
            }
            m_state_step = 0;
        } else {
            m_state_step++;
            if (m_state_step > SLIDE_FALL_STEPS && m_pos.y - m_ground_y > FX32_CONST(100))
                this->change_state(st_fall);
        }

        {
            dExtFrameCtrl_c& anim
                    = *m_models.m_body_models[get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)];
            u32 w = anim.curr_frame;
            if ((u16)(w >> 12) >= 4) {
                set_slide_kick_attack_clsn();
                m_attack_clsn.clear();
                m_attack_clsn.refresh_frame();
            }
        }
    }

    advance_anims();
    m_prev_vert_speed = m_speed.y;
    return 1;
}

int daPly_c::st_slide_kick_init()
{
    extern CourseRandom s_player_rng;
    Audio::play_bank0(NCS_SE_PT_SIDE_JUMP_ROLL, m_cam_space_pos);
    unsigned int r = random_int_internal(&s_player_rng.value);
    Audio::play_char_voice(m_character, s_slide_kick_voices[(r >> 4) & 1], m_cam_space_pos);
    this->set_anim(PLAYER_ANIM_SLIDING_KICK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    int* yv = &m_horz_speed;
    m_speed.y = FX32_CONST(20);
    yv[0] += FX32_CONST(15);
    if (m_horz_speed > FX32_CONST(40))
        m_horz_speed = FX32_CONST(40);
    m_state_work = 0;
    m_is_sliding_on_ground = 0;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    return 1;
}

int daPly_c::st_sweep_kick_main()
{
    extern unsigned short g_controller_inputs_pressed[];
    if (g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_JUMP)
        this->change_state(st_jump);
    update_punch_kick_attack(PUNCH_KICK_ATTACK_SWEEP_KICK);
    if (this->finished_anim()) {
        m_state_step = 1;
        this->change_state(st_crouch);
    }
    advance_anims();
    return 1;
}

int daPly_c::st_sweep_kick_init()
{
    this->set_anim(PLAYER_ANIM_ROLL_KICK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_horz_speed = 0;
    m_attack_clashed = 0;
    Audio::play_char_voice(m_character, NCS_SE_VO_KICK, m_cam_space_pos);
    return 1;
}

#define ADDR(cursor) ((int *)(cursor))

void daPly_c::update_slide_steering()
{
    extern char g_controller_inputs_mag[];
    approach_linear(m_horz_speed, 0, 0x599);

    {
        int tblval = g_controller_inputs[g_active_player_slot].mag;
        if (tblval != 0) {
            short difference = (short)(m_desired_angle_y - m_prev_angle.y);
            int idx2 = ((unsigned short)difference >> 4) * 2;
            int r1 = _ffix(0x48400000, (unsigned short)difference >> 4);
            int sinv = FX_SinCosTable_[idx2 + 1];
            int scaled = FX_MUL(sinv, FX32_CONST(1.5));
            int combined = FX_MUL(scaled, tblval);
            approach_linear(m_horz_speed, r1, combined);

            {
                short* prev_angle_y = (short*)ADDR(&m_prev_angle.y);
                int cosv = FX_SinCosTable_[idx2];
                int tblval2 = g_controller_inputs[g_active_player_slot].mag;
                int scaled2 = FX_MUL(cosv, FX32_CONST(0.125));
                int combined2 = FX_MUL(scaled2, tblval2);
                *prev_angle_y = (short)(*prev_angle_y + combined2);
            }
        }
    }

    {
        short cur = m_prev_angle.y;
        int ad = angle_delta(cur, m_angle.y);
        short target = cur;
        if (ad >= DEG(90))
            target = (short)(m_prev_angle.y + DEG(180));
        approach_angle(&m_angle.y, target, 8, DEG(90), 0x10);
    }

    if (_fgr(_fflt(m_horz_speed), 0x48400000) != 0) {
        *ADDR(&m_horz_speed) -= FX32_CONST(1.0);
    }

    if (_fls(_fflt(m_horz_speed), -0x3e800000) != 0) {
        *ADDR(&m_horz_speed) += FX32_CONST(2);
    }
}

#undef ADDR

int daPly_c::st_butt_slide_main()
{
    extern u16 g_controller_inputs_pressed[];
    switch (m_state_phase) {
        case 0:
            play_slide_sound_and_dust();
            if (m_is_airborne == 0) {
                m_is_sliding_on_ground = 1;
                update_sliding(FX32_CONST(4));
                deflect_slide_off_wall();
            }
            if (m_horz_speed == 0) {
                if (m_slide_type == 0) {
                    m_state_phase = SLIDE_PHASE_STOPPED;
                    m_state_work = 0;
                    break;
                }
                (this->m_slide_stopped_timer)++;
                if (m_slide_stopped_timer >= SLIDE_STOPPED_FRAMES) {
                    m_state_phase = SLIDE_PHASE_STOPPED;
                    m_state_work = 0;
                    break;
                }
            } else {
                m_slide_stopped_timer = 0;
            }
            if (snap_to_slide_ground() != 0) {
                if ((g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_JUMP) != 0
                    && m_state_wait_timer == 0) {
                    m_jump_combo_stage = JUMP_COMBO_SINGLE;
                    this->change_state(st_jump);
                    return 1;
                }
                m_looping_sound_handle = sound_keep_looping_at_scaled(
                        m_looping_sound_handle,
                        NCS_SEQARC_PLAYER,
                        m_ground_sound_type + NCS_SE_PL_SLIP_NOCODE,
                        &m_cam_space_pos,
                        m_horz_speed,
                        0
                );
            } else {
                m_state_step = 0;
                m_state_phase = 1;
                m_state_work = 0;
                if ((m_state_arg | m_slide_type) != 0)
                    m_speed.y = FX32_CONST(21);
                play_jump_sound(0);
                m_is_airborne = 1;
                m_land_sound_played = 0;
                break;
            }
            tilt_to_floor(0);
            tilt_body_butt_slide();
            break;
        case 1:
            m_angle.z = 0;
            m_angle.x = m_angle.z;
            if (m_is_airborne == 0) {
                if (m_land_sound_played == 0) {
                    m_land_sound_played = 1;
                    Audio::play_bank0(m_ground_sound_type + NCS_SE_PT_BOUND_NOCODE, m_cam_space_pos);
                }
                if (m_state_work == 0 && m_floor_normal.y >= SLIDE_BOUNCE_MIN_NORMAL_Y) {
                    m_speed.y = -m_prev_vert_speed / 2;
                    (this->m_state_work)++;
                } else {
                    m_state_phase = 0;
                    m_speed.y = 0;
                    break;
                }
            } else {
                update_slide_steering();
            }
            (this->m_state_step)++;
            if (m_state_step > SLIDE_FALL_STEPS && m_pos.y - m_ground_y > FX32_CONST(500)) {
                this->change_state(st_fall);
                return 1;
            }
            break;
        case SLIDE_PHASE_STOPPED:
            m_angle.z = 0;
            m_angle.x = m_angle.z;
            if (m_state_work == 0) {
                this->set_anim(PLAYER_ANIM_SLIPED, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                m_prev_angle.y = m_angle.y;
                m_state_work = 1;
            } else if (this->finished_anim() != 0) {
                this->change_state(st_walk);
            }
            break;
    }

    m_prev_vert_speed = m_speed.y;
    advance_anims();
    m_state_arg = m_slide_type;
    return 1;
}

int daPly_c::st_butt_slide_init()
{
    extern dCamera_c* g_camera;
    this->set_anim(PLAYER_ANIM_SLIP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = 0;
    if (m_slide_type) {
        g_camera->set_slide_state(m_player_no);
    }
    m_state_phase = 0;
    m_state_arg = m_slide_type;
    m_state_wait_timer = BUTT_SLIDE_WAIT_FRAMES;
    m_is_sliding_on_ground = 0;
    return 1;
}

void daPly_c::tilt_body_butt_slide()
{
    s16 spine_rot_y = 0, spine_rot_z = 0;
    s16 stick_x, stick_y;

    if (m_horz_speed != 0) {
        stick_x = g_controller_inputs[g_active_player_slot].nx;
        stick_y = g_controller_inputs[g_active_player_slot].ny;
        spine_rot_y = (s16)FX_MUL(stick_x, DEG(15));
        spine_rot_z = (s16)FX_MUL(-stick_y, DEG(30));
    }

    if (angle_delta(m_angle.y, m_prev_angle.y) >= DEG(90)) {
        spine_rot_y = (s16)(-spine_rot_y);
        spine_rot_z = (s16)(-spine_rot_z);
    }

    approach_angle(&m_spine_rot[1], spine_rot_y, 8, DEG(2.8125), 0x20);
    approach_angle(&m_spine_rot[2], spine_rot_z, 8, DEG(2.8125), 0x20);
}

int daPly_c::st_stomach_slide_main()
{
    extern u16 g_controller_inputs_pressed[];
    extern u8 g_debug_settings;
    dActor_c* light0 = m_held_obj;
    if (light0 != 0) {
        u32* cursor = &light0->m_flags;
        *cursor |= ACTOR_FLAG_CARRIED;
    }

    switch (m_state_phase) {
        case 0:
            play_slide_sound_and_dust();
            if (m_is_airborne == 0) {
                m_is_sliding_on_ground = 1;
                if (this->is_state(st_dive) && m_held_obj != 0) {
                    m_horz_speed = 0;
                } else {
                    {
                        u32 arg = FX32_CONST(4);
                        if (m_slide_type == 0)
                            arg = FX32_CONST(8);
                        update_sliding(arg);
                    }
                    deflect_slide_off_wall();
                    if (this->is_state(st_dive) && (u16)(m_state_flags & PLAYER_SF_ON_SLIPPERY_FLOOR)) {
                        begin_sliding(SLIDE_STOMACH);
                    }
                }
            }
            if (m_horz_speed == 0) {
                if (m_slide_type == 0) {
                    m_state_step = 0;
                    m_state_phase = SLIDE_PHASE_STOPPED;
                    break;
                }
                {
                    {
                        u8* cursor = &m_slide_stopped_timer;
                        *cursor = (u8)(*cursor + 1);
                    }
                }
                if (m_slide_stopped_timer >= SLIDE_STOPPED_FRAMES) {
                    m_state_step = 0;
                    m_state_phase = SLIDE_PHASE_STOPPED;
                    break;
                }
            } else {
                m_slide_stopped_timer = 0;
            }

            if (snap_to_slide_ground()) {
                if (try_enter_big_fall_landing()) {
                    return 1;
                }
                if (this->is_anim(PLAYER_ANIM_SLDCT) && this->finished_anim()) {
                    this->set_anim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                }
                {
                    u16 flags = g_controller_inputs[g_active_player_slot].pressed;
                    if ((flags & PLAYER_INPUT_ATTACK) || (flags & PLAYER_INPUT_JUMP)) {
                        if (!(u16)(m_state_flags & PLAYER_SF_ON_SLIPPERY_FLOOR)) {
                            this->change_state(st_slide_kick_recover);
                        }
                    }
                }
                tilt_to_floor(0);
            } else {
                if (this->is_state(st_stomach_slide)) {
                    m_state_phase = 1;
                    m_state_step = 0;
                    if (*(int*)((char*)&g_debug_settings + DEBUG_SETTING_SLOPE_PUSH) != 0) {
                        if ((m_state_arg | m_slide_type) != 0) {
                            m_speed.y = FX32_CONST(21);
                        }
                    }
                    play_jump_sound(0);
                    this->set_anim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                }
            }
            set_stomach_slide_attack_clsn();
            m_attack_clsn.clear();
            m_attack_clsn.refresh_frame();
            break;

        case 1:
            set_stomach_slide_attack_clsn();
            m_attack_clsn.clear();
            m_attack_clsn.refresh_frame();
            if (m_is_airborne == 0) {
                m_state_phase = 0;
                m_speed.y = 0;
                m_state_step = 0;
                this->set_anim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                break;
            }
            update_slide_steering();
            {
                u8* cursor = &m_state_step;
                *cursor = (u8)(*cursor + 1);
            }
            if (m_state_step <= SLIDE_FALL_STEPS)
                break;
            if (m_pos.y - m_ground_y <= FX32_CONST(500))
                break;
            this->change_state(st_fall);
            return 1;

        case SLIDE_PHASE_STOPPED:
            m_angle.z = 0;
            m_angle.x = m_angle.z;
            if (m_state_step == 0) {
                dActor_c* light = m_held_obj;
                if (is_holding_object(this)) {
                    u32 animId = PLAYER_ANIM_CARRY_LOST;
                    if (is_flag_set(light, ACTOR_FLAG_CARRY_HIGH)) {
                        animId = PLAYER_ANIM_N_CARRY_LOST;
                        if (create_param == PLAYER_CHAR_WARIO) {
                            if (is_actor_id(light, da_ply_actor_bombhei)) {
                                animId = PLAYER_ANIM_CARRY_LOST;
                            }
                        }
                    }
                    this->set_anim(animId, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                } else {
                    this->set_anim(PLAYER_ANIM_LOST, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                }
                m_prev_angle.y = m_angle.y;
                {
                    u8* cursor = &m_state_step;
                    *cursor = (u8)(*cursor + 1);
                }
                break;
            }
            if (this->finished_anim()) {
                if (try_enter_crazed_crate_state(m_held_obj)) {
                    return 1;
                }
                this->change_state(st_walk);
            }
            break;
    }

    if (m_is_airborne != 0) {
        s16 v = CoreLib::atan2(m_horz_speed >> 8, m_speed.y >> 8) - DEG(90);
        if (v < 0)
            v = 0;
        if (v >= 0x2aaa)
            v = 0x2aaa;
        approach_linear2(m_angle.x, v, DEG(2.8125));
    }
    advance_anims();
    m_state_arg = m_slide_type;
    return 1;
}

int daPly_c::st_stomach_slide_init()
{
    extern dCamera_c* g_camera;
    this->set_anim(PLAYER_ANIM_SLDCT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = 0;
    if (m_slide_type) {
        g_camera->set_slide_state(m_player_no);
    }
    m_state_work = 0;
    m_state_phase = 0;
    m_slide_stopped_timer = 0;
    m_state_arg = m_slide_type;
    m_is_sliding_on_ground = 0;
    return 1;
}

int daPly_c::st_dive_init()
{
    extern CourseRandom s_player_rng;
    Audio::play_bank0(NCS_SE_PT_SIDE_JUMP_ROLL, m_cam_space_pos);
    unsigned int r = random_int_internal(&s_player_rng.value);
    Audio::play_char_voice(m_character, s_dive_voices[(r >> 4) & 1], m_cam_space_pos);
    this->set_anim(PLAYER_ANIM_SLDCT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = 0;
    int* yv = &m_horz_speed;
    m_speed.y = FX32_CONST(30);
    yv[0] += FX32_CONST(15);
    if (m_horz_speed > FX32_CONST(40))
        m_horz_speed = FX32_CONST(40);
    m_is_airborne = 1;
    m_land_sound_played = 0;
    m_state_work = 0;
    m_state_phase = 0;
    m_slide_stopped_timer = 0;
    m_is_sliding_on_ground = 0;
    m_state_arg = m_slide_type;
    return 1;
}

extern "C" {
extern daPly_c::MachineState st_dive;
}

int daPly_c::is_diving()
{
    return this->is_state(st_dive) != 0;
}

int daPly_c::lost_grabbed_object()
{
    return ((this))->is_anim(PLAYER_ANIM_CARRY_LOST) || ((this))->is_anim(PLAYER_ANIM_N_CARRY_LOST);
}

int daPly_c::is_front_sliding()
{
    return ((this))->is_anim(PLAYER_ANIM_SLPBK) || ((this))->is_anim(PLAYER_ANIM_SLDCT);
}

int daPly_c::deflect_slide_off_wall()
{
    int atan;

    if (!(m_clsn_flags & PLAYER_CLSN_WALL))
        return 0;

    atan = CoreLib::atan2(m_wall_normal.x, m_wall_normal.z);
    if (angle_delta(atan, m_prev_angle.y) < DEG(135))
        return 0;

    if (floor_is_slippery() != 0) {
        m_horz_speed = FX_MUL(m_horz_speed, FX32_CONST(0.9));
        if (m_horz_speed < FX32_CONST(4))
            m_horz_speed = FX32_CONST(4);
        m_prev_angle.y = atan - (s16)(m_prev_angle.y - atan) + DEG(180);
    }
    return 0;
}

int daPly_c::st_punch_kick_main()
{
    extern u16 g_controller_inputs_pressed[];
    extern s16 g_controller_inputs_mag[];
    u16 st = m_state_timer;

    if (st != 0) {
        if (st == 1) {
            start_punch_kick_step();
        }
    } else {
        if (m_punch_kick_cooldown == 0) {
            u8 idx_value = g_active_player_slot;
            u16 flags = g_controller_inputs[idx_value].pressed;
            if ((flags & PLAYER_INPUT_ATTACK) != 0 && m_punch_kick_step < PUNCH_KICK_STEP_KICK) {
                m_punch_kick_step++;
                this->st_punch_kick_init();
                return 1;
            }
        }

        update_punch_kick_attack(m_punch_kick_step);

        if (m_is_airborne == 0) {
            if (m_punch_kick_step == PUNCH_KICK_STEP_KICK && m_state_phase == 0) {
                m_state_phase = 1;
                if (check_fall_damage() != 0)
                    return 1;
            }

            approach_linear(m_horz_speed, 0, FX32_CONST(0.5));
            play_landing_sound_once();

            if (should_begin_sliding() != 0) {
                begin_sliding(SLIDE_BY_FACING);
                return 1;
            }

            if (this->finished_anim() || m_punch_kick_step == PUNCH_KICK_STEP_KICK) {
                this->change_state(st_walk);
                m_punch_kick_cooldown = PUNCH_KICK_COOLDOWN_FRAMES;

                if (m_punch_kick_step != PUNCH_KICK_STEP_KICK)
                    m_horz_speed = 0;

                if (m_prev_angle.y != m_angle.y) {
                    m_horz_speed = 0;
                    m_prev_angle.y = m_angle.y;
                }

                {
                    u8 idx2 = g_active_player_slot;
                    s16 val = g_controller_inputs[idx2].mag;
                    if (val == 0 && m_punch_kick_step == PUNCH_KICK_STEP_KICK) {
                        this->set_anim(PLAYER_ANIM_JMPED, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                        m_prev_angle.y = m_angle.y;
                        m_horz_speed = 0;
                    }
                }

                if (m_punch_kick_step == PUNCH_KICK_STEP_KICK && m_is_in_shallow_water == 0)
                    spawn_mega_landing_puff();
            }
        }
    }

    advance_anims();
    return 1;
}

void daPly_c::start_punch_kick_step()
{
    extern u16 g_controller_inputs_held[];
    extern CourseRandom s_player_rng;
    int model;
    u32 r;
    int idx_value;
    if (g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_JUMP) {
        m_punch_kick_step = PUNCH_KICK_STEP_KICK;
    }
    set_anim(s_punch_kick_anims[m_punch_kick_step], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    model = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    dExtFrameCtrl_c* ctrl = &(dExtFrameCtrl_c&)*m_models.m_body_models[model];
    if ((this && this) && this) {
    }
    ctrl->curr_frame = 0;
    m_punch_kick_cooldown = s_punch_kick_cooldowns[m_punch_kick_step];
    if ((m_punch_kick_step) == PUNCH_KICK_STEP_KICK) {
        if (((g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_JUMP) != 0)
            || ((m_is_airborne) != 0)) {
            m_speed.y = FX32_CONST(32);
            m_vert_accel = -FX32_CONST(4);
        } else {
            m_speed.y = FX32_CONST(12);
            m_vert_accel = -FX32_CONST(1.5);
        }
        m_is_airborne = 1;
        m_land_sound_played = 0;
    }
    idx_value = m_punch_kick_step;
    if (idx_value != PUNCH_KICK_STEP_KICK) {
        r = random_int_internal(&s_player_rng.value);
        idx_value = (idx_value + (r >> 4)) & 1;
    }
    Audio::play_char_voice(m_character, s_punch_kick_voices[idx_value], m_cam_space_pos);
    if ((m_is_mega) != 0) {
        Audio::play_bank0(NCS_SE_PT_BIG_PUNCHKICK, m_cam_space_pos);
        return;
    }
    if ((m_punch_kick_step) != PUNCH_KICK_STEP_KICK) {
        Audio::play_bank0(NCS_SE_PT_PUNCH_SWING, m_cam_space_pos);
    } else {
        Audio::play_bank0(NCS_SE_PT_KICK_SWING, m_cam_space_pos);
    }
}

int daPly_c::st_punch_kick_init()
{
    m_peak_y = m_pos.y;
    m_attack_clashed = 0;
    m_state_timer = PUNCH_KICK_INIT_TIMER_FRAMES;
    m_state_phase = 0;
    if (m_punch_kick_step == PUNCH_KICK_STEP_KICK || this->is_collecting_cap())
        return 1;
    if (m_is_mega == 0) {
        set_punch_attack_clsn();
        m_attack_clsn.clear();
        m_attack_clsn.refresh_frame();
    } else {
        m_attack_clsn.clear();
    }
    return 1;
}

int daPly_c::try_enter_dizzy_stars_state()
{
    if (m_is_airborne)
        return 0;
    if (is_vulnerable() == 0)
        return 0;
    if (m_is_metal)
        return 0;
    if (md_cc_ac_pos_c.other_owner == 0)
        return 0;
    if (md_cc_ac_pos_c.hit_flags & DCC_STUN_HIT) {
        return change_state(st_dizzy_stars) != 0;
    }
    return 0;
}

int daPly_c::is_ground_pounding()
{
    if (!is_state(st_ground_pound))
        return 0;
    if (m_state_step == 0)
        return 1;
    return 0;
}

void daPly_c::fall_off_climb()
{
    change_state(st_fall);
}

void daPly_c::knock_off_climbing_players()
{
    int index;
    FxVec3 v;
    if (!IsVsMode())
        return;
    for (index = 0; index < g_num_players; index++) {
        daPly_c* player = g_players[index];
        int* cursor;
        if (player == 0)
            continue;
        if (player->m_climb_clsn == 0)
            continue;
        cursor = &player->m_pos.x;
        v.x = cursor[0];
        v.y = cursor[1];
        v.z = cursor[2];
        v.y = m_pos.y;
        if (vec3_dist(&m_pos, &v) >= FX32_CONST(300))
            continue;
        player->fall_off_climb();
    }
}

int daPly_c::st_ground_pound_cleanup()
{
    md_cc_ac_pos_c.flags &= ~DCC_GROUND_POUND;
    return 1;
}

int daPly_c::st_ground_pound_main()
{
    extern dCamera_c* g_camera;
    extern char g_controller_inputs_mag[];
    s8 timer = m_state_step;
    if (timer > 0) {
        m_speed.y = 0;
        if (m_state_step == GROUND_POUND_STEP_START)
            m_speed.y = FX32_CONST(10);
        if (finished_anim() != 0) {
            m_state_step -= 1;
            if (m_state_step != 0) {
                u32 anim = PLAYER_ANIM_HIPAT;
                if (m_is_mega != 0)
                    anim = PLAYER_ANIM_SU_HIPAT;
                this->set_anim(anim, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            } else {
                u32 anim = PLAYER_ANIM_HIPED;
                if (m_is_mega != 0)
                    anim = PLAYER_ANIM_SU_HIPED;
                this->set_anim(anim, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                m_speed.y = -FX32_CONST(50);
                Audio::play_char_voice(m_character, NCS_SE_VO_HIP_ATK, m_cam_space_pos);
                m_peak_y = m_pos.y;
            }
        }
    } else if (timer == 0) {
        u16 st;
        ((TerrainContactEvent*)&m_mesh_clsn)->notify_floor_ground_pounded(this);
        st = m_state_timer;
        if (st != 0) {
            if (st == 1) {
                play_landing_sound_once();
                this->set_anim(PLAYER_ANIM_SLIPED, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                m_state_step = 0xff;
                *&md_cc_ac_pos_c.flags &= ~DCC_GROUND_POUND;
            }
            {
                u16 f = m_state_flags & PLAYER_SF_ON_SLIPPERY_FLOOR;
                if (f != 0) {
                    begin_sliding(1);
                    return 1;
                }
            }
        } else {
            if (m_is_airborne == 0) {
                if (check_fall_damage() == FALL_CHECK_BIG_LANDING)
                    return 1;
                knock_off_climbing_players();
                if (m_is_mega != 0) {
                    Audio::play_bank0(NCS_SE_PT_BIG_HIPATTACK, m_cam_space_pos);
                } else {
                    Audio::play_bank0((u32)m_ground_sound_type + NCS_SE_PT_HIPATTACK_NOCODE, m_cam_space_pos);
                }
                {
                    FxVec3 v;
                    int x = m_pos.x;
                    v.x = x;
                    v.y = m_pos.y;
                    int z = m_pos.z;
                    v.z = z;
                    if (m_is_mega != 0) {
                        int yy = m_pos.y + FX32_CONST(20);
                        v.y = yy;
                        ParticleFx::EffectSystem::new_simple(PTCL_MEGA_GROUND_POUND_A, x, yy, z);
                        ParticleFx::EffectSystem::new_simple(PTCL_MEGA_GROUND_POUND_B, v.x, v.y, v.z);
                        if (m_is_in_shallow_water == 0) {
                            ParticleFx::EffectSystem::new_simple(PTCL_MEGA_GROUND_POUND_DRY_A, v.x, v.y, v.z);
                            int y2 = m_pos.y + FX32_CONST(60);
                            int xx = v.x;
                            int zz = v.z;
                            v.y = y2;
                            ParticleFx::EffectSystem::new_simple(PTCL_MEGA_GROUND_POUND_DRY_B, xx, y2, zz);
                        }
                    } else if (create_param != PLAYER_CHAR_WARIO) {
                        int yy = m_pos.y + FX32_CONST(10);
                        v.y = yy;
                        ParticleFx::EffectSystem::new_simple(PTCL_GROUND_POUND, x, yy, z);
                        if (m_is_in_shallow_water == 0) {
                            int y2 = m_pos.y + FX32_CONST(60);
                            int xx = v.x;
                            int zz = v.z;
                            v.y = y2;
                            ParticleFx::EffectSystem::new_simple(PTCL_GROUND_POUND_DRY_A, xx, y2, zz);
                            ParticleFx::EffectSystem::new_simple(PTCL_GROUND_POUND_DRY_B, v.x, v.y, v.z);
                        }
                    } else {
                        int yy = m_pos.y + FX32_CONST(10);
                        v.y = yy;
                        ParticleFx::EffectSystem::new_simple(PTCL_WARIO_GROUND_POUND_A, x, yy, z);
                        ParticleFx::EffectSystem::new_simple(PTCL_WARIO_GROUND_POUND_B, v.x, v.y, v.z);
                        if (m_is_in_shallow_water == 0) {
                            int y2 = m_pos.y + FX32_CONST(50);
                            int xx = v.x;
                            int zz = v.z;
                            v.y = y2;
                            ParticleFx::EffectSystem::new_simple(PTCL_WARIO_GROUND_POUND_DRY_A, xx, y2, zz);
                            ParticleFx::EffectSystem::new_simple(PTCL_WARIO_GROUND_POUND_DRY_B, v.x, v.y, v.z);
                        }
                    }
                }
                g_camera->shake_from_point(&m_pos, FX32_CONST(1400));
                m_state_timer = GROUND_POUND_LAND_TIMER_FRAMES;
            } else {
                set_ground_pound_attack_clsn();
                m_attack_clsn.clear();
                m_attack_clsn.refresh_frame();
            }
        }
    } else {
        if (g_controller_inputs[g_active_player_slot].mag != 0 || finished_anim() != 0) {
            this->change_state(st_walk);
            return 1;
        }
        check_ground_cancels(1);
    }
    advance_anims();
    return 1;
}

int daPly_c::st_ground_pound_init()
{
    unsigned int anim;
    release_held_actor();
    m_jump_combo_stage = JUMP_COMBO_SINGLE;
    m_speed.y = 0;
    m_horz_speed = 0;
    m_prev_angle.y = m_angle.y;
    anim = PLAYER_ANIM_HIPSR;
    if (m_is_mega)
        anim = PLAYER_ANIM_SU_HIPSR;
    this->set_anim(anim, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_step = GROUND_POUND_STEP_START;
    Audio::play_bank0(NCS_SE_PT_ROLL, m_cam_space_pos);
    md_cc_ac_pos_c.flags |= DCC_GROUND_POUND;
    return 1;
}

int daPly_c::begin_attack()
{
    extern char g_controller_inputs_held[];
    if (is_holding_object(this)) {
        change_state(st_throw);
        return 1;
    }
    if (create_param == PLAYER_CHAR_YOSHI && m_is_mega == 0) {
        change_state(st_yoshi_power);
        return 1;
    }
    if (!(g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_JUMP) && m_is_mega == 0
        && (m_horz_speed >= scale_by_char_factor(FX32_CONST(32)) || is_state(st_side_flip)
            || (is_state(st_jump) && m_jump_combo_stage == JUMP_COMBO_TRIPLE))) {
        if (m_horz_speed < scale_by_char_factor(FX32_CONST(36)))
            m_horz_speed = scale_by_char_factor(FX32_CONST(36));
        return change_state(st_dive);
    }

    if (m_is_airborne != 0)
        m_punch_kick_step = PUNCH_KICK_STEP_KICK;
    else
        m_punch_kick_step = PUNCH_KICK_STEP_PUNCH;
    return change_state(st_punch_kick);
}

int daPly_c::st_tornado_spin_main()
{
    FxVec3 pos;
    FxVec3 clsn_pos;
    int delta_x = m_pos.x - m_attached_actor->m_pos.x;
    int dz = m_pos.z - m_attached_actor->m_pos.z;
    int sx = FX_MUL(delta_x, FX32_CONST(0.95));
    int sz = FX_MUL(dz, FX32_CONST(0.95));
    int spd = m_speed.y;
    if (spd < 0) {
        m_speed.y = FX32_ONE;
    } else if (spd < FX32_CONST(60)) {
        m_speed.y += FX32_ONE;
    }
    m_attach_offset_y += m_speed.y;
    if (m_attach_offset_y < 0)
        m_attach_offset_y = 0;

    if (m_attach_offset_y > ((daTor_c*)m_attached_actor)->md_cc_ac_c.height
        || (m_clsn_flags & PLAYER_CLSN_CEILING) != 0) {
        m_state_phase = 0;
        this->change_state(st_spin);
        if (m_speed.y < FX32_CONST(20))
            m_speed.y = FX32_CONST(20);
        return 1;
    }
    if (m_angle_y_speed < DEG(67.5))
        m_angle_y_speed += DEG(1.40625);
    m_angle.y += m_angle_y_speed;
    {
        int v = m_angle_y_speed;
        if (v >= FX32_CONST(1))
            v = FX32_CONST(1);
        {
            int k = (u16)v >> 4;
            int sinv = FX_SinCosTable_[k * 2 + 1];
            int cosv = FX_SinCosTable_[k * 2];
            pos.x = FX_MUL(sz, cosv) + (m_attached_actor->m_pos.x + FX_MUL(sx, sinv));
            pos.z = FX_MUL(sz, sinv) + (m_attached_actor->m_pos.z - FX_MUL(sx, cosv));
            pos.y = m_attach_offset_y + m_attached_actor->m_pos.y;
        }
    }
    dBgCh_Gnd rc;
    clsn_pos = pos;
    clsn_pos.y += FX32_CONST(100);
    rc.set_obj_and_pos(clsn_pos, this);
    if (rc.detect_clsn() != 0) {
        m_pos.x = pos.x;
        m_pos.y = pos.y;
        m_pos.z = pos.z;
    } else {
        if (m_pos.y >= m_ground_y)
            m_pos.y = pos.y;
        else
            m_pos.y = m_ground_y;
    }
    advance_anims();
    return 1;
}

int daPly_c::st_tornado_spin_init()
{
    extern dCamera_c* g_camera;
    release_held_actor();
    this->set_anim(PLAYER_ANIM_SPIN_JUMP, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    m_speed.y = 0;
    m_vert_accel = 0;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    g_camera->set_carried_state(m_player_no);
    m_attach_offset_y = m_pos.y - m_attached_actor->m_pos.y;
    Audio::play_char_voice(m_character, NCS_SE_VO_TATSUMAKI, m_cam_space_pos);
    return 1;
}

int daPly_c::is_tornado_spinning()
{
    return this->is_state(st_tornado_spin);
}

int daPly_c::enter_tornado(dActor_c* tornado)
{
    if (m_is_no_control != 0 || is_state(st_tornado_spin) || is_state(st_crazed_crate))
        return 0;
    m_attached_actor = tornado;
    change_state(st_tornado_spin);
    return 1;
}

int daPly_c::st_balloon_cleanup()
{
    end_balloon();
    return 1;
}

void daPly_c::update_balloon_wobble(short* angle, short* velocity)
{
    if (*velocity >= BALLOON_WOBBLE_LIMIT)
        *velocity -= BALLOON_WOBBLE_DAMP;
    if (*velocity <= -BALLOON_WOBBLE_LIMIT)
        *velocity += BALLOON_WOBBLE_DAMP;
    if (*angle < 0)
        *velocity += BALLOON_WOBBLE_PULL;
    else
        *velocity -= BALLOON_WOBBLE_PULL;
    *angle = *angle + *velocity;
}

void daPly_c::play_balloon_bounce_sound()
{
    if (m_state_arg)
        return;
    Audio::play_bank0(NCS_SE_PT_BALOON_BOUND, m_cam_space_pos);
    m_state_arg = BALLOON_BOUNCE_SOUND_FRAMES;
}

s32 daPly_c::st_balloon_main()
{
    extern s16 g_controller_inputs_pressed[];
    extern s16 g_controller_inputs_mag[];
    if (m_state_arg != 0) {
        m_state_arg--;
    }
    m_peak_y = m_pos.y;
    m_vert_accel = 0;
    m_terminal_velocity = -FX32_CONST(12);
    approach_linear(m_speed.y, -FX32_CONST(6), FX32_CONST(0.5));

    if (m_balloon_timer == 0) {
        end_balloon();
        this->change_state(st_fall);
        return 1;
    }

    u16 flags = g_controller_inputs[g_active_player_slot].pressed;
    if (flags & PLAYER_INPUT_CROUCH) {
        end_balloon();
        this->change_state(st_ground_pound);
        return 1;
    }

    if ((flags & PLAYER_INPUT_JUMP) && m_state_wait_timer == 0) {
        if (m_state_timer == 0) {
            m_speed.y += FX32_CONST(12);
            if (m_speed.y < FX32_CONST(12))
                m_speed.y = FX32_CONST(12);
            if (m_speed.y > FX32_CONST(16))
                m_speed.y = FX32_CONST(16);
        } else {
            m_speed.y += FX32_CONST(6);
            if (m_speed.y < FX32_CONST(6))
                m_speed.y = FX32_CONST(6);
            if (m_speed.y > FX32_CONST(12))
                m_speed.y = FX32_CONST(12);
        }
        Audio::play_bank0(NCS_SE_PT_BALOON_JUMP, m_cam_space_pos);
        m_state_timer = BALLOON_JUMP_TIMER_FRAMES;
    }

    if (m_clsn_flags & PLAYER_CLSN_WALL) {
        s16 ang = CoreLib::atan2(m_wall_normal.x, m_wall_normal.z);
        s16 difference = angle_delta(ang, m_prev_angle.y);
        if (difference > DEG(90)) {
            this->play_balloon_bounce_sound();
            m_prev_angle.y = (s16)((ang * 2 + DEG(180)) - m_prev_angle.y);
            m_horz_speed = FX_MUL(m_horz_speed, FX32_CONST(1.25));
            if (m_horz_speed > FX32_CONST(20))
                m_horz_speed = FX32_CONST(20);
            if (m_horz_speed < FX32_CONST(4))
                m_horz_speed = FX32_CONST(4);
            s32 idx_value = ((u16)difference >> 4) * 2;
            s16 t0 = FX_SinCosTable_[idx_value + 1];
            s32 v1 = FX_MUL(m_horz_speed, t0);
            s32 v = FX_MUL(v1, FX32_CONST(0.0390625));
            s16 t1 = FX_SinCosTable_[idx_value];
            m_angle_y_speed = (s16)FX_MUL(t1, v);
            m_angle_x_speed = (s16)FX_MUL(t0, v);
        }
    }

    u8 mode = m_clsn_flags;
    if (mode & 1) {
        s32 g = m_prev_vert_speed;
        if (g < 0) {
            m_speed.y = -FX_MUL(g, FX32_CONST(2.5));
            this->play_balloon_bounce_sound();
        }
    } else if (mode & 4) {
        s32 g = m_prev_vert_speed;
        if (g > 0) {
            m_speed.y = -(s32)((((long long)g << 14) + 0x800) >> 12);
            m_state_wait_timer = BALLOON_BOUNCE_WAIT_FRAMES;
            this->play_balloon_bounce_sound();
        }
    }

    if (m_speed.y >= FX32_CONST(10))
        m_speed.y = FX32_CONST(10);

    s32 target_speed = 0;
    if (g_controller_inputs[g_active_player_slot].mag != 0) {
        approach_angle(&m_prev_angle.y, m_desired_angle_y, 0x20, DEG(45), 0x10);
        target_speed = FX32_CONST(16);
    }
    approach_linear2(m_angle.y, m_prev_angle.y, DEG(2.8125));
    approach_linear(m_horz_speed, scale_by_stick_mag(target_speed, 0), FX32_CONST(0.0625));
    update_balloon_wobble(&m_angle.z, &m_angle_y_speed);
    update_balloon_wobble(&m_angle.x, &m_angle_x_speed);
    m_prev_vert_speed = m_speed.y;
    m_models.m_anm_model1.advance();
    return 1;
}

int daPly_c::st_balloon_init()
{
    extern dCamera_c* g_camera;
    extern int g_b_mario_start_animation_file[];
    release_held_actor();
    m_is_in_air_state = 1;
    m_is_fall_screaming = 0;
    if (m_speed.y >= FX32_CONST(16))
        m_speed.y = FX32_CONST(16);
    if (m_speed.y <= -FX32_CONST(16))
        m_speed.y = -FX32_CONST(16);
    m_horz_speed = 0;
    m_model_offset_y = FX32_CONST(100);
    g_camera->set_float_state(m_player_no);
    m_angle_y_speed = 0x100;
    m_angle_x_speed = 0x100;
    m_prev_vert_speed = m_speed.y;
    m_models.m_anm_model1.set_anim(
            (BCAFile*)((void*)g_b_mario_start_animation_file[1]), PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0
    );
    m_models.m_anm_model1.curr_frame = 0;
    return 1;
}

void daPly_c::end_balloon()
{
    m_balloon_timer = 0;
    if (m_is_balloon != 1)
        return;
    m_is_balloon = 0;
    m_opacity = PLAYER_OPACITY_MAX;
    end_powerup_music(NCS_BGM_BALLOON);
    FxVec3 v;
    v.x = m_pos.x;
    v.y = m_pos.y;
    v.z = m_pos.z;
    v.y = m_pos.y + FX32_CONST(80);
    ParticleFx::EffectSystem::new_simple(PTCL_BALLOON_POWER_A, v.x, v.y, v.z);
    ParticleFx::EffectSystem::new_simple(PTCL_BALLOON_POWER_B, v.x, v.y, v.z);
    Audio::play_bank0(NCS_SE_PT_BALOON_RET, m_cam_space_pos);
}

void daPly_c::init_balloon_mario()
{
    FxVec3 v;

    if (m_is_balloon != 0)
        return;

    end_all_powerups();
    m_is_balloon = 1;
    m_balloon_timer = POWERUP_DURATION;
    this->change_state(st_balloon);
    start_powerup_music(NCS_BGM_BALLOON);
    start_event(PLAYER_EVENT_BALLOON);

    v.x = m_pos.x;
    v.y = m_pos.y;
    v.z = m_pos.z;
    v.y = m_pos.y + FX32_CONST(80);
    ParticleFx::EffectSystem::new_simple(PTCL_BALLOON_POWER_A, v.x, v.y, v.z);
    ParticleFx::EffectSystem::new_simple(PTCL_BALLOON_POWER_B, v.x, v.y, v.z);

    Audio::play_bank0(NCS_SE_PT_BALOON_CHG, m_cam_space_pos);
}

int daPly_c::st_wind_carry_main()
{
    if (m_is_airborne == 0) {
        this->play_landing_sound_once();
        this->change_state(st_dive);
        this->set_anim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        m_speed.y = 0;
        return 1;
    }

    update_air_movement(FX32_CONST(1.5), FX32_CONST(0.5));
    {
        int val = m_pos.y + FX32_CONST(1300);
        if (m_surface_type == SURFACE_TYPE_WIND && val > -FX32_CONST(8500) && val < FX32_CONST(2200)) {
            int speed;
            if (val < 0)
                speed = FX32_CONST(50);
            else
                speed = FX32_CONST(10000) / ((val + FX32_CONST(200)) >> 12);
            if (m_speed.y < speed) {
                int* cursor = &this->m_speed.y;
                *cursor = *cursor + (speed >> 3);
                if (m_speed.y > speed)
                    m_speed.y = speed;
            }
        }
    }

    if (m_state_step == 0 && finished_anim() != 0) {
        this->set_anim(PLAYER_ANIM_SHOOT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        {
            u8* q = &this->m_state_step;
            *q = *q + 1;
        }
    }
    advance_anims();
    return 1;
}

int daPly_c::st_wind_carry_init()
{
    extern dCamera_c* g_camera;
    drop_held_obj();
    this->set_anim(PLAYER_ANIM_JUMP_TO_FLY, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_speed.y = 0;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    g_camera->set_float_state(m_player_no);
    return 1;
}

int daPly_c::try_enter_wind_carry()
{
    int t = m_pos.y + FX32_CONST(1300);
    if (t < -FX32_CONST(8500))
        return 0;
    {
        Vector316f v;
        v.z = 0;
        v.y = FX32_CONST(1);
        v.x = v.z;
        spawn_current_flow_particle(v);
    }
    m_surface_sound_handle = Audio::play_long(
            m_surface_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_BLOWUP_WIND, m_cam_space_pos, 0
    );
    if (is_state(st_wind_carry) || is_state(st_cannon) || is_state(daPly_c::s_state_owl) || m_is_metal || m_is_mega
        || m_is_no_control || m_is_airborne == 0)
        return 0;
    if (is_flying() != 0 || m_is_balloon != 0) {
        if (t < FX32_CONST(2200))
            m_pos.y += FX32_CONST(8);
        return 0;
    }
    change_state(st_wind_carry);
    return 1;
}

int daPly_c::st_jump_quicksand_main()
{
    u8 t = m_state_work;
    m_state_work++;
    if (t < QUICKSAND_JUMP_FRAMES) {
        m_sink_depth -= FX_MUL((QUICKSAND_JUMP_FRAMES + 1 - m_state_work) << 12, 0xccc);
        if (m_sink_depth < FX32_CONST(1))
            m_sink_depth = FX32_CONST(1.0625);
    } else {
        this->change_state(st_land);
    }
    advance_anims();
    return 1;
}

int daPly_c::st_jump_quicksand_init()
{
    m_jumped_from_quicksand = 1;
    this->set_anim(PLAYER_ANIM_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_state_work = 0;
    m_speed.y = 0;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    return 1;
}

int daPly_c::st_cannon_cleanup()
{
    md_cc_ac_pos_c.flags &= ~DCC_GROUND_POUND;
    return 1;
}

int daPly_c::st_cannon_main()
{
    extern void play_bank3_sound_at_position(unsigned int id, const FxVec3* v);
    extern u16 g_controller_inputs_pressed[];
    extern dCamera_c* g_camera;
    switch (m_state_step) {
        case CANNON_STEP_ENTER:
            break;
        case CANNON_STEP_AIM: {
            if ((g_controller_inputs[g_active_player_slot].pressed & (PLAYER_INPUT_ATTACK | PLAYER_INPUT_JUMP)
                )
                == 0)
                break;

            dCamera_c* cursor = g_camera;
            m_prev_angle.y = get_angle_to_camera(m_player_no) + DEG(180);
            m_angle.y = m_prev_angle.y;

            int ang = (u16)cursor->m_angle_x;
            int j = ang >> 4;
            m_horz_speed = FX_MUL(FX_SinCosTable_[j * 2 + 1], FX32_CONST(100));
            m_speed.y = FX_MUL(FX_SinCosTable_[j * 2], FX32_CONST(100));
            m_angle.x = 0;
            m_state_step = CANNON_STEP_SHOT;
            m_opacity = PLAYER_OPACITY_MAX;
            m_is_body_clsn_enabled = 1;
            md_cc_ac_pos_c.flags |= DCC_GROUND_POUND;
            cursor->set_fly_state(m_player_no);
            play_bank3_sound_at_position(NCS_SE_SCT_THO_LAUNCH, &m_cam_space_pos);
            Audio::play_bank0(NCS_SE_PT_GO_UP, m_cam_space_pos);
            Audio::play_char_voice(m_character, NCS_SE_VO_JUMP_T0, m_cam_space_pos);
            clear_no_control();
            m_is_control_disabled = 0;
            break;
        }
        case CANNON_STEP_SHOT:
            if ((m_clsn_flags & (PLAYER_CLSN_WALL | PLAYER_CLSN_CEILING)) != 0) {
                start_wall_bonk((short)(m_angle.y + DEG(180)));
                return 1;
            }
            if (m_is_airborne == 0) {
                if (m_state_work != 0) {
                    this->change_state(st_stomach_slide);
                    return 1;
                }
                this->change_state(st_stomach_slide);
                m_is_airborne = 1;
                m_land_sound_played = 0;
                m_speed.y = FX32_CONST(10);
                return 1;
            }
            if (m_has_wings != 0 && m_speed.y < 0) {
                this->set_anim(PLAYER_ANIM_SHOOT_TO_FLY, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                m_state_step = CANNON_STEP_TO_FLY;
                return 1;
            }
            m_horz_speed -= FX32_CONST(0.03125);
            if (m_horz_speed < FX32_CONST(10))
                m_horz_speed = FX32_CONST(10);
            if (m_speed.y >= 0)
                ParticleFx::running_sliding_dust_at(m_pos.x, m_pos.y, m_pos.z);
            if (m_state_work == 0)
                m_angle.x = CoreLib::atan2(m_horz_speed >> 8, m_speed.y >> 8) - DEG(90);
            advance_anims();
        case CANNON_STEP_TO_FLY:
            if (this->finished_anim()) {
                m_state_step = 1;
                this->change_state(st_fly);
            }
            advance_anims();
            break;
    }
    return 1;
}

int daPly_c::st_cannon_init()
{
    disable_interaction();
    m_is_underwater = 0;
    m_is_in_air_state = 1;
    m_is_fall_screaming = 0;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    release_held_actor();
    m_state_step = CANNON_STEP_ENTER;
    this->set_anim(PLAYER_ANIM_SHOOT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    m_vert_accel = -FX32_CONST(1.125);
    m_opacity = 0;
    m_is_body_clsn_enabled = 0;
    m_state_work = 0;
    m_is_control_disabled = 1;
    return 1;
}

extern "C" {
extern daPly_c::MachineState st_cannon;
}

int daPly_c::is_inside_of_cannon()
{
    if (!this->is_state(st_cannon))
        return 0;
    if (m_state_step != CANNON_STEP_SHOT)
        return 1;
    return 0;
}

extern "C" {
extern daPly_c::MachineState st_cannon;
}

int daPly_c::is_being_shot_out_of_cannon()
{
    if (!this->is_state(st_cannon))
        return 0;
    if (m_state_step == CANNON_STEP_SHOT)
        return 1;
    return 0;
}

extern "C" {
int player_start_cannon_aim(daPly_c* player)
{
    extern dCamera_c* g_camera;
    if (player->m_state_step)
        return 0;
    player->m_state_step = CANNON_STEP_AIM;
    g_camera->set_inside_cannon_state(player->m_player_no);
    return 1;
}
}

int daPly_c::try_enter_cannon_state()
{
    extern dCamera_c* g_camera;
    if (m_is_no_control != 0 || is_flying() != 0 || is_state(st_ledge_hang) != 0) {
        return 0;
    }
    m_state_step = CANNON_STEP_ENTER;
    change_state(st_cannon);
    g_camera->set_enter_cannon_state(m_player_no);
    return 1;
}

int daPly_c::st_owl_cleanup()
{
    end_state_music(NCS_BGM_OWLFLY);
    m_held_obj = 0;
    return 1;
}

int daPly_c::st_owl_main()
{
    extern unsigned char g_controller_inputs_held[];
    extern char g_controller_inputs_mag[];
    extern dCamera_c* g_camera;
    unsigned char st;

    m_peak_y = m_pos.y;
    st = m_state_step;
    if (st != OWL_STEP_MESSAGE && st != OWL_STEP_CAMERA_BACK) {
        if (m_held_obj == 0 || (g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_JUMP) == 0
            || (m_clsn_flags & PLAYER_CLSN_WALL)) {
            this->change_state(st_fall);
            return 1;
        }
    }

    switch (st) {
        case OWL_STEP_RISE:
            if (m_attach_offset_y <= m_pos.y) {
                (this->m_state_step)++;
                m_vert_accel = -FX32_CONST(2.75);
            }
            if (m_is_airborne != 0) {
                if (m_speed.y < 0) {
                    approach_linear(m_speed.y, FX32_CONST(60), FX32_CONST(8));
                } else {
                    approach_linear(m_speed.y, FX32_CONST(60), FX32_CONST(2));
                }
            } else {
                m_speed.y = FX32_CONST(8);
                m_is_airborne = 1;
                m_land_sound_played = 0;
            }
            approach_angle(&m_angle.y, m_angle_y_speed, 0x10, DEG(1.40625), 0);
            break;

        case OWL_STEP_CARRIED:
        case OWL_STEP_CARRIED_TIMED: {
            int frame = (u16)((u32)((daOwl_c*)m_held_obj)->m_anm_model.curr_frame >> 12);
            short ang = (frame + 0xb) * 0xccc;
            m_speed.y = FX_CosIdx((u16)ang >> 4) * 10;
            m_horz_speed = FX32_CONST(20);
            if (g_controller_inputs[g_active_player_slot].mag != 0) {
                approach_angle(&m_angle.y, m_desired_angle_y, 0x20, DEG(1.40625), 0);
            }
            if (m_state_step == OWL_STEP_CARRIED) {
                if (m_attach_offset_y - FX32_CONST(3800) > m_pos.y) {
                    m_owl_far_camera = 1;
                    DialogMessage::open_message(OWL_MESSAGE_ID);
                    g_camera->set_look_target_state(m_player_no, 0);
                    m_vert_accel = 0;
                    disable_interaction();
                    m_state_step = OWL_STEP_MESSAGE;
                }
            } else {
                if (m_state_timer == 0) {
                    this->change_state(st_fall);
                    return 1;
                }
            }
            break;
        }

        case OWL_STEP_MESSAGE:
            m_horz_speed = 0;
            m_speed.y = m_horz_speed;
            if (g_msg_box_open == 0) {
                m_state_step = OWL_STEP_CAMERA_BACK;
                g_camera->set_carried_state(m_player_no);
            }
            break;

        case OWL_STEP_CAMERA_BACK:
            if ((g_camera->m_flags & CAMERA_FLAG_TALK_RESTORE) == 0) {
                m_state_step = OWL_STEP_CARRIED_TIMED;
                m_state_timer = OWL_CARRIED_TIMED_FRAMES;
                clear_no_control();
                m_owl_far_camera = 0;
            }
            break;
    }

    if (this->finished_anim()) {
        this->set_anim(PLAYER_ANIM_MONKEY_WAIT_R, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    m_prev_angle.y = m_angle.y;
    advance_anims();
    return 1;
}

int daPly_c::st_owl_init()
{
    extern dCamera_c* g_camera;
    m_terminal_velocity = -FX32_CONST(75);
    m_vert_accel = 0;
    m_state_step = OWL_STEP_RISE;
    m_horz_speed = 0;
    this->set_anim(PLAYER_ANIM_MONKEY_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    g_camera->set_carried_state(m_player_no);
    start_state_music(NCS_BGM_OWLFLY);
    return 1;
}

int daPly_c::release_owl()
{
    if (this->is_state(daPly_c::s_state_owl) == 0)
        return 0;
    this->st_owl_cleanup();
    this->change_state(st_fall);
    return 1;
}

int daPly_c::get_owl_grip_state()
{
    if (!this->is_state(daPly_c::s_state_owl) || this->m_held_obj == 0)
        return -1;
    return this->m_state_step != 0;
}

int daPly_c::grab_owl(dActor_c* obj, FxVec3* pos)
{
    extern u16 g_controller_inputs_held[];
    if (this->m_is_mega != 0 || this->m_is_balloon != 0)
        return 0;
    if ((g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_JUMP) == 0)
        return 0;
    if (this->m_held_obj != 0)
        return 0;
    this->change_state(daPly_c::s_state_owl);
    this->m_held_obj = obj;
    this->m_attach_offset_y = pos->y;
    this->m_angle_y_speed = vec3_horz_angle(&this->m_pos, pos);
    return 1;
}

void daPly_c::update_fly_motion()
{
    typedef unsigned long long u64;
    int vb = this->m_speed.y;
    int va = this->m_horz_speed;
    int b = vb >> 8;
    int sq = b * b;
    int a = va >> 8;
    sq += a * a;
    this->m_prev_vert_speed = CoreLib::sqrt((u64)sq) << 8;

    {
        s16 tval = g_controller_inputs[g_active_player_slot].ny;
        int div5 = this->m_prev_vert_speed / 5;
        int v = FX_MUL((tval >> 6), div5);
        if (v < -0x8000)
            v = -0x8000;
        if (v >= 0x8000)
            v = 0x7fff;

        if (v > 0) {
            if (this->m_angle_x_speed < 0) {
                this->m_angle_x_speed += 0x40;
                if (this->m_angle_x_speed > 0x20)
                    this->m_angle_x_speed = 0x20;
            } else {
                s16 step;
                if (this->m_angle_x_speed < v)
                    step = 0x20;
                else
                    step = 0x40;
                approach_linear2(this->m_angle_x_speed, (s16)v, step);
            }
        } else if (v < 0) {
            if (this->m_angle_x_speed > 0) {
                this->m_angle_x_speed -= 0x40;
                if (this->m_angle_x_speed < -0x20)
                    this->m_angle_x_speed = -0x20;
            } else {
                s16 step;
                if (this->m_angle_x_speed < v)
                    step = 0x40;
                else
                    step = 0x20;
                approach_linear2(this->m_angle_x_speed, (s16)v, step);
            }
        } else {
            approach_linear2(this->m_angle_x_speed, 0, 0x40);
        }
    }

    {
        int u2 = this->m_prev_vert_speed;
        s16 tval2 = g_controller_inputs[g_active_player_slot].nx;
        int quarter = u2 / 4;
        int v2 = 0 - FX_MUL((tval2 >> 6), quarter);
        if (v2 < -0x8000)
            v2 = -0x8000;
        if (v2 >= 0x8000)
            v2 = 0x7fff;

        if (v2 > 0) {
            if (this->m_angle_y_speed < 0) {
                this->m_angle_y_speed += 0x40;
                if (this->m_angle_y_speed > 0x10)
                    this->m_angle_y_speed = 0x10;
            } else {
                s16 step;
                if (this->m_angle_y_speed < v2)
                    step = 0x10;
                else
                    step = 0x20;
                approach_linear2(this->m_angle_y_speed, (s16)v2, step);
            }
        } else if (v2 < 0) {
            if (this->m_angle_y_speed > 0) {
                this->m_angle_y_speed -= 0x40;
                if (this->m_angle_y_speed < -0x10)
                    this->m_angle_y_speed = -0x10;
            } else {
                s16 step;
                if (this->m_angle_y_speed < v2)
                    step = 0x20;
                else
                    step = 0x10;
                approach_linear2(this->m_angle_y_speed, (s16)v2, step);
            }
        } else {
            approach_linear2(this->m_angle_y_speed, 0, 0x40);
        }
    }

    this->m_prev_angle.y += this->m_angle_y_speed;
    this->m_prev_angle.z = (s16)((0 - this->m_angle_y_speed) * 0x14);

    this->m_prev_vert_speed -= ((this->m_prev_angle.x >> 1) + 0x100);
    if (this->m_prev_vert_speed < 0)
        this->m_prev_vert_speed = -this->m_prev_vert_speed;

    {
        int* cursor = &this->m_prev_vert_speed;
        *cursor -= (FX32_CONST(1) - FX_SinCosTable_[((u16)(this->m_angle_y_speed) >> 4) * 2 + 1]) >> 1;
    }
    if (this->m_prev_vert_speed < 0)
        this->m_prev_vert_speed = 0;

    if (this->m_prev_vert_speed > FX32_CONST(16)) {
        this->m_prev_angle.x += ((this->m_prev_vert_speed - FX32_CONST(32.0)) * 6) >> 12;
    } else if (this->m_prev_vert_speed <= FX32_CONST(4)) {
        this->m_prev_angle.x -= 0x600;
    } else {
        this->m_prev_angle.x += ((this->m_prev_vert_speed - FX32_CONST(32.0)) * 0xa) >> 12;
    }

    this->m_prev_angle.x += this->m_angle_x_speed;
    if (this->m_prev_angle.x > 0x2aaa)
        this->m_prev_angle.x = 0x2aaa;
    if (this->m_prev_angle.x < -0x2aaa)
        this->m_prev_angle.x = -0x2aaa;

    this->m_speed.y = FX_MUL(this->m_prev_vert_speed, FX_SinCosTable_[((u16)this->m_prev_angle.x >> 4) * 2]);
    this->m_horz_speed
            = FX_MUL(this->m_prev_vert_speed, FX_SinCosTable_[((u16)this->m_prev_angle.x >> 4) * 2 + 1]);

    {
        this->m_angle.x = this->m_prev_angle.x;
        this->m_angle.y = this->m_prev_angle.y;
        this->m_angle.z = this->m_prev_angle.z;
        s16 r = (s16)(0 - this->m_prev_angle.x);
        int spd = this->m_prev_vert_speed;
        int t = spd >> 5;
        if (t >= FX32_CONST(1))
            t = FX32_CONST(1);
        s16 P = (s16)FX_MUL(t, 0x2aaaU);
        if (r > P)
            r = P;
        if (r < -P)
            r = (s16)(-P);
        this->m_angle.x = r;
    }
}

int daPly_c::st_fly_main()
{
    extern u16 g_controller_inputs_pressed;
    extern u16 g_controller_inputs_held;
    m_peak_y = m_pos.y;

    if ((g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_CROUCH) != 0) {
        if (has_swallowable_mouth_obj() != 0) {
            this->change_state(st_swallow);
        } else {
            this->change_state(st_ground_pound);
        }
        return 1;
    }

    if (m_has_wings == 0) {
        this->change_state(st_fall);
        return 1;
    }
    if (m_is_airborne == 0) {
        this->play_landing_sound_once();
        this->change_state(st_dive);
        this->set_anim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        m_speed.y = 0;
        return 1;
    }

    if (this->is_anim(PLAYER_ANIM_JUMP_TO_FLY) != 0) {
        if (m_speed.y > FX32_CONST(32)) {
            m_vert_accel = -FX32_CONST(3.25);
            if (m_speed.y >= 0) {
                if ((g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_JUMP) == 0) {
                    m_vert_accel = -FX32_CONST(8);
                }
            } else {
                m_vert_accel = -FX32_CONST(2);
                this->m_horz_speed = this->m_horz_speed + FX32_CONST(0.875);
            }
            if (this->finished_anim() != 0) {
                m_vert_accel = 0;
                m_terminal_velocity = -FX32_CONST(75);
                this->set_anim(PLAYER_ANIM_FLY_POSE, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            }
        } else {
            m_vert_accel = 0;
            m_terminal_velocity = -FX32_CONST(75);
            (this)->update_fly_motion();
        }
    } else {
        (this)->update_fly_motion();
    }

    Vector316f dir;
    FxVec3 joint_pos;
    {
        s16 n = FX_SinCosTable_[((u16)m_prev_angle.x >> 4) * 2 + 1];
        s32 neg_cos_pitch = (s16)-n;
        s16 t = FX_SinCosTable_[((u16)m_angle.y >> 4) * 2];
        dir.x = (s16)FX_MUL(neg_cos_pitch, t);
        dir.y = FX_SinCosTable_[((u16)m_angle.x >> 4) * 2];
        s16 t2 = FX_SinCosTable_[((u16)m_angle.y >> 4) * 2 + 1];
        dir.z = (s16)FX_MUL(neg_cos_pitch, t2);
    }

    if (m_prev_vert_speed >= FX32_CONST(40)) {
        m_particle1 = ParticleFx::EffectSystem::New(m_particle1, PTCL_FLY_BODY, m_pos.x, m_pos.y, m_pos.z, &dir, 0);
    }

    if (m_prev_vert_speed >= FX32_CONST(48)) {
        if (m_prev_angle.x > DEG(11.25)) {
            if (m_state_arg == 0) {
                Audio::play_bank0(NCS_SE_PT_GO_UP, m_cam_space_pos);
                play_jump_sound(JUMP_COMBO_TRIPLE);
                m_state_arg++;
            }
            {
                Mat4x3* bone = &m_models.m_body_models[this->get_body_model_id(
                                                               this->create_param & PLAYER_PARAM_CHAR_MASK, 0
                                                       )]
                                        ->data.transforms[PLY_BONE_FLY_TRAIL_A];
                dExtAnmModel_c* m2 = m_models.m_body_models[this->get_body_model_id(
                        this->create_param & PLAYER_PARAM_CHAR_MASK, 0
                )];
                MTX_MultVec43(&bone->t, &m2->mat4x3, &joint_pos);
                vec3_mul_scalar_in_place(&joint_pos, FX32_CONST(8));
                m_particle2 = ParticleFx::EffectSystem::New(
                        m_particle2,
                        PTCL_FLY_JOINT,
                        joint_pos.x,
                        joint_pos.y,
                        joint_pos.z,
                        (const Vector316f*)(&dir),
                        0
                );
            }
            {
                Mat4x3* bone = &m_models.m_body_models[this->get_body_model_id(
                                                               this->create_param & PLAYER_PARAM_CHAR_MASK, 0
                                                       )]
                                        ->data.transforms[PLY_BONE_FLY_TRAIL_B];
                dExtAnmModel_c* m2 = m_models.m_body_models[this->get_body_model_id(
                        this->create_param & PLAYER_PARAM_CHAR_MASK, 0
                )];
                MTX_MultVec43(&bone->t, &m2->mat4x3, &joint_pos);
                vec3_mul_scalar_in_place(&joint_pos, FX32_CONST(8));
                m_particle3 = ParticleFx::EffectSystem::New(
                        m_particle3,
                        PTCL_FLY_JOINT,
                        joint_pos.x,
                        joint_pos.y,
                        joint_pos.z,
                        (const Vector316f*)(&dir),
                        0
                );
            }
        }
    } else {
        m_state_arg = 0;
    }

    {
        s32 v = m_prev_vert_speed;
        s32 r1 = (v / 0x1000) * 3;
        if (r1 >= FLY_LOOP_PITCH_MAX) {
            r1 = FLY_LOOP_PITCH_MAX;
        }
        m_looping_sound_handle = sound_keep_looping_at_with_pitch(
                m_looping_sound_handle, 0, NCS_SE_PL_FLY_LV, NCS_SEQARC_SCENE, r1, &m_cam_space_pos, 0
        );
    }
    advance_anims();
    return 1;
}

int daPly_c::st_fly_init()
{
    extern dCamera_c* g_camera;
    m_angle_x_speed = 0;
    m_angle_y_speed = 0;
    m_prev_angle.x = 0;
    m_prev_angle.z = 0;
    m_prev_angle.y = m_angle.y;
    release_held_actor();
    if (m_state_step == 0) {
        m_speed.y = FX32_CONST(93);
        this->set_anim(PLAYER_ANIM_JUMP_TO_FLY, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        m_terminal_velocity = -FX32_CONST(4);
    } else {
        m_vert_accel = 0;
        this->set_anim(PLAYER_ANIM_FLY_POSE, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    g_camera->set_fly_state(m_player_no);
    return 1;
}

void daPly_c::end_wings()
{
    if (m_has_wings == 0)
        return;
    m_has_wings = 0;
    if (!IsVsMode()) {
        if ((g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) == 0)
            return;
        if (is_castle_fall_cutscene_running())
            return;
    }
    end_powerup_music(NCS_BGM_MUTEKI);
}

void daPly_c::init_wing_feathers(bool b_)
{
    int b = b_;

    if (!IsVsMode()) {
        if (create_param != PLAYER_CHAR_MARIO)
            return;
    }
    end_mega();
    m_has_wings = 1;
    m_powerup_timer = WING_CAP_DURATION;
    {
        if (!IsVsMode())
            start_powerup_music(NCS_BGM_MUTEKI);
        else
            start_powerup_music(NCS_BGM_VSMUTEKI);
    }
    if (b == 0)
        return;
    start_event(PLAYER_EVENT_WING_CAP);
}

int daPly_c::is_flying()
{
    return is_state(st_fly) != 0;
}

void daPly_c::spawn_landing_run_dust()
{
    if (g_controller_inputs[g_active_player_slot].mag < FX32_CONST(0.375))
        return;
    spawn_ground_dust();
}

int daPly_c::st_land_main()
{
    extern u16 g_controller_inputs_pressed[];
    extern u16 g_controller_inputs_held[];
    extern s16 g_controller_inputs_mag[];
    if (should_begin_sliding()) {
        begin_sliding(SLIDE_BY_FACING);
        update_sliding(FX32_CONST(4));
        return 1;
    }

    spawn_landing_run_dust();
    u16 state_flags = m_state_flags;

    if ((u16)(state_flags & PLAYER_SF_TALK_PENDING) == 0) {
        if ((g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_JUMP)
            || (u16)(state_flags & PLAYER_SF_JUMP_BUFFERED) != 0) {
            m_state_flags &= ~PLAYER_SF_JUMP_BUFFERED;
            if (was_state(&st_long_jump) != 0
                && (g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_CROUCH)
                && m_horz_speed >= 0) {
                this->change_state(st_long_jump);
                return 1;
            }
            if (this->is_anim(PLAYER_ANIM_TJMP2) != 0) {
                m_angle.y = m_prev_angle.y;
            }
            if (is_holding_object(this)) {
                m_jump_combo_timer = 0;
            }
            this->change_state(st_jump);
            return 1;
        }
        if (try_resume_mouthful() != 0) {
            return 1;
        }
        if (g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_ATTACK) {
            return begin_attack();
        }
    } else {
        m_state_flags &= ~PLAYER_SF_JUMP_BUFFERED;
    }

    approach_linear(m_horz_speed, scale_by_stick_mag(scale_by_char_factor(FX32_CONST(32)), 0), FX32_CONST(4));

    if (was_state(&st_back_flip) != 0) {
        m_horz_speed = 0;
    }

    if (m_state_timer == 0) {
        if ((g_controller_inputs[g_active_player_slot].mag != 0) || (this->finished_anim() != 0)) {
            if (this->is_anim(PLAYER_ANIM_BROAD_JUMP_END) != 0) {
                this->set_anim(PLAYER_ANIM_SQUAT_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            } else {
                if (this->is_anim(PLAYER_ANIM_TJMP2) != 0) {
                    m_angle.y = (s16)(m_angle.y + DEG(180));
                }
                if ((g_controller_inputs[g_active_player_slot].mag != 0)
                    && angle_delta(m_angle.y, m_prev_angle.y) >= DEG(90)) {
                    if (angle_delta(m_desired_angle_y, m_angle.y) >= DEG(90)) {
                        m_angle.y = m_prev_angle.y;
                    } else {
                        m_horz_speed = 0 - m_horz_speed;
                    }
                }
                m_prev_angle.y = m_angle.y;
                this->change_state(st_walk);
                if (this->is_state(st_walk) != 0 && m_state_step != 0
                    && m_horz_speed >= scale_by_char_factor(FX32_CONST(28))) {
                    m_spine_rot[2] = DEG(90);
                }
                return 1;
            }
        } else if (was_state(&st_jump) == 0) {
            m_horz_speed = 0;
        }
    }

    advance_anims();
    return 1;
}

int daPly_c::st_land_init()
{
    extern char g_controller_inputs_mag[];
    daPly_c::MachineState* prev_state;

    this->play_landing_sound_once();
    prev_state = m_prev_state;

    if (m_jumped_from_quicksand == 0) {
        int v = m_surface_type;
        if (v >= SURFACE_TYPE_QUICKSAND_SHALLOW && v <= SURFACE_TYPE_QUICKSAND_SINK) {
            int s = m_sink_depth;
            if (s < FX32_CONST(30)) {
                m_sink_depth = FX32_CONST(30);
            }
        }
    }

    int r1;
    if (prev_state == &st_jump) {
        r1 = get_landing_anim();
    } else if (prev_state == &st_fall) {
        r1 = PLAYER_ANIM_LAEND;
    } else if (prev_state == &st_side_flip) {
        r1 = PLAYER_ANIM_TJMP2;
    } else if (prev_state == &st_back_flip) {
        m_prev_angle.y = m_angle.y;
        m_horz_speed = 0;
        r1 = PLAYER_ANIM_BACK_JUMP_END;
    } else if (prev_state == &st_headstand_jump || prev_state == &st_small_launch_up) {
        r1 = PLAYER_ANIM_2JMPED;
    } else if (prev_state == &st_long_jump) {
        r1 = PLAYER_ANIM_BROAD_JUMP_END;
    } else if (prev_state == &st_spin) {
        r1 = PLAYER_ANIM_SPIN_JUMP_END;
    } else {
        r1 = PLAYER_ANIM_JMPED;
    }

    this->set_anim(r1, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);

    int idx_value = g_active_player_slot;
    short sval = g_controller_inputs[idx_value].mag;
    if (sval == 0 && (is_anim(PLAYER_ANIM_BACK_JUMP_END) || is_anim(PLAYER_ANIM_ROLL_JUMP_END))) {
        (this)->play_land_voice();
    }
    m_state_step = 0;
    if (prev_state == &st_jump && m_jump_combo_stage == JUMP_COMBO_TRIPLE) {
        m_state_step = 1;
    }

    m_state_timer = LAND_TIMER_FRAMES;
    if (check_fall_damage() != FALL_CHECK_BIG_LANDING && m_is_in_shallow_water == 0) {
        this->spawn_mega_landing_puff();
    }

    return 1;
}

int daPly_c::get_landing_anim()
{
    if (is_anim(PLAYER_ANIM_LAND) == 0)
        m_jump_combo_timer = LAND_COMBO_FRAMES;
    if (m_is_mega != 0)
        return PLAYER_ANIM_SU_JUMP_END;
    return s_jump_combo_land_anims[m_jump_combo_stage];
}

int daPly_c::st_small_launch_up_main()
{
    if (m_is_airborne == 0) {
        this->change_state(st_land);
    }
    advance_anims();
    return 1;
}

int daPly_c::st_small_launch_up_init()
{
    m_jumped_from_quicksand = 0;
    m_is_in_air_state = 1;
    m_is_fall_screaming = 0;
    m_jump_combo_stage = JUMP_COMBO_SINGLE;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    this->set_anim(PLAYER_ANIM_ROLL, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    m_speed.y = FX32_CONST(42);
    m_horz_speed = 0;
    m_angle.x = m_prev_angle.x;
    m_angle.y = m_prev_angle.y;
    m_angle.z = m_prev_angle.z;
    return 1;
}

int daPly_c::st_slope_jump_main()
{
    extern unsigned short g_controller_inputs_pressed[];
    approach_linear(m_horz_speed, 0, FX32_CONST(0.5));
    if (m_is_airborne == 0) {
        this->change_state(st_walk);
    }
    if (g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_ATTACK) {
        m_prev_angle.y = m_angle.y;
        if (m_is_mega == 0) {
            if (create_param == PLAYER_CHAR_YOSHI) {
                this->change_state(st_yoshi_power);
            } else {
                this->change_state(st_dive);
            }
        }
    }
    advance_anims();
    return 1;
}

int daPly_c::st_slope_jump_init()
{
    m_jumped_from_quicksand = 0;
    if (try_quicksand_jump())
        return 1;
    m_is_in_air_state = 1;
    m_is_fall_screaming = 0;
    m_jump_combo_stage = JUMP_COMBO_SINGLE;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    this->set_anim(PLAYER_ANIM_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_speed.y = FX32_CONST(42);
    apply_quicksand_to_jump();
    if (m_horz_speed > 0) {
        m_horz_speed = FX_MUL(m_horz_speed, FX32_CONST(0.75));
    }
    play_jump_sound(0);
    return 1;
}

int daPly_c::try_enter_crazed_crate_state(dActor_c* held)
{
    if (held == 0)
        return 0;
    if (!is_actor_id(held, da_ply_actor_batta_block))
        return 0;
    change_state(st_crazed_crate);
    return 1;
}

int daPly_c::st_crazed_crate_cleanup()
{
    md_cc_ac_pos_c.flags &= ~DCC_GROUND_POUND;
    m_jump_combo_stage = JUMP_COMBO_SINGLE;
    return 1;
}

int daPly_c::st_crazed_crate_main()
{
    update_air_movement(FX32_CONST(1), FX32_CONST(1.5));

    if (m_clsn_flags & PLAYER_CLSN_WALL) {
        int atan = CoreLib::atan2(m_wall_normal.x, this->m_wall_normal.z);
        int difference = angle_delta(atan, this->m_angle.y);
        if (difference >= DEG(135)) {
            m_angle.y = (s16)(2 * atan - m_angle.y) + DEG(180);
            m_prev_angle.y = m_angle.y;
            m_pos.x += FX_MUL(m_horz_speed, FX_CosIdx((u16)m_prev_angle.y >> 4));
            m_pos.z += FX_MUL(m_horz_speed, FX_SinIdx((u16)m_prev_angle.y >> 4));
        }
    }

    m_angle.y = m_prev_angle.y;

    if (m_is_airborne == 0) {
        if (m_jump_combo_stage < JUMP_COMBO_TRIPLE) {
            m_jump_combo_stage++;
            bounce_on_crazed_crate(this->m_jump_combo_stage);
        } else {
            if (create_param == PLAYER_CHAR_YOSHI) {
                if (m_obj_in_mouth != 0) {
                    ((fBase_c*)m_obj_in_mouth)->mark_for_destruction();
                }
                FxVec3 pos;
                pos.x = m_pos.x;
                pos.y = m_pos.y;
                pos.z = m_pos.z;
                this->spawn_coins(pos, 5, FX32_CONST(15), 0);
                clear_mouth_object();
            } else {
                release_held_actor();
            }
            this->change_state(st_stomach_slide);
            this->set_anim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        }
    }

    int horz_speed = m_horz_speed;
    int vert_speed = m_speed.y;
    int atan2 = CoreLib::atan2(horz_speed >> 8, vert_speed >> 8);
    m_angle.x = (s16)(atan2 - DEG(90));

    return 1;
}

void daPly_c::bounce_on_crazed_crate(int a)
{
    m_speed.y = s_crazed_crate_bounce_vert_speeds[a];
    m_horz_speed = s_crazed_crate_bounce_horz_speeds[a];
    if (a != 0)
        landing_dust(true);
    if (a != CRAZED_CRATE_BOUNCE_LARGE)
        play_bank3_sound_at(NCS_SE_SCT_BOXJUMP_S, &m_cam_space_pos);
    else
        play_bank3_sound_at(NCS_SE_SCT_BOXJUMP_L, &m_cam_space_pos);
}

int daPly_c::st_crazed_crate_init()
{
    m_jumped_from_quicksand = 0;
    m_is_in_air_state = 1;
    m_is_fall_screaming = 0;
    m_jump_combo_stage = JUMP_COMBO_SINGLE;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    this->set_anim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    bounce_on_crazed_crate(m_jump_combo_stage);
    m_prev_angle.y = m_angle.y;
    md_cc_ac_pos_c.flags |= DCC_GROUND_POUND;
    return 1;
}

void daPly_c::spin_bounce(fx32 f)
{
    if (this->is_state(st_ground_pound))
        return;
    if (this->get_health() == 0)
        return;
    this->m_speed.y = f;
    Audio::play_char_voice(this->m_character, NCS_SE_VO_POIN, this->m_cam_space_pos);
    Audio::play_bank0(NCS_SE_PT_STEP_HIT, this->m_cam_space_pos);
    this->m_state_phase = 1;
    this->change_state(st_spin);
}

int daPly_c::is_spinning()
{
    return this->is_state(st_spin) != 0;
}

int daPly_c::st_spin_cleanup()
{
    md_cc_ac_pos_c.flags &= ~DCC_GROUND_POUND;
    return 1;
}

int daPly_c::st_spin_main()
{
    extern u16 g_controller_inputs_held[];
    update_air_movement(FX32_CONST(1), FX32_CONST(1));
    if (m_is_airborne == 0) {
        m_angle.y = m_prev_angle.y;
        this->change_state(st_land);
    }
    if (g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_JUMP) {
        m_terminal_velocity = -FX32_CONST(9);
        m_angle.y += DEG(45);
    } else {
        m_terminal_velocity = -FX32_CONST(12);
        m_angle.y += DEG(33.75);
    }
    advance_anims();
    return 1;
}

int daPly_c::st_spin_init()
{
    extern dCamera_c* g_camera;
    m_jumped_from_quicksand = 0;
    m_is_in_air_state = 1;
    m_is_fall_screaming = 0;
    m_jump_combo_stage = JUMP_COMBO_SINGLE;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    this->set_anim(PLAYER_ANIM_SPIN_JUMP, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    m_terminal_velocity = -FX32_CONST(16);
    if (m_state_phase) {
        m_speed.y = FX32_CONST(80);
        play_jump_sound(JUMP_COMBO_TRIPLE);
    }
    u32* cursor = &md_cc_ac_pos_c.flags;
    int old = *cursor;
    dCamera_c** cam = &g_camera;
    *cursor = old | DCC_GROUND_POUND;
    unsigned char pid = m_player_no;
    (*cam)->set_spin_state(pid);
    return 1;
}

int daPly_c::st_long_jump_main()
{
    update_air_movement(FX32_CONST(1.5), FX32_CONST(0.5));
    if (m_is_airborne == 0) {
        this->change_state(st_land);
    }
    advance_anims();
    return 1;
}

int daPly_c::st_long_jump_init()
{
    m_jumped_from_quicksand = 0;
    if (try_steep_jump()) {
        return 1;
    }
    if (try_mega_jump()) {
        return 1;
    }
    if (try_quicksand_jump()) {
        return 1;
    }
    m_is_in_air_state = 1;
    m_is_fall_screaming = 0;
    m_jump_combo_stage = JUMP_COMBO_SINGLE;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    this->set_anim(PLAYER_ANIM_BROAD_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_speed.y = FX32_CONST(30);
    apply_quicksand_to_jump();
    m_vert_accel = -FX32_CONST(2);
    m_horz_speed = FX_MUL(m_horz_speed, FX32_CONST(1.5));
    if (m_horz_speed >= FX32_CONST(60)) {
        m_horz_speed = FX32_CONST(60);
    }
    if (m_is_metal == 0) {
        Audio::play_bank0((u32)m_ground_sound_type + NCS_SE_PT_JUMP_NOCODE, m_cam_space_pos);
    } else {
        Audio::play_bank0(NCS_SE_PT_METAL_JUMP, m_cam_space_pos);
    }
    Audio::play_char_voice(m_character, NCS_SE_VO_JUMP_B0, m_cam_space_pos);
    return 1;
}

int daPly_c::st_side_flip_main()
{
    extern u16 g_controller_inputs_pressed[];
    extern u16 g_controller_inputs_held[];
    ((TerrainContactEvent*)&m_mesh_clsn)->notify_ceiling_hit_from_underneath(this);

    if (is_state(st_water_jump)) {
        if (m_speed.y < 0) {
            m_horz_speed = FX32_CONST(18);
        }
        update_air_movement(0, FX32_CONST(0.5));
    } else {
        update_air_movement(FX32_CONST(1.5), FX32_CONST(0.5));
    }

    if (m_is_airborne == 0) {
        this->change_state(st_land);
    } else {
        if (!is_state(st_slide_kick_recover)) {
            u16 r0v = g_controller_inputs[g_active_player_slot].pressed;
            if (r0v & PLAYER_INPUT_CROUCH) {
                if (is_state(st_back_flip)) {
                    m_prev_angle.y = m_angle.y;
                }
            }
            if (check_air_cancels()) {
                return 1;
            }
        } else {
            if (this->finished_anim()) {
                this->set_anim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            }
        }

        m_vert_accel = -FX32_CONST(4);

        if (m_speed.y >= 0) {
            u16 r1v = g_controller_inputs[g_active_player_slot].held;
            if ((r1v & PLAYER_INPUT_JUMP) != 0 || is_state(st_side_flip) || is_state(st_slide_kick_recover)
                || is_state(st_back_flip)) {
                m_vert_accel = -FX32_CONST(3.25);
            }
        } else {
            if (create_param == PLAYER_CHAR_LUIGI && is_state(st_back_flip)) {
                m_state_phase = 0;
                this->change_state(st_spin);
                return 1;
            }
        }

        if (is_state(st_side_flip)) {
            dExtFrameCtrl_c& anim
                    = *m_models.m_body_models[get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)];
            u32 w = anim.curr_frame;
            if ((u16)(w >> 12) == 0x10) {
                Audio::play_bank0(NCS_SE_PT_ROLL_SWING, m_cam_space_pos);
            }
        }
    }

    advance_anims();
    return 1;
}

int daPly_c::st_water_jump_init()
{
    m_jumped_from_quicksand = 0;
    m_is_in_air_state = 1;
    m_is_fall_screaming = 0;
    m_jump_combo_stage = JUMP_COMBO_SINGLE;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    this->set_anim(PLAYER_ANIM_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_speed.y = FX32_CONST(42);
    m_horz_speed = FX32_CONST(18);
    Audio::play_bank0(NCS_SE_PT_JUMP_FROM_WATER, m_cam_space_pos);
    play_jump_sound(0);
    return 1;
}

int daPly_c::st_headstand_jump_init()
{
    m_jumped_from_quicksand = 0;
    m_is_in_air_state = 1;
    m_is_fall_screaming = 0;
    m_jump_combo_stage = JUMP_COMBO_SINGLE;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    this->set_anim(PLAYER_ANIM_HANDSTAND_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_speed.y = FX32_CONST(62);
    m_horz_speed = FX32_CONST(24);
    Audio::play_char_voice(m_character, NCS_SE_VO_JUMP_T0, m_cam_space_pos);
    return 1;
}

int daPly_c::st_wall_jump_main()
{
    extern unsigned short g_controller_inputs_pressed[];
    extern void (daPly_c::* s_character_air_handlers[])();
    ((TerrainContactEvent*)&m_mesh_clsn)->notify_ceiling_hit_from_underneath(this);
    update_air_movement(FX32_CONST(1.5), FX32_CONST(0.5));
    if (m_is_airborne == 0) {
        this->change_state(st_land);
    } else {
        if (g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_CROUCH) {
            if (this->is_state(st_back_flip)) {
                m_prev_angle.y = m_angle.y;
            }
        }
        if (check_air_cancels())
            return 1;
        (this->*s_character_air_handlers[create_param])();
    }
    advance_anims();
    return 1;
}

int daPly_c::st_wall_jump_init()
{
    m_jumped_from_quicksand = 0;
    m_is_in_air_state = 1;
    m_is_fall_screaming = 0;
    m_jump_combo_stage = JUMP_COMBO_SINGLE;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    this->set_anim(PLAYER_ANIM_WJMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    if (create_param == PLAYER_CHAR_WARIO) {
        m_speed.y = FX32_CONST(42.625);
    } else {
        set_vert_speed_by_char_factor(FX32_CONST(62));
    }
    m_horz_speed = FX32_CONST(24);
    m_angle.y = m_angle.y + DEG(180);
    m_prev_angle.y = m_angle.y;
    m_state_work = 1;
    m_state_step = 0;
    Audio::play_char_voice(m_character, NCS_SE_VO_JUMP_T0, m_cam_space_pos);
    return 1;
}

int daPly_c::st_back_flip_init()
{
    m_jumped_from_quicksand = 0;
    if (try_steep_jump())
        return 1;
    if (try_mega_jump())
        return 1;
    if (try_quicksand_jump())
        return 1;
    m_is_in_air_state = 1;
    m_is_fall_screaming = 0;
    m_jump_combo_stage = JUMP_COMBO_SINGLE;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    this->set_anim(PLAYER_ANIM_BACK_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_speed.y = FX32_CONST(62);
    if (create_param == PLAYER_CHAR_LUIGI)
        m_speed.y = FX32_CONST(76);
    apply_quicksand_to_jump();
    m_horz_speed = FX32_CONST(16);
    m_prev_angle.y = m_angle.y + DEG(180);
    play_jump_sound(0);
    return 1;
}

int daPly_c::st_slide_kick_recover_init()
{
    m_jumped_from_quicksand = 0;
    m_is_in_air_state = 1;
    m_is_fall_screaming = 0;
    release_held_actor();
    m_jump_combo_stage = JUMP_COMBO_SINGLE;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    m_speed.y = FX32_CONST(32);
    this->set_anim(PLAYER_ANIM_ROLL, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    play_jump_sound(0);
    Audio::play_bank0(NCS_SE_PT_ROLL_SWING, m_cam_space_pos);
    return 1;
}

int daPly_c::st_side_flip_init()
{
    m_jumped_from_quicksand = 0;
    if (try_steep_jump())
        return 1;
    if (try_mega_jump())
        return 1;
    if (try_quicksand_jump())
        return 1;
    m_is_in_air_state = 1;
    m_is_fall_screaming = 0;
    m_jump_combo_stage = JUMP_COMBO_SINGLE;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    m_horz_speed = FX32_CONST(8);
    m_speed.y = FX32_CONST(62);
    apply_quicksand_to_jump();
    this->set_anim(PLAYER_ANIM_TJMP1, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    m_prev_angle.y = m_desired_angle_y;
    m_angle.y = m_desired_angle_y + DEG(180);
    play_jump_sound(0);
    return 1;
}

int daPly_c::st_fall_main()
{
    update_air_movement(FX32_CONST(1.5), FX32_CONST(0.5));
    if (m_is_airborne == 0) {
        this->change_state(st_land);
    } else if (check_air_cancels()) {
        return 1;
    }
    advance_anims();
    if (m_horz_speed >= scale_by_char_factor(FX32_CONST(40)))
        m_horz_speed = scale_by_char_factor(FX32_CONST(40));
    return 1;
}

int daPly_c::st_fall_init()
{
    m_jumped_from_quicksand = 0;
    m_is_in_air_state = 1;
    m_is_fall_screaming = 0;
    m_jump_combo_stage = JUMP_COMBO_SINGLE;
    m_is_airborne = 1;
    m_land_sound_played = 0;
    if (this->is_anim(PLAYER_ANIM_SLIP)) {
        this->set_anim(PLAYER_ANIM_SLPLA, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        m_state_step = 1;
    } else {
        this->set_anim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        m_state_step = 0;
    }
    m_peak_y = m_pos.y;
    return 1;
}

void daPly_c::update_yoshi_flutter()
{
    extern unsigned char g_controller_inputs_held[];
    if ((m_clsn_flags) & (PLAYER_CLSN_CEILING | PLAYER_CLSN_HEAD_BONK)) {
        change_state(st_fall);
        return;
    }

    if ((m_state_step) != 0) {
        if ((g_controller_inputs[g_active_player_slot].held) & PLAYER_INPUT_JUMP) {
            if ((m_clsn_flags)&PLAYER_CLSN_CEILING) {
                m_speed.y = -FX32_CONST(32);
            }
            m_looping_sound_handle = play_char_voice_long(
                    m_looping_sound_handle, m_character, NCS_SE_VO_STRADDLE, &m_cam_space_pos, 0
            );
            m_horz_speed = FX_MUL(m_horz_speed, FX32_CONST(0.9375));
            if ((m_speed.y) < 0) {
                int* cursor = (&m_speed.y);
                *cursor = *cursor + FX32_CONST(0.75);
            } else {
                int* cursor = (&m_speed.y);
                *cursor = *cursor + FX32_CONST(1);
            }
            if ((m_speed.y) < FX32_CONST(17)) {
                return;
            }
        }
        m_state_step = 0;
        m_state_work = 0;
        set_anim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        return;
    }

    m_vert_accel = scale_gravity_by_char_factor(-FX32_CONST(4.0));
    if ((m_speed.y) >= 0) {
        m_vert_accel = -FX32_CONST(8);
        if ((g_controller_inputs[g_active_player_slot].held) & PLAYER_INPUT_JUMP) {
            m_vert_accel = scale_gravity_by_char_factor(-FX32_CONST(3.0));
        }
        return;
    }

    if ((m_speed.y) >= -FX32_CONST(8)) {
        return;
    }

    if ((g_controller_inputs[g_active_player_slot].held) & PLAYER_INPUT_JUMP) {
        if ((m_state_work) == 1) {
            m_state_step = 1;
            m_vert_accel = 0;
            set_anim(PLAYER_ANIM_RUN, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            dExtFrameCtrl_c& anim
                    = *m_models.m_body_models[get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)];
            anim.speed = FX32_CONST(4);
        }
    }
}

extern "C" {
void player_update_luigi_scuttle(daPly_c* player)
{
    extern unsigned char g_controller_inputs_held[];
    player->m_vert_accel = -FX32_CONST(4);
    player->m_terminal_velocity = -FX32_CONST(75);
    if ((player->m_speed.y) >= 0) {
        player->m_vert_accel = -FX32_CONST(8);
        if ((g_controller_inputs[g_active_player_slot].held) & PLAYER_INPUT_JUMP) {
            player->m_vert_accel = -FX32_CONST(3.25);
        }
    }
    if ((player->m_speed.y) >= 0) {
        return;
    }
    if ((g_controller_inputs[g_active_player_slot].held) & PLAYER_INPUT_JUMP) {
        player->set_anim(PLAYER_ANIM_RUN, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        dExtFrameCtrl_c& anim = *player->m_models.m_body_models[player->get_body_model_id(
                player->create_param & PLAYER_PARAM_CHAR_MASK, 0
        )];
        anim.speed = FX32_CONST(4);
        player->m_looping_sound_handle = play_char_voice_long(
                player->m_looping_sound_handle,
                player->m_character,
                NCS_SE_VO_STRADDLE,
                &player->m_cam_space_pos,
                0
        );
        if ((player->m_has_wings) != 0) {
            player->m_vert_accel = player->scale_gravity_by_char_factor(-FX32_CONST(4.0)) >> 1;
            player->m_terminal_velocity = -FX32_CONST(37.5);
        } else {
            player->m_vert_accel = player->scale_gravity_by_char_factor(-FX32_CONST(4.0));
        }
    } else if (player->is_anim(PLAYER_ANIM_RUN) != 0) {
        player->set_anim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
}
}

extern "C" {
void player_update_jump_gravity(daPly_c* player)
{
    extern unsigned char g_controller_inputs_held[];
    player->m_vert_accel = player->scale_gravity_by_char_factor(-FX32_CONST(4.0));
    player->m_terminal_velocity = -FX32_CONST(75);
    if (player->m_speed.y >= 0) {
        player->m_vert_accel = -FX32_CONST(8);
        if (g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_JUMP)
            player->m_vert_accel = -FX32_CONST(3.25);
    }
    if (player->m_speed.y >= 0)
        return;
    if (player->m_jump_combo_stage == JUMP_COMBO_DOUBLE)
        player->set_anim(PLAYER_ANIM_2JMP2, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    if ((g_controller_inputs[g_active_player_slot].held & PLAYER_INPUT_JUMP) == 0)
        return;
    if (player->m_has_wings == 0)
        return;
    player->m_vert_accel = -FX32_CONST(2);
    player->m_terminal_velocity = -FX32_CONST(37.5);
}
}

int daPly_c::st_jump_main()
{
    extern u16 g_controller_inputs_pressed[];
    extern void (daPly_c::* s_character_air_handlers[])();
    ((TerrainContactEvent*)&m_mesh_clsn)->notify_ceiling_hit_from_underneath(this);
    update_air_movement(FX32_CONST(0.8125), FX32_CONST(0.5));

    if (m_is_airborne == 0) {
        if (m_state_timer != 0) {
            m_state_flags |= PLAYER_SF_JUMP_BUFFERED;
        }
        this->change_state(st_land);
    } else {
        {
            if (g_controller_inputs[g_active_player_slot].cnt != 0) {
                g_controller_inputs[g_active_player_slot].cnt = 5;
            }
            if (g_controller_inputs[g_active_player_slot].pressed & PLAYER_INPUT_JUMP) {
                m_state_timer = 5;
            }
        }

        if (check_air_cancels())
            return 1;

        if (m_jump_combo_stage == JUMP_COMBO_TRIPLE) {
            m_vert_accel = -FX32_CONST(4);
            m_terminal_velocity = -FX32_CONST(75);
            if (m_speed.y >= 0) {
                m_vert_accel = -FX32_CONST(3.25);
            }

            {
                dExtFrameCtrl_c& anim = *m_models.m_body_models[get_body_model_id(
                        create_param & PLAYER_PARAM_CHAR_MASK, 0
                )];
                u32 w = anim.curr_frame;
                u16 t = (u16)(w >> 12);
                if (t == 4 || t == 0x18 || t == 0x2c) {
                    Audio::play_bank0(NCS_SE_PT_ROLL_SWING, m_cam_space_pos);
                }
            }
        } else {
            int idx_value = create_param;
            if (m_is_mega != 0) {
                idx_value = 0;
            }
            (this->*s_character_air_handlers[idx_value])();
        }
    }

    advance_anims();
    return 1;
}

int daPly_c::st_jump_init()
{
    m_jumped_from_quicksand = 0;
    if (try_steep_jump() != 0)
        return 1;
    if (try_quicksand_jump() != 0)
        return 1;

    m_is_in_air_state = 1;
    m_is_fall_screaming = 0;
    if (m_jump_combo_timer == 0) {
        m_jump_combo_stage = JUMP_COMBO_SINGLE;
    } else {
        m_jump_combo_stage = (m_jump_combo_stage + 1) % (JUMP_COMBO_TRIPLE + 1);
    }

    if (m_sink_depth > FX32_CONST(1) || is_holding_object(this))
        m_jump_combo_stage = JUMP_COMBO_SINGLE;

    if (m_is_mega != 0)
        m_jump_combo_stage = JUMP_COMBO_SINGLE;

    if (m_jump_combo_stage == JUMP_COMBO_TRIPLE && m_has_wings == 0) {
        if (m_horz_speed <= scale_by_char_factor(FX32_CONST(20)))
            m_jump_combo_stage = JUMP_COMBO_SINGLE;
    }

    m_is_airborne = 1;
    m_land_sound_played = 0;
    if (m_has_wings == 1 && m_jump_combo_stage == JUMP_COMBO_TRIPLE) {
        m_state_step = 0;
        this->change_state(st_fly);
    } else {
        int v = s_jump_combo_speeds[m_jump_combo_stage] + (m_horz_speed >> 2);
        if (m_is_mega != 0) {
            set_vert_speed_by_char_factor(FX_MUL(v, FX32_CONST(1.25)));
        } else {
            set_vert_speed_by_char_factor(v);
        }
        apply_quicksand_to_jump();
        if (m_is_mega == 0) {
            this->set_anim(s_jump_combo_anims[m_jump_combo_stage], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        } else {
            this->set_anim(PLAYER_ANIM_SU_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        }
        if (m_horz_speed > scale_by_char_factor(FX32_CONST(100))) {
            m_horz_speed = scale_by_char_factor(FX32_CONST(100));
        }
    }

    m_state_work = 0;
    if (create_param == PLAYER_CHAR_YOSHI) {
        if (m_jump_combo_stage != JUMP_COMBO_TRIPLE)
            m_state_work = 1;
    }

    m_state_step = 0;
    m_state_arg = 0;
    m_unused_jump_word = 0;
    play_jump_sound(m_jump_combo_stage);

    m_horz_speed = FX_MUL(m_horz_speed, 0xccc);

    if (angle_delta(m_prev_angle.y, m_angle.y) >= DEG(90)) {
        m_horz_speed >>= 2;
    }

    if (is_wall_ahead(0x64, 0x32) != 0) {
        m_state_flags |= PLAYER_SF_NO_WALL_SLIDE;
        m_horz_speed = 0;
    }
    return 1;
}

void daPly_c::play_land_voice()
{
    Audio::play_char_voice(this->m_character, NCS_SE_VO_LAND_H, this->m_cam_space_pos);
}

extern "C" {
inline int random_int_inline(int* state)
{
    return random_int_internal(state);
}
}

void daPly_c::play_jump_sound(int jump_stage)
{
    extern CourseRandom s_player_rng;
    if ((m_is_metal) == 0) {
        Audio::play_bank0((m_ground_sound_type) + NCS_SE_PT_JUMP_NOCODE, m_cam_space_pos);
    } else {
        Audio::play_bank0(NCS_SE_PT_METAL_JUMP, m_cam_space_pos);
    }
    int voice = (jump_stage * 2) + (random_int_inline(&s_player_rng.value) & 1);
    Audio::play_char_voice(m_character, s_jump_voices[voice], m_cam_space_pos);
}

int daPly_c::check_air_cancels()
{
    extern u16 g_controller_inputs_pressed[];
    u16 buttons;
    dActor_c* held;

    if (try_resume_mouthful())
        return 1;

    buttons = g_controller_inputs[g_active_player_slot].pressed;
    if (buttons & PLAYER_INPUT_CROUCH) {
        if (is_state(st_side_flip)) {
            m_angle.y = m_angle.y + DEG(180);
        }
        if (has_swallowable_mouth_obj()) {
            change_state(st_swallow);
        } else {
            change_state(st_ground_pound);
        }
        return 1;
    }

    if (buttons & PLAYER_INPUT_ATTACK) {
        held = m_held_obj;
        if (is_holding_object(this)) {
            if (!is_flag_set(held, ACTOR_FLAG_NOT_THROWABLE)) {
                change_state(st_throw);
            }
            return 1;
        }

        if (is_state(st_jump) && m_jump_combo_stage != JUMP_COMBO_TRIPLE) {
            if (begin_attack())
                return 1;
        } else {
            if (is_state(st_fall) || is_state(st_headstand_jump) || is_state(st_slide_kick_recover)
                || is_state(st_back_flip) || is_state(st_long_jump) || is_state(st_water_jump))
                return 0;

            if (is_state(st_side_flip)) {
                m_angle.y = m_angle.y + DEG(180);
            }
            m_prev_angle.y = m_angle.y;

            if (m_is_mega == 0) {
                if (create_param == PLAYER_CHAR_YOSHI) {
                    change_state(st_yoshi_power);
                } else {
                    change_state(st_dive);
                }
            } else {
                m_punch_kick_step = PUNCH_KICK_STEP_KICK;
                change_state(st_punch_kick);
            }

            m_angle.y = m_prev_angle.y;
            return 1;
        }
    }
    return 0;
}

void daPly_c::update_air_movement(int accel, int decel)
{
    extern s16 g_controller_inputs_mag[];
    int target_speed;

    if (create_param == PLAYER_CHAR_LUIGI)
        accel <<= 1;

    if (g_controller_inputs[g_active_player_slot].mag != 0) {
        if (m_clsn_flags & PLAYER_CLSN_WALL) {
            int t = CoreLib::atan2(m_wall_normal.x, m_wall_normal.z);
            if (angle_delta((s16)(t + DEG(180)), m_prev_angle.y) < DEG(45)) {
                if (m_horz_speed >= FX32_CONST(3))
                    m_horz_speed = FX32_CONST(3);
            }
        }
        if (is_state(st_long_jump)) {
            target_speed = scale_by_char_factor(FX32_CONST(60));
            s16 yaw_diff = angle_delta(m_desired_angle_y, m_angle.y);
            yaw_diff = yaw_diff + DEG(90);
            s16 cosine = FX_SinCosTable_[((u16)yaw_diff >> 4) * 2];
            target_speed = FX_MUL(target_speed, cosine);
            if (target_speed < 0)
                target_speed = -target_speed;
            if (target_speed < FX32_CONST(10))
                target_speed = FX32_CONST(10);
        } else {
            target_speed = scale_by_stick_mag(
                    scale_by_char_factor(FX32_CONST(33)), scale_by_char_factor(FX32_CONST(10))
            );
        }

        s16 target_yaw = m_desired_angle_y;
        if (m_horz_speed != 0) {
            if (angle_delta(m_prev_angle.y, target_yaw) > DEG(135)) {
                target_yaw = target_yaw + DEG(180);
                target_speed = -target_speed;
            }
            approach_angle(&m_prev_angle.y, target_yaw, 0x10, DEG(1.40625), 0);
        } else {
            m_prev_angle.y = target_yaw;
        }
    } else {
        target_speed = 0;
        accel = decel;
    }

    approach_linear(m_horz_speed, target_speed, accel);

    if (angle_delta(m_prev_angle.y, m_angle.y) < DEG(90))
        return;

    if (m_horz_speed >= FX32_CONST(16))
        m_horz_speed -= FX32_CONST(2);
}

void daPly_c::apply_quicksand_to_jump()
{
    if (m_sink_depth <= FX32_CONST(1))
        return;
    if (m_quicksand_jump_timer == 0) {
        m_speed.y = FX_MUL(m_speed.y, FX32_CONST(0.5625));
        m_horz_speed >>= 1;
        m_jumped_from_quicksand = 1;
    } else {
        if (m_sink_depth < FX32_CONST(11))
            m_sink_depth = FX32_CONST(11);
    }
}

int daPly_c::try_quicksand_jump()
{
    if (m_sink_depth < FX32_CONST(11))
        return 0;
    change_state(st_jump_quicksand);
    return 1;
}

int daPly_c::try_mega_jump()
{
    if (m_is_mega == 0)
        return 0;
    change_state(st_jump);
    return 1;
}

int daPly_c::try_steep_jump()
{
    int thr;
    if (is_facing_downhill())
        return 0;
    switch (get_floor_class()) {
        case FLOOR_CLASS_VERY_SLIPPERY_A:
        case FLOOR_CLASS_VERY_SLIPPERY_B:
            thr = SLIDE_FLAT_NORMAL_Y_VERY_SLIPPERY;
            break;
        case FLOOR_CLASS_SLIPPERY:
            thr = SLIDE_FLAT_NORMAL_Y_SLIPPERY;
            break;
        default:
            thr = SLIDE_FLAT_NORMAL_Y_DEFAULT;
            break;
        case FLOOR_CLASS_GRIPPY_A:
        case FLOOR_CLASS_GRIPPY_B:
            thr = SLIDE_FLAT_NORMAL_Y_DEFAULT;
            break;
    }
    if (m_floor_normal.y > thr)
        return 0;
    change_state(st_slope_jump);
    return 1;
}

int daPly_c::check_fall_damage()
{
    extern dCamera_c* g_camera;
    int fall_height;

    fall_height = m_peak_y - m_pos.y;
    shake_camera_on_wario_landing();

    if (was_state(&st_spin) != 0 || was_state(&st_crazed_crate) != 0 || m_is_mega != 0)
        return 0;

    if (try_enter_big_fall_landing() != 0)
        return FALL_CHECK_BIG_LANDING;

    if (fall_height > FX32_CONST(3000)) {
        m_state_step = HURT_KIND_BIG;
        m_hurt_damage = 0;
        change_state(st_hurt);

        if (take_damage(PLAYER_FALL_DAMAGE_BIG * PLAYER_HEALTH_UNIT, 1) != 0) {
            {
                u8* cursor = &m_state_step;
                *cursor &= 1;
            }
            change_state(st_dead_hit);
            return 1;
        }

        g_camera->shake_from_point(&m_pos, FX32_CONST(2000));
        m_is_fall_screaming = 0;
        Audio::play_char_voice(m_character, NCS_SE_VO_DAMAGE_H, m_cam_space_pos);
    } else if (fall_height > FX32_CONST(1150)) {
        if (floor_is_slippery() == 0) {
            if (take_damage(PLAYER_FALL_DAMAGE_MEDIUM * PLAYER_HEALTH_UNIT, 1) != 0) {
                if (is_state(st_hurt) != 0) {
                    {
                        u8* cursor = &m_state_step;
                        *cursor &= 1;
                    }
                    change_state(st_dead_hit);
                } else {
                    die(PLAYER_DEATH_KNOCKED_DOWN);
                }
                return 1;
            }

            start_scale_anim(1);
            m_speed.y = 0;
            g_camera->shake_from_point(&m_pos, FX32_CONST(2000));
            m_is_fall_screaming = 0;
            Audio::play_char_voice(m_character, NCS_SE_VO_DAMAGE_H, m_cam_space_pos);
        }
    }

    m_peak_y = m_pos.y;
    return 0;
}

int daPly_c::try_enter_big_fall_landing()
{
    signed char c = g_current_sublevel;

    if (c == SUBLEVEL_SNOW_LAND || c == SUBLEVEL_SNOW_MT || c == SUBLEVEL_DESERT_LAND
        || c == SUBLEVEL_RAINBOW_MARIO) {
        int val = m_surface_type;
        if (val == SURFACE_TYPE_LAVA || val == 0xe) {
            return 0;
        }

        if (!m_mesh_clsn.is_on_ground()) {
            return 0;
        }

        dBgPi* cr = m_mesh_clsn.get_floor_result();
        if (cr->get_clsn_id() != -1) {
            if (dActor_c::find_with_id(cr->get_clsn_id()) != 0) {
                return 0;
            }
        }

        int difference = m_peak_y - m_pos.y;
        if (difference > FX32_CONST(1000) && m_floor_normal.y >= FX32_CONST(0.866)) {
            m_state_step = 0;
            if (is_state(st_dive)) {
                m_state_step = 1;
            } else if (is_state(st_ground_pound)) {
                m_state_step = 2;
            } else {
                if (was_state(&st_side_flip)) {
                    m_angle.y = m_prev_angle.y;
                }
            }

            m_state_arg = 0;
            if (c == SUBLEVEL_DESERT_LAND) {
                m_state_arg = 1;
            } else if (c == SUBLEVEL_RAINBOW_MARIO) {
                m_state_arg = 2;
            }

            change_state(st_stuck_in_ground);
            return 1;
        }
    }
    return 0;
}

void daPly_c::shake_camera_on_wario_landing()
{
    extern dCamera_c* g_camera;
    if (create_param != PLAYER_CHAR_WARIO)
        return;
    if (m_peak_y - m_pos.y < FX32_CONST(400))
        return;
    g_camera->shake_from_point(&m_pos, FX32_CONST(800));
}

struct Player3078 {
    char cursor[0x400];
};
int daPly_c::was_state(void* s)
{
    return m_prev_state == s;
}

bool daPly_c::is_state(daPly_c::MachineState& state)
{
    return m_state == &state;
}

int daPly_c::change_state(daPly_c::MachineState& state)
{
    extern dCamera_c* g_camera;
    daPly_c::MachineState* new_state = &state;
    m_requested_state = new_state;

    {
        daPly_c::MachineState* cur;
        int ok;

        cur = m_state;
        if (cur == 0)
            ok = 1;
        else if (cur->m_cleanup == 0)
            ok = 1;
        else
            ok = (this->*(cur->m_cleanup))();
        if (!ok)
            return 0;
    }

    if (m_state == &st_no_control && (unsigned short)(m_state_flags & PLAYER_SF_RELEASE_NO_CONTROL) == 0
        && m_is_no_control != 0 && new_state != &st_walk && new_state != &st_swim
        && new_state != &st_metal_water_ground && new_state != &st_no_control) {
        return 0;
    }

    if (is_holding_object(this)) {
        if (new_state == &st_walk) {
            m_state_step = 1;
            new_state = &st_hold_light;
        }
    }

    m_looping_sound_handle = 0;
    m_particle3 = 0;
    m_particle2 = m_particle3;
    m_particle1 = m_particle2;

    m_prev_state = m_state;
    m_state = new_state;

    m_hide_shadow = 0;
    m_is_body_clsn_enabled = 1;
    m_skip_ground_update = 0;

    m_model_offset_z = 0;
    m_model_offset_y = m_model_offset_z;

    m_is_in_air_state = 0;
    m_tongue_hit_dist = 0;

    m_angle.z = 0;
    m_angle.x = m_angle.z;

    m_is_control_disabled = 0;
    m_detect_water = 0;
    m_attack_clashed = 0;

    m_state_flags &= ~PLAYER_SF_NO_WALL_SLIDE;

    {
        int v1 = FX32_CONST(4);
        int v2 = FX32_CONST(75);
        v1 = -v1;
        v2 = -v2;
        m_vert_accel = v1;
        m_terminal_velocity = v2;
    }

    m_state_timer = 0;

    clear_braking();

    m_is_taking_damage = 0;
    clear_no_control();

    reset_head_and_spine_rot();

    if (g_camera != 0) {
        g_camera->set_default_state(m_player_no);
    }

    {
        daPly_c::MachineState* s = m_state;
        if (s->m_init == 0)
            return 1;
        return (this->*(s->m_init))();
    }
}

int daPly_c::cleanup_resources()
{
    void unload_silver_star_and_number(void);
    void unload_key_models(int kind);
    extern AnimationFileRef g_y_head_eat_out_animation_file;
    extern AnimationFileRef g_b_mario_start_animation_file;
    extern AnimationFileRef g_y_head_eat_animation_file;
    int index;

    end_mega();
    end_vanish();
    end_metal();
    end_wings();
    for (index = 0; index < PLAYER_MODEL_SETS; index++) {
        int j;
        if (m_models.m_body_models[index] != 0)
            delete m_models.m_body_models[index];
        if (m_models.m_head_models[index] != 0)
            delete m_models.m_head_models[index];
        j = index + PLAYER_HEAD_NOCAP_BASE;
        if (m_models.m_head_models[j] != 0)
            delete m_models.m_head_models[j];
        {
            int* q = m_models.m_body_tex_params[index];
            if (q != 0)
                ::operator delete[]((void*)q);
            q = m_models.m_head_tex_params[index];
            if (q != 0)
                ::operator delete[]((void*)q);
            q = m_models.m_head_tex_params[j];
            if (q != 0)
                ::operator delete[]((void*)q);
        }
    }
    if (m_models.m_body_models[PLY_BODY_MODEL_METAL] != 0)
        delete m_models.m_body_models[PLY_BODY_MODEL_METAL];
    if (m_models.m_sleep_bubble_model != 0)
        delete m_models.m_sleep_bubble_model;
    {
        if (m_trail_pos != 0)
            delete[] m_trail_pos;
        if (m_trail_flags != 0)
            ::operator delete[](m_trail_flags);
        if (m_held_obj_queue != 0)
            ::operator delete[]((void*)m_held_obj_queue);
    }
    ((g_player_anim_files[m_char_file_base + (create_param & PLAYER_CHAR_INDEX_MASK)]))->release();
    if (IsVsMode())
        release_vs_anim_files();
    g_mario_model_file.release();
    g_luigi_model_file.release();
    g_wario_model_file.release();
    g_yoshi_model_file.release();
    g_mario_head_cap_model_file.release();
    g_luigi_head_cap_model_file.release();
    g_wario_head_cap_model_file.release();
    g_mario_head_nocap_model_file.release();
    g_luigi_head_nocap_model_file.release();
    g_wario_head_nocap_model_file.release();
    g_yoshi_head_model_file.release();
    g_yoshi_head_fill_model_file.release();
    g_carry_pose_animation_file.release();
    g_w_carry_pose_animation_file.release();
    g_y_head_eat_out_animation_file.release();
    g_y_head_eat_animation_file.release();
    g_y_head_eat_fail_animation_file.release();
    g_y_head_eat_success_animation_file.release();
    g_wing_flutter_animation_file.release();
    g_tx_wait_tex_seq_file.release();
    g_tx_sdown_tex_seq_file.release();
    g_tx_bkdwn_tex_seq_file.release();
    g_tx_jfdwn_tex_seq_file.release();
    g_tx_firejmp_tex_seq_file.release();
    g_tx_fjpend_tex_seq_file.release();
    g_l_tx_wait_tex_seq_file.release();
    g_l_tx_sdown_tex_seq_file.release();
    g_l_tx_bkdwn_tex_seq_file.release();
    g_l_tx_jfdwn_tex_seq_file.release();
    g_l_tx_firejmp_tex_seq_file.release();
    g_l_tx_fjpend_tex_seq_file.release();
    g_w_tx_wait_tex_seq_file.release();
    g_w_tx_sdown_tex_seq_file.release();
    g_w_tx_bkdwn_tex_seq_file.release();
    g_w_tx_jfdwn_tex_seq_file.release();
    g_w_tx_firejmp_tex_seq_file.release();
    g_w_tx_fjpend_tex_seq_file.release();
    g_y_tx_wait_tex_seq_file.release();
    g_y_tx_sdown_tex_seq_file.release();
    g_y_tx_bkdwn_tex_seq_file.release();
    g_y_tx_jfdwn_tex_seq_file.release();
    g_y_tx_firejmp_tex_seq_file.release();
    g_y_tx_fjpend_tex_seq_file.release();
    g_l_tx_bodytrans_tex_seq_file.release();
    g_l_tx_headtrans_tex_seq_file.release();
    if (!IsVsMode()) {
        g_number_model_file.release();
        g_big1_up_number_model_file.release();
        g_abuku_model_file.release();
        g_b_mario_start_animation_file.release();
        g_n_carry_pose_animation_file.release();
        g_tx_gas_wait_tex_seq_file.release();
        g_tx_damage_wait_tex_seq_file.release();
        g_tx_damage_start_tex_seq_file.release();
        g_tx_sleep_wait_tex_seq_file.release();
        g_tx_sleep_start_tex_seq_file.release();
        g_tx_sleep_end_tex_seq_file.release();
        g_tx_sleep_to_lie_tex_seq_file.release();
        g_tx_lie_wait_tex_seq_file.release();
        g_tx_lie_end_tex_seq_file.release();
        g_tx_return_down_tex_seq_file.release();
        g_tx_ed_kiss_to_pose_tex_seq_file.release();
        g_tx_ed_kiss_wait_tex_seq_file.release();
        g_l_tx_gas_wait_tex_seq_file.release();
        g_l_tx_damage_wait_tex_seq_file.release();
        g_l_tx_damage_start_tex_seq_file.release();
        g_l_tx_sleep_wait_tex_seq_file.release();
        g_l_tx_sleep_start_tex_seq_file.release();
        g_l_tx_sleep_end_tex_seq_file.release();
        g_l_tx_sleep_to_lie_tex_seq_file.release();
        g_l_tx_lie_wait_tex_seq_file.release();
        g_l_tx_lie_end_tex_seq_file.release();
        g_l_tx_return_down_tex_seq_file.release();
        g_l_tx_ed_amazed_tex_seq_file.release();
        g_w_tx_gas_wait_tex_seq_file.release();
        g_w_tx_damage_wait_tex_seq_file.release();
        g_w_tx_damage_start_tex_seq_file.release();
        g_w_tx_sleep_wait_tex_seq_file.release();
        g_w_tx_sleep_start_tex_seq_file.release();
        g_w_tx_sleep_end_tex_seq_file.release();
        g_w_tx_sleep_to_lie_tex_seq_file.release();
        g_w_tx_lie_wait_tex_seq_file.release();
        g_w_tx_lie_end_tex_seq_file.release();
        g_w_tx_return_down_tex_seq_file.release();
        g_w_tx_ed_amazed_tex_seq_file.release();
        g_y_tx_gas_wait_tex_seq_file.release();
        g_y_tx_damage_wait_tex_seq_file.release();
        g_y_tx_damage_start_tex_seq_file.release();
        g_y_tx_sleep_wait_tex_seq_file.release();
        g_y_tx_sleep_start_tex_seq_file.release();
        g_y_tx_sleep_end_tex_seq_file.release();
        g_y_tx_sleep_to_lie_tex_seq_file.release();
        g_y_tx_lie_wait_tex_seq_file.release();
        g_y_tx_lie_end_tex_seq_file.release();
        g_y_tx_return_down_tex_seq_file.release();
    }
    if (m_loaded_resource_flags & PLAYER_RES_SILVER_STARS)
        unload_silver_star_and_number();
    if (m_loaded_resource_flags & PLAYER_RES_MARIO_CAP)
        g_mario_cap_model_file.release();
    if (m_loaded_resource_flags & PLAYER_RES_LUIGI_CAP)
        g_luigi_cap_model_file.release();
    if (m_loaded_resource_flags & PLAYER_RES_WARIO_CAP)
        g_wario_cap_model_file.release();
    if (m_loaded_resource_flags & PLAYER_RES_KEY_MODELS)
        unload_key_models(m_key_model_id);
    if (!IsVsMode()) {
        if (m_loaded_resource_flags & PLAYER_RES_POWERUP_MODELS) {
            g_b_mario_all_model_file.release();
            g_wing_model_file.release();
            g_wario_metal_model_file.release();
        }
    } else {
        g_wing_model_file.release();
    }
    if (m_loaded_resource_flags & PLAYER_RES_OTHER_CHAR_ANIMS) {
        u32 idx_value = m_hat_character;
        if (idx_value == create_param)
            idx_value = m_prev_character;
        ((g_player_anim_files[m_char_file_base + idx_value]))->release();
    }
    return 1;
}

void daPly_c::on_pending_destroy()
{ }

int daPly_c::render()
{
    struct VtableShape {
        virtual void destroy();
        virtual void destroy_and_free();
        virtual void do_set_file();
        virtual void update_verts();
        virtual void pose_from_root();
        virtual void render(void* a);
        virtual void render_from_root(void* a, void* b);
    };
    extern Mat4x3 g_scratch_mtx;
    if (IsVsMode()) {
        if (g_session_slot_present[m_player_no] == 0)
            return 1;
    }
    if (this->is_state(st_electrocute)) {
        if (m_invincible_timer & PLAYER_INVINCIBLE_BLINK_BIT)
            return 1;
    } else {
        if (m_invincible_timer & 1)
            return 1;
    }
    if (m_opacity == 0)
        return 1;
    if (!(m_flags & MFLAG_FAR_AWAY)) {
        dExtAnm2Model_c* body_mdl;
        int index;
        body_mdl = m_models.m_body_models[this->get_body_model_id(m_body_model_id, 1)];
        if (m_is_balloon == 0) {
            body_mdl->apply_opacity(m_opacity, 0);
            {
                if (IsVsMode()) {
                    if (create_param == PLAYER_CHAR_YOSHI) {
                        int* cursor = (int*)(int)&body_mdl->data;
                        BMDFile* hdr = (BMDFile*)cursor[0];
                        BMDMaterial* rec = (BMDMaterial*)cursor[1];
                        u32 i2;
                        for (i2 = 0; i2 < hdr->num_materials; i2++) {
                            rec->tex_image_param = m_vs_yoshi_material_param;
                            rec++;
                        }
                    }
                }
            }
            body_mdl->dExtSimpleModel_c::render(&m_scale);
            if (create_param == PLAYER_CHAR_LUIGI) {
                m_models.m_tex_seq_player[0].refresh_frame(m_models.m_body_models[1]->data);
                m_models.m_tex_seq_player[0].curr_frame = m_player_tex_frame << 12;
            }
            player_render_mirror_reflection(body_mdl, &m_scale, m_opacity);
            if (m_drawn_has_wings != 0) {
                m_models.m_anm_model2.apply_opacity(m_opacity, 0);
                if (m_body_model_id == PLAYER_MODEL_INDEX_YOSHI) {
                    matrix4_x3_from_translation(&g_scratch_mtx, -FX32_CONST(1.7), -FX32_CONST(0.4), 0);
                    matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, DEG(90));
                    MTX_Concat43(&g_scratch_mtx, &body_mdl->data.transforms[PLY_BONE_SPINE], &g_scratch_mtx);
                    ((VtableShape*)((char*)&m_models.m_anm_model2))
                            ->render_from_root(&g_scratch_mtx, &m_scale);
                } else {
                    m_models.m_anm_model2.render_from_root(
                            (u32)&body_mdl->data.transforms[PLY_BONE_HEAD], &m_scale
                    );
                }
            }
        } else {
            m_models.m_anm_model1.apply_opacity(m_opacity, 0);
            m_models.m_anm_model1.render(&m_scale);
        }
        index = get_head_model_id(m_body_model_id, 1);
        {
            dExtSimpleModel_c* mdl4 = m_models.m_head_models[index];
            if (mdl4 != 0 && index != PLY_HEAD_MODEL_METAL && index != PLY_HEAD_MODEL_BALLOON) {
                mdl4->apply_opacity(m_opacity, 0);
                {
                    if (IsVsMode()) {
                        if (create_param == PLAYER_CHAR_YOSHI) {
                            int* cursor = (int*)(int)&m_models.m_head_models[index]->data;
                            BMDFile* hdr = (BMDFile*)cursor[0];
                            BMDMaterial* rec = (BMDMaterial*)cursor[1];
                            u32 i2;
                            for (i2 = 0; i2 < hdr->num_materials; i2++) {
                                rec->tex_image_param = m_vs_yoshi_material_param;
                                rec++;
                            }
                        }
                    }
                }
                if (index == PLAYER_MODEL_INDEX_YOSHI) {
                    m_models.m_head_models[index]->dExtSimpleModel_c::render(&m_scale);
                } else {
                    Mat4x3* dst = m_models.m_head_models[index]->data.transforms;
                    Mat4x3* src = &body_mdl->data.transforms[PLY_BONE_HEAD];
                    *dst = *src;
                    ((VtableShape*)(char*)m_models.m_head_models[index])->render(&m_scale);
                }
                if (create_param == PLAYER_CHAR_LUIGI) {
                    m_models.m_tex_seq_player[1].refresh_frame(m_models.m_head_models[1]->data);
                    m_models.m_tex_seq_player[1].curr_frame = m_player_tex_frame << 12;
                }
                if (is_changing_cap() == 0) {
                    m_models.m_tex_seq_body[m_body_model_id].refresh_frame(m_models.m_head_models[index]->data);
                }
                player_render_mirror_reflection(
                        (dExtSimpleModel_c*)(char*)m_models.m_head_models[index], &m_scale, m_opacity
                );
                if (has_sleep_bubble()) {
                    m_models.m_sleep_bubble_model->render(&m_sleep_bubble_scale);
                }
            }
        }
    }
    return 1;
}

extern "C" void player_render_mirror_reflection(dExtSimpleModel_c* obj, FxVec3* vec, unsigned int opacity)
{
    extern Mat4x3 g_scratch_mtx;
    void MTX_Scale43_Veneer(void* m, int sx, int sy, int sz);
    void MTX_Concat33(const Mat4x3* a, const Mat4x3* b, Mat4x3* ab);
    int ip = (g_current_sublevel == SUBLEVEL_EX_LUIGI);

    if (!ip) {
        if (g_current_sublevel != SUBLEVEL_CASTLE_2F)
            return;
        if (g_current_area_id != 3)
            return;
    }

    if (ip) {
        int ok;
        if (g_mirror_luigi_fade == 0 || (g_mirror_luigi_fade_dither & 0x20000) != 0)
            ok = 1;
        else
            ok = 0;
        if (!ok)
            return;
    }

    Mat4x3 saved;
    Mat4x3* src = &obj->mat4x3;
    saved = *src;

    int mirror_x;
    if (ip)
        mirror_x = 0;
    else
        mirror_x = 0x1086000;
    int t = mirror_x >> 3;
    t <<= 1;
    int difference = t - src->t.x;
    src->t.x = difference;

    MTX_Scale43_Veneer(&g_scratch_mtx, -0x1000, 0x1000, 0x1000);
    MTX_Concat33(src, &g_scratch_mtx, src);

    obj->clear_material_flags(0x80);
    obj->set_material_flags(0x40);
    obj->dExtSimpleModel_c::render(vec);
    obj->apply_opacity(opacity, 0);
    obj->set_material_flags(0x80);
    obj->clear_material_flags(0x40);

    *src = saved;
}

int daPly_c::update_grabbed_pose()
{
    extern Mat4x3 g_scratch_mtx;
    ShortVec3 angs;
    FxVec3 v;
    FxVec3 tgt;
    daPly_c* cursor;
    unsigned int n;
    char* m;

    if (m_grabbed_by_actor == 0)
        return 0;
    if (m_grabbed_by_actor->m_carry_matrix == 0)
        return 0;

    v.x = 0;
    v.y = 0;
    v.z = 0;
    g_scratch_mtx = *m_grabbed_by_actor->m_carry_matrix;
    cursor = (daPly_c*)m_grabbed_by_actor;
    if (is_player_actor(cursor)) {
        if (!is_holding_object(cursor))
            return 0;
        if (!is_flag_set(this, ACTOR_FLAG_CARRIED))
            return 0;
        if ((unsigned int)(((int)cursor->m_char_file_base >> 2) - 0x6c) <= 1) {
            tgt.x = -FX32_CONST(3);
            tgt.y = -FX32_ONE;
            tgt.z = -FX32_CONST(4);
            angs.x = -DEG(45);
            angs.y = -DEG(22.5);
            angs.z = -DEG(22.5);
        } else {
            tgt.x = 0;
            tgt.y = -FX32_CONST(3);
            tgt.z = -FX32_CONST(4);
            angs.x = DEG(22.5);
            angs.y = DEG(157.5);
            angs.z = 0;
        }
        approach_linear(m_state_target.x, tgt.x, FX32_CONST(0.25));
        approach_linear(m_state_target.y, tgt.y, FX32_CONST(0.25));
        approach_linear(m_state_target.z, tgt.z, FX32_CONST(0.25));
        approach_angle(&m_angle.x, angs.x, 0x10, DEG(22.5), DEG(1.40625));
        approach_angle(&m_angle.y, angs.y, 0x10, DEG(22.5), DEG(1.40625));
        approach_angle(&m_angle.z, angs.z, 0x10, DEG(22.5), DEG(1.40625));
        matrix4_x3_apply_in_place_to_translation(
                &g_scratch_mtx, m_state_target.x, m_state_target.y, m_state_target.z
        );
        matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
        matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, m_angle.z);
    } else {
        if (is_actor_id(cursor, da_ply_actor_bombking)) {
            matrix4_x3_apply_in_place_to_translation(
                    &g_scratch_mtx, FX32_CONST(5.5), -FX32_CONST(6.5), -FX32_CONST(2)
            );
            matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, DEG(84.996), DEG(5), -DEG(109.995));
        } else {
            matrix4_x3_apply_in_place_to_translation(
                    &g_scratch_mtx, FX32_CONST(5.5), FX32_CONST(5), FX32_CONST(11)
            );
            matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, -DEG(8.4375), -DEG(53.4375), 0);
        }
    }
    m_shadow_matrix = g_scratch_mtx;
    v.x = g_scratch_mtx.t.x;
    v.y = g_scratch_mtx.t.y;
    v.z = g_scratch_mtx.t.z;
    m_pos.x = v.x << 3;
    m_pos.y = v.y << 3;
    m_pos.z = v.z << 3;
    m_prev_angle.y = m_grabbed_by_actor->m_angle.y;
    n = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    m = (char*)m_models.m_body_models[n];
    ((dExtSimpleModel_c*)m)->mat4x3 = g_scratch_mtx;
    m_models.m_anm_model2.mat4x3 = g_scratch_mtx;
    n = get_head_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    if (n != PLY_HEAD_MODEL_METAL && n != PLY_HEAD_MODEL_BALLOON) {
        m = (char*)m_models.m_head_models[n];
        if (m != 0) {
            ((dExtSimpleModel_c*)m)->mat4x3 = g_scratch_mtx;
        }
    }
    return 1;
}

void daPly_c::get_shadow_size(int* depth, int* radius)
{
    int v;
    int m;
    *depth = (m_model_offset_y + (m_pos.y - m_sink_depth) + FX32_CONST(15)) - m_ground_y;
    if (m_is_balloon != 0)
        *depth -= FX32_CONST(112);
    if (*depth <= FX32_CONST(1))
        *depth = FX32_CONST(1);
    m = FX32_CONST(100);
    if (m_is_mega != 0) {
        m = m_scale.y * 100;
    } else if (m_is_balloon != 0) {
        m = FX32_CONST(200);
    }
    v = FX_MUL(*depth, FX32_CONST(0.09375));
    *radius = m - v;
    if (*radius < FX32_CONST(10))
        *radius = FX32_CONST(10);
    *depth += FX32_CONST(40);
}

void daPly_c::update_player_matrices()
{
    extern union Mat4x3 g_scratch_mtx;
    int depth, radius;

    if (update_grabbed_pose() == 0) {
        int y = m_model_offset_y + (m_pos.y - m_sink_depth) + FX32_CONST(15);
        if (m_is_balloon != 0)
            y -= FX32_CONST(112);
        matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x >> 3, y >> 3, m_pos.z >> 3);
        m_shadow_matrix = g_scratch_mtx;

        {
            FxVec3 output;
            FxVec3 src;
            int offset_z = m_model_offset_z;
            src.y = m_model_offset_y - m_sink_depth;
            src.z = offset_z;
            src.x = 0;
            vec3_rotate_y_and_translate(&output, &m_pos, m_angle.y, &src);
            matrix4_x3_from_translation(&g_scratch_mtx, output.x >> 3, output.y >> 3, output.z >> 3);
        }

        matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
        matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, m_angle.z);

        if (m_is_balloon == 0) {
            int bodyID = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
            m_models.m_body_models[bodyID]->mat4x3 = g_scratch_mtx;
            m_models.m_anm_model2.mat4x3 = g_scratch_mtx;
        } else {
            m_models.m_anm_model1.mat4x3 = g_scratch_mtx;
        }

        {
            int head_model = get_head_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
            if (head_model != PLY_HEAD_MODEL_METAL && head_model != PLY_HEAD_MODEL_BALLOON) {
                dExtSimpleModel_c* q = m_models.m_head_models[head_model];
                if (q != 0) {
                    q->mat4x3 = g_scratch_mtx;
                }
            }
        }

        if (has_sleep_bubble() != 0) {
            int z = FX_MUL(m_sleep_bubble_scale.z, FX32_CONST(2.25)) + FX32_CONST(12.0);
            matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, FX32_CONST(7), z);
            m_models.m_sleep_bubble_model->mat4x3 = g_scratch_mtx;
        }
    }

    get_shadow_size(&depth, &radius);

    if ((m_opacity | m_is_vanish) == 0)
        m_hide_shadow = 1;

    if (m_mesh_clsn.is_on_ground() != 0) {
        dBgPi* fr = m_mesh_clsn.get_floor_result();
        if (fr->get_clsn_id() != -1) {
            void* a = dActor_c::find_with_id(fr->get_clsn_id());
            if (a != 0) {
                if (is_actor_id((dActor_c*)a, da_ply_actor_dosun)) {
                    depth += FX32_CONST(60);
                }
            }
        }
    }

    if (m_hide_shadow != 0)
        return;

    drop_shadow_rad_height(m_shadow_model, m_shadow_matrix, radius, depth, PLY_SHADOW_ALPHA);
}

void daPly_c::update_bone_matrices()
{
    extern Mat4x3 g_scratch_mtx;
    unsigned int mid;
    dExtAnm2Model_c* comp;
    int idx_value;

    mid = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    comp = m_models.m_body_models[mid];
    comp->update_bones_only();

    update_bone_rotations();

    mid = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    comp = m_models.m_body_models[mid];
    comp->data.update_verts_using_bones();

    idx_value = get_head_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);

    if (idx_value == PLAYER_MODEL_INDEX_YOSHI) {
        comp = m_models.m_body_models[get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0)];
        m_models.m_head_models[idx_value]->pose_from_root(comp->data.transforms[PLY_BONE_HEAD]);
    }

    {
        if (is_holding_object(this)) {
            mid = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
            comp = m_models.m_body_models[mid];
            g_scratch_mtx = comp->mat4x3;

            mid = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
            comp = m_models.m_body_models[mid];
            MTX_Concat43(&comp->data.transforms[14], &g_scratch_mtx, &g_scratch_mtx);

            m_held_obj_matrix = g_scratch_mtx;
            m_carry_matrix = &m_held_obj_matrix;
        }
    }

    mid = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    comp = m_models.m_body_models[mid];
    g_scratch_mtx = comp->mat4x3;

    mid = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    comp = m_models.m_body_models[mid];
    MTX_Concat43(&comp->data.transforms[PLY_BONE_HEAD], &g_scratch_mtx, &g_scratch_mtx);

    m_head_matrix = g_scratch_mtx;
}

dExtAnm2Model_c* daPly_c::get_body_model()
{
    int id = get_body_model_id(m_body_model_id, 1);
    return m_models.m_body_models[id];
}

int daPly_c::update_carry_hand_pose()
{
    int id;
    id = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    m_models.m_body_models[id]->release_bone_to_main_anim(PLY_BONE_SPINE);
    if (!is_holding_object(this))
        return 0;
    if (is_anim(PLAYER_ANIM_CARRY_THROW) || is_anim(PLAYER_ANIM_CARRY_START)
        || is_anim(PLAYER_ANIM_CARRY_WAIT) || is_anim(PLAYER_ANIM_CARRY_LOST)
        || is_anim(PLAYER_ANIM_N_CARRY_PUT) || is_anim(PLAYER_ANIM_N_CARRY_WAIT)
        || is_anim(PLAYER_ANIM_N_CARRY_LOST) || is_anim(PLAYER_ANIM_Y_EAT_OUT)
        || is_anim(PLAYER_ANIM_Y_EAT_SUCCESS) || is_anim(PLAYER_ANIM_Y_EAT)
        || is_anim(PLAYER_ANIM_H_CARRY_THROW) || is_anim(PLAYER_ANIM_H_CARRY_START)
        || is_anim(PLAYER_ANIM_H_CARRY_WAIT) || is_anim(PLAYER_ANIM_H_CARRY_WALK)
        || is_anim(PLAYER_ANIM_SLPBK) || is_anim(PLAYER_ANIM_MONKEY_START)
        || is_anim(PLAYER_ANIM_MONKEY_WAIT_R) || is_anim(PLAYER_ANIM_P_KOOPA_HOLD)
        || is_anim(PLAYER_ANIM_P_KOOPA_H_WAIT) || is_anim(PLAYER_ANIM_SWIM_CARRY)
        || is_anim(PLAYER_ANIM_PADDLE_CARRY))
        return 0;
    id = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    m_models.m_body_models[id]->pose_bone_from_other_anim(PLY_BONE_SPINE);
    return 1;
}

void daPly_c::prepare_draw()
{
    u8 was_balloon;
    u8 was_metal;
    u8 was_vanish;
    u8 had_wings;

    update_character_change();

    was_balloon = m_is_balloon;
    was_metal = m_is_metal;
    was_vanish = m_is_vanish;
    had_wings = m_has_wings;

    m_powerup_blink_on = 0;
    if (m_powerup_timer < POWERUP_BLINK_FRAMES) {
        m_powerup_blink_on = (u8)(m_powerup_timer & 1);
        if (m_powerup_blink_on == 0) {
            if (m_has_wings == 1 || m_is_vanish != 0) {
                m_is_vanish = 0;
                m_has_wings = m_is_vanish;
            }
            if (m_is_metal != 0) {
                u32 v;
                u32 id;
                dExtAnm2Model_c* dst;
                dExtAnm2Model_c* src;
                SharedFileRef* pool_entry;
                char* cursor;

                m_is_metal = 0;
                v = create_param;
                id = get_body_model_id((u8)v, 0);
                dst = m_models.m_body_models[id];
                src = m_models.m_body_models[PLY_BODY_MODEL_METAL];
                pool_entry = g_player_anim_files[m_char_file_base + v];
                cursor = (char*)pool_entry->file_ptr;
                dst->copy_state_from(*src, cursor, 0);
            }
        }
    }

    if (m_balloon_timer < POWERUP_BLINK_FRAMES) {
        if (m_is_balloon != 0) {
            m_is_balloon = (u8)(m_balloon_timer & 1);
            m_hide_shadow = 0;
            if (m_is_balloon == 0) {
                m_opacity = 0;
            } else {
                m_opacity = PLAYER_OPACITY_MAX;
            }
        }
    }

    update_player_matrices();
    update_carry_hand_pose();
    update_bone_matrices();

    m_body_model_id = (u8)create_param;
    m_drawn_is_balloon = m_is_balloon;
    m_drawn_is_metal = m_is_metal;
    m_player_tex_frame = m_is_vanish;
    m_drawn_has_wings = m_has_wings;
    m_drawn_has_no_cap = (u8)has_no_cap();

    m_is_balloon = was_balloon;
    m_is_metal = was_metal;
    m_is_vanish = was_vanish;
    m_has_wings = had_wings;
}

#define LAU(cursor) (cursor)

int daPly_c::behavior()
{
    struct C3;
    typedef int (C3::*PMF)();
    struct DebugSettingsView {
        char pad[0x26c];
        s32 force_ledge_hang;
    };
    extern DebugSettingsView g_debug_settings;
    extern s16 g_controller_inputs_ang;
    s32 scale;
    s32 mesh_scale;
    s32 size;
    s32 mul;
    s32 fall_flag;
    FxVec3 v0;
    FxVec3 v1;

    if (IsVsMode() && g_session_slot_present[m_player_no] == 0)
        return 1;

    scale = FX32_CONST(1.0);
    mesh_scale = scale;
    if (m_is_mega != 0) {
        scale = FX32_CONST(3.0);
        mesh_scale = 0x4200;
    } else if (m_is_balloon != 0) {
        scale = FX32_CONST(1.25);
        mesh_scale = FX32_CONST(2);
    }
    size = FX_MUL(mesh_scale, FX32_CONST(50));
    m_mesh_clsn.set_radius(size);
    m_mesh_clsn.set_height(size);
    md_cc_ac_pos_c.radius = scale * 0x28;
    mul = 0x96;
    if (is_state(st_crouch) || is_state(st_crawl) || is_state(st_butt_slide) || is_state(st_stomach_slide)
        || is_state(st_dive) || is_state(st_sweep_kick) || is_state(st_slide_kick)) {
        mul = 0x5a;
    }
    md_cc_ac_pos_c.height = mul * scale;

    if (m_is_mega != 0)
        md_cc_ac_pos_c.flags |= DCC_MEGA_CHARACTER;
    else
        md_cc_ac_pos_c.flags &= ~DCC_MEGA_CHARACTER;

    if (g_session_state == SESSION_NONE && !is_kuppa_script_running())
        g_active_player_slot = 0;
    else
        g_active_player_slot = m_player_no;

    if (update_event() != 0)
        return 1;

    dec_if_above0_short(&m_state_timer);
    dec_if_above0_short(&m_state_wait_timer);
    dec_if_above0_short(&m_invincible_timer);
    dec_if_above0_short(&m_jump_combo_timer);
    dec_if_above0_short(&m_punch_kick_cooldown);
    dec_if_above0_short(&m_stick_grace_timer);
    dec_if_above0_short(&m_crouch_timer);
    dec_if_above0_short(&m_scale_anim_timer);
    dec_if_above0_short(&m_hold_heavy_timer);
    dec_if_above0_short(&m_climb_cooldown);
    dec_if_above0_short(&m_walk_timer);
    dec_if_above0_short(&m_water_run_timer);
    dec_if_above0_short(&m_quicksand_run_timer);
    dec_if_above0_short(&m_quicksand_jump_timer);
    dec_if_above0_short(&m_teleport_timer);

    if (m_teleport_timer == 1)
        g_show_touch_screen_arrows = 0;

    if (m_is_control_disabled == 0) {
        dec_if_above0_short(&m_balloon_timer);
        if (dec_if_above0_short(&m_fire_timer) == 0)
            end_fire();
        if (dec_if_above0_short(&m_powerup_timer) == 0) {
            end_wings();
            end_vanish();
            end_metal();
        }
        if (dec_if_above0_short(&m_mega_timer) == 0)
            end_mega();

        if (m_prev_area_id != m_area_id) {
            m_prev_area_id = m_area_id;
            m_mouth_hold_timer = 0;
        }
        if (dec_if_above0_short(&m_mouth_hold_timer) == 0 && m_obj_in_mouth != 0)
            release_mouthful();
    }

    {
        s16 ang = m_desired_angle_y;
        m_prev_desired_angle_y = ang;
        m_desired_angle_y = g_controller_inputs[g_active_player_slot].ang;
        if (g_session_state == SESSION_NONE) {
            s16 add = get_angle_to_camera(0);
            s16* cursor = &m_desired_angle_y;
            *cursor = (s16)(*cursor + add);
        } else {
            s16 add = get_angle_to_camera(m_player_no);
            s16* cursor = &m_desired_angle_y;
            *cursor = (s16)(*cursor + add);
        }
    }

    check_warp_request();
    update_camera_mode();
    try_become_fire_yoshi();

    {
        daPly_c::MachineState* st = m_state;
        if (st->m_main != 0)
            (this->*(st->m_main))();
    }

    if ((u16)(m_state_flags & PLAYER_SF_ANIM_CHANGED) != 0) {
        this->change_state(st_respawn);
        m_state_flags &= ~PLAYER_SF_ANIM_CHANGED;
    }

    if (m_is_no_control != 0)
        fall_flag = 1;
    else
        fall_flag = 0;
    if (g_current_sublevel == SUBLEVEL_HABATAKE && is_state(st_level_enter) != 0)
        fall_flag = 0;

    if (m_is_airborne == 0 || fall_flag != 0 || m_peak_y < m_pos.y)
        m_peak_y = m_pos.y;

    if (m_is_airborne == 0 && m_is_fall_screaming != 0) {
        Audio::play_char_voice(m_character, NCS_SE_VO_STOP, m_cam_space_pos);
        m_is_fall_screaming = 0;
    }
    if (m_is_airborne != 0 && m_is_fall_screaming == 0 && is_state(st_spin) == 0
        && (m_peak_y - m_pos.y) > FX32_CONST(1150)) {
        m_is_fall_screaming = 1;
        Audio::play_char_voice(m_character, NCS_SE_VO_FALL, m_cam_space_pos);
    }

    if (m_is_in_shallow_water != 0 && m_is_underwater == 0 && m_is_airborne == 0)
        spawn_water_surface_effect(m_horz_speed);

    m_pre_clsn_angle_y = m_angle.y;
    m_state_flags &= ~(PLAYER_SF_RELEASE_NO_CONTROL | PLAYER_SF_TALK_PENDING);

    if (m_has_wings != 0)
        m_models.m_anm_model2.advance();

    m_pre_clsn_pos = m_pos;
    update_pos_with_surface_forces(&md_cc_ac_pos_c);
    update_yoshi_trail();

    {
        s32* cursor = (s32*)LAU((int)&v0);
        s32 z = 0;
        cursor[0] = z;
        cursor[1] = z;
        {
            daPly_c::MachineState* st = &st_ledge_hang;
            cursor[2] = z;
            if (is_state(*st) != 0) {
                if (m_is_mega != 0) {
                    s32 t = FX32_CONST(300);
                    v0.y = -t;
                } else {
                    s32 t = FX32_CONST(100);
                    v0.y = -t;
                }
            } else if (is_state(st_headstand) != 0) {
                v0.y = FX32_CONST(100);
            }
        }
    }
    v1.x = v0.x;
    v1.y = v0.y;
    v1.z = v0.z;
    md_cc_ac_pos_c.set_pos_relative_to_actor(v1);
    update_ground_collision();

    if (m_is_in_shallow_water != 0)
        m_ground_sound_type = GROUND_SOUND_WATER;

    if (g_debug_settings.force_ledge_hang != 0) {
        g_debug_settings.force_ledge_hang = 0;
        this->change_state(st_fall);
        m_state_step = 0;
        this->change_state(*reinterpret_cast<daPly_c::MachineState*>(&st_ledge_hang));
    }

    refresh_scale_anim();
    update_player_contact();

    {
        u16 t = m_invincible_timer;
        if (t != 0) {
            if (t == 1)
                md_cc_ac_pos_c.vuln_flags |= 0x10000000;
            else
                md_cc_ac_pos_c.vuln_flags &= ~0x10000000;
        }
    }

    md_cc_ac_pos_c.clear();
    if (m_is_body_clsn_enabled != 0)
        md_cc_ac_pos_c.refresh_frame();

    if (g_session_state == SESSION_NONE)
        g_active_player_slot = 0;
    else
        g_active_player_slot = g_local_player_id;

    prepare_draw();

    {
        s32 mesh_scale = m_tongue_hit_dist;
        if (mesh_scale != 0) {
            u8 ch = m_use_alt_body_model;
            Mat4x3* t4 = &m_models.m_head_models[(ch << 2) + 3]->data.transforms[3];
            if (mesh_scale < 0)
                mesh_scale = -mesh_scale;
            t4->t.z = mesh_scale >> 3;
        }
    }

    g_carried_yoshi_egg_params = 0;
    if (create_param == PLAYER_CHAR_YOSHI) {
        void* cursor = m_held_obj_queue[0];
        if (cursor != 0)
            g_carried_yoshi_egg_params = ((daYegg_c*)cursor)->m_param_high;
    }

    return 1;
}

#undef LAU

s32 daPly_c::init_resources()
{
    extern void d_bg_ch_actr_set_wall_rejection_half_extent(int* cursor, int a);
    void load_silver_star_and_number(void);
    void set_cap_held_by_toad(void);
    int start_with_far_camera(void);
    extern s8 g_star_select_picked_character;
    extern u8 g_prev_return_state;
    FxVec3 pos;
    unsigned int a, b;
    u8 n8;
    u8 sub;
    int changed;
    int index;
    unsigned int u;
    u8 egg_params;
    u8 cur;
    int td, tx, tz;

    a = create_param;
    m_player_no = (a >> PLAYER_ID_SHIFT) & 3;
    n8 = a >> 8;
    b = create_param;
    sub = (b >> PLAYER_SUB_SHIFT) & 7;
    m_character = b & 7;
    pad_6da[0] = sub;
    changed = 0;
    if (!IsVsMode()) {
        if (sublevel_to_level(g_current_sublevel) == COURSE_CASTLE) {
            g_carried_yoshi_egg_params = 0;
            cur = m_character;
            if (sub != cur) {
                g_star_select_picked_character = -1;
                sub = cur;
                g_player_characters[m_player_no] = m_character;
                changed = 1;
            }
        }
        if (g_star_select_picked_character >= 0)
            sub = m_character;
    }
    create_param = sub;
    if (!is_castle_fall_cutscene_running()
        && (IsVsMode() || (g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) != 0
            || is_kuppa_script_running())) {
        if (m_player_no == g_local_player_id) {
            play_character_sound();
            load_character_voices();
        }
    }
    load_models_and_anims();
    if (changed != 0)
        start_cap_change();
    m_trail_pos = da_ply_alloc_trail_positions();
    m_trail_flags = (u8*)::operator new[](0x32);
    m_held_obj_queue = (dActor_c**)::operator new[](HELD_OBJ_QUEUE_SIZE * sizeof(dActor_c*));
    __builtin__clear((void*)m_held_obj_queue, HELD_OBJ_QUEUE_SIZE * sizeof(dActor_c*));
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    init_body_clsn();
    m_mesh_clsn.init(this, FX32_CONST(50.0), FX32_CONST(50.0), &m_prev_angle, &m_angle);
    d_bg_ch_actr_set_wall_rejection_half_extent((int*)&m_mesh_clsn, FX32_CONST(40));
    m_terminal_velocity = -FX32_CONST(75);
    m_spawn_pos = m_pos;
    m_spawn_angle_y = m_angle.y;
    m_ground_y = PLY_NO_FLOOR_Y;
    m_water_surface_y = PLY_NO_FLOOR_Y;
    m_toxic_surface_y = PLY_NO_FLOOR_Y;
    m_opacity = PLAYER_OPACITY_MAX;
    m_floor_path_id = 0xff;
    m_prev_area_id = m_area_id;
    egg_params = g_carried_yoshi_egg_params;
    if (egg_params != 0) {
        if (create_param == PLAYER_CHAR_YOSHI) {
            m_egg_params = egg_params;
            spawn_egg();
            if ((egg_params & 0x80) != 0) {
                if ((m_loaded_resource_flags & PLAYER_RES_SILVER_STARS) == 0) {
                    load_silver_star_and_number();
                    m_loaded_resource_flags |= PLAYER_RES_SILVER_STARS;
                }
            }
        }
    }
    g_carried_yoshi_egg_params = 0;
    if (g_prev_return_state == 1) {
        if (SaveImage::has_player_lost_cap() != 0)
            set_cap_held_by_toad();
    }
    start_level_entry(n8);
    dBgCh_Gnd rc;
    tz = m_pos.z;
    tx = m_pos.x;
    td = g_level_max_y;
    pos.x = tx;
    pos.y = td;
    pos.z = tz;
    rc.m_probe_height = td * 2;
    rc.set_obj_and_pos(pos, this);
    rc.start_detecting_water();
    if (g_current_sublevel == SUBLEVEL_PEACH_SLIDER) {
        g_return_sublevel = SUBLEVEL_CASTLE_1F;
        g_return_entrance_id = 0xe;
    }
    if (start_with_far_camera() != 0)
        m_use_far_camera = 1;
    m_peak_y = m_pos.y;
    return 1;
}

void daPly_c::load_models_and_anims()
{
    extern s8 g_num_stage_stars[];
    extern AnimationFileRef g_y_head_eat_out_animation_file;
    extern AnimationFileRef g_y_head_eat_animation_file;
    extern AnimationFileRef g_b_mario_start_animation_file;
    s32 index;
    s32 j;
    s32 bodyId;
    void* ma;
    void* cursor;
    s32 n;
    s32 k;
    s32 outer;
    dExtAnmTexPat_c* texseq;
    SharedFileRef* entry;

    dExtFrameCtrl_c::load_file(g_carry_pose_animation_file);
    dExtFrameCtrl_c::load_file(g_w_carry_pose_animation_file);
    dExtFrameCtrl_c::load_file(g_y_head_eat_out_animation_file);
    dExtFrameCtrl_c::load_file(g_y_head_eat_fail_animation_file);
    dExtFrameCtrl_c::load_file(g_y_head_eat_success_animation_file);
    dExtFrameCtrl_c::load_file(g_y_head_eat_animation_file);
    dExtFrameCtrl_c::load_file(g_wing_flutter_animation_file);

    if (g_num_stage_stars[m_player_no] != 0) {
        load_silver_star_and_number();
        m_loaded_resource_flags |= PLAYER_RES_SILVER_STARS;
    }

    {
        s32 b = create_param;
        s32 a = m_character;
        if (a != b) {
            switch (b) {
                case PLAYER_CHAR_MARIO:
                    dExtSimpleModel_c::load_file(g_mario_cap_model_file);
                    m_loaded_resource_flags |= PLAYER_RES_MARIO_CAP;
                    break;
                case PLAYER_CHAR_LUIGI:
                    dExtSimpleModel_c::load_file(g_luigi_cap_model_file);
                    m_loaded_resource_flags |= PLAYER_RES_LUIGI_CAP;
                    break;
                case PLAYER_CHAR_WARIO:
                    dExtSimpleModel_c::load_file(g_wario_cap_model_file);
                    m_loaded_resource_flags |= PLAYER_RES_WARIO_CAP;
                    break;
            }
        }
    }

    dExtAnmTexPat_c::load_file(g_tx_wait_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_tx_sdown_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_tx_bkdwn_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_tx_jfdwn_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_tx_firejmp_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_tx_fjpend_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_l_tx_wait_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_l_tx_sdown_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_l_tx_bkdwn_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_l_tx_jfdwn_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_l_tx_firejmp_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_l_tx_fjpend_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_w_tx_wait_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_w_tx_sdown_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_w_tx_bkdwn_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_w_tx_jfdwn_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_w_tx_firejmp_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_w_tx_fjpend_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_y_tx_wait_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_y_tx_sdown_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_y_tx_bkdwn_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_y_tx_jfdwn_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_y_tx_firejmp_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_y_tx_fjpend_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_l_tx_bodytrans_tex_seq_file);
    dExtAnmTexPat_c::load_file(g_l_tx_headtrans_tex_seq_file);

    if (!IsVsMode()) {
        dExtFrameCtrl_c::load_file(g_b_mario_start_animation_file);
        dExtSimpleModel_c::load_file(g_number_model_file);
        dExtSimpleModel_c::load_file(g_big1_up_number_model_file);
        dExtFrameCtrl_c::load_file(g_n_carry_pose_animation_file);
        dExtAnmTexPat_c::load_file(g_tx_gas_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_tx_damage_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_tx_damage_start_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_tx_sleep_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_tx_sleep_start_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_tx_sleep_end_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_tx_sleep_to_lie_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_tx_lie_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_tx_lie_end_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_tx_return_down_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_tx_ed_kiss_to_pose_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_tx_ed_kiss_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_l_tx_gas_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_l_tx_damage_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_l_tx_damage_start_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_l_tx_sleep_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_l_tx_sleep_start_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_l_tx_sleep_end_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_l_tx_sleep_to_lie_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_l_tx_lie_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_l_tx_lie_end_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_l_tx_return_down_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_l_tx_ed_amazed_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_w_tx_gas_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_w_tx_damage_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_w_tx_damage_start_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_w_tx_sleep_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_w_tx_sleep_start_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_w_tx_sleep_end_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_w_tx_sleep_to_lie_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_w_tx_lie_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_w_tx_lie_end_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_w_tx_return_down_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_w_tx_ed_amazed_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_y_tx_gas_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_y_tx_damage_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_y_tx_damage_start_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_y_tx_sleep_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_y_tx_sleep_start_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_y_tx_sleep_end_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_y_tx_sleep_to_lie_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_y_tx_lie_wait_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_y_tx_lie_end_tex_seq_file);
        dExtAnmTexPat_c::load_file(g_y_tx_return_down_tex_seq_file);
    }

    if (!IsVsMode()) {
        m_char_file_base = 0;
    } else {
        m_char_file_base = PLAYER_ANIM_E_SHOCK * PLAYER_ANIM_FILES_PER_ANIM;
        load_vs_anim_files();
    }

    dExtFrameCtrl_c::load_file(*g_player_anim_files[m_char_file_base]);

    index = 0;
    do {
        m_models.m_body_models[index] = new dExtAnm2Model_c;
        m_models.m_body_models[index]->set_file(dExtSimpleModel_c::load_file(*s_body_model_files[index]), 1, 1);
        m_models.m_body_models[index]->set_other_anim(
                (BCAFile*)g_player_anim_files[index + PLAYER_ANIM_CARRY_POSE * PLAYER_ANIM_FILES_PER_ANIM]
                        ->file_ptr,
                0,
                FX32_ONE,
                0
        );
        m_models.m_body_tex_params[index] = player_save_tex_image_params(m_models.m_body_models[index]);
        index++;
    } while (index < PLAYER_MODEL_SETS);

    reset_head_and_spine_rot();

    index = 0;
    do {
        if (index == PLAYER_MODEL_INDEX_YOSHI) {
            m_models.m_head_models[index] = new dExtAnmModel_c;
            m_models.m_head_models[index]->set_file(
                    dExtSimpleModel_c::load_file(*s_head_cap_model_files[index]), 1, 1
            );
            ((dExtAnmModel_c*)m_models.m_head_models[index])
                    ->set_anim(
                            (BCAFile*)g_y_head_eat_animation_file.file_ptr, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0
                    );
        } else {
            m_models.m_head_models[index] = new dExtSimpleModel_c;
            m_models.m_head_models[index]->set_file(
                    dExtSimpleModel_c::load_file(*s_head_cap_model_files[index]), 1, 1
            );
        }
        m_models.m_head_tex_params[index] = player_save_tex_image_params(m_models.m_head_models[index]);
        index++;
    } while (index < PLAYER_MODEL_SETS);

    j = 0;
    do {
        cursor = new dExtSimpleModel_c;
        {
            s32 idx_value = j + PLAYER_HEAD_NOCAP_BASE;
            m_models.m_head_models[idx_value] = (dExtSimpleModel_c*)cursor;
            m_models.m_head_models[idx_value]->set_file(
                    dExtSimpleModel_c::load_file(*s_head_no_cap_model_files[j]), 1, 1
            );
            m_models.m_head_tex_params[idx_value] = player_save_tex_image_params(m_models.m_head_models[idx_value]);
        }
        j++;
    } while (j < PLAYER_MODEL_SETS);

    if (!IsVsMode()) {
        m_models.m_sleep_bubble_model = new dExtSimpleModel_c;
        m_models.m_sleep_bubble_model->set_file(dExtSimpleModel_c::load_file(g_abuku_model_file), 1, -1);

        if (g_current_sublevel != SUBLEVEL_CASTLE_1F && g_current_sublevel != SUBLEVEL_CASTLE_2F
            && g_current_sublevel != SUBLEVEL_CASTLE_B1) {
            m_loaded_resource_flags |= PLAYER_RES_POWERUP_MODELS;
            m_models.m_body_models[PLY_BODY_MODEL_METAL] = new dExtAnm2Model_c;
            m_models.m_body_models[PLY_BODY_MODEL_METAL]->set_file(
                    dExtSimpleModel_c::load_file(g_wario_metal_model_file), 1, -1
            );
            m_models.m_body_models[PLY_BODY_MODEL_METAL]->set_other_anim(
                    (BCAFile*)g_player_anim_files
                            [PLAYER_ANIM_CARRY_POSE * PLAYER_ANIM_FILES_PER_ANIM + PLAYER_CHAR_WARIO]
                                    ->file_ptr,
                    0,
                    FX32_ONE,
                    0
            );
            m_models.m_anm_model1.set_file(dExtSimpleModel_c::load_file(g_b_mario_all_model_file), 1, 1);
            m_models.m_anm_model1.set_anim(
                    (BCAFile*)g_b_mario_start_animation_file.file_ptr, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0
            );
            m_models.m_anm_model2.set_file(dExtSimpleModel_c::load_file(g_wing_model_file), 1, 1);
            m_models.m_anm_model2.set_anim(
                    (BCAFile*)g_wing_flutter_animation_file.file_ptr, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0
            );
        }
    } else {
        m_models.m_anm_model2.set_file(dExtSimpleModel_c::load_file(g_wing_model_file), 1, 1);
        m_models.m_anm_model2.set_anim(
                (BCAFile*)g_wing_flutter_animation_file.file_ptr, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0
        );
    }

    m_shadow_model.init_cylinder();

    bodyId = get_body_model_id(PLAYER_CHAR_YOSHI, 0);
    ma = m_models.m_body_models[bodyId];
    m_vs_yoshi_material_param = (m_player_no << 1) + ((dExtAnmModel_c*)ma)->data.materials->tex_image_param;

    n = 0;
    if (IsVsMode())
        n = PLAYER_TEXSEQ_VS_FIRST;

    if (n < PLAYER_TEXSEQ_END) {
        outer = n * PLAYER_ANIM_FILES_PER_ANIM;
        do {
            k = 0;
            texseq = m_models.m_tex_seq_body;
            do {
                entry = g_player_tex_seq_files[outer + k];
                dExtAnmTexPat_c::prepare(
                        *(BMDFile*)s_head_cap_model_files[k]->file_ptr, *(BTPFile*)entry->file_ptr
                );
                if (n == PLAYER_TEXSEQ_END - 1) {
                    texseq->set_file(*(BTPFile*)entry->file_ptr, ANIM_LOOP, FX32_ONE, 0);
                }
                k++;
                texseq++;
            } while (k < PLAYER_ANIM_FILES_PER_ANIM);
            n++;
            outer += PLAYER_ANIM_FILES_PER_ANIM;
        } while (n < PLAYER_TEXSEQ_END);
    }

    dExtAnmTexPat_c::prepare(
            *(BMDFile*)g_luigi_model_file.file_ptr, *(BTPFile*)g_l_tx_bodytrans_tex_seq_file.file_ptr
    );
    m_models.m_tex_seq_player[0].set_file(
            *(BTPFile*)g_l_tx_bodytrans_tex_seq_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
    dExtAnmTexPat_c::prepare(
            *(BMDFile*)g_luigi_head_cap_model_file.file_ptr, *(BTPFile*)g_l_tx_headtrans_tex_seq_file.file_ptr
    );
    m_models.m_tex_seq_player[1].set_file(
            *(BTPFile*)g_l_tx_headtrans_tex_seq_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
}

void daPly_c::play_character_sound()
{
    sound_load_voice_group((void*)s_character_sound_groups[m_character & PLAYER_CHAR_INDEX_MASK]);
}

void daPly_c::load_character_voices()
{
    if (IsVsMode())
        return;
    sound_load_group_above_voices((void*)s_character_voice_groups[create_param & PLAYER_CHAR_INDEX_MASK]);
}

void daPly_c::init_body_clsn()
{
    FxVec3 v;
    v.x = s_body_clsn_offset[0];
    v.y = s_body_clsn_offset[1];
    v.z = s_body_clsn_offset[2];
    md_cc_ac_pos_c.init(
            this,
            v,
            FX32_CONST(40),
            FX32_CONST(150),
            DCC_CHAR_BODY | DCC_PLAYER,
            DCC_TOUCH | DCC_PLAYER_INTERACT | DCC_PLAYER | DCC_ENEMY | DCC_COLLECTABLE | DCC_YOSHI_TONGUE
                    | DCC_EXPLOSION | DCC_EGG | DCC_GRAB | DCC_DIVE | DCC_SLIDE_KICK | DCC_BREAKDANCE
                    | DCC_KICK | DCC_PUNCH | DCC_GROUND_POUND | 0x00030800
    );
}

void daPly_c::update_bone_rotations()
{
    ModelJoint* md;
    BMDFile* mp;
    BMDBone* r4p;
    int id;
    FxVec3 d;

    id = get_body_model_id(create_param & PLAYER_PARAM_CHAR_MASK, 0);
    {
        ModelParts* cursor = &m_models.m_body_models[id]->data;
        md = cursor->bones;
        mp = cursor->model_file;
    }
    r4p = mp->bones;

    md[PLY_BONE_SPINE].rot_y += m_spine_rot[1];
    md[PLY_BONE_SPINE].rot_z += m_spine_rot[2];

    {
        int b = m_head_rot_mode;
        if (b == HEAD_ROT_OFF) {
        } else if (b == HEAD_ROT_ADD) {
            md[PLY_BONE_HEAD].rot_x += (u16)m_head_rot[0];
            md[PLY_BONE_HEAD].rot_y += (u16)m_head_rot[1];
            md[PLY_BONE_HEAD].rot_z += (u16)m_head_rot[2];
        } else if (b == HEAD_ROT_SET) {
            md[PLY_BONE_HEAD].rot_x = *m_head_rot;
            md[PLY_BONE_HEAD].rot_y = m_head_rot[1];
            md[PLY_BONE_HEAD].rot_z = m_head_rot[2];
        } else if (b == HEAD_ROT_SET_SWIZZLED) {
            md[PLY_BONE_HEAD].rot_z = (s16)(*m_head_rot + DEG(90));
            md[PLY_BONE_HEAD].rot_y = m_head_rot[1];
            md[PLY_BONE_HEAD].rot_x = m_head_rot[2];
            md[PLY_BONE_SPINE].rot_z = *m_spine_rot;
            md[PLY_BONE_SPINE].rot_x = m_spine_rot[1];
            md[PLY_BONE_SPINE].rot_y = m_spine_rot[2];
        } else if (b == HEAD_ROT_EASE_BACK) {
            approach_linear2(m_head_rot[0], (s16)(md[PLY_BONE_HEAD].rot_z - DEG(90)), DEG(5.625));
            approach_linear2(m_head_rot[1], md[PLY_BONE_HEAD].rot_y, DEG(5.625));
            approach_linear2(m_head_rot[2], md[PLY_BONE_HEAD].rot_x, DEG(5.625));
            md[PLY_BONE_HEAD].rot_z = (s16)(*m_head_rot + DEG(90));
            md[PLY_BONE_HEAD].rot_y = m_head_rot[1];
            md[PLY_BONE_HEAD].rot_x = m_head_rot[2];
        }
    }

    m_head_bone_rot[0] = md[PLY_BONE_HEAD].rot_x;
    m_head_bone_rot[1] = md[PLY_BONE_HEAD].rot_y;
    m_head_bone_rot[2] = md[PLY_BONE_HEAD].rot_z;

    md->trans_x = r4p->trans_x;
    md->trans_y = r4p->trans_y;
    md->trans_z = r4p->trans_z;

    {
        int b = m_root_motion_mode;
        if (b != ROOT_MOTION_OFF) {
            if ((b & 1) == 1) {
                m_state_target.x = md[1].trans_x;
                if (m_root_motion_mode < ROOT_MOTION_WITH_Y_LATCH)
                    m_state_target.y = 0;
                else
                    m_state_target.y = md[1].trans_y;
                m_state_target.z = md[1].trans_z;
                m_state_anchor = m_state_target;
                m_root_motion_mode++;
            } else {
                d.x = (md[1].trans_x - m_state_target.x) << 3;
                if (m_root_motion_mode < ROOT_MOTION_WITH_Y_LATCH)
                    d.y = 0;
                else
                    d.y = (md[1].trans_y - m_state_target.y) << 3;
                d.z = (md[1].trans_z - m_state_target.z) << 3;
                vec3_rotate_y_and_translate(&m_pos, &m_pos, m_angle.y, &d);
                m_state_target.x = md[1].trans_x;
                if (m_root_motion_mode >= ROOT_MOTION_WITH_Y_LATCH)
                    m_state_target.y = md[1].trans_y;
                m_state_target.z = md[1].trans_z;
            }
            md[1].trans_x = 0;
            if (m_root_motion_mode >= ROOT_MOTION_WITH_Y_LATCH)
                md[1].trans_y = 0;
            md[1].trans_z = 0;
        }
    }

    md += 2;
    r4p += 2;
    {
        s16 index = 2;
        if (mp->num_bones > 2) {
            do {
                md->trans_x = r4p->trans_x;
                md->trans_y = r4p->trans_y;
                md->trans_z = r4p->trans_z;
                index = (s16)(index + 1);
                md++;
                r4p++;
            } while ((u32)index < mp->num_bones);
        }
    }
}

void daPly_c::reset_head_and_spine_rot()
{
    m_spine_rot[0] = 0;
    m_spine_rot[1] = 0;
    m_spine_rot[2] = 0;
    m_head_rot[0] = 0;
    m_head_rot[1] = 0;
    m_head_rot[2] = 0;
    m_head_rot_mode = HEAD_ROT_OFF;
}

daPly_c::~daPly_c()
{ }

daPly_c::daPly_c()
{ }

int daPly_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_PLAYER;
}

extern "C" {
extern unsigned short s_rainbow_toon_table[];
void player_rotate_toon_table(void*)
{
    unsigned short* dst = s_rainbow_toon_table;
    unsigned short a = *dst;
    unsigned short b = dst[1];
    unsigned short* src = (unsigned short*)((char*)dst + 4);
    int index;
    for (index = 2; index < 32; index++) {
        *dst++ = *src++;
    }
    dst[0] = a;
    dst[1] = b;
}

static inline int color_lerp(int to, int t, int from_scaled)
{
    return (to * t) + from_scaled;
}

int color_interp(int unused, int from, int to, int t)
{
    int r;
    int g;
    int b;
    int s;
    unsigned int output;
    if (t >= FX32_CONST(1)) {
        return to;
    }
    if (t <= 0) {
        return from;
    }
    s = FX32_CONST(1) - t;
    r = (from & RGB555_R_MASK) * s;
    g = (from & RGB555_G_MASK) * s;
    b = (from & RGB555_B_MASK) * s;
    r = color_lerp(to & RGB555_R_MASK, t, r);
    g = color_lerp(to & RGB555_G_MASK, t, g);
    b = color_lerp(to & RGB555_B_MASK, t, b);
    output = ((r | g) | b) << 4;
    return output >> 0x10;
}
}

extern "C" {
void player_blend_toon_table(void* ramp, int blend)
{
    unsigned short* src = ((blend_color_ramp*)ramp)->base;
    unsigned short* target = s_rainbow_toon_table;
    unsigned short* dst = ((blend_color_ramp*)ramp)->blended;
    int index;
    for (index = 0; index < 32; index++) {
        *dst++ = color_interp((int)ramp, *src++, *target++, blend);
    }
    G3X_SetToonTable(((blend_color_ramp*)ramp)->blended);
}

blend_color_ramp::blend_color_ramp()
{
    unsigned short* dst = base;
    unsigned short* copy = blended;
    int index = 0;
    do {
        unsigned short grey = (index * 0x400) | (index | (index * 0x20));
        *dst++ = grey;
        *copy++ = grey;
        index++;
    } while (index < 32);
    REG_DISP3DCNT &= ~0x3002;
}
}

struct ModelMaterialRes {
    char pad[0x24];
    unsigned int num_materials;
};

struct ModelMaterial {
    char pad[0x1c];
    unsigned int tex_image_param;
    char pad2[0x10];
};
extern "C" {
void player_clear_tex_image_params(void* model)
{
    void** cursor = (void**)((char*)model + 8);
    ModelMaterialRes* res = (ModelMaterialRes*)cursor[0];
    unsigned int n = res->num_materials;
    ModelMaterial* mat = (ModelMaterial*)cursor[1];
    unsigned int index;
    for (index = 0; index < n; index++, mat++)
        mat->tex_image_param = 0;
}

void player_restore_tex_image_params(void* model, int* saved)
{
    void** cursor = (void**)((char*)model + 8);
    ModelMaterialRes* res = (ModelMaterialRes*)cursor[0];
    unsigned int n = res->num_materials;
    ModelMaterial* dst = (ModelMaterial*)cursor[1];
    unsigned int index;
    for (index = 0; index < n; index++, dst++, saved++)
        dst->tex_image_param = *saved;
}

int* player_save_tex_image_params(void* model)
{
    void** pp;
    ModelMaterialRes* res;
    unsigned int count;
    int* output;
    int* cursor;
    ModelMaterial* src;
    unsigned int index;

    pp = (void**)((long long)(int)((char*)model + 8));
    res = (ModelMaterialRes*)pp[0];
    count = res->num_materials;
    output = (int*)::operator new[](count << 2);

    cursor = output;
    src = (ModelMaterial*)pp[1];
    for (index = 0; index < count; index++, src++)
        *cursor++ = src->tex_image_param;
    return output;
}
}

extern "C" {
int s_body_clsn_offset[3];
script_command s_script_commands[14];
unsigned int s_script_commands_ready;
anim_script_step s_anim_script_ed_kiss_wait[1];
}

enum PlayerAsset {
    ASSET_B_MARIO_ALL_BMD = 0x04be,
    ASSET_B_MARIO_BODY_BMD = 0x04bf,
    ASSET_B_MARIO_HEAD_CAP_BMD = 0x04c0,
    ASSET_B_MARIO_START_BCA = 0x04c1,
    ASSET_COLD_WAIT_BCA = 0x04c2,
    ASSET_COLD_WAIT_END_BCA = 0x04c3,
    ASSET_COLD_WAIT_START_BCA = 0x04c4,
    ASSET_DAMAGE_START_BCA = 0x04c5,
    ASSET_DAMAGE_WAIT_BCA = 0x04c6,
    ASSET_DOOR_PULL_BCA = 0x04c7,
    ASSET_DOOR_PUSH_BCA = 0x04c8,
    ASSET_DROWN_DIE_BCA = 0x04c9,
    ASSET_ED_CAP_OFF_BCA = 0x04ca,
    ASSET_ED_CAP_OFF_WAIT_BCA = 0x04cb,
    ASSET_ED_FLY_BCA = 0x04cc,
    ASSET_ED_FLY_START_BCA = 0x04cd,
    ASSET_ED_KISS_TO_POSE_BCA = 0x04ce,
    ASSET_ED_KISS_WAIT_BCA = 0x04cf,
    ASSET_ED_LOOK_LEFT_BCA = 0x04d0,
    ASSET_ED_LOOK_LEFT_END_BCA = 0x04d1,
    ASSET_ED_LOOK_LEFT_WAIT_BCA = 0x04d2,
    ASSET_ED_NOD_BCA = 0x04d3,
    ASSET_ED_PUTUP_WAIT_BCA = 0x04d4,
    ASSET_ED_WAIT_BCA = 0x04d5,
    ASSET_ED_WAVE_BCA = 0x04d6,
    ASSET_E_DOWN_BCA = 0x04d7,
    ASSET_FALL_DIE_BCA = 0x04d8,
    ASSET_FALL_SAND_BCA = 0x04d9,
    ASSET_FIRST_CHANGE_BCA = 0x04da,
    ASSET_GAS_DIE_BCA = 0x04db,
    ASSET_GAS_WAIT_BCA = 0x04dc,
    ASSET_H_CARRY_START_BCA = 0x04dd,
    ASSET_H_CARRY_THROW_BCA = 0x04de,
    ASSET_H_CARRY_WAIT_BCA = 0x04df,
    ASSET_H_CARRY_WALK_BCA = 0x04e0,
    ASSET_KEY_GET_BCA = 0x04e1,
    ASSET_KEY_OPEN_BCA = 0x04e2,
    ASSET_LIE_END_BCA = 0x04e3,
    ASSET_LIE_WAIT_BCA = 0x04e4,
    ASSET_L_ED_AMAZED_BCA = 0x04e5,
    ASSET_L_ED_CAP_OFF_BCA = 0x04e6,
    ASSET_L_ED_CAP_OFF_WAIT_BCA = 0x04e7,
    ASSET_L_ED_LOOKUP_WAIT_BCA = 0x04e8,
    ASSET_L_ED_LOOK_MARIO_BCA = 0x04e9,
    ASSET_L_ED_LOOK_M_WAIT_BCA = 0x04ea,
    ASSET_L_ED_WAIT_BCA = 0x04eb,
    ASSET_L_ENTRY_WAIT_BCA = 0x04ec,
    ASSET_L_ENTRY_WAIT_END_BCA = 0x04ed,
    ASSET_L_FIRST_CHANGE_BCA = 0x04ee,
    ASSET_L_LIE_END_BCA = 0x04ef,
    ASSET_L_LIE_WAIT_BCA = 0x04f0,
    ASSET_L_OP_LOOK_WARIO_BCA = 0x04f1,
    ASSET_L_OP_NOD_BCA = 0x04f2,
    ASSET_L_OP_TURN_BCA = 0x04f3,
    ASSET_L_SLEEP_END_BCA = 0x04f4,
    ASSET_L_SLEEP_START_BCA = 0x04f5,
    ASSET_L_SLEEP_TO_LIE_BCA = 0x04f6,
    ASSET_L_SLEEP_WAIT_BCA = 0x04f7,
    ASSET_L_TX_DAMAGE_START_BTP = 0x04f8,
    ASSET_L_TX_DAMAGE_WAIT_BTP = 0x04f9,
    ASSET_L_TX_ED_AMAZED_BTP = 0x04fa,
    ASSET_L_TX_GAS_WAIT_BTP = 0x04fb,
    ASSET_L_TX_LIE_END_BTP = 0x04fc,
    ASSET_L_TX_LIE_WAIT_BTP = 0x04fd,
    ASSET_L_TX_RETURN_DOWN_BTP = 0x04fe,
    ASSET_L_TX_SLEEP_END_BTP = 0x04ff,
    ASSET_L_TX_SLEEP_START_BTP = 0x0500,
    ASSET_L_TX_SLEEP_TO_LIE_BTP = 0x0501,
    ASSET_L_TX_SLEEP_WAIT_BTP = 0x0502,
    ASSET_M_ENTRY_WAIT_BCA = 0x0503,
    ASSET_M_ENTRY_WAIT_END_BCA = 0x0504,
    ASSET_N_CARRY_LOST_BCA = 0x0505,
    ASSET_N_CARRY_POSE_BCA = 0x0506,
    ASSET_N_CARRY_PUT_BCA = 0x0507,
    ASSET_N_CARRY_START_BCA = 0x0508,
    ASSET_N_CARRY_WAIT_BCA = 0x0509,
    ASSET_N_CARRY_WALK_BCA = 0x050a,
    ASSET_OP_GO_BCA = 0x050b,
    ASSET_OP_WAIT_BCA = 0x050c,
    ASSET_PADDLE_1_BCA = 0x050d,
    ASSET_PADDLE_2_BCA = 0x050e,
    ASSET_PADDLE_CARRY_BCA = 0x050f,
    ASSET_PADDLE_END_BCA = 0x0510,
    ASSET_PUTON_T_CAP_BCA = 0x0511,
    ASSET_P_KOOPA_HOLD_BCA = 0x0512,
    ASSET_P_KOOPA_H_WAIT_BCA = 0x0513,
    ASSET_P_KOOPA_THROW_BCA = 0x0514,
    ASSET_RETURN_DOWN_BCA = 0x0515,
    ASSET_RETURN_NOCAP_BCA = 0x0516,
    ASSET_RETURN_STAR_BCA = 0x0517,
    ASSET_SCALE_UP_BCA = 0x0518,
    ASSET_SDROP_HEAD_BCA = 0x0519,
    ASSET_SDROP_HEAD_END_BCA = 0x051a,
    ASSET_SDROP_HEAD_WAIT_BCA = 0x051b,
    ASSET_SDROP_HIP_BCA = 0x051c,
    ASSET_SDROP_HIP_END_BCA = 0x051d,
    ASSET_SDROP_HIP_WAIT_BCA = 0x051e,
    ASSET_SDROP_LEG_BCA = 0x051f,
    ASSET_SDROP_LEG_END_BCA = 0x0520,
    ASSET_SDROP_LEG_WAIT_BCA = 0x0521,
    ASSET_SDROP_WAIT_BCA = 0x0522,
    ASSET_SDROP_WALK_BCA = 0x0523,
    ASSET_SHF_DIE_BCA = 0x0524,
    ASSET_SHOOT_BCA = 0x0525,
    ASSET_SHOOT_TO_FLY_BCA = 0x0526,
    ASSET_SLEEP_END_BCA = 0x0527,
    ASSET_SLEEP_START_BCA = 0x0528,
    ASSET_SLEEP_TO_LIE_BCA = 0x0529,
    ASSET_SLEEP_WAIT_BCA = 0x052a,
    ASSET_STAR_OPEN_BCA = 0x052b,
    ASSET_SU_HIPAT_BCA = 0x052c,
    ASSET_SU_HIPED_BCA = 0x052d,
    ASSET_SU_HIPSR_BCA = 0x052e,
    ASSET_SU_JUMP_BCA = 0x052f,
    ASSET_SU_JUMP_END_BCA = 0x0530,
    ASSET_SU_RUN_BCA = 0x0531,
    ASSET_SU_WAIT_BCA = 0x0532,
    ASSET_SU_WALK_BCA = 0x0533,
    ASSET_SU_WALK_END_BCA = 0x0534,
    ASSET_SU_WALK_START_BCA = 0x0535,
    ASSET_SWIM_BCA = 0x0536,
    ASSET_SWIM_ATTACK_BCA = 0x0537,
    ASSET_SWIM_CARRY_BCA = 0x0538,
    ASSET_SWIM_DAMAGE_BCA = 0x0539,
    ASSET_SWIM_DIE_BCA = 0x053a,
    ASSET_SWIM_IN_BCA = 0x053b,
    ASSET_SWIM_STAR_GET_BCA = 0x053c,
    ASSET_SWIM_THROW_BCA = 0x053d,
    ASSET_SWIM_WAIT_BCA = 0x053e,
    ASSET_S_DIE_BCA = 0x053f,
    ASSET_TX_DAMAGE_START_BTP = 0x0540,
    ASSET_TX_DAMAGE_WAIT_BTP = 0x0541,
    ASSET_TX_ED_KISS_TO_POSE_BTP = 0x0542,
    ASSET_TX_ED_KISS_WAIT_BTP = 0x0543,
    ASSET_TX_GAS_WAIT_BTP = 0x0544,
    ASSET_TX_LIE_END_BTP = 0x0545,
    ASSET_TX_LIE_WAIT_BTP = 0x0546,
    ASSET_TX_RETURN_DOWN_BTP = 0x0547,
    ASSET_TX_SLEEP_END_BTP = 0x0548,
    ASSET_TX_SLEEP_START_BTP = 0x0549,
    ASSET_TX_SLEEP_TO_LIE_BTP = 0x054a,
    ASSET_TX_SLEEP_WAIT_BTP = 0x054b,
    ASSET_WARIO_METAL_MODEL_BMD = 0x054c,
    ASSET_W_ED_AMAZED_WAIR_BCA = 0x054d,
    ASSET_W_ED_CAP_OFF_BCA = 0x054e,
    ASSET_W_ED_CAP_OFF_WAIT_BCA = 0x054f,
    ASSET_W_ED_LOOKUP_WAIT_BCA = 0x0550,
    ASSET_W_ED_WAIT_BCA = 0x0551,
    ASSET_W_ED_WAVE_BCA = 0x0552,
    ASSET_W_ENTRY_WAIT_BCA = 0x0553,
    ASSET_W_ENTRY_WAIT_END_BCA = 0x0554,
    ASSET_W_FIRST_CHANGE_BCA = 0x0555,
    ASSET_W_KEY_GET_BCA = 0x0556,
    ASSET_W_LIE_END_BCA = 0x0557,
    ASSET_W_LIE_WAIT_BCA = 0x0558,
    ASSET_W_OP_LOOK_LUIGI_BCA = 0x0559,
    ASSET_W_OP_NOD_BCA = 0x055a,
    ASSET_W_OP_POINT_BCA = 0x055b,
    ASSET_W_OP_TURN_BCA = 0x055c,
    ASSET_W_SLEEP_END_BCA = 0x055d,
    ASSET_W_SLEEP_START_BCA = 0x055e,
    ASSET_W_SLEEP_TO_LIE_BCA = 0x055f,
    ASSET_W_SLEEP_WAIT_BCA = 0x0560,
    ASSET_W_TX_DAMAGE_START_BTP = 0x0561,
    ASSET_W_TX_DAMAGE_WAIT_BTP = 0x0562,
    ASSET_W_TX_ED_AMAZED_BTP = 0x0563,
    ASSET_W_TX_GAS_WAIT_BTP = 0x0564,
    ASSET_W_TX_LIE_END_BTP = 0x0565,
    ASSET_W_TX_LIE_WAIT_BTP = 0x0566,
    ASSET_W_TX_RETURN_DOWN_BTP = 0x0567,
    ASSET_W_TX_SLEEP_END_BTP = 0x0568,
    ASSET_W_TX_SLEEP_START_BTP = 0x0569,
    ASSET_W_TX_SLEEP_TO_LIE_BTP = 0x056a,
    ASSET_W_TX_SLEEP_WAIT_BTP = 0x056b,
    ASSET_Y_ED_LOOKUP_WAIT_BCA = 0x056c,
    ASSET_Y_ED_LOOK_CAM_BCA = 0x056d,
    ASSET_Y_ED_SHY_TO_WAIT_BCA = 0x056e,
    ASSET_Y_ED_SHY_WAIT_BCA = 0x056f,
    ASSET_Y_ED_TURN_BCA = 0x0570,
    ASSET_Y_ED_WAIT_BCA = 0x0571,
    ASSET_Y_EGG_RUN_BCA = 0x0572,
    ASSET_Y_EGG_WAIT_BCA = 0x0573,
    ASSET_Y_LIE_END_BCA = 0x0574,
    ASSET_Y_LIE_WAIT_BCA = 0x0575,
    ASSET_Y_OP_LIE_TO_SIT_BCA = 0x0576,
    ASSET_Y_OP_SIT_TO_STAND_BCA = 0x0577,
    ASSET_Y_OP_SIT_WAIT_BCA = 0x0578,
    ASSET_Y_OP_STAND_WAIT_BCA = 0x0579,
    ASSET_Y_SLEEP_END_BCA = 0x057a,
    ASSET_Y_SLEEP_START_BCA = 0x057b,
    ASSET_Y_SLEEP_TO_LIE_BCA = 0x057c,
    ASSET_Y_SLEEP_WAIT_BCA = 0x057d,
    ASSET_Y_TX_DAMAGE_START_BTP = 0x057e,
    ASSET_Y_TX_DAMAGE_WAIT_BTP = 0x057f,
    ASSET_Y_TX_GAS_WAIT_BTP = 0x0580,
    ASSET_Y_TX_LIE_END_BTP = 0x0581,
    ASSET_Y_TX_LIE_WAIT_BTP = 0x0582,
    ASSET_Y_TX_RETURN_DOWN_BTP = 0x0583,
    ASSET_Y_TX_SLEEP_END_BTP = 0x0584,
    ASSET_Y_TX_SLEEP_START_BTP = 0x0585,
    ASSET_Y_TX_SLEEP_TO_LIE_BTP = 0x0586,

    ASSET_2JMP1_BCA = 0x801d,
    ASSET_2JMP2_BCA = 0x801e,
    ASSET_2JMPED_BCA = 0x801f,
    ASSET_L_RUN_BCA = 0x8020,
    ASSET_L_TX_BKDWN_BTP = 0x8021,
    ASSET_L_TX_BODYTRANS_BTP = 0x8022,
    ASSET_L_TX_FIREJMP_BTP = 0x8023,
    ASSET_L_TX_FJPEND_BTP = 0x8024,
    ASSET_L_TX_HEADTRANS_BTP = 0x8025,
    ASSET_L_TX_JFDWN_BTP = 0x8026,
    ASSET_L_TX_SDOWN_BTP = 0x8027,
    ASSET_L_TX_WAIT_BTP = 0x8028,
    ASSET_L_WAIT_BCA = 0x8029,
    ASSET_L_WALK_BCA = 0x802a,
    ASSET_W_CARRY_LOST_BCA = 0x802b,
    ASSET_W_CARRY_POSE_BCA = 0x802c,
    ASSET_W_CARRY_START_BCA = 0x802d,
    ASSET_W_CARRY_THROW_BCA = 0x802e,
    ASSET_W_CARRY_WAIT_BCA = 0x802f,
    ASSET_W_GSWING_END_BCA = 0x8030,
    ASSET_W_GSWING_POSE_BCA = 0x8031,
    ASSET_W_GSWING_START_BCA = 0x8032,
    ASSET_W_GSWING_THROW_BCA = 0x8033,
    ASSET_W_RUN_BCA = 0x8034,
    ASSET_W_TX_BKDWN_BTP = 0x8035,
    ASSET_W_TX_FIREJMP_BTP = 0x8036,
    ASSET_W_TX_FJPEND_BTP = 0x8037,
    ASSET_W_TX_JFDWN_BTP = 0x8038,
    ASSET_W_TX_SDOWN_BTP = 0x8039,
    ASSET_W_TX_WAIT_BTP = 0x803a,
    ASSET_W_WAIT_BCA = 0x803b,
    ASSET_W_WALK_BCA = 0x803c,
    ASSET_Y_EAT_BCA = 0x803d,
    ASSET_Y_EAT_FAIL_BCA = 0x803e,
    ASSET_Y_EAT_OUT_BCA = 0x803f,
    ASSET_Y_EAT_SUCCESS_BCA = 0x8040,
    ASSET_Y_ENTRY_WAIT_BCA = 0x8041,
    ASSET_Y_ENTRY_WAIT_END_BCA = 0x8042,
    ASSET_Y_HEAD_EAT_BCA = 0x8043,
    ASSET_Y_HEAD_EAT_FAIL_BCA = 0x8044,
    ASSET_Y_HEAD_EAT_OUT_BCA = 0x8045,
    ASSET_Y_HEAD_EAT_SUCCESS_BCA = 0x8046,
    ASSET_Y_LAY_EGG_BCA = 0x8047,
    ASSET_Y_RUN_BCA = 0x8048,
    ASSET_Y_TX_BKDWN_BTP = 0x8049,
    ASSET_Y_TX_FIREJMP_BTP = 0x804a,
    ASSET_Y_TX_FJPEND_BTP = 0x804b,
    ASSET_Y_TX_JFDWN_BTP = 0x804c,
    ASSET_Y_TX_SDOWN_BTP = 0x804d,
    ASSET_Y_TX_SLEEP_WAIT_BTP = 0x804e,
    ASSET_Y_TX_WAIT_BTP = 0x804f,
    ASSET_Y_WAIT_BCA = 0x8050,
    ASSET_Y_WALK_BCA = 0x8051,
    ASSET_ATTACK_1_BCA = 0x8052,
    ASSET_ATTACK_2_BCA = 0x8053,
    ASSET_ATTACK_3_BCA = 0x8054,
    ASSET_BACK_JUMP_BCA = 0x8055,
    ASSET_BACK_JUMP_END_BCA = 0x8056,
    ASSET_BKDWN_BCA = 0x8057,
    ASSET_BRAKE_BCA = 0x8058,
    ASSET_BREND_BCA = 0x8059,
    ASSET_BROAD_JUMP_BCA = 0x805a,
    ASSET_BROAD_JUMP_END_BCA = 0x805b,
    ASSET_CARRY_LOST_BCA = 0x805c,
    ASSET_CARRY_POSE_BCA = 0x805d,
    ASSET_CARRY_START_BCA = 0x805e,
    ASSET_CARRY_THROW_BCA = 0x805f,
    ASSET_CARRY_WAIT_BCA = 0x8060,
    ASSET_CARRY_WALK_BCA = 0x8061,
    ASSET_CRAWL_BCA = 0x8062,
    ASSET_CRAWL_END_BCA = 0x8063,
    ASSET_CRAWL_START_BCA = 0x8064,
    ASSET_E_SHOCK_BCA = 0x8065,
    ASSET_ENTRY_REPLY_BCA = 0x8066,
    ASSET_ENTRY_REPLY_END_BCA = 0x8067,
    ASSET_FIREJMP_BCA = 0x8068,
    ASSET_FJPEND_BCA = 0x8069,
    ASSET_FLY_POSE_BCA = 0x806a,
    ASSET_HANDSTAND_END_BCA = 0x806b,
    ASSET_HANDSTAND_JUMP_BCA = 0x806c,
    ASSET_HANDSTAND_START_BCA = 0x806d,
    ASSET_HANDSTAND_WAIT_BCA = 0x806e,
    ASSET_HANG_JUMP_UP_BCA = 0x806f,
    ASSET_HANG_START_BCA = 0x8070,
    ASSET_HANG_UP_BCA = 0x8071,
    ASSET_HANG_WAIT_BCA = 0x8072,
    ASSET_HIPAT_BCA = 0x8073,
    ASSET_HIPED_BCA = 0x8074,
    ASSET_HIPSR_BCA = 0x8075,
    ASSET_JFDWN_BCA = 0x8076,
    ASSET_JMPED_BCA = 0x8077,
    ASSET_JUMP_BCA = 0x8078,
    ASSET_JUMP_TO_FLY_BCA = 0x8079,
    ASSET_LAEND_BCA = 0x807a,
    ASSET_LAND_BCA = 0x807b,
    ASSET_LOSE_BCA = 0x807c,
    ASSET_LOST_BCA = 0x807d,
    ASSET_LUIGI_HEAD_CAP_BMD = 0x807e,
    ASSET_LUIGI_HEAD_NOCAP_BMD = 0x807f,
    ASSET_LUIGI_MODEL_BMD = 0x8080,
    ASSET_MARIO_HEAD_CAP_BMD = 0x8081,
    ASSET_MARIO_HEAD_NOCAP_BMD = 0x8082,
    ASSET_MARIO_MODEL_BMD = 0x8083,
    ASSET_MONKEY_L_TO_R_BCA = 0x8084,
    ASSET_MONKEY_R_TO_L_BCA = 0x8085,
    ASSET_MONKEY_START_BCA = 0x8086,
    ASSET_MONKEY_WAIT_L_BCA = 0x8087,
    ASSET_MONKEY_WAIT_R_BCA = 0x8088,
    ASSET_PUSH_BCA = 0x8089,
    ASSET_PUTON_CAP_BCA = 0x808a,
    ASSET_RIDE_BCA = 0x808b,
    ASSET_RIDE_START_BCA = 0x808c,
    ASSET_ROLL_BCA = 0x808d,
    ASSET_ROLL_JUMP_BCA = 0x808e,
    ASSET_ROLL_JUMP_END_BCA = 0x808f,
    ASSET_ROLL_KICK_BCA = 0x8090,
    ASSET_RUN_BCA = 0x8091,
    ASSET_SDOWN_BCA = 0x8092,
    ASSET_SFBDN_BCA = 0x8093,
    ASSET_SFFDN_BCA = 0x8094,
    ASSET_SHFDN_BCA = 0x8095,
    ASSET_SLDCT_BCA = 0x8096,
    ASSET_SLIDING_KICK_BCA = 0x8097,
    ASSET_SLIDING_KICK_END_BCA = 0x8098,
    ASSET_SLIP_BCA = 0x8099,
    ASSET_SLIPED_BCA = 0x809a,
    ASSET_SLPBK_BCA = 0x809b,
    ASSET_SLPLA_BCA = 0x809c,
    ASSET_SOFT_STEP_BCA = 0x809d,
    ASSET_SPIN_JUMP_BCA = 0x809e,
    ASSET_SPIN_JUMP_END_BCA = 0x809f,
    ASSET_SQUAT_END_BCA = 0x80a0,
    ASSET_SQUAT_START_BCA = 0x80a1,
    ASSET_SQUAT_WAIT_BCA = 0x80a2,
    ASSET_STAR_GET_BCA = 0x80a3,
    ASSET_STRUGGLE_BCA = 0x80a4,
    ASSET_TJMP1_BCA = 0x80a5,
    ASSET_TJMP2_BCA = 0x80a6,
    ASSET_TREE_CLIMB_BCA = 0x80a7,
    ASSET_TREE_POSE_BCA = 0x80a8,
    ASSET_TREE_START_BCA = 0x80a9,
    ASSET_TREE_WAIT_BCA = 0x80aa,
    ASSET_TRNED_BCA = 0x80ab,
    ASSET_TURN_BCA = 0x80ac,
    ASSET_TX_BKDWN_BTP = 0x80ad,
    ASSET_TX_FIREJMP_BTP = 0x80ae,
    ASSET_TX_FJPEND_BTP = 0x80af,
    ASSET_TX_JFDWN_BTP = 0x80b0,
    ASSET_TX_SDOWN_BTP = 0x80b1,
    ASSET_TX_WAIT_BTP = 0x80b2,
    ASSET_WAIT_BCA = 0x80b3,
    ASSET_WALK_BCA = 0x80b4,
    ASSET_WALL_WAIT_BCA = 0x80b5,
    ASSET_WALL_WALK_L_BCA = 0x80b6,
    ASSET_WALL_WALK_R_BCA = 0x80b7,
    ASSET_WARIO_HEAD_CAP_BMD = 0x80b8,
    ASSET_WARIO_HEAD_NOCAP_BMD = 0x80b9,
    ASSET_WARIO_MODEL_BMD = 0x80ba,
    ASSET_WIN_BCA = 0x80bb,
    ASSET_WING_FLUTTER_BCA = 0x80bc,
    ASSET_WING_MODEL_BMD = 0x80bd,
    ASSET_WJMP_BCA = 0x80be,
    ASSET_WSLD_BCA = 0x80bf,
    ASSET_YOSHI_CUBE_EGG_BMD = 0x80c0,
    ASSET_YOSHI_EGG_BMD = 0x80c1,
    ASSET_YOSHI_HEAD_BMD = 0x80c2,
    ASSET_YOSHI_HEAD_FILL_BMD = 0x80c3,
    ASSET_YOSHI_MODEL_BMD = 0x80c4,
    ASSET_Y_VS_HAND_UP_BCA = 0x8419,
    ASSET_Y_VS_HANDUP_WAIT_BCA = 0x841a,
    ASSET_Y_VS_LOSE_A_BCA = 0x841b,
    ASSET_Y_VS_LOSE_B_BCA = 0x841c,
    ASSET_Y_VS_LOSE_C_BCA = 0x841d,
    ASSET_Y_VS_WAIT_1P_BCA = 0x841e,
    ASSET_Y_VS_WAIT_1P_END_BCA = 0x841f,
    ASSET_Y_VS_WAIT_2P_BCA = 0x8420,
    ASSET_Y_VS_WAIT_2P_END_BCA = 0x8421,
    ASSET_Y_VS_WAIT_3P_BCA = 0x8422,
    ASSET_Y_VS_WAIT_3P_END_BCA = 0x8423,
    ASSET_Y_VS_WAIT_4P_BCA = 0x8424,
    ASSET_Y_VS_WAIT_4P_END_BCA = 0x8425,
    ASSET_Y_VS_WIN_WAIT_BCA = 0x8426
};

extern "C" void random_state_seed(int* cursor, int v);

inline CourseRandom::CourseRandom(int seed)
{
    random_state_seed(&value, seed);
}

CourseRandom s_player_rng(1234);
ModelFileRef g_b_mario_all_model_file(ASSET_B_MARIO_ALL_BMD);
ModelFileRef g_b_mario_body_model_file(ASSET_B_MARIO_BODY_BMD);
ModelFileRef g_b_mario_head_cap_model_file(ASSET_B_MARIO_HEAD_CAP_BMD);
ModelFileRef g_luigi_head_cap_model_file(ASSET_LUIGI_HEAD_CAP_BMD);
ModelFileRef g_luigi_head_nocap_model_file(ASSET_LUIGI_HEAD_NOCAP_BMD);
ModelFileRef g_luigi_model_file(ASSET_LUIGI_MODEL_BMD);
ModelFileRef g_mario_head_cap_model_file(ASSET_MARIO_HEAD_CAP_BMD);
ModelFileRef g_mario_head_nocap_model_file(ASSET_MARIO_HEAD_NOCAP_BMD);
ModelFileRef g_mario_model_file(ASSET_MARIO_MODEL_BMD);
ModelFileRef g_wario_head_cap_model_file(ASSET_WARIO_HEAD_CAP_BMD);
ModelFileRef g_wario_head_nocap_model_file(ASSET_WARIO_HEAD_NOCAP_BMD);
ModelFileRef g_wario_metal_model_file(ASSET_WARIO_METAL_MODEL_BMD);
ModelFileRef g_wario_model_file(ASSET_WARIO_MODEL_BMD);
ModelFileRef g_wing_model_file(ASSET_WING_MODEL_BMD);
ModelFileRef g_yoshi_cube_egg_model_file(ASSET_YOSHI_CUBE_EGG_BMD);
ModelFileRef g_yoshi_egg_model_file(ASSET_YOSHI_EGG_BMD);
ModelFileRef g_yoshi_head_model_file(ASSET_YOSHI_HEAD_BMD);
ModelFileRef g_yoshi_head_fill_model_file(ASSET_YOSHI_HEAD_FILL_BMD);
ModelFileRef g_yoshi_model_file(ASSET_YOSHI_MODEL_BMD);
AnimationFileRef g2_jmp1_animation_file(ASSET_2JMP1_BCA);
AnimationFileRef g2_jmp2_animation_file(ASSET_2JMP2_BCA);
AnimationFileRef g2_jmped_animation_file(ASSET_2JMPED_BCA);
AnimationFileRef g_l_ed_amazed_animation_file(ASSET_L_ED_AMAZED_BCA);
AnimationFileRef g_l_ed_cap_off_animation_file(ASSET_L_ED_CAP_OFF_BCA);
AnimationFileRef g_l_ed_cap_off_wait_animation_file(ASSET_L_ED_CAP_OFF_WAIT_BCA);
AnimationFileRef g_l_ed_look_m_wait_animation_file(ASSET_L_ED_LOOK_M_WAIT_BCA);
AnimationFileRef g_l_ed_look_mario_animation_file(ASSET_L_ED_LOOK_MARIO_BCA);
AnimationFileRef g_l_ed_lookup_wait_animation_file(ASSET_L_ED_LOOKUP_WAIT_BCA);
AnimationFileRef g_l_ed_wait_animation_file(ASSET_L_ED_WAIT_BCA);
AnimationFileRef g_l_entry_wait_animation_file(ASSET_L_ENTRY_WAIT_BCA);
AnimationFileRef g_l_entry_wait_end_animation_file(ASSET_L_ENTRY_WAIT_END_BCA);
AnimationFileRef g_l_first_change_animation_file(ASSET_L_FIRST_CHANGE_BCA);
AnimationFileRef g_l_lie_end_animation_file(ASSET_L_LIE_END_BCA);
AnimationFileRef g_l_lie_wait_animation_file(ASSET_L_LIE_WAIT_BCA);
AnimationFileRef g_l_op_look_wario_animation_file(ASSET_L_OP_LOOK_WARIO_BCA);
AnimationFileRef g_l_op_nod_animation_file(ASSET_L_OP_NOD_BCA);
AnimationFileRef g_l_op_turn_animation_file(ASSET_L_OP_TURN_BCA);
AnimationFileRef g_l_run_animation_file(ASSET_L_RUN_BCA);
AnimationFileRef g_l_sleep_end_animation_file(ASSET_L_SLEEP_END_BCA);
AnimationFileRef g_l_sleep_start_animation_file(ASSET_L_SLEEP_START_BCA);
AnimationFileRef g_l_sleep_to_lie_animation_file(ASSET_L_SLEEP_TO_LIE_BCA);
AnimationFileRef g_l_sleep_wait_animation_file(ASSET_L_SLEEP_WAIT_BCA);
AnimationFileRef g_l_wait_animation_file(ASSET_L_WAIT_BCA);
AnimationFileRef g_l_walk_animation_file(ASSET_L_WALK_BCA);
AnimationFileRef g_m_entry_wait_animation_file(ASSET_M_ENTRY_WAIT_BCA);
AnimationFileRef g_m_entry_wait_end_animation_file(ASSET_M_ENTRY_WAIT_END_BCA);
AnimationFileRef g_w_carry_lost_animation_file(ASSET_W_CARRY_LOST_BCA);
AnimationFileRef g_w_carry_pose_animation_file(ASSET_W_CARRY_POSE_BCA);
AnimationFileRef g_w_carry_start_animation_file(ASSET_W_CARRY_START_BCA);
AnimationFileRef g_w_carry_throw_animation_file(ASSET_W_CARRY_THROW_BCA);
AnimationFileRef g_w_carry_wait_animation_file(ASSET_W_CARRY_WAIT_BCA);
AnimationFileRef g_w_ed_amazed_wair_animation_file(ASSET_W_ED_AMAZED_WAIR_BCA);
AnimationFileRef g_w_ed_cap_off_animation_file(ASSET_W_ED_CAP_OFF_BCA);
AnimationFileRef g_w_ed_cap_off_wait_animation_file(ASSET_W_ED_CAP_OFF_WAIT_BCA);
AnimationFileRef g_w_ed_lookup_wait_animation_file(ASSET_W_ED_LOOKUP_WAIT_BCA);
AnimationFileRef g_w_ed_wait_animation_file(ASSET_W_ED_WAIT_BCA);
AnimationFileRef g_w_ed_wave_animation_file(ASSET_W_ED_WAVE_BCA);
AnimationFileRef g_w_entry_wait_animation_file(ASSET_W_ENTRY_WAIT_BCA);
AnimationFileRef g_w_entry_wait_end_animation_file(ASSET_W_ENTRY_WAIT_END_BCA);
AnimationFileRef g_w_first_change_animation_file(ASSET_W_FIRST_CHANGE_BCA);
AnimationFileRef g_w_gswing_end_animation_file(ASSET_W_GSWING_END_BCA);
AnimationFileRef g_w_gswing_pose_animation_file(ASSET_W_GSWING_POSE_BCA);
AnimationFileRef g_w_gswing_start_animation_file(ASSET_W_GSWING_START_BCA);
AnimationFileRef g_w_gswing_throw_animation_file(ASSET_W_GSWING_THROW_BCA);
AnimationFileRef g_w_key_get_animation_file(ASSET_W_KEY_GET_BCA);
AnimationFileRef g_w_lie_end_animation_file(ASSET_W_LIE_END_BCA);
AnimationFileRef g_w_lie_wait_animation_file(ASSET_W_LIE_WAIT_BCA);
AnimationFileRef g_w_op_look_luigi_animation_file(ASSET_W_OP_LOOK_LUIGI_BCA);
AnimationFileRef g_w_op_nod_animation_file(ASSET_W_OP_NOD_BCA);
AnimationFileRef g_w_op_point_animation_file(ASSET_W_OP_POINT_BCA);
AnimationFileRef g_w_op_turn_animation_file(ASSET_W_OP_TURN_BCA);
AnimationFileRef g_w_run_animation_file(ASSET_W_RUN_BCA);
AnimationFileRef g_w_sleep_end_animation_file(ASSET_W_SLEEP_END_BCA);
AnimationFileRef g_w_sleep_start_animation_file(ASSET_W_SLEEP_START_BCA);
AnimationFileRef g_w_sleep_to_lie_animation_file(ASSET_W_SLEEP_TO_LIE_BCA);
AnimationFileRef g_w_sleep_wait_animation_file(ASSET_W_SLEEP_WAIT_BCA);
AnimationFileRef g_w_wait_animation_file(ASSET_W_WAIT_BCA);
AnimationFileRef g_w_walk_animation_file(ASSET_W_WALK_BCA);
AnimationFileRef g_y_eat_animation_file(ASSET_Y_EAT_BCA);
AnimationFileRef g_y_eat_fail_animation_file(ASSET_Y_EAT_FAIL_BCA);
AnimationFileRef g_y_eat_out_animation_file(ASSET_Y_EAT_OUT_BCA);
AnimationFileRef g_y_eat_success_animation_file(ASSET_Y_EAT_SUCCESS_BCA);
AnimationFileRef g_y_ed_look_cam_animation_file(ASSET_Y_ED_LOOK_CAM_BCA);
AnimationFileRef g_y_ed_lookup_wait_animation_file(ASSET_Y_ED_LOOKUP_WAIT_BCA);
AnimationFileRef g_y_ed_shy_to_wait_animation_file(ASSET_Y_ED_SHY_TO_WAIT_BCA);
AnimationFileRef g_y_ed_shy_wait_animation_file(ASSET_Y_ED_SHY_WAIT_BCA);
AnimationFileRef g_y_ed_turn_animation_file(ASSET_Y_ED_TURN_BCA);
AnimationFileRef g_y_ed_wait_animation_file(ASSET_Y_ED_WAIT_BCA);
AnimationFileRef g_y_egg_run_animation_file(ASSET_Y_EGG_RUN_BCA);
AnimationFileRef g_y_egg_wait_animation_file(ASSET_Y_EGG_WAIT_BCA);
AnimationFileRef g_y_entry_wait_animation_file(ASSET_Y_ENTRY_WAIT_BCA);
AnimationFileRef g_y_entry_wait_end_animation_file(ASSET_Y_ENTRY_WAIT_END_BCA);
AnimationFileRef g_y_head_eat_animation_file(ASSET_Y_HEAD_EAT_BCA);
AnimationFileRef g_y_head_eat_fail_animation_file(ASSET_Y_HEAD_EAT_FAIL_BCA);
AnimationFileRef g_y_head_eat_out_animation_file(ASSET_Y_HEAD_EAT_OUT_BCA);
AnimationFileRef g_y_head_eat_success_animation_file(ASSET_Y_HEAD_EAT_SUCCESS_BCA);
AnimationFileRef g_y_lay_egg_animation_file(ASSET_Y_LAY_EGG_BCA);
AnimationFileRef g_y_lie_end_animation_file(ASSET_Y_LIE_END_BCA);
AnimationFileRef g_y_lie_wait_animation_file(ASSET_Y_LIE_WAIT_BCA);
AnimationFileRef g_y_op_lie_to_sit_animation_file(ASSET_Y_OP_LIE_TO_SIT_BCA);
AnimationFileRef g_y_op_sit_to_stand_animation_file(ASSET_Y_OP_SIT_TO_STAND_BCA);
AnimationFileRef g_y_op_sit_wait_animation_file(ASSET_Y_OP_SIT_WAIT_BCA);
AnimationFileRef g_y_op_stand_wait_animation_file(ASSET_Y_OP_STAND_WAIT_BCA);
AnimationFileRef g_y_run_animation_file(ASSET_Y_RUN_BCA);
AnimationFileRef g_y_sleep_end_animation_file(ASSET_Y_SLEEP_END_BCA);
AnimationFileRef g_y_sleep_start_animation_file(ASSET_Y_SLEEP_START_BCA);
AnimationFileRef g_y_sleep_to_lie_animation_file(ASSET_Y_SLEEP_TO_LIE_BCA);
AnimationFileRef g_y_sleep_wait_animation_file(ASSET_Y_SLEEP_WAIT_BCA);
AnimationFileRef g_y_vs_hand_up_animation_file(ASSET_Y_VS_HAND_UP_BCA);
AnimationFileRef g_y_vs_handup_wait_animation_file(ASSET_Y_VS_HANDUP_WAIT_BCA);
AnimationFileRef g_y_vs_lose_a_animation_file(ASSET_Y_VS_LOSE_A_BCA);
AnimationFileRef g_y_vs_lose_b_animation_file(ASSET_Y_VS_LOSE_B_BCA);
AnimationFileRef g_y_vs_lose_c_animation_file(ASSET_Y_VS_LOSE_C_BCA);
AnimationFileRef g_y_vs_wait1_p_animation_file(ASSET_Y_VS_WAIT_1P_BCA);
AnimationFileRef g_y_vs_wait1_p_end_animation_file(ASSET_Y_VS_WAIT_1P_END_BCA);
AnimationFileRef g_y_vs_wait2_p_animation_file(ASSET_Y_VS_WAIT_2P_BCA);
AnimationFileRef g_y_vs_wait2_p_end_animation_file(ASSET_Y_VS_WAIT_2P_END_BCA);
AnimationFileRef g_y_vs_wait3_p_animation_file(ASSET_Y_VS_WAIT_3P_BCA);
AnimationFileRef g_y_vs_wait3_p_end_animation_file(ASSET_Y_VS_WAIT_3P_END_BCA);
AnimationFileRef g_y_vs_wait4_p_animation_file(ASSET_Y_VS_WAIT_4P_BCA);
AnimationFileRef g_y_vs_wait4_p_end_animation_file(ASSET_Y_VS_WAIT_4P_END_BCA);
AnimationFileRef g_y_vs_win_wait_animation_file(ASSET_Y_VS_WIN_WAIT_BCA);
AnimationFileRef g_y_wait_animation_file(ASSET_Y_WAIT_BCA);
AnimationFileRef g_y_walk_animation_file(ASSET_Y_WALK_BCA);
AnimationFileRef g_attack1_animation_file(ASSET_ATTACK_1_BCA);
AnimationFileRef g_attack2_animation_file(ASSET_ATTACK_2_BCA);
AnimationFileRef g_attack3_animation_file(ASSET_ATTACK_3_BCA);
AnimationFileRef g_b_mario_start_animation_file(ASSET_B_MARIO_START_BCA);
AnimationFileRef g_back_jump_animation_file(ASSET_BACK_JUMP_BCA);
AnimationFileRef g_back_jump_end_animation_file(ASSET_BACK_JUMP_END_BCA);
AnimationFileRef g_bkdwn_animation_file(ASSET_BKDWN_BCA);
AnimationFileRef g_brake_animation_file(ASSET_BRAKE_BCA);
AnimationFileRef g_brend_animation_file(ASSET_BREND_BCA);
AnimationFileRef g_broad_jump_animation_file(ASSET_BROAD_JUMP_BCA);
AnimationFileRef g_broad_jump_end_animation_file(ASSET_BROAD_JUMP_END_BCA);
AnimationFileRef g_carry_lost_animation_file(ASSET_CARRY_LOST_BCA);
AnimationFileRef g_carry_pose_animation_file(ASSET_CARRY_POSE_BCA);
AnimationFileRef g_carry_start_animation_file(ASSET_CARRY_START_BCA);
AnimationFileRef g_carry_throw_animation_file(ASSET_CARRY_THROW_BCA);
AnimationFileRef g_carry_wait_animation_file(ASSET_CARRY_WAIT_BCA);
AnimationFileRef g_carry_walk_animation_file(ASSET_CARRY_WALK_BCA);
AnimationFileRef g_cold_wait_animation_file(ASSET_COLD_WAIT_BCA);
AnimationFileRef g_cold_wait_end_animation_file(ASSET_COLD_WAIT_END_BCA);
AnimationFileRef g_cold_wait_start_animation_file(ASSET_COLD_WAIT_START_BCA);
AnimationFileRef g_crawl_animation_file(ASSET_CRAWL_BCA);
AnimationFileRef g_crawl_end_animation_file(ASSET_CRAWL_END_BCA);
AnimationFileRef g_crawl_start_animation_file(ASSET_CRAWL_START_BCA);
AnimationFileRef g_damage_start_animation_file(ASSET_DAMAGE_START_BCA);
AnimationFileRef g_damage_wait_animation_file(ASSET_DAMAGE_WAIT_BCA);
AnimationFileRef g_door_pull_animation_file(ASSET_DOOR_PULL_BCA);
AnimationFileRef g_door_push_animation_file(ASSET_DOOR_PUSH_BCA);
AnimationFileRef g_drown_die_animation_file(ASSET_DROWN_DIE_BCA);
AnimationFileRef g_e_down_animation_file(ASSET_E_DOWN_BCA);
AnimationFileRef g_e_shock_animation_file(ASSET_E_SHOCK_BCA);
AnimationFileRef g_ed_cap_off_animation_file(ASSET_ED_CAP_OFF_BCA);
AnimationFileRef g_ed_cap_off_wait_animation_file(ASSET_ED_CAP_OFF_WAIT_BCA);
AnimationFileRef g_ed_fly_animation_file(ASSET_ED_FLY_BCA);
AnimationFileRef g_ed_fly_start_animation_file(ASSET_ED_FLY_START_BCA);
AnimationFileRef g_ed_kiss_to_pose_animation_file(ASSET_ED_KISS_TO_POSE_BCA);
AnimationFileRef g_ed_kiss_wait_animation_file(ASSET_ED_KISS_WAIT_BCA);
AnimationFileRef g_ed_look_left_animation_file(ASSET_ED_LOOK_LEFT_BCA);
AnimationFileRef g_ed_look_left_end_animation_file(ASSET_ED_LOOK_LEFT_END_BCA);
AnimationFileRef g_ed_look_left_wait_animation_file(ASSET_ED_LOOK_LEFT_WAIT_BCA);
AnimationFileRef g_ed_nod_animation_file(ASSET_ED_NOD_BCA);
AnimationFileRef g_ed_putup_wait_animation_file(ASSET_ED_PUTUP_WAIT_BCA);
AnimationFileRef g_ed_wait_animation_file(ASSET_ED_WAIT_BCA);
AnimationFileRef g_ed_wave_animation_file(ASSET_ED_WAVE_BCA);
AnimationFileRef g_entry_reply_animation_file(ASSET_ENTRY_REPLY_BCA);
AnimationFileRef g_entry_reply_end_animation_file(ASSET_ENTRY_REPLY_END_BCA);
AnimationFileRef g_fall_die_animation_file(ASSET_FALL_DIE_BCA);
AnimationFileRef g_fall_sand_animation_file(ASSET_FALL_SAND_BCA);
AnimationFileRef g_firejmp_animation_file(ASSET_FIREJMP_BCA);
AnimationFileRef g_first_change_animation_file(ASSET_FIRST_CHANGE_BCA);
AnimationFileRef g_fjpend_animation_file(ASSET_FJPEND_BCA);
AnimationFileRef g_fly_pose_animation_file(ASSET_FLY_POSE_BCA);
AnimationFileRef g_gas_die_animation_file(ASSET_GAS_DIE_BCA);
AnimationFileRef g_gas_wait_animation_file(ASSET_GAS_WAIT_BCA);
AnimationFileRef g_h_carry_start_animation_file(ASSET_H_CARRY_START_BCA);
AnimationFileRef g_h_carry_throw_animation_file(ASSET_H_CARRY_THROW_BCA);
AnimationFileRef g_h_carry_wait_animation_file(ASSET_H_CARRY_WAIT_BCA);
AnimationFileRef g_h_carry_walk_animation_file(ASSET_H_CARRY_WALK_BCA);
AnimationFileRef g_handstand_end_animation_file(ASSET_HANDSTAND_END_BCA);
AnimationFileRef g_handstand_jump_animation_file(ASSET_HANDSTAND_JUMP_BCA);
AnimationFileRef g_handstand_start_animation_file(ASSET_HANDSTAND_START_BCA);
AnimationFileRef g_handstand_wait_animation_file(ASSET_HANDSTAND_WAIT_BCA);
AnimationFileRef g_hang_jump_up_animation_file(ASSET_HANG_JUMP_UP_BCA);
AnimationFileRef g_hang_start_animation_file(ASSET_HANG_START_BCA);
AnimationFileRef g_hang_up_animation_file(ASSET_HANG_UP_BCA);
AnimationFileRef g_hang_wait_animation_file(ASSET_HANG_WAIT_BCA);
AnimationFileRef g_hipat_animation_file(ASSET_HIPAT_BCA);
AnimationFileRef g_hiped_animation_file(ASSET_HIPED_BCA);
AnimationFileRef g_hipsr_animation_file(ASSET_HIPSR_BCA);
AnimationFileRef g_jfdwn_animation_file(ASSET_JFDWN_BCA);
AnimationFileRef g_jmped_animation_file(ASSET_JMPED_BCA);
AnimationFileRef g_jump_animation_file(ASSET_JUMP_BCA);
AnimationFileRef g_jump_to_fly_animation_file(ASSET_JUMP_TO_FLY_BCA);
AnimationFileRef g_key_get_animation_file(ASSET_KEY_GET_BCA);
AnimationFileRef g_key_open_animation_file(ASSET_KEY_OPEN_BCA);
AnimationFileRef g_laend_animation_file(ASSET_LAEND_BCA);
AnimationFileRef g_land_animation_file(ASSET_LAND_BCA);
AnimationFileRef g_lie_end_animation_file(ASSET_LIE_END_BCA);
AnimationFileRef g_lie_wait_animation_file(ASSET_LIE_WAIT_BCA);
AnimationFileRef g_lose_animation_file(ASSET_LOSE_BCA);
AnimationFileRef g_lost_animation_file(ASSET_LOST_BCA);
AnimationFileRef g_monkey_l_to_r_animation_file(ASSET_MONKEY_L_TO_R_BCA);
AnimationFileRef g_monkey_r_to_l_animation_file(ASSET_MONKEY_R_TO_L_BCA);
AnimationFileRef g_monkey_start_animation_file(ASSET_MONKEY_START_BCA);
AnimationFileRef g_monkey_wait_l_animation_file(ASSET_MONKEY_WAIT_L_BCA);
AnimationFileRef g_monkey_wait_r_animation_file(ASSET_MONKEY_WAIT_R_BCA);
AnimationFileRef g_n_carry_lost_animation_file(ASSET_N_CARRY_LOST_BCA);
AnimationFileRef g_n_carry_pose_animation_file(ASSET_N_CARRY_POSE_BCA);
AnimationFileRef g_n_carry_put_animation_file(ASSET_N_CARRY_PUT_BCA);
AnimationFileRef g_n_carry_start_animation_file(ASSET_N_CARRY_START_BCA);
AnimationFileRef g_n_carry_wait_animation_file(ASSET_N_CARRY_WAIT_BCA);
AnimationFileRef g_n_carry_walk_animation_file(ASSET_N_CARRY_WALK_BCA);
AnimationFileRef g_op_go_animation_file(ASSET_OP_GO_BCA);
AnimationFileRef g_op_wait_animation_file(ASSET_OP_WAIT_BCA);
AnimationFileRef g_p_koopa_h_wait_animation_file(ASSET_P_KOOPA_H_WAIT_BCA);
AnimationFileRef g_p_koopa_hold_animation_file(ASSET_P_KOOPA_HOLD_BCA);
AnimationFileRef g_p_koopa_throw_animation_file(ASSET_P_KOOPA_THROW_BCA);
AnimationFileRef g_paddle1_animation_file(ASSET_PADDLE_1_BCA);
AnimationFileRef g_paddle2_animation_file(ASSET_PADDLE_2_BCA);
AnimationFileRef g_paddle_carry_animation_file(ASSET_PADDLE_CARRY_BCA);
AnimationFileRef g_paddle_end_animation_file(ASSET_PADDLE_END_BCA);
AnimationFileRef g_push_animation_file(ASSET_PUSH_BCA);
AnimationFileRef g_puton_cap_animation_file(ASSET_PUTON_CAP_BCA);
AnimationFileRef g_puton_t_cap_animation_file(ASSET_PUTON_T_CAP_BCA);
AnimationFileRef g_return_down_animation_file(ASSET_RETURN_DOWN_BCA);
AnimationFileRef g_return_nocap_animation_file(ASSET_RETURN_NOCAP_BCA);
AnimationFileRef g_return_star_animation_file(ASSET_RETURN_STAR_BCA);
AnimationFileRef g_ride_animation_file(ASSET_RIDE_BCA);
AnimationFileRef g_ride_start_animation_file(ASSET_RIDE_START_BCA);
AnimationFileRef g_roll_animation_file(ASSET_ROLL_BCA);
AnimationFileRef g_roll_jump_animation_file(ASSET_ROLL_JUMP_BCA);
AnimationFileRef g_roll_jump_end_animation_file(ASSET_ROLL_JUMP_END_BCA);
AnimationFileRef g_roll_kick_animation_file(ASSET_ROLL_KICK_BCA);
AnimationFileRef g_run_animation_file(ASSET_RUN_BCA);
AnimationFileRef g_s_die_animation_file(ASSET_S_DIE_BCA);
AnimationFileRef g_scale_up_animation_file(ASSET_SCALE_UP_BCA);
AnimationFileRef g_sdown_animation_file(ASSET_SDOWN_BCA);
AnimationFileRef g_sdrop_head_animation_file(ASSET_SDROP_HEAD_BCA);
AnimationFileRef g_sdrop_head_end_animation_file(ASSET_SDROP_HEAD_END_BCA);
AnimationFileRef g_sdrop_head_wait_animation_file(ASSET_SDROP_HEAD_WAIT_BCA);
AnimationFileRef g_sdrop_hip_animation_file(ASSET_SDROP_HIP_BCA);
AnimationFileRef g_sdrop_hip_end_animation_file(ASSET_SDROP_HIP_END_BCA);
AnimationFileRef g_sdrop_hip_wait_animation_file(ASSET_SDROP_HIP_WAIT_BCA);
AnimationFileRef g_sdrop_leg_animation_file(ASSET_SDROP_LEG_BCA);
AnimationFileRef g_sdrop_leg_end_animation_file(ASSET_SDROP_LEG_END_BCA);
AnimationFileRef g_sdrop_leg_wait_animation_file(ASSET_SDROP_LEG_WAIT_BCA);
AnimationFileRef g_sdrop_wait_animation_file(ASSET_SDROP_WAIT_BCA);
AnimationFileRef g_sdrop_walk_animation_file(ASSET_SDROP_WALK_BCA);
AnimationFileRef g_sfbdn_animation_file(ASSET_SFBDN_BCA);
AnimationFileRef g_sffdn_animation_file(ASSET_SFFDN_BCA);
AnimationFileRef g_shf_die_animation_file(ASSET_SHF_DIE_BCA);
AnimationFileRef g_shfdn_animation_file(ASSET_SHFDN_BCA);
AnimationFileRef g_shoot_animation_file(ASSET_SHOOT_BCA);
AnimationFileRef g_shoot_to_fly_animation_file(ASSET_SHOOT_TO_FLY_BCA);
AnimationFileRef g_sldct_animation_file(ASSET_SLDCT_BCA);
AnimationFileRef g_sleep_end_animation_file(ASSET_SLEEP_END_BCA);
AnimationFileRef g_sleep_start_animation_file(ASSET_SLEEP_START_BCA);
AnimationFileRef g_sleep_to_lie_animation_file(ASSET_SLEEP_TO_LIE_BCA);
AnimationFileRef g_sleep_wait_animation_file(ASSET_SLEEP_WAIT_BCA);
AnimationFileRef g_sliding_kick_animation_file(ASSET_SLIDING_KICK_BCA);
AnimationFileRef g_sliding_kick_end_animation_file(ASSET_SLIDING_KICK_END_BCA);
AnimationFileRef g_slip_animation_file(ASSET_SLIP_BCA);
AnimationFileRef g_sliped_animation_file(ASSET_SLIPED_BCA);
AnimationFileRef g_slpbk_animation_file(ASSET_SLPBK_BCA);
AnimationFileRef g_slpla_animation_file(ASSET_SLPLA_BCA);
AnimationFileRef g_soft_step_animation_file(ASSET_SOFT_STEP_BCA);
AnimationFileRef g_spin_jump_animation_file(ASSET_SPIN_JUMP_BCA);
AnimationFileRef g_spin_jump_end_animation_file(ASSET_SPIN_JUMP_END_BCA);
AnimationFileRef g_squat_end_animation_file(ASSET_SQUAT_END_BCA);
AnimationFileRef g_squat_start_animation_file(ASSET_SQUAT_START_BCA);
AnimationFileRef g_squat_wait_animation_file(ASSET_SQUAT_WAIT_BCA);
AnimationFileRef g_star_get_animation_file(ASSET_STAR_GET_BCA);
AnimationFileRef g_star_open_animation_file(ASSET_STAR_OPEN_BCA);
AnimationFileRef g_struggle_animation_file(ASSET_STRUGGLE_BCA);
AnimationFileRef g_su_hipat_animation_file(ASSET_SU_HIPAT_BCA);
AnimationFileRef g_su_hiped_animation_file(ASSET_SU_HIPED_BCA);
AnimationFileRef g_su_hipsr_animation_file(ASSET_SU_HIPSR_BCA);
AnimationFileRef g_su_jump_animation_file(ASSET_SU_JUMP_BCA);
AnimationFileRef g_su_jump_end_animation_file(ASSET_SU_JUMP_END_BCA);
AnimationFileRef g_su_run_animation_file(ASSET_SU_RUN_BCA);
AnimationFileRef g_su_wait_animation_file(ASSET_SU_WAIT_BCA);
AnimationFileRef g_su_walk_animation_file(ASSET_SU_WALK_BCA);
AnimationFileRef g_su_walk_end_animation_file(ASSET_SU_WALK_END_BCA);
AnimationFileRef g_su_walk_start_animation_file(ASSET_SU_WALK_START_BCA);
AnimationFileRef g_swim_animation_file(ASSET_SWIM_BCA);
AnimationFileRef g_swim_attack_animation_file(ASSET_SWIM_ATTACK_BCA);
AnimationFileRef g_swim_carry_animation_file(ASSET_SWIM_CARRY_BCA);
AnimationFileRef g_swim_damage_animation_file(ASSET_SWIM_DAMAGE_BCA);
AnimationFileRef g_swim_die_animation_file(ASSET_SWIM_DIE_BCA);
AnimationFileRef g_swim_in_animation_file(ASSET_SWIM_IN_BCA);
AnimationFileRef g_swim_star_get_animation_file(ASSET_SWIM_STAR_GET_BCA);
AnimationFileRef g_swim_throw_animation_file(ASSET_SWIM_THROW_BCA);
AnimationFileRef g_swim_wait_animation_file(ASSET_SWIM_WAIT_BCA);
AnimationFileRef g_tjmp1_animation_file(ASSET_TJMP1_BCA);
AnimationFileRef g_tjmp2_animation_file(ASSET_TJMP2_BCA);
AnimationFileRef g_tree_climb_animation_file(ASSET_TREE_CLIMB_BCA);
AnimationFileRef g_tree_pose_animation_file(ASSET_TREE_POSE_BCA);
AnimationFileRef g_tree_start_animation_file(ASSET_TREE_START_BCA);
AnimationFileRef g_tree_wait_animation_file(ASSET_TREE_WAIT_BCA);
AnimationFileRef g_trned_animation_file(ASSET_TRNED_BCA);
AnimationFileRef g_turn_animation_file(ASSET_TURN_BCA);
AnimationFileRef g_wait_animation_file(ASSET_WAIT_BCA);
AnimationFileRef g_walk_animation_file(ASSET_WALK_BCA);
AnimationFileRef g_wall_wait_animation_file(ASSET_WALL_WAIT_BCA);
AnimationFileRef g_wall_walk_l_animation_file(ASSET_WALL_WALK_L_BCA);
AnimationFileRef g_wall_walk_r_animation_file(ASSET_WALL_WALK_R_BCA);
AnimationFileRef g_win_animation_file(ASSET_WIN_BCA);
AnimationFileRef g_wing_flutter_animation_file(ASSET_WING_FLUTTER_BCA);
AnimationFileRef g_wjmp_animation_file(ASSET_WJMP_BCA);
AnimationFileRef g_wsld_animation_file(ASSET_WSLD_BCA);
TexPatternFileRef g_l_tx_bkdwn_tex_seq_file(ASSET_L_TX_BKDWN_BTP);
TexPatternFileRef g_l_tx_bodytrans_tex_seq_file(ASSET_L_TX_BODYTRANS_BTP);
TexPatternFileRef g_l_tx_damage_start_tex_seq_file(ASSET_L_TX_DAMAGE_START_BTP);
TexPatternFileRef g_l_tx_damage_wait_tex_seq_file(ASSET_L_TX_DAMAGE_WAIT_BTP);
TexPatternFileRef g_l_tx_ed_amazed_tex_seq_file(ASSET_L_TX_ED_AMAZED_BTP);
TexPatternFileRef g_l_tx_firejmp_tex_seq_file(ASSET_L_TX_FIREJMP_BTP);
TexPatternFileRef g_l_tx_fjpend_tex_seq_file(ASSET_L_TX_FJPEND_BTP);
TexPatternFileRef g_l_tx_gas_wait_tex_seq_file(ASSET_L_TX_GAS_WAIT_BTP);
TexPatternFileRef g_l_tx_headtrans_tex_seq_file(ASSET_L_TX_HEADTRANS_BTP);
TexPatternFileRef g_l_tx_jfdwn_tex_seq_file(ASSET_L_TX_JFDWN_BTP);
TexPatternFileRef g_l_tx_lie_end_tex_seq_file(ASSET_L_TX_LIE_END_BTP);
TexPatternFileRef g_l_tx_lie_wait_tex_seq_file(ASSET_L_TX_LIE_WAIT_BTP);
TexPatternFileRef g_l_tx_return_down_tex_seq_file(ASSET_L_TX_RETURN_DOWN_BTP);
TexPatternFileRef g_l_tx_sdown_tex_seq_file(ASSET_L_TX_SDOWN_BTP);
TexPatternFileRef g_l_tx_sleep_end_tex_seq_file(ASSET_L_TX_SLEEP_END_BTP);
TexPatternFileRef g_l_tx_sleep_start_tex_seq_file(ASSET_L_TX_SLEEP_START_BTP);
TexPatternFileRef g_l_tx_sleep_to_lie_tex_seq_file(ASSET_L_TX_SLEEP_TO_LIE_BTP);
TexPatternFileRef g_l_tx_sleep_wait_tex_seq_file(ASSET_L_TX_SLEEP_WAIT_BTP);
TexPatternFileRef g_l_tx_wait_tex_seq_file(ASSET_L_TX_WAIT_BTP);
TexPatternFileRef g_w_tx_bkdwn_tex_seq_file(ASSET_W_TX_BKDWN_BTP);
TexPatternFileRef g_w_tx_damage_start_tex_seq_file(ASSET_W_TX_DAMAGE_START_BTP);
TexPatternFileRef g_w_tx_damage_wait_tex_seq_file(ASSET_W_TX_DAMAGE_WAIT_BTP);
TexPatternFileRef g_w_tx_ed_amazed_tex_seq_file(ASSET_W_TX_ED_AMAZED_BTP);
TexPatternFileRef g_w_tx_firejmp_tex_seq_file(ASSET_W_TX_FIREJMP_BTP);
TexPatternFileRef g_w_tx_fjpend_tex_seq_file(ASSET_W_TX_FJPEND_BTP);
TexPatternFileRef g_w_tx_gas_wait_tex_seq_file(ASSET_W_TX_GAS_WAIT_BTP);
TexPatternFileRef g_w_tx_jfdwn_tex_seq_file(ASSET_W_TX_JFDWN_BTP);
TexPatternFileRef g_w_tx_lie_end_tex_seq_file(ASSET_W_TX_LIE_END_BTP);
TexPatternFileRef g_w_tx_lie_wait_tex_seq_file(ASSET_W_TX_LIE_WAIT_BTP);
TexPatternFileRef g_w_tx_return_down_tex_seq_file(ASSET_W_TX_RETURN_DOWN_BTP);
TexPatternFileRef g_w_tx_sdown_tex_seq_file(ASSET_W_TX_SDOWN_BTP);
TexPatternFileRef g_w_tx_sleep_end_tex_seq_file(ASSET_W_TX_SLEEP_END_BTP);
TexPatternFileRef g_w_tx_sleep_start_tex_seq_file(ASSET_W_TX_SLEEP_START_BTP);
TexPatternFileRef g_w_tx_sleep_to_lie_tex_seq_file(ASSET_W_TX_SLEEP_TO_LIE_BTP);
TexPatternFileRef g_w_tx_sleep_wait_tex_seq_file(ASSET_W_TX_SLEEP_WAIT_BTP);
TexPatternFileRef g_w_tx_wait_tex_seq_file(ASSET_W_TX_WAIT_BTP);
TexPatternFileRef g_y_tx_bkdwn_tex_seq_file(ASSET_Y_TX_BKDWN_BTP);
TexPatternFileRef g_y_tx_damage_start_tex_seq_file(ASSET_Y_TX_DAMAGE_START_BTP);
TexPatternFileRef g_y_tx_damage_wait_tex_seq_file(ASSET_Y_TX_DAMAGE_WAIT_BTP);
TexPatternFileRef g_y_tx_firejmp_tex_seq_file(ASSET_Y_TX_FIREJMP_BTP);
TexPatternFileRef g_y_tx_fjpend_tex_seq_file(ASSET_Y_TX_FJPEND_BTP);
TexPatternFileRef g_y_tx_gas_wait_tex_seq_file(ASSET_Y_TX_GAS_WAIT_BTP);
TexPatternFileRef g_y_tx_jfdwn_tex_seq_file(ASSET_Y_TX_JFDWN_BTP);
TexPatternFileRef g_y_tx_lie_end_tex_seq_file(ASSET_Y_TX_LIE_END_BTP);
TexPatternFileRef g_y_tx_lie_wait_tex_seq_file(ASSET_Y_TX_LIE_WAIT_BTP);
TexPatternFileRef g_y_tx_return_down_tex_seq_file(ASSET_Y_TX_RETURN_DOWN_BTP);
TexPatternFileRef g_y_tx_sdown_tex_seq_file(ASSET_Y_TX_SDOWN_BTP);
TexPatternFileRef g_y_tx_sleep_end_tex_seq_file(ASSET_Y_TX_SLEEP_END_BTP);
TexPatternFileRef g_y_tx_sleep_start_tex_seq_file(ASSET_Y_TX_SLEEP_START_BTP);
TexPatternFileRef g_y_tx_sleep_to_lie_tex_seq_file(ASSET_Y_TX_SLEEP_TO_LIE_BTP);
TexPatternFileRef g_y_tx_sleep_wait_tex_seq_file(ASSET_Y_TX_SLEEP_WAIT_BTP);
TexPatternFileRef g_y_tx_wait_tex_seq_file(ASSET_Y_TX_WAIT_BTP);
TexPatternFileRef g_tx_bkdwn_tex_seq_file(ASSET_TX_BKDWN_BTP);
TexPatternFileRef g_tx_damage_start_tex_seq_file(ASSET_TX_DAMAGE_START_BTP);
TexPatternFileRef g_tx_damage_wait_tex_seq_file(ASSET_TX_DAMAGE_WAIT_BTP);
TexPatternFileRef g_tx_ed_kiss_to_pose_tex_seq_file(ASSET_TX_ED_KISS_TO_POSE_BTP);
TexPatternFileRef g_tx_ed_kiss_wait_tex_seq_file(ASSET_TX_ED_KISS_WAIT_BTP);
TexPatternFileRef g_tx_firejmp_tex_seq_file(ASSET_TX_FIREJMP_BTP);
TexPatternFileRef g_tx_fjpend_tex_seq_file(ASSET_TX_FJPEND_BTP);
TexPatternFileRef g_tx_gas_wait_tex_seq_file(ASSET_TX_GAS_WAIT_BTP);
TexPatternFileRef g_tx_jfdwn_tex_seq_file(ASSET_TX_JFDWN_BTP);
TexPatternFileRef g_tx_lie_end_tex_seq_file(ASSET_TX_LIE_END_BTP);
TexPatternFileRef g_tx_lie_wait_tex_seq_file(ASSET_TX_LIE_WAIT_BTP);
TexPatternFileRef g_tx_return_down_tex_seq_file(ASSET_TX_RETURN_DOWN_BTP);
TexPatternFileRef g_tx_sdown_tex_seq_file(ASSET_TX_SDOWN_BTP);
TexPatternFileRef g_tx_sleep_end_tex_seq_file(ASSET_TX_SLEEP_END_BTP);
TexPatternFileRef g_tx_sleep_start_tex_seq_file(ASSET_TX_SLEEP_START_BTP);
TexPatternFileRef g_tx_sleep_to_lie_tex_seq_file(ASSET_TX_SLEEP_TO_LIE_BTP);
TexPatternFileRef g_tx_sleep_wait_tex_seq_file(ASSET_TX_SLEEP_WAIT_BTP);
TexPatternFileRef g_tx_wait_tex_seq_file(ASSET_TX_WAIT_BTP);

daPly_c::MachineState st_walk = { &daPly_c::st_walk_init, &daPly_c::st_walk_main, 0 };
daPly_c::MachineState daPly_c::s_state_wait
        = { &daPly_c::st_wait_init, &daPly_c::st_wait_main, &daPly_c::st_wait_cleanup };
daPly_c::MachineState st_turn_around = { &daPly_c::st_turn_around_init, &daPly_c::st_turn_around_main, 0 };
daPly_c::MachineState st_jump = { &daPly_c::st_jump_init, &daPly_c::st_jump_main, 0 };
daPly_c::MachineState st_fall = { &daPly_c::st_fall_init, &daPly_c::st_fall_main, 0 };
daPly_c::MachineState st_side_flip = { &daPly_c::st_side_flip_init, &daPly_c::st_side_flip_main, 0 };
daPly_c::MachineState st_slide_kick_recover
        = { &daPly_c::st_slide_kick_recover_init, &daPly_c::st_side_flip_main, 0 };
daPly_c::MachineState st_fly = { &daPly_c::st_fly_init, &daPly_c::st_fly_main, 0 };
daPly_c::MachineState daPly_c::s_state_owl = { &daPly_c::st_owl_init, &daPly_c::st_owl_main, &daPly_c::st_owl_cleanup };
daPly_c::MachineState st_wind_carry = { &daPly_c::st_wind_carry_init, &daPly_c::st_wind_carry_main, 0 };
daPly_c::MachineState st_balloon
        = { &daPly_c::st_balloon_init, &daPly_c::st_balloon_main, &daPly_c::st_balloon_cleanup };
daPly_c::MachineState st_tornado_spin = { &daPly_c::st_tornado_spin_init, &daPly_c::st_tornado_spin_main, 0 };
daPly_c::MachineState st_cannon
        = { &daPly_c::st_cannon_init, &daPly_c::st_cannon_main, &daPly_c::st_cannon_cleanup };
daPly_c::MachineState st_shell = { &daPly_c::st_shell_init, &daPly_c::st_shell_main, &daPly_c::st_shell_cleanup };
daPly_c::MachineState st_stomach_slide = { &daPly_c::st_stomach_slide_init, &daPly_c::st_stomach_slide_main, 0 };
daPly_c::MachineState st_butt_slide = { &daPly_c::st_butt_slide_init, &daPly_c::st_butt_slide_main, 0 };
daPly_c::MachineState st_hold_light
        = { &daPly_c::st_hold_light_init, &daPly_c::st_hold_light_main, &daPly_c::st_hold_light_cleanup };
daPly_c::MachineState st_hold_heavy = { &daPly_c::st_hold_heavy_init, &daPly_c::st_hold_heavy_main, 0 };
daPly_c::MachineState st_wall_slide = { &daPly_c::st_wall_slide_init, &daPly_c::st_wall_slide_main, 0 };
daPly_c::MachineState st_wall_jump = { &daPly_c::st_wall_jump_init, &daPly_c::st_wall_jump_main, 0 };
daPly_c::MachineState st_slope_jump = { &daPly_c::st_slope_jump_init, &daPly_c::st_slope_jump_main, 0 };
daPly_c::MachineState st_land = { &daPly_c::st_land_init, &daPly_c::st_land_main, 0 };
daPly_c::MachineState st_on_wall = { &daPly_c::st_on_wall_init, &daPly_c::st_on_wall_main, 0 };
daPly_c::MachineState st_spin = { &daPly_c::st_spin_init, &daPly_c::st_spin_main, &daPly_c::st_spin_cleanup };
daPly_c::MachineState st_crazed_crate = { &daPly_c::st_crazed_crate_init,
                                   &daPly_c::st_crazed_crate_main,
                                   &daPly_c::st_crazed_crate_cleanup };
daPly_c::MachineState st_wait_quicksand = { &daPly_c::st_wait_quicksand_init, &daPly_c::st_wait_quicksand_main, 0 };
daPly_c::MachineState st_jump_quicksand = { &daPly_c::st_jump_quicksand_init, &daPly_c::st_jump_quicksand_main, 0 };
daPly_c::MachineState st_crouch = { &daPly_c::st_crouch_init, &daPly_c::st_crouch_main, 0 };
daPly_c::MachineState st_crawl = { &daPly_c::st_crawl_init, &daPly_c::st_crawl_main, 0 };
daPly_c::MachineState st_back_flip = { &daPly_c::st_back_flip_init, &daPly_c::st_side_flip_main, 0 };
daPly_c::MachineState st_long_jump = { &daPly_c::st_long_jump_init, &daPly_c::st_long_jump_main, 0 };
daPly_c::MachineState st_punch_kick = { &daPly_c::st_punch_kick_init, &daPly_c::st_punch_kick_main, 0 };
daPly_c::MachineState st_ground_pound = { &daPly_c::st_ground_pound_init,
                                   &daPly_c::st_ground_pound_main,
                                   &daPly_c::st_ground_pound_cleanup };
daPly_c::MachineState st_dive = { &daPly_c::st_dive_init, &daPly_c::st_stomach_slide_main, 0 };
daPly_c::MachineState st_throw = { &daPly_c::st_throw_init, &daPly_c::st_throw_main, 0 };
daPly_c::MachineState st_grab_bowser_tail = { &daPly_c::st_grab_bowser_tail_init,
                                       &daPly_c::st_grab_bowser_tail_main,
                                       &daPly_c::st_grab_bowser_tail_cleanup };
daPly_c::MachineState st_swing_player = { &daPly_c::st_swing_player_init,
                                   &daPly_c::st_swing_player_main,
                                   &daPly_c::st_swing_player_cleanup };
daPly_c::MachineState st_sweep_kick = { &daPly_c::st_sweep_kick_init, &daPly_c::st_sweep_kick_main, 0 };
daPly_c::MachineState st_slide_kick = { &daPly_c::st_slide_kick_init, &daPly_c::st_slide_kick_main, 0 };
daPly_c::MachineState st_camera_zoom
        = { &daPly_c::st_camera_zoom_init, &daPly_c::st_camera_zoom_main, &daPly_c::st_camera_zoom_cleanup };
daPly_c::MachineState st_null = { &daPly_c::st_null_init, &daPly_c::st_null_main, &daPly_c::st_null_cleanup };
daPly_c::MachineState st_swim = { &daPly_c::st_swim_init, &daPly_c::st_swim_main, &daPly_c::st_swim_cleanup };
daPly_c::MachineState st_water_jump = { &daPly_c::st_water_jump_init, &daPly_c::st_side_flip_main, 0 };
daPly_c::MachineState st_metal_water_ground = { &daPly_c::st_metal_water_ground_init,
                                         &daPly_c::st_metal_water_ground_main,
                                         &daPly_c::st_swim_cleanup };
daPly_c::MachineState st_metal_water_water = { &daPly_c::st_metal_water_water_init,
                                        &daPly_c::st_metal_water_water_main,
                                        &daPly_c::st_swim_cleanup };
daPly_c::MachineState st_climb = { &daPly_c::st_climb_init, &daPly_c::st_climb_main, &daPly_c::st_climb_cleanup };
daPly_c::MachineState st_headstand
        = { &daPly_c::st_headstand_init, &daPly_c::st_headstand_main, &daPly_c::st_climb_cleanup };
daPly_c::MachineState st_climb_jump = { &daPly_c::st_wall_jump_init, &daPly_c::st_wall_jump_main, 0 };
daPly_c::MachineState st_headstand_jump = { &daPly_c::st_headstand_jump_init, &daPly_c::st_side_flip_main, 0 };
daPly_c::MachineState st_ledge_hang
        = { &daPly_c::st_ledge_hang_init, &daPly_c::st_ledge_hang_main, &daPly_c::st_ledge_hang_cleanup };
daPly_c::MachineState st_ledge_grab = { &daPly_c::st_ledge_grab_init, &daPly_c::st_ledge_grab_main, 0 };
daPly_c::MachineState st_ceiling_grate = { &daPly_c::st_ceiling_grate_init, &daPly_c::st_ceiling_grate_main, 0 };
daPly_c::MachineState st_yoshi_power
        = { &daPly_c::st_yoshi_power_init, &daPly_c::st_yoshi_power_main, &daPly_c::st_yoshi_power_cleanup };
daPly_c::MachineState st_swallow = { &daPly_c::st_swallow_init, &daPly_c::st_swallow_main, 0 };
daPly_c::MachineState st_in_yoshi_mouth = { &daPly_c::st_in_yoshi_mouth_init,
                                     &daPly_c::st_in_yoshi_mouth_main,
                                     &daPly_c::st_in_yoshi_mouth_cleanup };
daPly_c::MachineState st_small_launch_up
        = { &daPly_c::st_small_launch_up_init, &daPly_c::st_small_launch_up_main, 0 };
daPly_c::MachineState st_hurt = { &daPly_c::st_hurt_init, &daPly_c::st_hurt_main, &daPly_c::st_hurt_cleanup };
daPly_c::MachineState st_hurt_water = { &daPly_c::st_hurt_water_init, &daPly_c::st_hurt_water_main, 0 };
daPly_c::MachineState st_electrocute = { &daPly_c::st_electrocute_init, &daPly_c::st_electrocute_main, 0 };
daPly_c::MachineState st_burn_fire = { &daPly_c::st_burn_fire_init, &daPly_c::st_burn_fire_main, 0 };
daPly_c::MachineState st_burn_lava = { &daPly_c::st_burn_lava_init, &daPly_c::st_burn_lava_main, 0 };
daPly_c::MachineState st_dead_hit = { &daPly_c::st_dead_hit_init, &daPly_c::st_dead_hit_main, 0 };
daPly_c::MachineState st_dead_pit = { &daPly_c::st_dead_pit_init, &daPly_c::st_dead_pit_main, 0 };
daPly_c::MachineState st_grabbed
        = { &daPly_c::st_grabbed_init, &daPly_c::st_grabbed_main, &daPly_c::st_grabbed_cleanup };
daPly_c::MachineState st_thrown
        = { &daPly_c::st_thrown_init, &daPly_c::st_thrown_main, &daPly_c::st_thrown_cleanup };
daPly_c::MachineState st_no_control
        = { &daPly_c::st_no_control_init, &daPly_c::st_no_control_main, &daPly_c::st_no_control_cleanup };
daPly_c::MachineState st_debug_fly = { &daPly_c::st_debug_fly_init, &daPly_c::st_debug_fly_main, 0 };
daPly_c::MachineState st_teleport = { &daPly_c::st_teleport_init, &daPly_c::st_teleport_main, 0 };
daPly_c::MachineState st_squish
        = { &daPly_c::st_squish_init, &daPly_c::st_squish_main, &daPly_c::st_squish_cleanup };
daPly_c::MachineState st_dizzy_stars
        = { &daPly_c::st_dizzy_stars_init, &daPly_c::st_dizzy_stars_main, &daPly_c::st_dizzy_stars_cleanup };
daPly_c::MachineState st_bonk = { &daPly_c::st_bonk_init, &daPly_c::st_bonk_main, 0 };
daPly_c::MachineState st_bowser_earthquake
        = { &daPly_c::st_bowser_earthquake_init, &daPly_c::st_bowser_earthquake_main, 0 };
daPly_c::MachineState st_stuck_in_ground
        = { &daPly_c::st_stuck_in_ground_init, &daPly_c::st_stuck_in_ground_main, 0 };
daPly_c::MachineState st_talk = { &daPly_c::st_talk_init, &daPly_c::st_talk_main, &daPly_c::st_talk_cleanup };
daPly_c::MachineState st_level_enter
        = { &daPly_c::st_level_enter_init, &daPly_c::st_level_enter_main, &daPly_c::st_level_enter_cleanup };
daPly_c::MachineState st_respawn = { &daPly_c::st_respawn_init, &daPly_c::st_respawn_main, 0 };
daPly_c::MachineState st_opening_wake_up
        = { &daPly_c::st_opening_wake_up_init, &daPly_c::st_opening_wake_up_main, 0 };
daPly_c::MachineState st_ending_fly = { &daPly_c::st_ending_fly_init, &daPly_c::st_ending_fly_main, 0 };

blend_color_ramp s_cap_toon_ramp;

void (daPly_c::* s_character_air_handlers[4])() = {
    pmf_player_update_jump_gravity.pmf,
    pmf_player_update_luigi_scuttle.pmf,
    pmf_player_update_jump_gravity_2.pmf,
    &daPly_c::update_yoshi_flutter,
};
void (daPly_c::* s_no_control_starts[20])() = {
    pmf_player_start_collect.pmf,
    pmf_player_start_collect_2.pmf,
    pmf_player_start_collect_3.pmf,
    pmf_player_start_collect_4.pmf,
    &daPly_c::start_no_control_facing_camera,
    &daPly_c::start_watch_event,
    &daPly_c::start_warp,
    &daPly_c::start_enter_door,
    &daPly_c::start_change_cap,
    &daPly_c::start_boo_cage_jump,
    &daPly_c::start_enter_star_door,
    &daPly_c::start_unlock_key_door,
    &daPly_c::start_wait_before_walk,
    &daPly_c::start_mega_grow,
    &daPly_c::start_unlock_star_door,
    &daPly_c::start_put_on_cap,
    &daPly_c::start_character_intro,
    &daPly_c::start_white_door_reward,
    &daPly_c::start_head_track_target,
    &daPly_c::start_wait_for_big_door,
};
void (daPly_c::* s_level_enter_steps[7])() = {
    &daPly_c::update_level_enter_fall,     &daPly_c::update_level_enter_landing,
    &daPly_c::finish_level_enter,          &daPly_c::update_level_enter_fly_in,
    pmf_player_level_enter_find_water.pmf, &daPly_c::launch_level_enter,
    &daPly_c::update_level_enter_show_key,
};

daPly_c* da_ply_c_class_init()
{
    return new daPly_c;
}

EndingFlightPoint g_jumbo_star_keyframes[27] = {
    { 20, 0, 713, -2970 },      { 30, 0, 680, -3500 },      { 40, 1000, 700, -4000 },
    { 50, 2500, 750, -3500 },   { 50, 3500, 800, -2000 },   { 50, 4000, 850, 0 },
    { 50, 3500, 900, 2000 },    { 50, 2000, 950, 3500 },    { 50, 0, 1000, 4000 },
    { 50, -2000, 1050, 3500 },  { 50, -3500, 1100, 2000 },  { 50, -4000, 1150, 0 },
    { 50, -3500, 1200, -2000 }, { 50, -2000, 1250, -3500 }, { 50, 0, 1300, -4000 },
    { 50, 2000, 1350, -3500 },  { 50, 3500, 1400, -2000 },  { 50, 4000, 1450, 0 },
    { 50, 3500, 1500, 2000 },   { 50, 2000, 1600, 3500 },   { 50, 0, 1700, 4000 },
    { 50, -2000, 1800, 3500 },  { 50, -3500, 1900, 2000 },  { 30, -4000, 2000, 0 },
    { 0, -3500, 2100, -2000 },  { 0, -2000, 2200, -3500 },  { 0, 0, 2300, -4000 },
};
