#define WATER_TATUMAKI_POS_SHIFT 3

enum DaWaterTatumakiCAssetId {
    ASSET_WATER_TATUMAKI_BCA = 0x04a8,
    ASSET_WATER_TATUMAKI_BMD = 0x04a9
};

#pragma defer_codegen off

#include "game/actor/spawn_params.h"
#include "game/actors/object/whirlpool.h"
#include "game/actor/game_actor.h"
#include "game/game_common.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_texture_srt.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/particle/particle_engine.h"

enum {
    kAnimSpeed = 0x1000,
    SPIN_TARGET = 0x1000,
    kSpinStep = 0x200,
    TIGHT_RADIUS = 0x100,
    RADIUS_STEP = 0x1000,
    FUNNEL_DEPTH = 0x64000,
    SINK_STEP = 0x4000,
    CHASE_STEP = 0x1e000,
    HALF_TURN = 0x8000,
    LOOK_DOWN = -0x2000,
    PULL_TILT = 0x2000,
    CAPTURE_REACH = 0x12c000,
    DRAW_REACH = 0x44c000,
    DRAW_DIVISOR = 35,
    SPRAY_LIFT = 0x384000,
    SPRAY_EFFECT = 0x139
};

extern "C" ModelFile g_water_tatumaki_model_file;
extern "C" AnimFile g_water_tatumaki_animation_file;
extern daWater_Tatumaki_c::State s_spin_state;
extern daWater_Tatumaki_c::State s_drag_state;
extern BTAFile s_whirlpool_bta;

extern "C" {
extern void kill_player(void);
}

daWater_Tatumaki_c::~daWater_Tatumaki_c() {}

int daWater_Tatumaki_c::state_drag() {
    Vector3 target;
    Vector3 offset;
    Vector3 player_pos;
    daPly_c *player;

    target.x = 0;
    target.y = 0;
    target.z = 0;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    target.z = this->m_pull_radius;
    player = this->closest_player();
    if (player) {
        matrix4_x3_from_rotation_y(&g_scratch_mtx, this->m_pull_angle);
        MTX_MultVec43(&target, &g_scratch_mtx, &offset);
        target.x = this->m_center.x;
        target.y = this->m_center.y;
        target.z = this->m_center.z;
        approach_linear2(this->m_pull_spin, SPIN_TARGET, kSpinStep);
        approach_linear(this->m_pull_radius, TIGHT_RADIUS, RADIUS_STEP);
        approach_linear(this->m_pull_height, this->m_center.y - FUNNEL_DEPTH, SINK_STEP);
        this->m_pull_angle += this->m_pull_spin;
        target.y = this->m_pull_height;
        target.x += offset.x;
        target.z += offset.z;
        approach_linear(this->m_pull_pos, target, CHASE_STEP);
        player->m_pos.x = this->m_pull_pos.x;
        player->m_pos.y = this->m_pull_pos.y;
        player->m_pos.z = this->m_pull_pos.z;
        {
            int ang = this->horz_angle_to_c_player() + HALF_TURN;
            player->m_angle.x = LOOK_DOWN;
            player->m_angle.y = ang;
            player->m_angle.z = 0;
        }
        {
            const Vector3 &p = player->m_pos;
            player_pos = p;
            if (this->m_center.y > player_pos.y) {
                if (this->m_player_killed == 0) {
                    kill_player();
                    this->m_player_killed = 1;
                }
            }
        }
    }
    return 1;
}

int daWater_Tatumaki_c::init_state_drag() {
    daPly_c *player = this->closest_player();
    if (player) {
        const Vector3 *player_pos = &player->m_pos;
        Vector3 pos;
        pos.x = player_pos->x;
        pos.y = player_pos->y;
        pos.z = player_pos->z;
        this->m_pull_angle = vec3_horz_angle(&this->m_pos, &pos);
        this->m_unused_word = 0;
        this->m_pull_height = 0;
        this->m_pull_radius = 0;
        this->m_pull_pos.x = pos.x;
        this->m_pull_pos.y = pos.y;
        this->m_pull_pos.z = pos.z;
        this->m_pull_height = pos.y;
        this->m_pull_radius = vec3_horz_dist(&this->m_center, &pos);
    }
    return 1;
}

