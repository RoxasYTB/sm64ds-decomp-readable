enum DaObjPileCAssetId {
    ASSET_PILE_BMD = 0x0481,
    ASSET_PILE_KCL = 0x0482
};

#include "game/game_decls.h"
#include "game/actors/object/stump.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "game/actors/trigger/mega_mushroom_tag.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_PILE_SINK_ATTACK_COOLDOWN_FRAMES 15

#define OBJ_PILE_CLSN_SCALE 0x199

#define OBJ_PILE_STEP_HEIGHT 60
#define OBJ_PILE_NUM_STEPS 3
#define OBJ_PILE_COIN_COUNT 5
#define OBJ_PILE_CIRCLE_JUMP_LIMIT 100
#define OBJ_PILE_CIRCLE_TOTAL 0x30000
enum DaObjPileCActorId {
    ACTOR_KINOKO_TAG = 320,
};

void play_bank3_sound_at_position(unsigned int a, const FxVec3* b);

extern ModelFileRef g_pile_model_file;
extern CollisionFileRef g_pile_collision_file;

#pragma defer_codegen off

daObjPile_c::~daObjPile_c()
{ }

void daObjPile_c::notify_tag_pile_gone()
{
    dActor_c* tag = m_linked_tag;
    if (!tag)
        return;
    if (tag->actor_id_value == ACTOR_KINOKO_TAG)
        ((daObjKinokoTag_c*)tag)->m_linked_pile_gone = 1;
}

void daObjPile_c::sink(int flag)
{
    if (flag != 0) {
        unsigned char n = m_steps_left;
        int m = n * OBJ_PILE_STEP_HEIGHT;
        m_pos.y -= m << 12;
        m_steps_left = 0;
    } else {
        m_pos.y -= FX32_CONST(60);
        m_steps_left--;
    }
    m_attack_cooldown = OBJ_PILE_SINK_ATTACK_COOLDOWN_FRAMES;
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    if (m_steps_left != 0)
        return;

    FxVec3 pos = m_pos;
    pos.y += FX32_CONST(380);
    if (m_busy == 0) {
        if (get_bit_in_death_table() == 0) {
            FxVec3 coin_pos = pos;
            spawn_coins(coin_pos, OBJ_PILE_COIN_COUNT, FX32_CONST(5), 0);
        }
    }
    track_in_death_table();
    notify_tag_pile_gone();
}

void daObjPile_c::on_hit_by_mega_char(daPly_c& player)
{
    if (m_busy)
        return;
    if (&player == 0)
        return;
    if (m_steps_left == 0)
        return;
    if (m_attack_cooldown)
        return;
    player.inc_mega_kill_count();
    poof_dust();
    play_bank3_sound_at_position(NCS_SE_SCT_PILE_HIT, &m_cam_space_pos);
    sink(1);
}

void daObjPile_c::on_ground_pounded(dActor_c& other)
{
    if (&other == 0)
        return;
    if (m_steps_left == 0)
        return;
    if (m_attack_cooldown)
        return;
    Audio::play_bank3(NCS_SE_SCT_PILE_HIT, m_cam_space_pos);
    int f = 0;
    if (other.create_param == PLAYER_CHAR_WARIO || ((daPly_c&)other).m_is_mega != 0)
        f = 1;
    sink(f);
}

s32 daObjPile_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    g_pile_model_file.release();
    g_pile_collision_file.release();
    return 1;
}

s32 daObjPile_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjPile_c::behavior()
{
    daPly_c* player = closest_player();
    if (m_steps_left == OBJ_PILE_NUM_STEPS && get_bit_in_death_table() == 0
        && player->m_pos.y < m_pos.y + FX32_CONST(100)) {
        int angle = horz_angle_to_c_player();
        if (dist_to_c_player() > FX32_CONST(400)) {
            m_angle_delta = 0;
        } else {
            s16 diff = (angle - m_prev_angle);
            int val = m_angle_delta;
            int* p;

            if ((val > 0 && diff < -OBJ_PILE_CIRCLE_JUMP_LIMIT)
                || (val < 0 && diff > OBJ_PILE_CIRCLE_JUMP_LIMIT))
                m_angle_delta = 0;
            p = &m_angle_delta;
            *p = *p + diff;
            {
                int a = m_angle_delta;
                if (a < 0)
                    a = -a;
                if (a > OBJ_PILE_CIRCLE_TOTAL && m_busy == 0 && get_bit_in_death_table() == 0) {
                    FxVec3 v;
                    v.x = m_pos.x;
                    v.y = m_pos.y;
                    v.z = m_pos.z;
                    v.y += FX32_CONST(200);
                    spawn_coins(FxVec3(v.x, v.y, v.z), OBJ_PILE_COIN_COUNT, FX32_CONST(5), 0);
                    track_in_death_table();
                }
            }
        }
        m_prev_angle = angle;
    }
    dec_if_above0_byte(&m_attack_cooldown);
    is_clsn_in_range_on_screen(0, 0);
    return 1;
}

s32 daObjPile_c::init_resources()
{
    BMDFile* m = dExtSimpleModel_c::load_file(g_pile_model_file);
    m_model.set_file(m, 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    KCLFile* k = dBgW_Kc::load_file(g_pile_collision_file);
    m_mesh_collider.set_file(k, m_clsn_mat, OBJ_PILE_CLSN_SCALE, m_angle.y, *(CLPSBlock*)g_pile_clps);
    m_steps_left = OBJ_PILE_NUM_STEPS;
    return 1;
}

daObjPile_c* da_obj_pile_c_class_init()
{
    return new daObjPile_c();
}

ModelFileRef g_pile_model_file(ASSET_PILE_BMD);
CollisionFileRef g_pile_collision_file(ASSET_PILE_KCL);
