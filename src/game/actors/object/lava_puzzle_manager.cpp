enum DaObjFlCoinCAssetId {
    ASSET_FL_14_00_BMD = 0x05ff,
    ASSET_FL_14_00_KCL = 0x0600,
    ASSET_FL_14_01_BMD = 0x0601,
    ASSET_FL_14_02_BMD = 0x0602,
    ASSET_FL_14_03_BMD = 0x0603,
    ASSET_FL_14_04_BMD = 0x0604,
    ASSET_FL_14_05_BMD = 0x0605,
    ASSET_FL_14_06_BMD = 0x0606,
    ASSET_FL_14_07_BMD = 0x0607,
    ASSET_FL_14_08_BMD = 0x0608,
    ASSET_FL_14_09_BMD = 0x0609,
    ASSET_FL_14_10_BMD = 0x060a,
    ASSET_FL_14_11_BMD = 0x060b,
    ASSET_FL_14_12_BMD = 0x060c,
    ASSET_FL_14_13_BMD = 0x060d
};

#include "engine/collision/surface_params.h"
#include "game/actors/object/lava_puzzle_piece.h"
#include "game/actors/object/lava_puzzle_manager.h"
#include "game/game_common.h"
#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "game/actors/item/coin.h"
#include "engine/model/model_simple.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_ids.h"

#define OBJ_FL_COIN_STATE_WAIT_STEP_TIMER_FRAMES_LIMIT 24

#define OBJ_FL_COIN_TYPE_PARAM_MASK 0xf
#define OBJ_FL_COIN_SHAKE_FRAMES 20
#define OBJ_FL_COIN_SLIDE_TICKS 4
#define OBJ_FL_COIN_PIECE_COIN_PARAM 2

enum DaObjFlCoinCActorId {
    ACTOR_PLAYER = 191,
};

typedef void (daObjFl_Puzzle_c::*PMF)();
struct Entry {
    PMF pmf;
};

enum {
    ACTOR_ID_FL_COIN = 0x4f,
    ACTOR_ID_COIN = 0x120
};

extern Entry s_fl_puzzle_states[];
extern SharedFilePtr *const s_fl_coin_model_files[];
extern ClsnFile g_fl1400_collision_file;
extern CLPSBlock s_fl_coin_clps_block;
extern const s8 *s_fl_puzzle_step_scripts[];

daObjFl_Puzzle_c *da_obj_fl_puzzle_c_class_init(void) {
    return new daObjFl_Puzzle_c;
}

daObjFl_Coin_c *da_obj_fl_coin_c_class_init(void) {
    return new daObjFl_Coin_c;
}

#pragma push
#pragma long_calls on
void daObjFl_Puzzle_c::StoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other) {
    static_cast<daObjFl_Puzzle_c *>(owner)->mark_touched_by_player(other);
}
#pragma pop

void daObjFl_Puzzle_c::mark_touched_by_player(dActor_c *other) {
    u8 isPlayer = other->actorID == ACTOR_PLAYER;
    if (isPlayer)
        m_had_clsn = 1;
}

s32 daObjFl_Coin_c::init_resources() {
    m_phase = 0;
    m_piece_flags = 0;
    m_live_coin_count = 0;
    return 1;
}

int daObjFl_Puzzle_c::init_resources() {
    m_type = param1 & OBJ_FL_COIN_TYPE_PARAM_MASK;
    m_model.set_file(dExtSimpleModel_c::load_file(*s_fl_coin_model_files[m_type]), 1, -1);
    update_model_matrix();
    update_clsn_matrix();
    m_mesh_collider.set_file(dBgW_Kc::load_file(g_fl1400_collision_file), m_clsn_mat, FX32_CONST(1.0), m_angle.y,
                          s_fl_coin_clps_block);
    m_mesh_collider.set_stood_on_callback(&StoodOnCallback);
    m_step_script = s_fl_puzzle_step_scripts[m_type];
    m_step_index = 0;
    m_unused_word = 0;
    m_step_timer = 0;
    m_had_clsn = 0;
    m_step_active = 1;
    m_state = PIECE_STATE_INIT;
    m_can_spawn_coin = 1;
    return 1;
}

