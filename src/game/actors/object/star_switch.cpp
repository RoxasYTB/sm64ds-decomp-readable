enum DaObjSwitchCAssetId {
    ASSET_OBJ_BOX_SWITCH_BMD = 0x045c,
    ASSET_OBJ_BOX_SWITCH_KCL = 0x045d,
    ASSET_OBJ_STAR_SWITCH_BMD = 0x048f,
    ASSET_OBJ_STAR_SWITCH_KCL = 0x0490
};

#include "game/game_common.h"
#include "game/actors/object/star_switch.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "game/actors/item/power_star.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OBJ_SWITCH_INIT_RESOURCES_PRESS_TIMER_FRAMES 5
#define OBJ_SWITCH_RESET_TIMERS_PRESS_TIMER_FRAMES 5
#define OBJ_SWITCH_STATE_IDLE_INIT_PRESS_TIMER_FRAMES 5
#define OBJ_SWITCH_STATE_IDLE_MAIN_PRESS_TIMER_FRAMES 5
#define OBJ_SWITCH_STATE_PRESSED_MAIN_TIMER_FRAMES_LIMIT 3
#define OBJ_SWITCH_STATE_TICKING_INIT_PRESS_TIMER_FRAMES 5
#define OBJ_SWITCH_STATE_UNPRESSED_MAIN_TIMER_FRAMES_LIMIT 3

#define OBJ_SWITCH_TIME_LIMIT_PARAM_SHIFT 8
#define OBJ_SWITCH_TIME_LIMIT_PARAM_MASK 0xff
#define OBJ_SWITCH_SWITCH_TYPE_PARAM_MASK 3
#define OBJ_SWITCH_EVENT_BIT_PARAM_SHIFT 3
#define OBJ_SWITCH_EVENT_BIT_PARAM_MASK 15

#define OBJ_SWITCH_CLSN_SCALE 0x199

#define OBJ_SWITCH_TIME_LIMIT_UNSET 0xff
#define OBJ_SWITCH_DEFAULT_TIME_LIMIT 400
#define OBJ_SWITCH_TIME_LIMIT_UNIT 10
#define OBJ_SWITCH_SCALE_X 1
#define OBJ_SWITCH_SCALE_Y 2
#define OBJ_SWITCH_SCALE_Z 4
#define OBJ_SWITCH_SCALE_INSTANT_FRAMES 1
#define OBJ_SWITCH_SCALE_ANIM_FRAMES 3
#define OBJ_SWITCH_MUSIC_DUCKED SOUND_VOLUME_HALF
#define OBJ_SWITCH_MUSIC_NORMAL SOUND_VOLUME_MAX
#define OBJ_SWITCH_MUSIC_RESTORE_RATE 0x64cc
#define OBJ_SWITCH_MUSIC_DUCK_RATE 0xc999
#define OBJ_SWITCH_FAST_TICK_FRAMES 45

enum DaObjSwitchCActorId {
    ACTOR_HANSWITCH = 11,
    ACTOR_STAR_SWITCH = 12,
    ACTOR_STAR = 178,
    ACTOR_PLAYER = 191,
};

namespace Event {
int clear_bit(unsigned int bit);
void set_bit(unsigned int bit);
}

extern "C" {
extern u32 g_next_actor_update_mask;
extern signed char g_current_sublevel;
extern ModelFileRef g_star_box_model_file;
extern daObjSwitch_c::ResourceSet g_switch_resources[];
extern daObjSwitch_c::StateStep s_switch_states[];

#define SWITCH_TYPE_PERMANENT 0
#define SWITCH_TYPE_HOLD 1
#define SWITCH_TYPE_STAR 2

enum DaObjSwitchCState {
    SWITCH_STATE_IDLE = 0,
    SWITCH_STATE_PRESSED = 1,
    SWITCH_STATE_TICKING = 2,
    SWITCH_STATE_UNPRESSED = 3,
    SWITCH_STATE_EXPIRED = 4,
};
extern ModelFileRef g_obj_box_switch_model_file;
extern CollisionFileRef g_obj_box_switch_collision_file;
extern ModelFileRef g_obj_star_switch_model_file;
extern CollisionFileRef g_obj_star_switch_collision_file;
extern void
hold_d_a_obj_switch(void* self, void* file, const Mat4x3* matrix, int scale, s16 angle, void* clps);
int play_bank2_if_not_active(int handle, int sound, short arg);
}
unsigned char is_area_showing(int area);
void load_silver_star_and_number();
void unload_silver_star_and_number();

