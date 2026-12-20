enum DaMorayCAssetId {
    ASSET_MORAY_BMD = 0x03b5,
    ASSET_MORAY_SEARCH_BCA = 0x03b6,
    ASSET_MORAY_SWIM_BCA = 0x03b7,
    ASSET_MORAY_SWIM_START_BCA = 0x03b8
};

#include "game/game_common.h"
#include "audio/sound_ids.h"
#include "game/actors/enemy/unagi.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/path/path_cursor.h"
#include "engine/animation/frame_control.h"
#include "engine/model/model_simple.h"
#include "game/player/player_actor.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "game/stage/area_ids.h"

#define MORAY_LAST_CYL_SEGMENT 6
#define MORAY_HEAD_CYL_SEGMENT 5
#define MORAY_SEGMENT_TARGET 7
#define MORAY_SEGMENT_TURN_STEP 0x40
#define MORAY_TURN_STEP 0x80
#define MORAY_STAR_ANIM_FIRST 21
#define MORAY_STAR_ANIM_LAST 60
#define MORAY_THROW_ANGLE 0x3300
#define MORAY_STAR_JOINT 4
#define MORAY_STAR_PARAM_RELEASE 0x40
#define MORAY_STAR_PARAM_HELD 0x50
#define MORAY_VARIANT_UNSET 0xff
#define MORAY_DEN_WAIT_NODE 8
#define MORAY_DEN_WAIT_NODE_SHORT_PATH 4
#define MORAY_STAR_INDEX_2 2
#define MORAY_VARIANT_STAR_1 2
#define MORAY_VARIANT_STAR_2 1

#define MORAY_HURT_DAMAGE 3

#define MORAY_NUM_SEGMENT_POS 7
#define MORAY_NUM_SEGMENT_ANGLE 7

#define MORAY_STATE_RETREAT_INIT_STATE_TIMER_FRAMES 100

#define MORAY_PATH_ID_PARAM_MASK 0xff
#define MORAY_VARIANT_PARAM_SHIFT 8
#define MORAY_VARIANT_PARAM_MASK 15
#define MORAY_STAR_PARAM_SHIFT 12
#define MORAY_STAR_PARAM_MASK 15

#define MORAY_BLEND_FRAMES 8

#define MORAY_POS_SHIFT 3

#pragma defer_codegen off

enum {
    ACTOR_PLAYER = 191,
    ACTOR_STAR = 178,
};

extern ModelFileRef g_moray_model_file;
extern AnimationFileRef g_moray_search_animation_file;
extern AnimationFileRef g_moray_swim_animation_file;
extern AnimationFileRef g_moray_swim_start_animation_file;

extern daMoray_c::MachineState s_retreat_state;
extern daMoray_c::MachineState s_den_wait_state;
extern daMoray_c::MachineState s_lunge_state;
extern daMoray_c::MachineState s_swim_out_state;
extern daMoray_c::MachineState s_path_swim_state;

extern "C" {
extern VecFx32 s_moray_cylinder_offset;

extern unsigned char g_current_star_id;

int angle_delta(int a, int b);
int sublevel_to_level(int sub);
}
int is_star_collected(int level, int star);
void play_bank3_sound_at_position(unsigned int id, const FxVec3* pos);

struct MorayRenderStep {
    s32 pad_00;
    s32 pad_04;
    s32 angle_scale;
};

MorayRenderStep s_moray_render_steps[6] = {
    { 0, 0, 1 }, { 0, 0, 1 }, { 0, 0, 1 }, { 0, 0, 1 }, { 0, 0, -1 }, { 0, 0, 0 },
};

daMoray_c::~daMoray_c()
{ }

