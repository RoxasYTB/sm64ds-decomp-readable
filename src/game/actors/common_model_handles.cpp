#include "engine/file/shared_file_ref.h"

ModelFileRef g_shell_green_model_file(0x03c7);
ModelFileRef g_shell_red_model_file(0x03c8);
ModelFileRef g_one_up_mushroom_model_file(0x9c0f);
ModelFileRef g_scale_up_kinoko_model_file(0x049f);
ModelFileRef g_bombhei_model_file(0x02b6);
ModelFileRef g_coin_yellow_poly4_model_file(0x8006);
ModelFileRef g_coin_yellow_poly32_model_file(0x8005);
ModelFileRef g_coin_red_poly4_model_file(0x8008);
ModelFileRef g_coin_red_poly32_model_file(0x8007);
ModelFileRef g_coin_blue_poly4_model_file(0x9c07);
ModelFileRef g_coin_blue_poly32_model_file(0x9c06);
ModelFileRef g_feather_model_file(0x800c);
ModelFileRef g_p_flower_close_model_file(0x0483);
ModelFileRef g_p_flower_open_model_file(0x0484);
ModelFileRef g_mario_cap_model_file(0x8011);
ModelFileRef g_luigi_cap_model_file(0x8010);
ModelFileRef g_wario_cap_model_file(0x8014);
ModelFileRef g_number_model_file(0x8009);
ModelFileRef g_silver_number_model_file(0x800b);
TexPatternFileRef g_number_texture_sequence_file(0x800a);
TexPatternFileRef g_s_number_texture_sequence_file(0x0453);
ModelFileRef g_abuku_model_file(0x8004);
ModelFileRef g_w_ring_model_file(0x04aa);
ModelFileRef g_kokuten_model_file(0x9c0c);

#include "game/actor/enemy.h"
#include "engine/collision/terrain_query_actor.h"
#include "game/game_common.h"
#include "engine/model/model_simple.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "game/actor/enemy_defeat_ids.h"

#define OV002_DEATH_SPAWN_COIN 1
#define OV002_DEATH_KILL_TRACK 2
#define OV002_DEATH_ENDED     2
#define OV002_POS_TO_MODEL_SHIFT 3

int dEnemyBase_c::update_kill_by_wall_or_ground(dBgCh_Actr* clsn, dExtSimpleModel_c* model, int flags)
{
    FxVec3 v;

    if (m_death_state != ENEMY_DEATH_INVINCIBLE_CHAR)
        return 0;

    if (m_death_timer == 0 || (clsn != 0 && (clsn->is_on_ground() || clsn->is_on_wall()))) {
        if (flags & 1)
            spawn_coin();
        if (flags & OV002_DEATH_KILL_TRACK)
            kill_and_track_in_death_table();
        m_death_state = 0;
        return OV002_DEATH_ENDED;
    }

    m_death_timer -= 1;
    update_pos(0);
    if (clsn != 0)
        update_wm_clsn(*clsn, 0);

    if (model != 0) {
        m_angle.x += m_spin_rate_x;
        m_angle.y += m_spin_rate_y;
        m_angle.z += m_spin_rate_z;
        vec3_asr(&v, &m_pos, OV002_POS_TO_MODEL_SHIFT);
        matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
        matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, on_aimed_at_with_egg() >> 3, 0);
        matrix4_x3_apply_in_place_to_rotation_zxy_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
        matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, (-on_aimed_at_with_egg()) >> 3, 0);
        model->mat4x3 = g_scratch_mtx;
    }
    return 1;
}
