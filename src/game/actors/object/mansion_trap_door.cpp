enum DATrsTrapAssetId {
    ASSET_TH_HONDANA_BMD = 0x06bb,
    ASSET_TH_HONDANA_KCL = 0x06bc,
    ASSET_TH_KAIDAN_BMD = 0x06bd,
    ASSET_TH_KAIDAN_KCL = 0x06be,
    ASSET_TH_MERY_GO_BMD = 0x06c1,
    ASSET_TH_MERY_GO_KCL = 0x06c2,
    ASSET_TH_TRAP_BMD = 0x06c3,
    ASSET_TH_TRAP_KCL = 0x06c4
};

#include "engine/collision/surface_params.h"
#include "game/game_common.h"
#include "game/actors/object/mansion_trap_door.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "audio/sound_player.h"
#include "game/actors/enemy/flying_book.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "game/actor/profile_ids.h"

#define ACTOR_BOOK_SWITCH 0xd5

#define STAIRS_STATE_START 0
#define STAIRS_STATE_RISE 1
#define STAIRS_STATE_SETTLE 2
#define STAIRS_STATE_CHIME 3
#define STAIRS_STATE_DONE 4
#define STAIRS_NUM_SETTLE_FRAMES 4
#define STAIRS_RISE_PER_FRAME 8
#define STAIRS_TOP_STEP 2
#define STAIRS_STEP_PARAM_SHIFT 8
#define STAIRS_STEP_PARAM_MASK 3
#define STAIRS_NUM_EXTRA_STEPS 2
#define STAIRS_STEP_SPACING_Z FX32_CONST(200)
#define STAIRS_STEP_ID_STRIDE 0x100
#define MERRY_GO_ROUND_SPIN DEG(0.703125)
#define BOOKSHELF_BOOKS_FIRST 1
#define BOOKSHELF_BOOKS_FIRST_TWO 3
#define BOOKSHELF_CHIME_DELAY_FRAMES 30
#define BOOKSHELF_CHIME_END_FRAMES 100
#define BOOKSHELF_SLIDE_FRAMES 101
#define BOOKSHELF_NUM_BOOKS 3
#define BOOKSHELF_OFFSET_STRIDE 2
#define TRAP_TILT_REST_ANGLE 0xbb8
#define TRAP_TILT_REST_FRAMES 15
#define TRAP_TILT_RETURN_SPEED 0xc8
#define TRAP_CLSN_SCALE 0x199
#define TRAP_BOOK_FACING DEG(-180)
#define TRAP_POS_TO_MATRIX_SHIFT 3

#define TRAP_STAIRCASE 0
#define TRAP_TILTING 1
#define TRAP_BOOKSHELF 2
#define TRAP_MERRY_GO_ROUND 3

#define ACTOR_KAIDAN 65

#pragma defer_codegen off

extern SharedFileRef* const s_trap_model_files[4];
extern SharedFileRef* const s_trap_collision_files[4];
CLPSBlock s_th_trap_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 5, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
};
CLPSBlock s_th_mery_go_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 11, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
};
CLPSBlock s_th_kaidan_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
};
CLPSBlock s_th_hondana_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
};
CLPSBlock s_th_unused_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 12, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY },
};
CLPSBlock* s_trap_clps_blocks[4] = {
    &s_th_kaidan_clps_block, &s_th_trap_clps_block, &s_th_hondana_clps_block, &s_th_mery_go_clps_block
};
s32 s_book_switch_spawn_offsets[6]
        = { 0x00002000, 0x000d4000, 0x00055000, 0x00043000, 0xfff83000, 0x0008e000 };

typedef void (daTrsTrap_c::*PMF)();
extern PMF s_trs_trap_states[];

extern "C" {
extern const signed char s_staircase_settle_offsets[4] = { -8, 8, -4, 4 };
extern const int s_staircase_step_limits[3] = { 200, 400, 600 };
}
u8 is_area_showing(int idx);

static inline int is_actor_type(u16 actor_type, int id)
{
    return actor_type == id;
}

daTrsTrap_c::~daTrsTrap_c()
{ }