void daMoray_c::update_hit_cylinders()
{
    FxVec3 va;
    FxVec3 vec_b;
    FxVec3 output;
    FxVec3 hv;
    int body_radius;
    dActor_c* p;
    int t;
    u32 id;
    int idx;
    int* px;

    va.x = this->m_pos.x;
    va.y = this->m_pos.y;
    va.z = this->m_pos.z;

    vec_b.x = 0;
    vec_b.y = 0;
    vec_b.z = 0;
    output.x = 0;
    output.y = 0;
    output.z = 0;

    body_radius = FX32_CONST(82);

    if (g_current_star_id == 1 && this->m_state != &s_path_swim_state) {
        vec_b.y = -FX32_CONST(296);
        vec_b.z = FX32_CONST(124);
        va.x = FX32_CONST(5600);
        va.y = -FX32_CONST(4464);
        va.z = FX32_CONST(1630);
        matrix4_x3_from_rotation_y(&g_scratch_mtx, this->m_angle.y);
        MTX_MultVec43(&vec_b, &g_scratch_mtx, &output);
        va.x = va.x + output.x;
        va.y = va.y + output.y;
        va.z = va.z + output.z;
        this->m_head_clsn.pos.x = va.x;
        this->m_head_clsn.pos.y = va.y;
        this->m_head_clsn.pos.z = va.z;
        this->m_head_clsn.radius = FX32_CONST(200);
        this->m_head_clsn.height = FX32_CONST(240);
    }

    this->m_cyl_segment++;
    if (this->m_cyl_segment > MORAY_LAST_CYL_SEGMENT)
        this->m_cyl_segment = 0;

    idx = this->m_cyl_segment;
    if (idx == MORAY_HEAD_CYL_SEGMENT)
        body_radius = FX32_CONST(184);
    vec_b.y = 0;
    vec_b.x = 0;
    vec_b.z = 0;
    output.x = 0;
    output.y = 0;
    output.z = 0;
    vec_b.y = -FX32_CONST(72);
    if (this->m_cyl_segment == MORAY_HEAD_CYL_SEGMENT)
        vec_b.z = FX32_CONST(124);

    matrix4_x3_from_rotation_y(&g_scratch_mtx, this->m_angle.y);
    MTX_MultVec43(&vec_b, &g_scratch_mtx, &output);

    {
        int* segment_x = &this->m_segment_pos[0].x;
        int* segment_y = &this->m_segment_pos[0].y;
        int* segment_z = &this->m_segment_pos[0].z;
        int idx2 = this->m_cyl_segment;
        ((int*)((char*)segment_x + idx2 * sizeof(FxVec3)))[0]
                = ((int*)((char*)segment_x + idx2 * sizeof(FxVec3)))[0] + output.x;
        idx2 = this->m_cyl_segment;
        ((int*)((char*)segment_y + idx2 * sizeof(FxVec3)))[0]
                = ((int*)((char*)segment_y + idx2 * sizeof(FxVec3)))[0] + output.y;
        idx2 = this->m_cyl_segment;
        ((int*)((char*)segment_z + idx2 * sizeof(FxVec3)))[0]
                = ((int*)((char*)segment_z + idx2 * sizeof(FxVec3)))[0] + output.z;
        idx2 = this->m_cyl_segment;
        px = (int*)((char*)segment_x + idx2 * sizeof(FxVec3));
        this->m_body_clsn.pos.x = px[0];
        this->m_body_clsn.pos.y = px[1];
        this->m_body_clsn.pos.z = px[2];
    }

    this->m_body_clsn.radius = body_radius;
    this->m_body_clsn.height = FX32_CONST(112);

    id = this->m_body_clsn.other_owner;
    if (id == 0)
        return;

    p = dActor_c::find_with_id(id);
    t = (p->actor_id_value == ACTOR_PLAYER);
    if (t == 0)
        return;

    hv.x = this->m_pos.x;
    hv.y = this->m_pos.y;
    hv.z = this->m_pos.z;
    ((daPly_c*)p)->hurt(hv, MORAY_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
}

int daMoray_c::state_retreat_main()
{
    if (this->m_state_timer == 0) {
        this->m_horz_speed = 0;
        this->m_prev_angle.x = this->m_init_angle_x;
        this->m_prev_angle.y = this->m_init_angle_y;
        this->m_prev_angle.z = this->m_init_angle_z;
        this->m_angle.x = this->m_prev_angle.x;
        this->m_angle.y = this->m_prev_angle.y;
        this->m_angle.z = this->m_prev_angle.z;
        set_state(&s_den_wait_state);
    }
    return 1;
}

int daMoray_c::state_retreat_init()
{
    this->m_state_timer = MORAY_STATE_RETREAT_INIT_STATE_TIMER_FRAMES;
    this->m_horz_speed = FX32_CONST(20);
    return 1;
}

int daMoray_c::state_path_swim_main()
{
    PathRef path;
    FxVec3 node;
    FxVec3 diff;
    FxVec3 scaled;
    int len;
    short heading_to_node;

    path.from_id(this->mPathID);
    path.get_node(node, this->m_path_node_index);

    heading_to_node = vec3_horz_angle(&this->m_pos, &node);
    {
        int turn = angle_delta(heading_to_node, this->m_prev_angle.y);
        this->m_segment_angle[MORAY_SEGMENT_TARGET] = turn / 2;
    }
    approach_linear(this->m_prev_angle.y, heading_to_node, MORAY_TURN_STEP);

    approach_linear(this->m_prev_angle.x, vec3_vert_angle(&this->m_pos, &node), MORAY_TURN_STEP);

    vec3_sub(&diff, &this->m_pos, &node);
    len = VEC_Mag(&diff);
    if (len == 0 || len <= FX32_CONST(10)) {
        if (this->m_variant == 1 && this->m_path_node_index == 0) {
            this->m_path_node_index = 1;
            set_state(&s_retreat_state);
            return 1;
        }
        this->m_path_node_index++;
        if (this->m_path_node_index >= this->m_path_node_count)
            this->m_path_node_index = 0;
        play_bank3_sound_at_position(NCS_SE_SCT_UTU_VOICE, &this->m_cam_space_pos);
    } else {
        vec3_mul_scalar(&scaled, &diff, FX_Div(FX32_CONST(10), len));
        VEC_Subtract(&this->m_pos, &scaled, &this->m_pos);
    }
    return 1;
}

int daMoray_c::state_path_swim_init()
{
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_moray_swim_animation_file.file_ptr, MORAY_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0
    );
    return 1;
}

