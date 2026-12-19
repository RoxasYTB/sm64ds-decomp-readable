enum DaPgDfdrCAssetId {
    ASSET_PENGUIN_BMD = 0x03fb,
    ASSET_PENGUIN_KCL = 0x03fc,
    ASSET_PENGUIN_BACK_BCA = 0x03fe,
    ASSET_PENGUIN_WAIT1_BCA = 0x0406,
    ASSET_PENGUIN_WAIT1_BTP = 0x0407,
    ASSET_PENGUIN_WALK2_BCA = 0x0409
};

#include "engine/collision/surface_params.h"
#include "audio/sound_ids.h"
#include "game/game_common.h"
#include "game/actors/npc/bridge_penguin.h"
#include "game/player/player_actor.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define PG_DFDR_NUM_ANIMATION_FILES 3

#define PG_DFDR_INIT_STATE_TURN_TIMER_FRAMES 20

#define PG_DFDR_CLSN_SCALE 0x199
#define PG_DFDR_START_ANGLE_Y 0xdd30
#define PG_DFDR_START_POS_Z 0x182bb8
#define PG_DFDR_TURN_STEP 0x514
#define PG_DFDR_WALK2_STEP_FRAME_A 10
#define PG_DFDR_WALK2_STEP_FRAME_B 22
#define PG_DFDR_BACK_STEP_FRAME_A 9
#define PG_DFDR_BACK_STEP_FRAME_B 22

struct BMDFile;
struct BTPFile;

extern CLPSBlock s_pg_dfdr_clps;

enum {
    kStateTurn = 0,
    kStateWalk = 1,
    STEP_COUNT = 9,
    SKIP_RENDER = 2
};

typedef daPgDfdr_c::state_func DfdrStateFunc;
typedef daPgDfdr_c::MachineState DfdrStateTable;

extern CollisionFileRef g_penguin_collision_file;
extern ModelFileRef g_penguin_model_file;
extern TexPatternFileRef g_pg_dfdr_penguin_wait1_texture_sequence_file;
extern AnimationFileRef g_pg_dfdr_penguin_wait1_animation_file;
extern AnimationFileRef g_penguin_walk2_animation_file;
extern AnimationFileRef g_penguin_back_animation_file;

extern SharedFileRef* const s_pg_dfdr_animation_files[3] = {
    &g_pg_dfdr_penguin_wait1_animation_file,
    &g_penguin_walk2_animation_file,
    &g_penguin_back_animation_file,
};
extern DfdrStateTable s_pg_dfdr_states[2];
struct PatrolStep {
    s32 distance;
    s32 speed;
    s16 start_heading;
    s16 end_heading;
};
extern PatrolStep s_pg_dfdr_patrol_steps[];

daPgDfdr_c* da_pg_dfdr_c_class_init()
{
    return new daPgDfdr_c();
}

s32 daPgDfdr_c::init_resources()
{
    int i;
    void* file;
    FxVec3 pos;

    file = dExtSimpleModel_c::load_file(g_penguin_model_file);
    m_anm_model.set_file((BMDFile*)file, 1, -1);

    for (i = 0; i < PG_DFDR_NUM_ANIMATION_FILES; i++) {
        SharedFileRef* anim = s_pg_dfdr_animation_files[i];
        dExtFrameCtrl_c::load_file(*anim);
    }

    dExtAnmTexPat_c::load_file(g_pg_dfdr_penguin_wait1_texture_sequence_file);
    dExtAnmTexPat_c::prepare(
            *(BMDFile*)g_penguin_model_file.file_ptr,
            *(BTPFile*)g_pg_dfdr_penguin_wait1_texture_sequence_file.file_ptr
    );
    m_texture_sequence.set_file(
            *(BTPFile*)g_pg_dfdr_penguin_wait1_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );

    m_angle.y = PG_DFDR_START_ANGLE_Y;
    m_prev_angle.y = m_angle.y;
    m_pos.x = FX32_CONST(1732);
    m_pos.y = FX32_CONST(3250);
    m_pos.z = PG_DFDR_START_POS_Z;
    update_model_matrix();

    file = dBgW_Kc::load_file(g_penguin_collision_file);
    m_mesh_collider.set_file((KCLFile*)file, m_clsn_mat, PG_DFDR_CLSN_SCALE, m_angle.y, s_pg_dfdr_clps);
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);

    m_vert_accel = 0;
    m_terminal_velocity = 0;
    md_cc_ac_c.init(this, FX32_CONST(130), FX32_CONST(200), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
    set_state(kStateWalk);

    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    pos.y += FX32_CONST(20);
    dBgCh_Gnd ground;
    ground.set_obj_and_pos(pos, 0);
    if (ground.detect_clsn())
        m_pos.y = ground.clsn_y;
    else
        m_pos.y = pos.y;
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    return 1;
}

s32 daPgDfdr_c::behavior()
{
    is_clsn_in_range_on_screen(0, 0);
    call_state_behavior();
    if (closest_player()->is_inside_of_cannon()) {
        m_flags &= ~SKIP_RENDER;
    } else {
        m_flags |= SKIP_RENDER;
    }
    m_anm_model.advance();
    m_texture_sequence.advance();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    update_model_matrix();
    return 1;
}

s32 daPgDfdr_c::render()
{
    m_texture_sequence.refresh_frame(m_anm_model.data);
    m_anm_model.render(0);
    return 1;
}