s32 daObjFl_Coin_c::Behavior() {
    switch (m_phase) {
    case 0:
        if (m_piece_flags == (FLCOIN_FLAG_PLAYER_TOUCHED | FLCOIN_FLAG_SCRIPT_WRAPPED)) {
            if (dist_to_c_player() < FX32_CONST(1000)) {
                m_phase++;
            }
        }
        break;
    case 1:
        break;
    }
    return 1;
}

int daObjFl_Puzzle_c::Behavior() {
    advance_step_script();
    (this->*s_fl_puzzle_states[m_state].pmf)();
    daObjFl_Coin_c *mgr = 0;
    unsigned int id = m_coin_mgr_id;
    if (id != 0)
        mgr = (daObjFl_Coin_c *)dActor_c::find_with_id(id);
    if (mgr == 0 || mgr->m_live_coin_count == 0) {
        m_step_timer++;
    }
    update_model_matrix();
    if (is_clsn_in_range(0, 0) != 0)
        update_clsn_matrix();
    return 1;
}

int daObjFl_Puzzle_c::Render() {
    m_model.Render(0);
    return 1;
}

int daObjFl_Puzzle_c::cleanup_resources() {
    unsigned char idx;
    m_mesh_collider.disable();
    idx = m_type;
    s_fl_coin_model_files[idx]->Release();
    g_fl1400_collision_file.Release();
    return 1;
}

void daObjFl_Puzzle_c::update_model_matrix() {
    int x = m_pos.x >> 3;
    int y = (m_pos.y + m_shake_offset_y) >> 3;
    int z = m_pos.z >> 3;
    matrix4_x3_from_translation(&m_model.mat4x3, x, y, z);
}

void daObjFl_Puzzle_c::update_clsn_matrix() {
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y + m_shake_offset_y, m_pos.z);
    m_clsn_mat = g_scratch_mtx;
    m_mesh_collider.Transform(m_clsn_mat, m_angle.y);
}

void daObjFl_Puzzle_c::advance_step_script() {
    daObjFl_Coin_c *a;
    if (m_had_clsn) {
        if (m_coin_mgr_id) {
            a = (daObjFl_Coin_c *)dActor_c::find_with_id(m_coin_mgr_id);
            if (a)
                a->m_piece_flags = FLCOIN_FLAG_PLAYER_TOUCHED;
        }
    }
    if (m_step_active)
        return;
    m_state = m_step_script[m_step_index];
    m_step_index++;
    if (m_step_script[m_step_index] == -1) {
        m_step_index = 0;
        if (m_coin_mgr_id) {
            a = (daObjFl_Coin_c *)dActor_c::find_with_id(m_coin_mgr_id);
            if (a)
                a->m_piece_flags |= FLCOIN_FLAG_SCRIPT_WRAPPED;
        }
    }
    m_step_active = 1;
    m_step_timer = 0;
}

void daObjFl_Puzzle_c::shake_then_slide(int dx, int dz, int slide_ticks) {
    unsigned int st = m_step_timer;

    if (st < OBJ_FL_COIN_SHAKE_FRAMES) {
        if (st & 1) {
            m_shake_offset_y = -FX32_CONST(6);
        } else {
            m_shake_offset_y = 0;
        }
        return;
    }

    if (st == OBJ_FL_COIN_SHAKE_FRAMES) {
        m_shake_offset_y = 0;
        Sound::play_bank3(NCS_SE_SCT_PUZZLE, m_cam_space_pos);
    }

    if (m_step_timer >= slide_ticks + OBJ_FL_COIN_SHAKE_FRAMES) {
        m_state = PIECE_STATE_WAIT;
        m_step_active = 0;
        return;
    }

    m_pos.x += dx;
    m_pos.z += dz;
}