int daMoray_c::state_lunge_main()
{
    FxVec3 local_offset;
    FxVec3 world_target;
    local_offset.x = 0;
    local_offset.y = 0;
    local_offset.z = 0;
    world_target.x = 0;
    world_target.y = 0;
    world_target.z = 0;
    unsigned int frame = (unsigned int)this->m_blend_anm_model.curr_frame << 4 >> 16;
    if (frame >= MORAY_STAR_ANIM_FIRST && frame <= MORAY_STAR_ANIM_LAST) {
        if (g_current_star_id == 1) {
            local_offset.z = FX32_CONST(700);
        } else {
            local_offset.z = FX32_CONST(500);
        }
        matrix4_x3_from_rotation_y(&g_scratch_mtx, this->m_angle.y);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, this->m_angle.x);
        MTX_MultVec43(&local_offset, &g_scratch_mtx, &world_target);
        world_target.x += this->m_home_pos.x;
        world_target.y += this->m_home_pos.y;
        world_target.z += this->m_home_pos.z;
        approach_linear(this->m_pos, world_target, FX32_CONST(20));
    }
    if (this->m_blend_anm_model.finished()) {
        this->m_horz_speed = 0;
        set_state(&s_swim_out_state);
    }
    return 1;
}

int daMoray_c::state_lunge_init()
{
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_moray_search_animation_file.file_ptr, MORAY_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    play_bank3_sound_at_position(NCS_SE_SCT_UTU_VOICE, &this->m_cam_space_pos);
    return 1;
}