void daPgDfdr_c::on_pending_destroy()
{ }

s32 daPgDfdr_c::cleanup_resources()
{
    int i;
    g_penguin_model_file.release();
    for (i = 0; i < PG_DFDR_NUM_ANIMATION_FILES; i++) {
        s_pg_dfdr_animation_files[i]->release();
    }
    g_pg_dfdr_penguin_wait1_texture_sequence_file.release();
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_penguin_collision_file.release();
    return 1;
}

void daPgDfdr_c::set_state(int idx)
{
    m_state_table = &s_pg_dfdr_states[idx];
    call_state_init();
}

void daPgDfdr_c::call_state_init()
{
    DfdrStateFunc* fn = &m_state_table->m_init_slot;
    (this->**fn)();
}

void daPgDfdr_c::call_state_behavior()
{
    DfdrStateFunc* fn = &m_state_table->m_behavior_slot;
    (this->**fn)();
}

int daPgDfdr_c::init_state_turn()
{
    m_anm_model.set_anim((BCAFile*)g_pg_dfdr_penguin_wait1_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;
    m_timer = PG_DFDR_INIT_STATE_TURN_TIMER_FRAMES;
    m_is_walking = 0;
    return 1;
}

int daPgDfdr_c::state_turn()
{
    if (dec_if_above0_byte(&m_timer) == 0) {
        unsigned char step = m_step_index;
        short end_heading = s_pg_dfdr_patrol_steps[step].end_heading;
        if (approach_linear(m_angle.y, end_heading, PG_DFDR_TURN_STEP) != 0) {
            set_state(kStateWalk);
        }
    }
    return 1;
}

void daPgDfdr_c::init_state_walk()
{
    m_distance_left = s_pg_dfdr_patrol_steps[m_step_index].distance;
    m_horz_speed = s_pg_dfdr_patrol_steps[m_step_index].speed;
    m_prev_angle.y = s_pg_dfdr_patrol_steps[m_step_index].start_heading;
    if (s_pg_dfdr_patrol_steps[m_step_index].start_heading
        != s_pg_dfdr_patrol_steps[m_step_index].end_heading) {
        m_anm_model.set_anim((BCAFile*)g_penguin_back_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
        m_anm_model.speed = FX32_ONE;
    } else {
        m_anm_model.set_anim((BCAFile*)g_penguin_walk2_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
        m_anm_model.speed = FX_MUL(s_pg_dfdr_patrol_steps[m_step_index].speed, FX32_CONST(5));
    }
    m_is_walking = 1;
}

int daPgDfdr_c::state_walk()
{
    int dist_left = m_distance_left;
    if (dist_left == 0) {
        m_step_index++;
        if (m_step_index >= STEP_COUNT)
            m_step_index = 0;
        set_state(kStateTurn);
        return 1;
    }
    {
        int speed = m_horz_speed;
        if (dist_left < speed) {
            m_horz_speed = dist_left;
            m_distance_left = 0;
        } else {
            m_distance_left -= speed;
        }
    }
    update_pos(&md_cc_ac_c);
    {
        unsigned short frame = (unsigned short)(m_anm_model.curr_frame >> 12);
        if (m_anm_model.file == (BCAFile*)g_penguin_walk2_animation_file.file_ptr) {
            if (frame == PG_DFDR_WALK2_STEP_FRAME_A || frame == PG_DFDR_WALK2_STEP_FRAME_B) {
                play_bank3_sound_at(NCS_SE_SCT_SPN_WALK, &m_cam_space_pos);
            }
        } else if (m_anm_model.file == (BCAFile*)g_penguin_back_animation_file.file_ptr) {
            if (frame == PG_DFDR_BACK_STEP_FRAME_A || frame == PG_DFDR_BACK_STEP_FRAME_B) {
                play_bank3_sound_at(NCS_SE_SCT_SPN_WALK, &m_cam_space_pos);
            }
        }
    }
    return 1;
}

void daPgDfdr_c::update_model_matrix()
{
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
    m_clsn_mat = m_anm_model.mat4x3;
    m_clsn_mat.t.x = m_pos.x;
    m_clsn_mat.t.y = m_pos.y;
    m_clsn_mat.t.z = m_pos.z;
    m_mesh_collider.transform(m_clsn_mat, m_angle.y);
}

ModelFileRef g_penguin_model_file(ASSET_PENGUIN_BMD);
AnimationFileRef g_pg_dfdr_penguin_wait1_animation_file(ASSET_PENGUIN_WAIT1_BCA);
AnimationFileRef g_penguin_walk2_animation_file(ASSET_PENGUIN_WALK2_BCA);
AnimationFileRef g_penguin_back_animation_file(ASSET_PENGUIN_BACK_BCA);
TexPatternFileRef g_pg_dfdr_penguin_wait1_texture_sequence_file(ASSET_PENGUIN_WAIT1_BTP);
CollisionFileRef g_penguin_collision_file(ASSET_PENGUIN_KCL);
DfdrStateTable s_pg_dfdr_states[2] = { (DfdrStateFunc)&daPgDfdr_c::init_state_turn,
                                       (DfdrStateFunc)&daPgDfdr_c::state_turn,
                                       (DfdrStateFunc)&daPgDfdr_c::init_state_walk,
                                       (DfdrStateFunc)&daPgDfdr_c::state_walk };