void daTrsTrap_c::update_model_transform()
{
    FxVec3 v;
    vec3_asr(&v, &m_pos, TRAP_POS_TO_MATRIX_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3 = g_scratch_mtx;
}

void daTrsTrap_c::update_clsn_matrix()
{
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_clsn_mat = g_scratch_mtx;
    m_moving_mesh_collider.transform(m_clsn_mat, m_angle.y);
}

int daTrsTrap_c::settle_staircase(int frame)
{
    if ((unsigned int)frame > STAIRS_NUM_SETTLE_FRAMES - 1 || (short)frame < 0)
        return 1;
    m_pos.y += s_staircase_settle_offsets[frame] << 12;
    return 0;
}

void daTrsTrap_c::update_merry_go_round()
{
    short* t;
    if (m_state != 0) {
        m_ang_vel_y = 0;
        return;
    }
    m_ang_vel_y = MERRY_GO_ROUND_SPIN;
    t = &m_angle.y;
    *t = (*t + m_ang_vel_y);
    update_occupied_flag();
    m_sound_handle
            = Audio::play_long(m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_TURNTABLE, m_cam_space_pos, 0);
}

void daTrsTrap_c::update_occupied_flag()
{
    if (m_init_latch == 0) {
        m_init_latch += 1;
        return;
    }
    if (m_standing_actor != 0 || is_area_showing(m_area_id)) {
        m_occupied_flag = 1;
    } else {
        m_occupied_flag = 0;
    }
}

void daTrsTrap_c::update_bookshelf()
{
    FxVec3 pp;
    dActor_c* p;

    m_area_id = ~0;
    if (is_area_showing(m_saved_area_id) == 0) {
        m_book_flags = 0;
        m_area_id = m_saved_area_id;
        return;
    }
    p = (dActor_c*)closest_player();
    {
        int* q = &p->m_pos.x;
        pp.x = q[0];
        pp.y = q[1];
        pp.z = q[2];
    }
    if (pp.x >= -FX32_CONST(1500))
        m_visible = 0;
    else
        m_visible = 1;

    switch (m_state) {
        case BOOKSHELF_STATE_WAIT_BOOKS:
            if ((m_book_flags & BOOKSHELF_FLAG_PLAYER_NEAR) == 0
                && vec3_dist(&m_pos, &pp) < FX32_CONST(800)) {
                short a = vec3_horz_angle(&m_pos, &pp);
                if (a <= -DEG(157.5) || a >= DEG(157.5))
                    m_book_flags |= BOOKSHELF_FLAG_PLAYER_NEAR;
            }
            {
                u8 m = m_book_flags & BOOKSHELF_BOOKS_MASK;
                if (m == BOOKSHELF_BOOKS_ALL) {
                    m_state = BOOKSHELF_STATE_OPEN_CHIME;
                    return;
                }
                if (m == BOOKSHELF_BOOKS_FIRST)
                    return;
                if (m == BOOKSHELF_BOOKS_FIRST_TWO)
                    return;
                m_book_flags &= BOOKSHELF_FLAG_PLAYER_NEAR;
            }
            return;
        case BOOKSHELF_STATE_OPEN_CHIME: {
            u16 t = m_state_timer;
            if (t > BOOKSHELF_CHIME_END_FRAMES) {
                m_state = BOOKSHELF_STATE_SLIDE;
                return;
            }
            if (t < BOOKSHELF_CHIME_DELAY_FRAMES)
                return;
            Audio::play_secret_sound(this, &m_sound_timer);
        }
            return;
        case BOOKSHELF_STATE_SLIDE:
            m_pos.x += FX32_CONST(5);
            m_sound_handle = Audio::play_long(
                    m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_WOODLIFT, m_cam_space_pos, 0
            );
            Audio::play_secret_sound(this, &m_sound_timer);
            if (m_state_timer > BOOKSHELF_SLIDE_FRAMES)
                m_state = BOOKSHELF_STATE_WAIT_CHIME_END;
            return;
        case BOOKSHELF_STATE_WAIT_CHIME_END:
            if (Audio::play_secret_sound(this, &m_sound_timer) == 0)
                return;
            mark_for_destruction();
            return;
    }
}

void daTrsTrap_c::on_book_switch(int m)
{
    m_book_flags |= m;
    unsigned char v = m_book_flags & BOOKSHELF_BOOKS_MASK;
    if (v != BOOKSHELF_BOOKS_FIRST && v != BOOKSHELF_BOOKS_FIRST_TWO && v != BOOKSHELF_BOOKS_ALL) {
        sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
        return;
    }
    sound_play_bank2_2_d(NCS_SE_SYS_CORRECT_CHIME);
}

void daTrsTrap_c::update_tilting_trap()
{
    if (m_standing_actor != 0) {
        m_ang_vel_x = (s16)((m_standing_actor->m_pos.z - m_pos.z) >> 0xc);
        m_angle.x += m_ang_vel_x;
    } else {
        int a = m_angle.x;
        if (a < 0)
            a = -a;
        if (a < TRAP_TILT_REST_ANGLE || m_state_timer > TRAP_TILT_REST_FRAMES) {
            int v;
            m_ang_vel_x = 0;
            v = m_angle.x;
            if (v > 0) {
                if (v < TRAP_TILT_RETURN_SPEED)
                    m_angle.x = 0;
                else
                    m_ang_vel_x = -TRAP_TILT_RETURN_SPEED;
            } else {
                if (v > -TRAP_TILT_RETURN_SPEED)
                    m_angle.x = 0;
                else
                    m_ang_vel_x = TRAP_TILT_RETURN_SPEED;
            }
        }
    }
    m_angle.x += m_ang_vel_x;
}

void daTrsTrap_c::update_staircase()
{
    int limit;
    daTrsTrap_c* other;

    limit = s_staircase_step_limits[m_step_index];
    other = (daTrsTrap_c*)dActor_c::find_with_id(m_parent_unique_id);
    if (other != 0) {
        if (other->m_triggered == 0)
            return;
        m_visible = 1;
    } else {
        if (m_triggered == 0)
            return;
        m_visible = 1;
    }

    switch (m_state) {
        case STAIRS_STATE_START:
            m_pos.y = m_home_pos.y;
            m_rise_progress = 0;
            m_state++;
        case STAIRS_STATE_RISE:
            m_pos.y += FX32_CONST(STAIRS_RISE_PER_FRAME);
            m_rise_progress += STAIRS_RISE_PER_FRAME;
            m_sound_handle
                    = Audio::play_long(m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_MOVE, m_cam_space_pos, 0);
            if (m_rise_progress <= limit)
                return;
            m_rise_progress = limit;
            m_pos.y = m_home_pos.y + (limit << 12);
            m_state++;
            return;
        case STAIRS_STATE_SETTLE:
            if (m_state_timer == 0)
                Audio::play_bank3(NCS_SE_SCT_WOODHIT, m_cam_space_pos);
            if (settle_staircase(m_state_timer) != 0)
                m_state++;
            return;
        case STAIRS_STATE_CHIME:
            if (m_step_index == STAIRS_TOP_STEP) {
                if (Audio::play_secret_sound(this, &m_sound_timer) != 0)
                    m_state++;
            } else {
                m_state++;
            }
            return;
        case STAIRS_STATE_DONE:
        default:
            return;
    }
}

int daTrsTrap_c::cleanup_resources()
{
    m_moving_mesh_collider.disable();
    s_trap_model_files[m_index]->release();
    s_trap_collision_files[m_index]->release();
    return 1;
}

void daTrsTrap_c::on_pending_destroy()
{ }

int daTrsTrap_c::render()
{
    if (m_visible == 0)
        return 1;
    m_model.render(0);
    return 1;
}

int daTrsTrap_c::behavior()
{
    unsigned char before = m_state;
    int idx = m_index;
    (this->*s_trs_trap_states[idx])();
    m_state_timer++;
    if (before != m_state) {
        m_state_timer = 0;
    }
    update_model_transform();
    update_clsn_matrix();
    m_standing_actor = 0;
    return 1;
}

int daTrsTrap_c::init_resources()
{
    u16 actor_type;
    u32 param;
    s32 dx;
    int i;
    int bit;
    FxVec3 pos;
    void* sp;

    param = create_param;
    m_step_index = (param >> STAIRS_STEP_PARAM_SHIFT) & STAIRS_STEP_PARAM_MASK;
    m_parent_unique_id = 0;
    m_visible = 1;
    actor_type = actor_id_value;
    if (is_actor_type(actor_type, PROFILE_KAIDAN)) {
        m_index = TRAP_STAIRCASE;
        if (m_step_index == 0) {
            bit = create_param & 1;
            dx = (bit ^ 1) * FX32_CONST(200);
            if (bit)
                m_visible = 0;
            m_pos.y = m_pos.y - FX32_CONST(600) + dx;
            pos.x = m_pos.x;
            pos.y = m_pos.y;
            pos.z = m_pos.z;
            for (i = 1; i <= STAIRS_NUM_EXTRA_STEPS; i++) {
                pos.z -= STAIRS_STEP_SPACING_Z;
                pos.y += dx;
                sp = dActor_c::spawn(ACTOR_KAIDAN, STAIRS_STEP_ID_STRIDE * i, pos, 0, m_area_id, -1);
                ((daTrsTrap_c*)sp)->m_parent_unique_id = unique_id;
                ((daTrsTrap_c*)sp)->m_visible = m_visible;
            }
        }
    } else if (is_actor_type(actor_type, PROFILE_TERESAPIT)) {
        m_index = TRAP_TILTING;
    } else if (is_actor_type(actor_type, PROFILE_BOOKSHELF)) {
        m_index = TRAP_BOOKSHELF;
    } else {
        m_index = TRAP_MERRY_GO_ROUND;
    }

    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_state = 0;
    m_standing_actor = 0;
    m_init_latch = 0;
    m_occupied_flag = 0;
    m_unused_flag = 0;
    m_triggered = 0;
    m_sound_handle = 0;
    m_sound_timer = 0;

    dBgW_Kc::load_file(*s_trap_collision_files[m_index]);
    if (m_model.set_file(dExtSimpleModel_c::load_file(*s_trap_model_files[m_index]), 1, -1) == 0)
        return 0;

    update_clsn_matrix();

    {
        int m = m_index;
        if (m == TRAP_MERRY_GO_ROUND) {
            m_moving_mesh_collider.set_file(
                    (KCLFile*)(s_trap_collision_files[m]->file_ptr),
                    m_clsn_mat,
                    FX32_CONST(1.0),
                    m_angle.y,
                    *(s_trap_clps_blocks[m])
            );
        } else {
            m_moving_mesh_collider.set_file(
                    (KCLFile*)(s_trap_collision_files[m]->file_ptr),
                    m_clsn_mat,
                    TRAP_CLSN_SCALE,
                    m_angle.y,
                    *(s_trap_clps_blocks[m])
            );
        }
    }

    m_moving_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);
    m_moving_mesh_collider.set_stood_on_callback(&daTrsTrap_c::on_mesh_clsn_touch);
    m_moving_mesh_collider.enable_for(this);

    if (m_index == TRAP_BOOKSHELF) {
        FxVec3 base;
        Vector316 spawn_angle;
        int j, even, odd, actorId, neg1;
        base.x = m_home_pos.x;
        base.y = m_home_pos.y;
        j = 0;
        base.z = m_home_pos.z;
        spawn_angle.x = 0;
        even = j;
        spawn_angle.y = TRAP_BOOK_FACING;
        spawn_angle.z = 0;
        odd = 1;
        actorId = ACTOR_BOOK_SWITCH;
        neg1 = -1;
        for (; j < BOOKSHELF_NUM_BOOKS; j++) {
            base.x = m_home_pos.x - s_book_switch_spawn_offsets[even];
            base.y = m_home_pos.y + s_book_switch_spawn_offsets[odd];
            base.z = m_home_pos.z - FX32_CONST(180);
            sp = dActor_c::spawn(actorId, j, base, &spawn_angle, m_area_id, neg1);
            ((daBook_c*)sp)->m_linked_actor_id = unique_id;
            even += BOOKSHELF_OFFSET_STRIDE;
            odd += BOOKSHELF_OFFSET_STRIDE;
        }
        m_saved_area_id = m_area_id;
    }
    m_book_flags = 0;
    m_ang_vel_x = 0;
    m_ang_vel_y = 0;
    m_ang_vel_z = 0;
    return 1;
}