int daMoray_c::state_swim_out_main()
{
    FxVec3 local_offset;
    FxVec3 world_target;
    local_offset.x = 0;
    local_offset.y = 0;
    local_offset.z = 0;
    world_target.x = 0;
    world_target.y = 0;
    world_target.z = 0;
    local_offset.z = FX32_CONST(1900);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, this->m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, this->m_angle.x);
    MTX_MultVec43(&local_offset, &g_scratch_mtx, &world_target);
    world_target.x += this->m_home_pos.x;
    world_target.y += this->m_home_pos.y;
    world_target.z += this->m_home_pos.z;
    approach_linear(this->m_pos, world_target, FX32_CONST(20));
    if (vec3_dist(&this->m_pos, &world_target) < FX32_CONST(20)) {
        play_bank3_sound_at_position(NCS_SE_SCT_UTU_VOICE, &this->m_cam_space_pos);
        set_state(&s_path_swim_state);
    }
    return 1;
}

int daMoray_c::state_swim_out_init()
{
    this->m_unused_idle_word = 0;
    play_bank3_sound_at_position(NCS_SE_SCT_UTU_VOICE, &this->m_cam_space_pos);
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_moray_swim_start_animation_file.file_ptr, MORAY_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0
    );
    return 1;
}

#pragma push
#pragma opt_propagation off
int daMoray_c::state_den_wait_main()
{
    daPly_c* player;
    FxVec3 player_pos;
    FxVec3 local;
    FxVec3 world;
    int thr_horz;
    int thr_vert;
    int thr_ang;
    unsigned char entrance;
    int dy;

    if (vec3_dist(&this->m_pos, &this->m_home_pos) > FX32_CONST(10)) {
        approach_linear(this->m_pos, this->m_home_pos, FX32_CONST(5));
        return 1;
    }

    this->m_pos.x = this->m_home_pos.x;
    this->m_pos.y = this->m_home_pos.y;
    this->m_pos.z = this->m_home_pos.z;

    player = this->closest_player();
    if (player != 0) {
        const FxVec3* pos = &player->m_pos;
        player_pos.x = pos->x;
        player_pos.y = pos->y;
        player_pos.z = pos->z;
        entrance = g_current_star_id;

        thr_horz = FX32_CONST(1000);
        thr_ang = MORAY_THROW_ANGLE;
        thr_vert = FX32_CONST(1048);
        thr_vert += FX32_CONST(1000);

        if (entrance == 1) {
            local.z = 0;
            local.z = FX32_CONST(100);
            local.x = 0;
            local.y = 0;
            world.x = 0;
            world.y = 0;
            world.z = 0;
            thr_horz = FX32_CONST(1173);
            thr_vert = FX32_CONST(1774);
            matrix4_x3_from_rotation_y(&g_scratch_mtx, this->m_angle.y);
            matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, this->m_angle.x);
            MTX_MultVec43(&local, &g_scratch_mtx, &world);
            world.x += this->m_home_pos.x;
            world.y += this->m_home_pos.y;
            world.z += this->m_home_pos.z;
            if (vec3_dist(&player_pos, &world) < FX32_CONST(548))
                set_state(&s_lunge_state);
        }

        if (angle_delta(this->horz_angle_to_c_player(), this->m_angle.y) < thr_ang) {
            if (vec3_horz_dist(&this->m_pos, &player_pos) < thr_horz) {
                dy = this->m_pos.y - player_pos.y;
                if (dy < 0)
                    dy = -dy;
                if (dy < thr_vert)
                    set_state(&s_lunge_state);
            }
        }
    }
    return 1;
}
#pragma pop

int daMoray_c::state_den_wait_init()
{
    this->m_unused_idle_word = 0;
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_moray_swim_start_animation_file.file_ptr, MORAY_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0
    );
    return 1;
}

int daMoray_c::set_state(MachineState* state)
{
    this->m_state = state;
    const daMoray_c::MachineState* installed = this->m_state;
    if (installed->m_init_slot == 0)
        return 1;
    return (this->*installed->m_init_slot)();
}

