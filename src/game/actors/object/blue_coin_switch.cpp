enum DAObjBcSwitchAssetId {
    ASSET_B_COIN_SWITCH_BMD = 0x043c,
    ASSET_B_COIN_SWITCH_KCL = 0x043d
};

#include "game/actors/object/blue_coin_switch.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "game/game_decls.h"
#include "game/stage/stage_events.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_BC_SWITCH_INIT_RESOURCES_COIN_TIMER_SEED_FRAMES 250

#define OBJ_BC_SWITCH_EVENT_BIT_PARAM_MASK 15
#define OBJ_BC_SWITCH_COIN_TIMER_SEED_PARAM_SHIFT 8
#define OBJ_BC_SWITCH_COIN_TIMER_SEED_PARAM_MASK 0xff
#define OBJ_BC_SWITCH_SEED_UNSET 0xff
#define OBJ_BC_SWITCH_SEED_UNIT_FRAMES 10
#define OBJ_BC_SWITCH_FAST_TICK_FRAMES 45
#define OBJ_BC_SWITCH_MUSIC_FADE_RESTORE 0x64cc
#define OBJ_BC_SWITCH_MUSIC_FADE_DUCK 0xc999

#define OBJ_BC_SWITCH_CLSN_SCALE 0x199

enum DAObjBcSwitchActorId {
    ACTOR_PLAYER = 191,
    ACTOR_BLUE_COIN = 290,
};

extern CollisionFileRef da_obj_bc_switch_c_clsn_file;
extern ModelFileRef da_obj_bc_switch_c_model_file;
extern CLPSBlock g_bc_switch_clps;

extern u8 is_area_showing(s32 idx);

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

daObjBC_Switch_c* da_obj_bc_switch_c_class_init(void)
{
    return new daObjBC_Switch_c();
}

extern "C" SpawnInfo<daObjBC_Switch_c> g_profile_bc_switch = {
    da_obj_bc_switch_c_class_init, 0x000a, 0x014b, 0x00000002, 0x000c8000, 0x000c8000, 0x01000000, 0x01000000,
};

void daObjBC_Switch_c::on_stood_upon(dBgW* collider, dActor_c* self, dActor_c* other)
{
    ((daObjBC_Switch_c*)self)->on_stood_on(other);
}

void daObjBC_Switch_c::on_stood_on(dActor_c* other)
{
    if (!is_player_actor(other))
        return;
    if (((daPly_c*)other)->is_ground_pounding() != 0)
        m_pressed = 1;
}

int daObjBC_Switch_c::init_resources()
{
    void* bmd;
    void* kcl;

    bmd = dExtSimpleModel_c::load_file(da_obj_bc_switch_c_model_file);
    m_model.set_file((BMDFile*)bmd, 1, -1);

    m_event_bit = create_param & OBJ_BC_SWITCH_EVENT_BIT_PARAM_MASK;
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    kcl = dBgW_Kc::load_file(da_obj_bc_switch_c_clsn_file);
    m_mesh_collider.set_file(
            (KCLFile*)kcl, m_clsn_mat, OBJ_BC_SWITCH_CLSN_SCALE, m_angle.y, g_bc_switch_clps
    );

    m_mesh_collider.set_stood_on_callback(&on_stood_upon);

    m_pressed = 0;

    m_stop_pos_y = m_pos.y - FX32_CONST(100);
    m_coin_timer_seed = (create_param >> OBJ_BC_SWITCH_COIN_TIMER_SEED_PARAM_SHIFT)
            & OBJ_BC_SWITCH_COIN_TIMER_SEED_PARAM_MASK;
    m_home_area_id = m_area_id;

    if (m_coin_timer_seed == OBJ_BC_SWITCH_SEED_UNSET || m_coin_timer_seed == 0) {
        m_coin_timer_seed = OBJ_BC_SWITCH_INIT_RESOURCES_COIN_TIMER_SEED_FRAMES;
    } else {
        m_coin_timer_seed *= OBJ_BC_SWITCH_SEED_UNIT_FRAMES;
    }
    return 1;
}

s32 daObjBC_Switch_c::behavior()
{
    u16 t;

    if (m_pressed == 1) {
        m_area_id = -1;
        if (is_area_showing(m_home_area_id) == 0)
            Audio::change_music_volume(SOUND_VOLUME_MAX, FX32_CONST(63));
    }
    if (m_pressed == 1) {
        if (m_pos.y > m_stop_pos_y) {
            m_pos.y = m_pos.y - FX32_CONST(20);
            if (m_pos.y <= m_stop_pos_y) {
                m_pos.y = m_stop_pos_y;
                Event::set_bit(m_event_bit);
                m_coin_timer = m_coin_timer_seed;
                m_mesh_collider.disable();
                poof_dust();
            }
        }
        if (m_coin_timer != 0) {
            if (dec_if_above0_short(&m_coin_timer) == 0) {
                m_coin_timer = 1;
                if (Audio::change_music_volume(SOUND_VOLUME_MAX, OBJ_BC_SWITCH_MUSIC_FADE_RESTORE) != 0)
                    kill_and_track_in_death_table();
            } else {
                t = m_coin_timer;
                if (t == OBJ_BC_SWITCH_FAST_TICK_FRAMES)
                    m_tick_sound = 0;
                else if (t < OBJ_BC_SWITCH_FAST_TICK_FRAMES)
                    m_tick_sound = play_bank2_if_not_active(m_tick_sound, NCS_SE_SYS_TIMER_FAST, 0);
                else
                    m_tick_sound = play_bank2_if_not_active(m_tick_sound, NCS_SE_SYS_TIMER_SLOW, 0);
                Audio::change_music_volume(SOUND_VOLUME_HALF, OBJ_BC_SWITCH_MUSIC_FADE_DUCK);
                if (dActor_c::find_with_actor_id(ACTOR_BLUE_COIN, 0) == 0)
                    m_coin_timer = 1;
            }
        }
    }
    update_model_pos_and_rot_y();
    if (is_clsn_in_range(FX32_CONST(500), 0) != 0)
        update_clsn_pos_and_rot();
    return 1;
}

int daObjBC_Switch_c::render()
{
    if (m_pos.y > m_stop_pos_y)
        m_model.render(0);
    return 1;
}

int daObjBC_Switch_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    da_obj_bc_switch_c_model_file.release();
    da_obj_bc_switch_c_clsn_file.release();
    return 1;
}

ModelFileRef da_obj_bc_switch_c_model_file(ASSET_B_COIN_SWITCH_BMD);
CollisionFileRef da_obj_bc_switch_c_clsn_file(ASSET_B_COIN_SWITCH_KCL);

int g_waterfall_sounds_disabled[4];
