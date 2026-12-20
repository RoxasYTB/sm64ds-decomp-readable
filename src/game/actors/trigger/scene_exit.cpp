#include "game/game_common.h"
#include "game/actors/trigger/scene_exit.h"
#include "game/scene/scene_base.h"
#include "engine/display/fader_color.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define ACTOR_DOKAN 298

extern "C" {
void start_exit_fader_wipe(int);
}
void load_level(int level_id, u32 entrance_id, int star_id, u32 load_mode, s8 return_entrance_id);
int is_star_collected_in_level(signed char level_id, int star_id);

extern u8 g_level_entry_band;
extern unsigned char g_local_player_id;
extern daPly_c* g_players[];
extern signed char g_next_sublevel;
extern signed char g_current_sublevel;
extern unsigned char g_current_star_id;
extern dCamera_c* g_camera;
extern dFdColor_c g_scene_color_fader;

daChScene_c* da_ch_scene_c_class_init()
{
    return new daChScene_c();
}

extern "C" SpawnInfo<daChScene_c> g_profile_ch_scene = {
    da_ch_scene_c_class_init, 0x015d, 0x015d, 0, 0, 0, 0, 0,
};

s32 daChScene_c::init_resources()
{
    if (g_current_sublevel == SUBLEVEL_KAIZOKU_IRIE && g_current_star_id != 1) {
        if (is_star_collected_in_level(SUBLEVEL_KAIZOKU_IRIE, 1) != 0)
            return 0;
    }

    if ((unsigned char)(create_param >> 24) == SUBLEVEL_WATER_LAND) {
        if (is_star_collected_in_level(SUBLEVEL_WATER_LAND, 1) != 0) {
            m_pos.x += FX32_CONST(2050);
        }
    }

    if (g_current_sublevel == SUBLEVEL_HORISOKO) {
        m_scale.x = FX32_CONST(11200);
        m_scale.y = FX32_CONST(12800);
    } else if (g_current_sublevel == SUBLEVEL_RAINBOW_MARIO) {
        m_scale.x = FX32_CONST(16000);
        m_scale.y = FX32_CONST(16000);
    } else {
        m_scale.x = (((create_param & 15) + 1) * FX32_CONST(100)) >> 1;
        m_scale.y = (((create_param >> 4) & 15) + 1) * FX32_CONST(100);
    }

    if (m_angle.x == 0) {
        m_scale.x += FX32_CONST(100);
        m_scale.y += FX32_CONST(100);
        m_pos.y -= FX32_CONST(50);
    }

    matrix4_x3_from_translation(&m_inv_mat, m_pos.x, m_pos.y, m_pos.z);
    matrix4_x3_apply_in_place_to_rotation_y(&m_inv_mat, -m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_x(&m_inv_mat, -m_angle.x);
    MTX_Inverse43(&m_inv_mat, &m_inv_mat);

    m_pos.y += m_scale.y >> 1;
    return 1;
}

s32 daChScene_c::behavior()
{
    FxVec3 held_local_pos;
    FxVec3 local_pos;
    daPly_c* player = g_players[g_local_player_id];
    if (m_horz_speed != 0) {
        MTX_MultVec43(&player->m_pos, &m_inv_mat, &held_local_pos);
        if (held_local_pos.z > m_horz_speed || held_local_pos.z < -FX32_CONST(768)) {
            held_local_pos.z = m_horz_speed;
            g_scratch_mtx = m_inv_mat;
            MTX_Inverse43(&g_scratch_mtx, &g_scratch_mtx);
            MTX_MultVec43(&held_local_pos, &g_scratch_mtx, &player->m_pos);
        }
        m_horz_speed -= FX32_CONST(32);
        if (m_horz_speed < -FX32_CONST(768)) {
            m_horz_speed = -FX32_CONST(768);
            if (g_next_sublevel < 0) {
                load_destination_level();
                dScene_c::set_and_stop_color_fader();
                g_scene_color_fader.color = GX_RGB(31, 31, 31);
            }
        }
    } else {
        if (g_next_sublevel < 0) {
            if (player->is_state_entering_level() == 0) {
                MTX_MultVec43(&player->m_pos, &m_inv_mat, &local_pos);
                {
                    int a = local_pos.x;
                    if (a < 0)
                        a = -a;
                    if (a <= m_scale.x) {
                        if (local_pos.y >= 0 && local_pos.y <= m_scale.y) {
                            if ((local_pos.z ^ m_scale.z) < 0) {
                                dCamera_c* cam;
                                m_angle.z = 0;
                                if (local_pos.y > FX32_CONST(256)) {
                                    m_angle.z = 2;
                                } else if (local_pos.y > FX32_CONST(96)) {
                                    m_angle.z = 1;
                                }
                                cam = g_camera;
                                if (player->is_in_no_control_kind(PLAYER_NOCTRL_ENTER_DOOR)) {
                                    load_destination_level();
                                    start_exit_fader_wipe(6);
                                    cam->hold_for_script();
                                } else {
                                    player->set_no_control_state(PLAYER_NOCTRL_WARP, -1, 0);
                                    if (m_angle.x != 0) {
                                        dActor_c* o;
                                        load_destination_level();
                                        start_exit_fader_wipe(5);
                                        cam->hold_for_script();
                                        o = dActor_c::find_with_actor_id(ACTOR_DOKAN, 0);
                                        while (o != 0) {
                                            if (vec3_dist(&o->m_pos, &m_pos) < FX32_CONST(300))
                                                break;
                                            o = dActor_c::find_with_actor_id(ACTOR_DOKAN, o);
                                        }
                                        if (o != 0) {
                                            sound_play_bank2_2_d(NCS_SE_SYS_DOKAN_IN);
                                        } else if (g_next_sublevel == SUBLEVEL_CAVE) {
                                            sound_play_bank2_2_d(NCS_SE_SYS_DECIDE);
                                        } else {
                                            sound_play_bank2_2_d(NCS_SE_SYS_PIPEWARP);
                                        }
                                    } else {
                                        int t = (signed char)(int)((create_param >> 24));
                                        if (t == SUBLEVEL_CLOCK_TOWER || t == SUBLEVEL_WATER_LAND) {
                                            load_destination_level();
                                            dScene_c::set_and_stop_color_fader();
                                            g_scene_color_fader.color = GX_RGB(31, 31, 31);
                                        }
                                        m_horz_speed = local_pos.z;
                                        cam->look_at_exit(*this);
                                        sound_play_bank2_2_d(NCS_SE_SYS_DECIDE);
                                    }
                                }
                            }
                        }
                    }
                }
                m_scale.z = local_pos.z;
            }
        }
    }
    return 1;
}

s32 daChScene_c::render()
{
    return 1;
}

void daChScene_c::on_pending_destroy()
{ }

s32 daChScene_c::cleanup_resources()
{
    return 1;
}

void daChScene_c::load_destination_level()
{
    g_level_entry_band = (u8)m_angle.z;
    {
        u32 v = create_param;
        u32 hi = v >> 24;
        u32 mid = (v >> 8) & 0xff;
        if (mid == 0xff)
            mid = -1;
        load_level((s8)hi, (u8)(v >> 16), -1, 0, (s8)mid);
    }
}