void daMoray_c::update_pose()
{
    FxVec3 local_offset;
    FxVec3 world_target;
    FxVec3 asr;
    Mat4x3* model_mtx;
    dActor_c* star;
    u32 star_unique_id;

    vec3_asr(&asr, &this->m_pos, MORAY_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, asr.x, asr.y, asr.z);
    local_offset.z = 0;
    local_offset.z = -FX32_CONST(400);
    local_offset.x = 0;
    local_offset.y = 0;
    world_target.x = 0;
    world_target.y = 0;
    world_target.z = 0;
    matrix4_x3_from_rotation_y(&g_scratch_mtx, this->m_angle.y);
    MTX_MultVec43(&local_offset, &g_scratch_mtx, &world_target);
    matrix4_x3_from_translation(
            &g_scratch_mtx,
            (this->m_pos.x + world_target.x) >> 3,
            this->m_pos.y >> 3,
            (this->m_pos.z + world_target.z) >> 3
    );
    matrix4_x3_apply_in_place_to_rotation_zxy_ext(
            &g_scratch_mtx, this->m_angle.x, this->m_angle.y, this->m_angle.z
    );
    this->m_blend_anm_model.mat4x3 = g_scratch_mtx;
    approach_linear(
            this->m_segment_angle[6], this->m_segment_angle[MORAY_SEGMENT_TARGET], MORAY_SEGMENT_TURN_STEP
    );
    model_mtx = &this->m_blend_anm_model.mat4x3;
    this->m_segment_angle[5] = this->m_segment_angle[6];
    for (int i = 0; i < MORAY_NUM_SEGMENT_POS; i++) {
        Mat4x3* dst;
        m_segment_pos[i].x = 0;
        m_segment_pos[i].y = 0;
        m_segment_pos[i].z = 0;
        dst = &g_scratch_mtx;
        *dst = *model_mtx;
        MTX_Concat43(&m_blend_anm_model.data.transforms[i], dst, dst);

        FxVec3& pos = m_segment_pos[i];
        pos.x = dst->t.x;
        pos.y = dst->t.y;
        pos.z = dst->t.z;
        m_segment_pos[i].x <<= 3;
        m_segment_pos[i].y <<= 3;
        m_segment_pos[i].z <<= 3;
    }
    star_unique_id = this->m_star_unique_id;
    if (star_unique_id == 0) {
        return;
    }
    star = dActor_c::find_with_id(star_unique_id);
    if (star == 0) {
        return;
    }
    this->m_star_pos.x = 0;
    this->m_star_pos.y = 0;
    this->m_star_pos.z = 0;
    MTX_Concat43(
            &this->m_blend_anm_model.data.transforms[MORAY_STAR_JOINT],
            &this->m_blend_anm_model.mat4x3,
            &this->m_star_mtx
    );
    matrix4_x3_from_translation(&g_scratch_mtx, FX32_CONST(40), 0, 0);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(
            &g_scratch_mtx, DEG(90), -DEG(180), this->m_star_spin_angle
    );
    MTX_Concat43(&g_scratch_mtx, &this->m_star_mtx, &this->m_star_mtx);
    g_scratch_mtx = this->m_star_mtx;
    this->m_star_pos.x = g_scratch_mtx.t.x;
    this->m_star_pos.y = g_scratch_mtx.t.y;
    this->m_star_pos.z = g_scratch_mtx.t.z;
    this->m_star_pos.x <<= 3;
    this->m_star_pos.y <<= 3;
    this->m_star_pos.z <<= 3;
    star->m_carry_matrix = &this->m_star_mtx;
}

s32 daMoray_c::cleanup_resources()
{
    g_moray_model_file.release();
    g_moray_search_animation_file.release();
    g_moray_swim_animation_file.release();
    g_moray_swim_start_animation_file.release();
    return 1;
}

void daMoray_c::on_pending_destroy()
{ }

s32 daMoray_c::render()
{
    int i;
    MorayRenderStep* step;
    ModelJoint* bone;

    m_blend_anm_model.update_bones_only();
    bone = m_blend_anm_model.data.bones + 1;
    step = s_moray_render_steps;
    for (i = 1; i < MORAY_NUM_SEGMENT_POS; i++) {
        s16 movement = m_segment_angle[i];
        u16* angle = &bone->rot_z;
        *angle = *angle + (u16)(s16)(movement * step->angle_scale);
        step++;
        bone++;
    }
    m_blend_anm_model.data.blend_bones(m_blend_anm_model.blend_weight);
    m_blend_anm_model.dExtSimpleModel_c::render(0);
    return 1;
}