extern ModelFileRef g_th_kaidan_model_file;
extern ModelFileRef g_th_trap_model_file;
extern ModelFileRef g_th_hondana_model_file;
extern ModelFileRef g_th_mery_go_model_file;
extern CollisionFileRef g_th_kaidan_collision_file;
extern CollisionFileRef g_th_trap_collision_file;
extern CollisionFileRef g_th_hondana_collision_file;
extern CollisionFileRef g_th_mery_go_collision_file;
extern SharedFileRef* const s_trap_model_files[4] = {
    &g_th_kaidan_model_file,
    &g_th_trap_model_file,
    &g_th_hondana_model_file,
    &g_th_mery_go_model_file,
};
extern SharedFileRef* const s_trap_collision_files[4] = {
    &g_th_kaidan_collision_file,
    &g_th_trap_collision_file,
    &g_th_hondana_collision_file,
    &g_th_mery_go_collision_file,
};
ModelFileRef g_th_hondana_model_file(ASSET_TH_HONDANA_BMD);
ModelFileRef g_th_kaidan_model_file(ASSET_TH_KAIDAN_BMD);
ModelFileRef g_th_mery_go_model_file(ASSET_TH_MERY_GO_BMD);
ModelFileRef g_th_trap_model_file(ASSET_TH_TRAP_BMD);
CollisionFileRef g_th_hondana_collision_file(ASSET_TH_HONDANA_KCL);
CollisionFileRef g_th_kaidan_collision_file(ASSET_TH_KAIDAN_KCL);
CollisionFileRef g_th_mery_go_collision_file(ASSET_TH_MERY_GO_KCL);
CollisionFileRef g_th_trap_collision_file(ASSET_TH_TRAP_KCL);

PMF s_trs_trap_states[] = {
    &daTrsTrap_c::update_staircase,
    &daTrsTrap_c::update_tilting_trap,
    &daTrsTrap_c::update_bookshelf,
    &daTrsTrap_c::update_merry_go_round,
};
