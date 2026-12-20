#include "game/actors/trigger/ambient_sound.h"
#include "game/actor/spawn_params.h"
#include "game/camera/camera.h"
#include "audio/sound_player.h"
#include "engine/save/save_file.h"
#include "game/stage/area_ids.h"
#include "audio/sound_ids.h"

#define SET_SE_SOUND_ID_PARAM_MASK 15
#define SET_SE_FIRST_AMBIENT_EFFECT 1
#define SET_SE_LAST_AMBIENT_EFFECT 4

int s_set_se_sound_ids[] = {
    0x18d, 0x100, 0x101, 0x102, 0x103, 0x81, 0x89, 0x9c, 0x9d, 0x9e,
};
extern int g_waterfall_sounds_disabled[];
extern int g_current_music_id;
extern dCamera_c* g_camera;
extern s8 g_current_sublevel;
extern u8 g_current_star_id;
extern u8 g_game_mode;
extern int g_running_kuppa_script;

int is_star_collected_in_level(s8 level_id, int star_id);

static inline int is_game_mode(int mode)
{
    return g_game_mode == mode;
}

static inline int is_kuppa_script_running()
{
    return g_running_kuppa_script != 0;
}

daSetSE_c* da_set_se_c_class_init()
{
    return new daSetSE_c();
}

extern "C" SpawnInfo<daSetSE_c> g_profile_set_se = {
    da_set_se_c_class_init, 0x015e, 0x015e, 0x64800000, 0, 0x00001000, 0, 0,
};

int daSetSE_c::init_resources()
{
    int disabled;

    if (g_current_sublevel == SUBLEVEL_KAIZOKU_IRIE
        && (g_current_star_id == 1 || is_star_collected_in_level(COURSE_WATER_LAND, 1) == 0))
        return 0;

    int soundID = create_param & SET_SE_SOUND_ID_PARAM_MASK;
    create_param = soundID;

    if (is_game_mode(0) && (g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) == 0
        && !is_kuppa_script_running())
        disabled = 1;
    else
        disabled = 0;

    g_waterfall_sounds_disabled[0] = disabled;
    return 1;
}

int daSetSE_c::behavior()
{
    u32 effect;
    int music;
    dCamera_c* cam;

    if (g_waterfall_sounds_disabled[0] != 0)
        return 1;

    effect = create_param;
    if (effect >= SET_SE_FIRST_AMBIENT_EFFECT && effect <= SET_SE_LAST_AMBIENT_EFFECT) {
        cam = g_camera;
        music = g_current_music_id;
        if (music == NCS_BGM_FIRE || music == NCS_BGM_MUTEKI || music == NCS_BGM_METAL
            || cam->is_underwater())
            return 1;
    }

    m_sound_handle = Audio::play_long(
            m_sound_handle, NCS_SEQARC_SCENE, s_set_se_sound_ids[create_param], m_cam_space_pos, 0
    );
    return 1;
}

int daSetSE_c::render()
{
    return 1;
}

void daSetSE_c::on_pending_destroy()
{ }

int daSetSE_c::cleanup_resources()
{
    return 1;
}