s32 daMoray_c::behavior()
{
    dActor_c* star;
    unsigned star_unique_id;

    dec_if_above0_short(&m_state_timer);
    if (m_state->execute)
        (this->*m_state->execute)();
    update_pos(&m_body_clsn);
    m_angle.x = m_prev_angle.x;
    m_angle.y = m_prev_angle.y;
    m_angle.z = m_prev_angle.z;
    update_pose();

    star_unique_id = m_star_unique_id;
    if (star_unique_id != 0) {
        star = find_with_id(star_unique_id);
        if (star != 0) {
            if (m_variant == 1) {
                daPly_c* player = closest_player();
                if (player != 0 && vec3_dist(&m_star_pos, &player->m_pos) < FX32_CONST(250)) {
                    star->mark_for_destruction();
                    spawn(ACTOR_STAR, m_star_param | MORAY_STAR_PARAM_RELEASE, m_star_pos, 0, m_area_id, -1);
                    m_star_unique_id = 0;
                }
            }
        } else {
            m_star_unique_id = 0;
        }
        if (m_star_unique_id != 0) {
            star->m_pos.x = m_star_pos.x;
            star->m_pos.y = m_star_pos.y;
            star->m_pos.z = m_star_pos.z;
            m_star_spin_angle += DEG(22.5);
        }
    }

    update_hit_cylinders();
    m_body_clsn.clear();
    m_body_clsn.refresh_frame();
    if (g_current_star_id == 1 && m_state != &s_path_swim_state) {
        m_head_clsn.clear();
        m_head_clsn.refresh_frame();
    }
    m_blend_anm_model.advance();
    return 1;
}