static inline int is_star_switch(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_STAR_SWITCH;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

daObjSwitch_c* da_obj_switch_c_class_init_hanswitch(void)
{
    return new daObjSwitch_c;
}

daObjSwitch_c* da_obj_switch_c_class_init_star_switch(void)
{
    return new daObjSwitch_c;
}

#pragma push
#pragma long_calls on
void daObjSwitch_c::on_stood_upon(dBgW* collider, dActor_c* owner, dActor_c* other)
{
    static_cast<daObjSwitch_c*>(owner)->on_stood_on(other);
}
#pragma pop

void daObjSwitch_c::on_stood_on(dActor_c* other)
{
    daPly_c* player = static_cast<daPly_c*>(other);
    if (!is_player_actor(other))
        return;
    if (player->m_is_underwater != 0) {
        if (player->m_is_metal == 0) {
            if (player->m_is_mega == 0)
                return;
        }
    }
    if (vec3_dist(&m_pos, &other->m_pos) < FX32_CONST(152))
        m_player_nearby = 1;
}

int daObjSwitch_c::init_resources()
{
    u8 idx;
    void* f;

    m_draw_scale.x = FX32_ONE;
    m_draw_scale.y = FX32_ONE;
    m_draw_scale.z = FX32_ONE;
    m_target_actor_id = 0;
    m_target_actor = 0;
    m_home_area_id = m_area_id;

    if (is_star_switch(this)) {
        m_flags |= ACTOR_UPDATE_MASK_STAR_CUTSCENE;
        m_switch_type = SWITCH_TYPE_STAR;
        mStarID = create_param;
        if (mStarID == STAR_ID_NONE)
            mStarID = 0;
        m_time_limit = (create_param >> OBJ_SWITCH_TIME_LIMIT_PARAM_SHIFT) & OBJ_SWITCH_TIME_LIMIT_PARAM_MASK;
        load_silver_star_and_number();
        dExtSimpleModel_c::load_file(g_star_box_model_file);
        m_resource_idx = 1;
    } else {
        m_switch_type = create_param & OBJ_SWITCH_SWITCH_TYPE_PARAM_MASK;
        m_event_bit = (create_param >> OBJ_SWITCH_EVENT_BIT_PARAM_SHIFT) & OBJ_SWITCH_EVENT_BIT_PARAM_MASK;
        m_time_limit = (create_param >> OBJ_SWITCH_TIME_LIMIT_PARAM_SHIFT) & OBJ_SWITCH_TIME_LIMIT_PARAM_MASK;
        Event::clear_bit(m_event_bit);
        m_resource_idx = 0;
    }

    idx = m_resource_idx;
    f = dExtSimpleModel_c::load_file(*g_switch_resources[idx].model);
    m_model.set_file((BMDFile*)f, 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_matrix();

    idx = m_resource_idx;
    f = dBgW_Kc::load_file(*g_switch_resources[idx].collision);
    m_mesh_collider.set_file(
            (KCLFile*)(f), m_clsn_mat, OBJ_SWITCH_CLSN_SCALE, m_angle.y, *g_switch_resources[idx].clps
    );

    m_mesh_collider.set_stood_on_callback(&on_stood_upon);

    {
        u16 h = m_time_limit;
        if (h == OBJ_SWITCH_TIME_LIMIT_UNSET || h == 0)
            m_time_limit = OBJ_SWITCH_DEFAULT_TIME_LIMIT;
        else
            m_time_limit *= OBJ_SWITCH_TIME_LIMIT_UNIT;
    }
    m_press_timer = OBJ_SWITCH_INIT_RESOURCES_PRESS_TIMER_FRAMES;
    m_pos.y += FX32_CONST(5);
    m_music_fade_done = 1;
    return 1;
}

int daObjSwitch_c::behavior()
{
    dActor_c* a;
    int target_id;
    int v;

    if (is_area_showing(m_home_area_id) == 0) {
        m_area_id = m_home_area_id;
        m_timer = 1;
        scale_over_time(OBJ_SWITCH_SCALE_Y, OBJ_SWITCH_SCALE_INSTANT_FRAMES, FX32_CONST(0.2), FX32_ONE);
        set_state(SWITCH_STATE_IDLE);
        a = dActor_c::find_with_id(m_target_actor_id);
        if (a != 0) {
            static_cast<daStar_c*>(a)->reset_appearance();
        }
    }

    if (is_star_switch(this)) {
        if (find_target_star() != 0) {
            a = dActor_c::find_with_id(m_target_actor_id);
            if (a != 0) {
                m_target_actor = a;
            }
        }
    }

    if (is_star_switch(this)) {
        target_id = m_target_actor_id;
        if (target_id == 0) {
            scale_over_time(OBJ_SWITCH_SCALE_Y, OBJ_SWITCH_SCALE_ANIM_FRAMES, FX32_CONST(0.2), FX32_ONE);
            update_model_pos_and_rot_y();
            if (is_clsn_in_range(0, 0) != 0) {
                update_clsn_matrix();
            }
            return 1;
        }
        if (dActor_c::find_with_id(target_id) == 0) {
            m_target_actor_id = 0;
            m_area_id = m_home_area_id;
            return 1;
        }
    }

    if ((g_next_actor_update_mask & ACTOR_UPDATE_MASK_STAR_CUTSCENE) == 0) {
        m_timer++;
    }
    call_state_behavior();
    update_model_pos_and_rot_y();
    if (is_clsn_in_range(0, 0) != 0) {
        update_clsn_matrix();
    }

    if (m_switch_type == SWITCH_TYPE_STAR) {
        if (m_music_fade_done == 0) {
            v = m_music_volume;
            if (v != OBJ_SWITCH_MUSIC_DUCKED) {
                if (v == OBJ_SWITCH_MUSIC_NORMAL) {
                    if ((g_next_actor_update_mask & ACTOR_UPDATE_MASK_STAR_CUTSCENE) == 0) {
                        m_music_fade_done = Audio::change_music_volume(v, OBJ_SWITCH_MUSIC_RESTORE_RATE);
                    }
                }
            } else {
                m_music_fade_done = Audio::change_music_volume(v, OBJ_SWITCH_MUSIC_DUCK_RATE);
            }
        }
    }

    m_player_nearby = 0;
    return 1;
}

int daObjSwitch_c::render()
{
    m_model.render(&m_draw_scale);
    return 1;
}

int daObjSwitch_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_switch_resources[m_resource_idx].model->release();
    g_switch_resources[m_resource_idx].collision->release();
    if (is_star_switch(this)) {
        unload_silver_star_and_number();
        g_star_box_model_file.release();
    }
    return 1;
}

void daObjSwitch_c::call_state_behavior()
{
    int state = m_state;
    (this->*s_switch_states[state].exec)();
}

void daObjSwitch_c::set_state(int next_state)
{
    m_state = next_state;
    int state = m_state;
    (this->*s_switch_states[state].m_init_slot)();
}

void daObjSwitch_c::reset_timers()
{
    m_timer = 0;
    m_press_timer = OBJ_SWITCH_RESET_TIMERS_PRESS_TIMER_FRAMES;
}

void daObjSwitch_c::state_idle_init()
{
    int ok = 1;
    dActor_c* p;
    m_timer = 0;
    m_press_timer = OBJ_SWITCH_STATE_IDLE_INIT_PRESS_TIMER_FRAMES;
    m_music_fade_done = 0;
    p = dActor_c::find_with_actor_id(ACTOR_HANSWITCH, 0);
    while (p != 0) {
        if (p != this) {
            if (static_cast<daObjSwitch_c*>(p)->m_state != SWITCH_STATE_IDLE)
                ok = 0;
        }
        p = dActor_c::find_with_actor_id(ACTOR_HANSWITCH, p);
    }
    if (ok != 0) {
        p = dActor_c::find_with_actor_id(ACTOR_STAR_SWITCH, 0);
        while (p != 0) {
            if (p != this) {
                if (static_cast<daObjSwitch_c*>(p)->m_state != SWITCH_STATE_IDLE)
                    ok = 0;
            }
            p = dActor_c::find_with_actor_id(ACTOR_STAR_SWITCH, p);
        }
    }
    if (ok != 0)
        m_music_volume = OBJ_SWITCH_MUSIC_NORMAL;
}

void daObjSwitch_c::state_idle_main()
{
    if (m_player_nearby) {
        if (dec_if_above0_byte(&m_press_timer) != 0)
            return;
        set_state(SWITCH_STATE_PRESSED);
        return;
    }
    m_press_timer = OBJ_SWITCH_STATE_IDLE_MAIN_PRESS_TIMER_FRAMES;
}

void daObjSwitch_c::state_pressed_main()
{
    scale_over_time(OBJ_SWITCH_SCALE_Y, OBJ_SWITCH_SCALE_ANIM_FRAMES, FX32_ONE, FX32_CONST(0.2));
    if (m_timer != OBJ_SWITCH_STATE_PRESSED_MAIN_TIMER_FRAMES_LIMIT)
        return;
    Audio::play_bank3(NCS_SE_SCT_RAFTSWITCH, m_cam_space_pos);
    if (is_star_switch(this)) {
        dActor_c* p = m_target_actor;
        if (p != 0) {
            static_cast<daStar_c*>(p)->set_switch_state(1);
            m_area_id = -1;
        }
    } else {
        if (g_current_sublevel == SUBLEVEL_CAVE && m_pos.x == -FX32_CONST(320)) {
            spawn_sound_obj(0);
        }
        Event::set_bit(m_event_bit);
    }
    set_state(SWITCH_STATE_TICKING);
}

void daObjSwitch_c::state_ticking_init()
{
    m_timer = 0;
    m_press_timer = OBJ_SWITCH_STATE_TICKING_INIT_PRESS_TIMER_FRAMES;
    m_music_fade_done = 0;
    m_music_volume = OBJ_SWITCH_MUSIC_DUCKED;
}

void daObjSwitch_c::state_ticking_main()
{
    int diff;
    if (m_switch_type == SWITCH_TYPE_PERMANENT)
        return;
    if (m_switch_type == SWITCH_TYPE_HOLD) {
        if (m_player_nearby == 0) {
            set_state(SWITCH_STATE_UNPRESSED);
            return;
        }
    }
    diff = m_time_limit - m_timer;
    if (!(g_next_actor_update_mask & ACTOR_UPDATE_MASK_STAR_CUTSCENE)) {
        if (diff == OBJ_SWITCH_FAST_TICK_FRAMES) {
            m_tick_sound_handle = 0;
        } else if (diff < OBJ_SWITCH_FAST_TICK_FRAMES) {
            m_tick_sound_handle = play_bank2_if_not_active(m_tick_sound_handle, NCS_SE_SYS_TIMER_FAST, 0);
        } else {
            m_tick_sound_handle = play_bank2_if_not_active(m_tick_sound_handle, NCS_SE_SYS_TIMER_SLOW, 0);
        }
    }
    if (m_timer > m_time_limit) {
        set_state(SWITCH_STATE_EXPIRED);
        return;
    }
    if (m_target_actor == 0)
        return;
    if (static_cast<daStar_c*>(m_target_actor)->m_state != daStar_c::STATE_COLLECT_BEGIN)
        return;
    set_state(SWITCH_STATE_EXPIRED);
}

void daObjSwitch_c::state_unpressed_main()
{
    scale_over_time(OBJ_SWITCH_SCALE_Y, OBJ_SWITCH_SCALE_ANIM_FRAMES, FX32_CONST(0.2), FX32_ONE);
    if (m_timer != OBJ_SWITCH_STATE_UNPRESSED_MAIN_TIMER_FRAMES_LIMIT)
        return;
    Audio::play_bank3(NCS_SE_SCT_RAFTSWITCH, m_cam_space_pos);
    if (is_star_switch(this)) {
        dActor_c* p = m_target_actor;
        if (p != 0 && static_cast<daStar_c*>(p)->m_player == 0) {
            static_cast<daStar_c*>(p)->set_switch_state(0);
        }
        m_area_id = m_home_area_id;
    } else {
        Event::clear_bit(m_event_bit);
    }
    set_state(SWITCH_STATE_IDLE);
}

void daObjSwitch_c::state_expired_main()
{
    if (!is_star_switch(this))
        Event::clear_bit(m_event_bit);
    set_state(SWITCH_STATE_UNPRESSED);
}

void daObjSwitch_c::scale_over_time(int mask, fx32 frames, fx32 base, fx32 target)
{
    fx32 d = FX_Div((fx32)m_timer, frames);
    fx32 diff = target - base;
    fx32 e = FX_MUL(diff, d);
    fx32 v = base + FX_Div(e, FX32_ONE);
    fx32 h = FX_MUL(v, FX32_CONST(60));
    m_displacement_y = FX32_CONST(60) - h;
    if (mask & OBJ_SWITCH_SCALE_X)
        m_draw_scale.x = v;
    if (mask & OBJ_SWITCH_SCALE_Y)
        m_draw_scale.y = v;
    if (mask & OBJ_SWITCH_SCALE_Z)
        m_draw_scale.z = v;
}

void daObjSwitch_c::on_ground_pounded(dActor_c& other)
{
    if (m_state != SWITCH_STATE_IDLE)
        return;
    set_state(SWITCH_STATE_PRESSED);
}

void daObjSwitch_c::update_clsn_matrix()
{
    m_clsn_mat = m_model.mat4x3;
    m_clsn_mat.t.x = m_pos.x;
    m_clsn_mat.t.y = m_pos.y - m_displacement_y;
    m_clsn_mat.t.z = m_pos.z;
    m_mesh_collider.transform(m_clsn_mat, m_angle.y);
}

int daObjSwitch_c::find_target_star()
{
    dActor_c* star;
    if (m_target_actor_id)
        return 0;
    star = dActor_c::find_with_actor_id(ACTOR_STAR, 0);
    while (star) {
        if (mStarID == static_cast<daStar_c*>(star)->mStarID) {
            m_target_actor_id = star->unique_id;
            return 1;
        }
        star = dActor_c::find_with_actor_id(ACTOR_STAR, star);
    }
    return 0;
}

ModelFileRef g_obj_box_switch_model_file(ASSET_OBJ_BOX_SWITCH_BMD);
CollisionFileRef g_obj_box_switch_collision_file(ASSET_OBJ_BOX_SWITCH_KCL);
ModelFileRef g_obj_star_switch_model_file(ASSET_OBJ_STAR_SWITCH_BMD);
CollisionFileRef g_obj_star_switch_collision_file(ASSET_OBJ_STAR_SWITCH_KCL);

daObjSwitch_c::StateStep s_switch_states[5] = {
    { &daObjSwitch_c::state_idle_init, &daObjSwitch_c::state_idle_main },
    { &daObjSwitch_c::reset_timers, &daObjSwitch_c::state_pressed_main },
    { &daObjSwitch_c::state_ticking_init, &daObjSwitch_c::state_ticking_main },
    { &daObjSwitch_c::reset_timers, &daObjSwitch_c::state_unpressed_main },
    { &daObjSwitch_c::reset_timers, &daObjSwitch_c::state_expired_main },
};