int daWater_Tatumaki_c::state_spin() {
    daPly_c *player = this->closest_player();
    if (player != 0) {
        Vector3 pos;
        {
            const Vector3 *player_pos = &player->m_pos;
            pos = *player_pos;
        }

        if (vec3_horz_dist(&this->m_center, &pos) <= CAPTURE_REACH) {
            int dy = this->m_center.y - pos.y;
            if (dy < 0)
                dy = -dy;
            if (dy <= CAPTURE_REACH) {
                player->enter_whirlpool();
                set_state(&s_drag_state);
                return 1;
            }
        }

        if (player->m_is_metal == 0) {
            int dist = vec3_dist(&this->m_center, &pos);
            if (dist < DRAW_REACH) {
                Vector3 pull;
                Vector3 out;
                int speed;
                speed = DRAW_REACH;
                speed -= dist;
                speed = speed / DRAW_DIVISOR;
                pull.x = 0;
                pull.y = 0;
                pull.z = speed;
                out.x = 0;
                out.y = 0;
                out.z = 0;

                matrix4_x3_from_rotation_y(&g_scratch_mtx,
                                        (short)(this->horz_angle_to_c_player() + HALF_TURN));
                matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, PULL_TILT);
                MTX_MultVec43(&pull, &g_scratch_mtx, &out);

                {
                    const Vector3 *player_pos = &player->m_pos;
                    pull = *player_pos;
                }
                pull.x += out.x;
                pull.y += out.y;
                pull.z += out.z;
                player->m_pos.x = pull.x;
                player->m_pos.y = pull.y;
                player->m_pos.z = pull.z;
            }
        }
    }
    return 1;
}

int daWater_Tatumaki_c::init_state_spin() {
    return 1;
}

int daWater_Tatumaki_c::set_state(const State *state) {
    m_state = state;
    const State *s = m_state;
    if (s->enter == 0)
        return 1;
    return (this->*s->enter)();
}

void daWater_Tatumaki_c::update_model_matrix() {
    Vector3 pos;
    vec3_asr(&pos, &m_pos, WATER_TATUMAKI_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, pos.x, pos.y, pos.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model.mat4x3 = g_scratch_mtx;
}

int daWater_Tatumaki_c::cleanup_resources() {
    g_water_tatumaki_model_file.Release();
    g_water_tatumaki_animation_file.Release();
    return 1;
}

void daWater_Tatumaki_c::on_pending_destroy() {}

int daWater_Tatumaki_c::Render() {
    m_texture_transformer.Update(m_anm_model.data);
    m_anm_model.Render(0);
    return 1;
}

int daWater_Tatumaki_c::Behavior() {
    dec_if_above0_short(&m_state_timer);
    if (m_state->execute != 0) {
        (this->*m_state->execute)();
    }
    update_pos(0);

    Vector3 pos = m_pos;
    pos.y += SPRAY_LIFT;
    mParticleID = Particle::System::New(mParticleID, SPRAY_EFFECT, pos.x, pos.y, pos.z, 0, 0);

    m_angle.x = m_prev_angle.x;
    m_angle.y = m_prev_angle.y;
    m_angle.z = m_prev_angle.z;

    update_model_matrix();
    m_texture_transformer.Advance();
    m_anm_model.Advance();
    return 1;
}

int daWater_Tatumaki_c::init_resources() {
    BMDFile *model = dExtSimpleModel_c::load_file(g_water_tatumaki_model_file);
    m_anm_model.set_file(model, 1, -1);

    dExtFrameCtrl_c::load_file(g_water_tatumaki_animation_file);

    BMDFile *loaded_model = (BMDFile *)g_water_tatumaki_model_file.file_ptr;
    dExtAnmTexSRT_c::prepare(*loaded_model, s_whirlpool_bta);
    m_texture_transformer.set_file(s_whirlpool_bta, ANIM_LOOP, kAnimSpeed, 0);

    m_texture_transformer.speed = kAnimSpeed;
    m_anm_model.speed = kAnimSpeed;

    m_center.x = m_pos.x;
    m_center.y = m_pos.y;
    m_center.z = m_pos.z;
    m_center.y -= FUNNEL_DEPTH;

    m_anm_model.set_anim((BCAFile *)g_water_tatumaki_animation_file.file_ptr, ANIM_LOOP, kAnimSpeed, 0);

    set_state(&s_spin_state);
    return 1;
}

daWater_Tatumaki_c *da_water_tatumaki_c_class_init() {
    return new daWater_Tatumaki_c();
}

ModelFile g_water_tatumaki_model_file(ASSET_WATER_TATUMAKI_BMD);
AnimFile g_water_tatumaki_animation_file(ASSET_WATER_TATUMAKI_BCA);

daWater_Tatumaki_c::State s_spin_state = {
    &daWater_Tatumaki_c::init_state_spin,
    &daWater_Tatumaki_c::state_spin,
};
daWater_Tatumaki_c::State s_drag_state = {
    &daWater_Tatumaki_c::init_state_drag,
    &daWater_Tatumaki_c::state_drag,
};

extern "C" SpawnInfo<daWater_Tatumaki_c> g_profile_water_tatumaki = {da_water_tatumaki_c_class_init,
                                                                     246,
                                                                     104,
                                                                     0x00000002,
                                                                     0x01000000,
                                                                     0x01000000,
                                                                     0x01000000,
                                                                     0x01000000};