s32 daMoray_c::init_resources()
{
    FxVec3 node;
    FxVec3 cyl_offset1;
    FxVec3 cyl_offset2;
    int i;
    void* file;
    dActor_c* spawned;

    file = dExtSimpleModel_c::load_file(g_moray_model_file);
    m_blend_anm_model.set_file((BMDFile*)file, 1, -1);
    dExtFrameCtrl_c::load_file(g_moray_search_animation_file);
    dExtFrameCtrl_c::load_file(g_moray_swim_animation_file);
    dExtFrameCtrl_c::load_file(g_moray_swim_start_animation_file);

    mPathID = create_param & MORAY_PATH_ID_PARAM_MASK;
    m_variant = (create_param >> MORAY_VARIANT_PARAM_SHIFT) & MORAY_VARIANT_PARAM_MASK;
    m_star_param = (create_param >> MORAY_STAR_PARAM_SHIFT) & MORAY_STAR_PARAM_MASK;
    if (m_variant == MORAY_VARIANT_UNSET)
        m_variant = 0;
    if (mPathID < 0)
        mPathID = 0;

    {
        PathRef path;
        path.from_id(mPathID);
        m_path_node_count = path.count_points();
    }

    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_terminal_velocity = -FX32_CONST(30);
    cyl_offset1.x = s_moray_cylinder_offset.x;
    cyl_offset1.y = s_moray_cylinder_offset.y;
    cyl_offset1.z = s_moray_cylinder_offset.z;
    m_body_clsn.init(
            this, cyl_offset1, FX32_CONST(50), FX32_CONST(80), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0
    );
    cyl_offset2.x = s_moray_cylinder_offset.x;
    cyl_offset2.y = s_moray_cylinder_offset.y;
    cyl_offset2.z = s_moray_cylinder_offset.z;
    m_head_clsn.init(this, cyl_offset2, FX32_CONST(50), FX32_CONST(80), DCC_ENEMY, 0);

    {
        PathRef path;
        path.from_id(mPathID);
    }
    m_path_node_index = 1;
    m_star_unique_id = 0;
    m_blend_anm_model.speed = FX32_ONE;

    if (g_current_star_id == 1 || is_star_collected(sublevel_to_level(SUBLEVEL_KAIZOKU_IRIE), 1) == 0) {
        if (m_variant == MORAY_VARIANT_STAR_1) {
            m_home_pos.y -= FX32_CONST(128);
            m_path_node_index = MORAY_DEN_WAIT_NODE;
            if (m_path_node_index >= m_path_node_count)
                m_path_node_index = MORAY_DEN_WAIT_NODE_SHORT_PATH;
            m_pos.y = m_home_pos.y;
            set_state(&s_den_wait_state);
        } else {
            return 0;
        }
    } else if (g_current_star_id == MORAY_STAR_INDEX_2
               || is_star_collected(sublevel_to_level(SUBLEVEL_KAIZOKU_IRIE), MORAY_STAR_INDEX_2) == 0) {
        if (m_variant == MORAY_VARIANT_STAR_2) {
            spawned = spawn(ACTOR_STAR, m_star_param | MORAY_STAR_PARAM_HELD, m_pos, 0, m_area_id, -1);
            if (spawned != 0) {
                m_star_unique_id = spawned->unique_id;
                spawned->m_flags = 0;
                spawned->set_ranges(0, FX32_CONST(1000), FX32_CONST(8000), FX32_CONST(8000));
            }
            set_state(&s_den_wait_state);
        } else {
            return 0;
        }
    } else {
        if (m_variant == 0) {
            PathRef path;
            path.from_id(mPathID);

            path.get_node(m_pos, 0);
            path.get_node(m_pos, 1);
            m_prev_angle.y = vec3_horz_angle(&m_pos, &node);
            m_angle.y = m_prev_angle.y;
            set_state(&s_path_swim_state);
        } else {
            return 0;
        }
    }

    for (i = 0; i < MORAY_NUM_SEGMENT_ANGLE; i++) {
        m_segment_angle[i] = 0;
        m_segment_angle[MORAY_SEGMENT_TARGET] = 0;
        m_segment_pos[i].x = m_pos.x;
        m_segment_pos[i].y = m_pos.y;
        m_segment_pos[i].z = m_pos.z;
    }
    m_init_angle_x = m_angle.x;
    m_init_angle_y = m_angle.y;
    m_init_angle_z = m_angle.z;
    return 1;
}

daMoray_c* da_moray_c_class_init()
{
    return new daMoray_c;
}

extern "C" SpawnInfo<daMoray_c> g_profile_moray
        = { da_moray_c_class_init, 242, 98, 0x00000000, 0x00000000, 0x003e8000, 0x01f40000, 0x01f40000 };

#pragma explicit_zero_data on
extern "C" u32 s_moray_zero_data[3] = { 0, 0, 0 };
#pragma explicit_zero_data off

ModelFileRef g_moray_model_file(ASSET_MORAY_BMD);
AnimationFileRef g_moray_search_animation_file(ASSET_MORAY_SEARCH_BCA);
AnimationFileRef g_moray_swim_animation_file(ASSET_MORAY_SWIM_BCA);
AnimationFileRef g_moray_swim_start_animation_file(ASSET_MORAY_SWIM_START_BCA);

daMoray_c::MachineState s_den_wait_state = { &daMoray_c::state_den_wait_init, &daMoray_c::state_den_wait_main };
daMoray_c::MachineState s_lunge_state = { &daMoray_c::state_lunge_init, &daMoray_c::state_lunge_main };
daMoray_c::MachineState s_swim_out_state = { &daMoray_c::state_swim_out_init, &daMoray_c::state_swim_out_main };
daMoray_c::MachineState s_path_swim_state = { &daMoray_c::state_path_swim_init, &daMoray_c::state_path_swim_main };
daMoray_c::MachineState s_retreat_state = { &daMoray_c::state_retreat_init, &daMoray_c::state_retreat_main };

VecFx32 s_moray_cylinder_offset;