void daObjFl_Puzzle_c::state_init() {
    daObjFl_Coin_c *a = (daObjFl_Coin_c *)dActor_c::find_with_actor_id(ACTOR_ID_FL_COIN, 0);
    if (a != 0) {
        Vector3 &p = a->m_pos;
        m_coin_mgr_id = a->unique_id;
        a->m_pos = Vector3(p.x, m_pos.y, p.z);
        m_step_active = 0;
        m_state++;
        return;
    }
    mark_for_destruction();
}

void daObjFl_Puzzle_c::state_wait() {
    if (m_can_spawn_coin != 0) {
        unsigned int id = m_coin_mgr_id;
        if (id != 0) {
            daObjFl_Coin_c *a = (daObjFl_Coin_c *)dActor_c::find_with_id(id);
            if (a != 0 && a->m_phase == 1) {
                m_can_spawn_coin = 0;
                spawn_coin();
            }
        }
    }
    if (m_step_timer >= OBJ_FL_COIN_STATE_WAIT_STEP_TIMER_FRAMES_LIMIT)
        m_step_active = 0;
}

void daObjFl_Puzzle_c::state_move_neg_x() {
    shake_then_slide(-FX32_CONST(120), 0, OBJ_FL_COIN_SLIDE_TICKS);
}

void daObjFl_Puzzle_c::state_move_pos_x() {
    shake_then_slide(FX32_CONST(120), 0, OBJ_FL_COIN_SLIDE_TICKS);
}

void daObjFl_Puzzle_c::state_move_neg_z() {
    shake_then_slide(0, -FX32_CONST(120), OBJ_FL_COIN_SLIDE_TICKS);
}

void daObjFl_Puzzle_c::state_move_pos_z() {
    shake_then_slide(0, FX32_CONST(120), OBJ_FL_COIN_SLIDE_TICKS);
}

void daObjFl_Puzzle_c::spawn_coin() {
    dActor_c *spawned = dActor_c::spawn(ACTOR_ID_COIN, OBJ_FL_COIN_PIECE_COIN_PARAM, m_pos, 0, m_area_id, -1);
    daObjFl_Coin_c *found;
    if (spawned == 0)
        return;
    if (m_coin_mgr_id == 0)
        return;
    found = (daObjFl_Coin_c *)dActor_c::find_with_id(m_coin_mgr_id);
    if (found == 0)
        return;
    ((daCoin_c *)spawned)->m_puzzle_manager_id = found->unique_id;
    found->m_live_coin_count += 1;
}

void da_obj_fl_puzzle_c_emit_deleting_destructor(daObjFl_Puzzle_c *piece) {
    delete piece;
}

void da_obj_fl_puzzle_c_emit_destructor(daObjFl_Puzzle_c *piece) {
    piece->~daObjFl_Puzzle_c();
}

void da_obj_fl_coin_c_emit_deleting_destructor(daObjFl_Coin_c *coin) {
    delete coin;
}

void da_obj_fl_coin_c_emit_destructor(daObjFl_Coin_c *coin) {
    coin->~daObjFl_Coin_c();
}

ModelFile g_fl1400_model_file(ASSET_FL_14_00_BMD);
ModelFile g_fl1401_model_file(ASSET_FL_14_01_BMD);
ModelFile g_fl1402_model_file(ASSET_FL_14_02_BMD);
ModelFile g_fl1403_model_file(ASSET_FL_14_03_BMD);
ModelFile g_fl1404_model_file(ASSET_FL_14_04_BMD);
ModelFile g_fl1405_model_file(ASSET_FL_14_05_BMD);
ModelFile g_fl1406_model_file(ASSET_FL_14_06_BMD);
ModelFile g_fl1407_model_file(ASSET_FL_14_07_BMD);
ModelFile g_fl1408_model_file(ASSET_FL_14_08_BMD);
ModelFile g_fl1409_model_file(ASSET_FL_14_09_BMD);
ModelFile g_fl1410_model_file(ASSET_FL_14_10_BMD);
ModelFile g_fl1411_model_file(ASSET_FL_14_11_BMD);
ModelFile g_fl1412_model_file(ASSET_FL_14_12_BMD);
ModelFile g_fl1413_model_file(ASSET_FL_14_13_BMD);
ClsnFile g_fl1400_collision_file(ASSET_FL_14_00_KCL);

