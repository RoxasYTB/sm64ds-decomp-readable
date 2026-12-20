#include "game/actors/trigger/endless_stairs_music.h"
#include "game/actor/spawn_params.h"
#include "base_types.h"
#include "engine/render/distance_fog.h"
#include "game/game_decls.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_player.h"
#include "engine/save/save_section.h"
#include "game/camera/camera.h"
#include "game/player/player_actor.h"
#include "game/actors/object/door.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define MUGEN_BGM_PARAM1_MASK 15
#define MUGEN_BGM_TRACK_MODE_BEHIND 2
#define MUGEN_BGM_FOG_FAR 0xffff
#define MUGEN_BGM_STARS_TO_ESCAPE 80
#define MUGEN_BGM_FOG_SCALE 0x40
#define MUGEN_BGM_FOG_NEAR_MIN 0x700
#define MUGEN_BGM_FADE_RATE 0x1451

extern signed char s_endless_stairs_fog_area_id;
extern signed char g_current_area_id;
extern DistanceFog* s_endless_stairs_fog;
extern u8 g_local_player_id;
extern daPly_c* g_players[];
extern FxVec3 g_zero_vector3;
extern dCamera_c* g_camera;

u8 count_stars(void);
daMugenBGM_c* da_mugen_bgm_c_class_init(void)
{
    return new daMugenBGM_c;
}

extern "C" SpawnInfo<daMugenBGM_c> g_profile_mugen_bgm = {
    da_mugen_bgm_c_class_init, 0x015f, 0x015f, 0, 0, 0, 0, 0,
};

int daMugenBGM_c::init_resources()
{
    DistanceFog* p;

    const daMugenBGM_c* ro = this;
    create_param = ro->create_param & MUGEN_BGM_PARAM1_MASK;
    if (create_param != 1) {
        s_endless_stairs_fog_angle = m_angle.y;
        p = new DistanceFog;
        s_endless_stairs_fog = p;
        if (p != 0) {
            p->init(0, FX32_CONST(0.4375), FX32_CONST(0.8125));
        }
        s_endless_stairs_fog_area_id = m_area_id;
    }
    m_area_id = -1;
    m_angle.y = -m_angle.y;
    return 1;
}

int daMugenBGM_c::behavior()
{
    int vol;
    int flag;
    int depth;
    int color;
    FxVec3 diff;
    FxVec3 rotated;

    vec3_sub(&diff, &g_players[g_local_player_id]->m_pos, &m_pos);
    vec3_rotate_y_and_translate(&rotated, &g_zero_vector3, m_angle.y, &diff);

    if (create_param == 1) {
        int z = rotated.z;
        int x = rotated.x;
        int az = (z < 0) ? -z : z;
        if (x < 0)
            x = -x;
        if (x < FX32_CONST(800)) {
            int y = rotated.y;
            if (y > -FX32_CONST(300) && y < FX32_CONST(1500) && az > FX32_CONST(50) && az < FX32_CONST(200))
                g_music_track_mode_override = (z < 0) ? MUGEN_BGM_TRACK_MODE_BEHIND : -1;
        }
        return 1;
    }

    depth = MUGEN_BGM_FOG_FAR;
    vol = SOUND_VOLUME_MAX;
    color = depth;
    flag = 0;

    if (count_stars() < MUGEN_BGM_STARS_TO_ESCAPE || g_save_block.file.m_character != PLAYER_CHAR_MARIO) {
        int x = rotated.x;
        color = GX_RGB(0, 8, 3);
        if (x < 0)
            x = -x;
        if (x < FX32_CONST(512)) {
            int y = rotated.y;
            if (y > -FX32_CONST(50) && y < FX32_CONST(4096) && rotated.z < 0) {
                int d;
                vol = 0;
                flag = SOUND_VOLUME_MAX;
                d = angle_delta(m_angle.y, g_camera->m_angle_y) - DEG(45);
                if (d < 0)
                    d = 0;
                else if (d > FX32_CONST(4))
                    d = FX32_CONST(4);
                depth = FX_MUL(rotated.z, (MUGEN_BGM_FOG_SCALE - (d >> 8))) + MUGEN_BGM_FOG_FAR;
                if (depth < MUGEN_BGM_FOG_NEAR_MIN)
                    depth = MUGEN_BGM_FOG_NEAR_MIN;
            }
        }
    }

    {
        DistanceFog* fog = s_endless_stairs_fog;
        if (fog != 0)
            fog->init(0, (u16)depth, color);
    }

    if (m_horz_speed == 0) {
        if (daDoor_c::is_kuppa_msg_bgm_over() == 0)
            return 1;
        m_horz_speed = 1;
    }

    if (Audio::play_sub(NCS_BGM_MUGEN, vol, flag, MUGEN_BGM_FADE_RATE, 0) != 0) {
        if (flag == 0)
            m_horz_speed = 0;
    }
    return 1;
}

int daMugenBGM_c::render()
{
    return 1;
}

void daMugenBGM_c::on_pending_destroy()
{ }

int daMugenBGM_c::cleanup_resources()
{
    return 1;
}

DistanceFog* daMugenBGM_c::get_active_fog()
{
    if (s_endless_stairs_fog_area_id == g_current_area_id)
        return s_endless_stairs_fog;
    return 0;
}