extern "C" {
extern Entry s_fl_puzzle_state_wait_pmf;
extern Entry s_fl_puzzle_state_move_pos_x_pmf;
extern Entry s_fl_puzzle_state_move_pos_z_pmf;
extern Entry s_fl_puzzle_state_init_pmf;
extern Entry s_fl_puzzle_state_move_neg_z_pmf;
extern Entry s_fl_puzzle_state_move_neg_x_pmf;
}
Entry s_fl_puzzle_states[6] = {
    s_fl_puzzle_state_init_pmf, s_fl_puzzle_state_wait_pmf, s_fl_puzzle_state_move_neg_x_pmf,
    s_fl_puzzle_state_move_pos_x_pmf, s_fl_puzzle_state_move_neg_z_pmf, s_fl_puzzle_state_move_pos_z_pmf,
};

extern SharedFilePtr *const s_fl_coin_model_files[] = {
    &g_fl1400_model_file, &g_fl1401_model_file, &g_fl1402_model_file, &g_fl1403_model_file, &g_fl1404_model_file,
    &g_fl1405_model_file, &g_fl1406_model_file, &g_fl1407_model_file, &g_fl1408_model_file, &g_fl1409_model_file,
    &g_fl1410_model_file, &g_fl1411_model_file, &g_fl1412_model_file, &g_fl1413_model_file,
};

CLPSBlock s_fl_coin_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};

s8 s_fl_puzzle_unused_pattern0[] = {1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 3, 1, -1, 0};
s8 s_fl_puzzle_unused_pattern1[] = {1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 1, 1, 1, 1, 1, 3, 1, 1, -1, 0};
s8 s_fl_puzzle_unused_pattern2[] = {1, 1, 1, 4, 1, 1, 1, 1, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 1, 1, 1, 1, 5, 1, 1, 1, -1, 0};
s8 s_fl_puzzle_unused_pattern3[] = {1, 1, 1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 1, 1, 1, 3, 1, 1, 1, 1, -1, 0};
s8 s_fl_puzzle_unused_pattern4[] = {1, 1, 1, 1, 1, 4, 1, 1, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 1, 1, 5, 1, 1, 1, 1, 1, -1, 0};
s8 s_fl_puzzle_unused_pattern5[] = {1, 1, 1, 1, 1, 1, 3, 1, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 1, 2, 1, 1, 1, 1, 1, 1, -1, 0};
s8 s_fl_puzzle_unused_pattern6[] = {1, 1, 1, 1, 1, 1, 1, 4, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 5, 1, 1, 1, 1, 1, 1, 1, -1, 0};
s8 s_fl_puzzle_unused_pattern7[] = {1, 1, 1, 1, 1, 1, 1, 1, 3, 1, 1, 1, 1,  1,
                            1, 1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1, -1, 0};
s8 s_fl_puzzle_unused_pattern8[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 5, 1, 1, 1,  1,
                            1, 1, 4, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, 0};
s8 s_fl_puzzle_unused_pattern9[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 3, 1, 1,  1,
                            1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, 0};
s8 s_fl_puzzle_unused_pattern10[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 5, 1,  1,
                            4, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, 0};
s8 s_fl_puzzle_unused_pattern11[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2,  3,
                            1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, 0};
s8 s_fl_puzzle_unused_pattern12[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, 0};
s8 s_fl_puzzle_unused_pattern13[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, 0};

SpawnInfo<daObjFl_Puzzle_c> g_profile_fl_puzzle = {
    da_obj_fl_puzzle_c_class_init, 0x004e, 0x011e, 2, 0, 0x180000, 0x02000000, 0x02000000,
};

SpawnInfo<daObjFl_Coin_c> g_profile_fl_coin = {
    da_obj_fl_coin_c_class_init, 0x004f, 0x011f, 0, 0, 0x400000, 0x02000000, 0x02000000,
};
