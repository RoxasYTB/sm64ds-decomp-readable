#include "game/actors/platform/work_elevator.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/collision/terrain_query_ground.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/quaternion_ops.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_CV_NEWS_LIFT_NUM_PLATFORM_MODELS 4
#define OBJ_CV_NEWS_LIFT_NUM_PLATFORM_COLLIDERS 4
#define OBJ_CV_NEWS_LIFT_NUM_PLATFORM_YAWS 4

#define OBJ_CV_NEWS_LIFT_ON_MAIN_MESH_RIDE_RESET_TIMER_FRAMES 300
#define OBJ_CV_NEWS_LIFT_ON_MAIN_MESH_RIDE_TILT_HOLD_TIMER_FRAMES 10
#define OBJ_CV_NEWS_LIFT_ON_PLATFORM0_RIDE_RESET_TIMER_FRAMES 300
#define OBJ_CV_NEWS_LIFT_ON_PLATFORM1_RIDE_RESET_TIMER_FRAMES 300
#define OBJ_CV_NEWS_LIFT_ON_PLATFORM2_RIDE_RESET_TIMER_FRAMES 300
#define OBJ_CV_NEWS_LIFT_ON_PLATFORM3_RIDE_RESET_TIMER_FRAMES 300
#define OBJ_CV_NEWS_LIFT_BEHAVIOR_WOBBLE_TIMER_FRAMES 60
#define OBJ_CV_NEWS_LIFT_BEHAVIOR_RESET_TIMER_FRAMES 300
#define OBJ_CV_NEWS_LIFT_BEHAVIOR_RESET_TIMER_FRAMES_LIMIT 270
#define OBJ_CV_NEWS_LIFT_RENDER_RESET_TIMER_FRAMES_LIMIT 45
#define OBJ_CV_NEWS_LIFT_UPDATE_MODEL_TRANSFORMS_RESET_TIMER_FRAMES_LIMIT 45

#define OBJ_CV_NEWS_LIFT_CLSN_SCALE 0x199

#define OBJ_CV_NEWS_LIFT_POS_SHIFT 3
#define OBJ_CV_NEWS_LIFT_TILT_SCALE 48
#define OBJ_CV_NEWS_LIFT_PLATFORM_2 2
#define OBJ_CV_NEWS_LIFT_PLATFORM_3 3
#define OBJ_CV_NEWS_LIFT_WOBBLE_PHASE_STEP 0x1f00
#define OBJ_CV_NEWS_LIFT_WOBBLE_AMP 0x1a
#define OBJ_CV_NEWS_LIFT_NUM_RAYS 3
#define OBJ_CV_NEWS_LIFT_BUMP_SOUND NCS_SE_SCT_OPELIFT_STOP
#define OBJ_CV_NEWS_LIFT_TILT_SLERP 0x199

enum DaObjCvNewsLiftCActorId {
    ACTOR_PLAYER = 191,
};

enum DaObjCvNewsLiftCAssetId {
    ASSET_CV_LIFT_BTN_BMD = 0x05d5,
    ASSET_CV_LIFT_BTN_KCL = 0x05d6,
    ASSET_CV_NEWS_LIFT_BMD = 0x05d7,
    ASSET_CV_NEWS_LIFT_KCL = 0x05d8
};

ModelFileRef g_cv_news_lift_model_file(ASSET_CV_NEWS_LIFT_BMD);
CollisionFileRef g_cv_news_lift_collision_file(ASSET_CV_NEWS_LIFT_KCL);
ModelFileRef g_cv_lift_button_model_file(ASSET_CV_LIFT_BTN_BMD);
CollisionFileRef g_cv_lift_button_collision_file(ASSET_CV_LIFT_BTN_KCL);

FxVec3 g_news_lift_platform_offsets[4] = {
    FxVec3(0, 0x32000, 0xc8000),
    FxVec3(0, 0x32000, -0xc8000),
    FxVec3(0xc8000, 0x32000, 0),
    FxVec3(-0xc8000, 0x32000, 0),
};

extern struct CLPSBlock s_obj_cv_news_lift_clps0;
extern struct CLPSBlock s_obj_cv_news_lift_clps1;

extern QuatFx g_identity_quaternion;
u16 s_news_lift_platform_yaws[4] = { 0, 0x8000, 0x4000, 0xc000 };

daObjCvNewsLift_c* da_obj_cv_news_lift_c_class_init()
{
    return new daObjCvNewsLift_c();
}

void daObjCvNewsLift_c::main_mesh_callback(dBgW* clsn, dActor_c* owner, dActor_c* other)
{
    int isPlayer = other->actor_id_value == ACTOR_PLAYER;
    if (isPlayer)
        static_cast<daObjCvNewsLift_c*>(owner)->on_main_mesh_ride(other);
}

void daObjCvNewsLift_c::on_main_mesh_ride(dActor_c* player)
{
    m_player_on_mesh = 1;
    m_reset_timer = OBJ_CV_NEWS_LIFT_ON_MAIN_MESH_RIDE_RESET_TIMER_FRAMES;
    if (m_bumped) {
        m_target_rotation = g_identity_quaternion;
    } else {
        g_scratch_mtx = m_clsn_mat;
        MTX_Inverse43(&g_scratch_mtx, &g_scratch_mtx);
        FxVec3 in_frame;
        MTX_MultVec43(&player->m_pos, &g_scratch_mtx, &in_frame);
        in_frame.y *= OBJ_CV_NEWS_LIFT_TILT_SCALE;
        FxVec3 axis;
        axis.x = 0;
        axis.y = FX32_ONE;
        axis.z = 0;
        quaternion_from_vector3(&m_target_rotation, &axis, &in_frame);
        quaternion_normalize((int*)&m_target_rotation);
        m_tilt_hold_timer = OBJ_CV_NEWS_LIFT_ON_MAIN_MESH_RIDE_TILT_HOLD_TIMER_FRAMES;
    }
}

void daObjCvNewsLift_c::platform0_callback(dBgW* clsn, dActor_c* owner, dActor_c* other)
{
    int isPlayer = other->actor_id_value == ACTOR_PLAYER;
    if (isPlayer)
        static_cast<daObjCvNewsLift_c*>(owner)->on_platform0_ride(other);
}

void daObjCvNewsLift_c::on_platform0_ride(dActor_c* player)
{
    m_reset_timer = OBJ_CV_NEWS_LIFT_ON_PLATFORM0_RIDE_RESET_TIMER_FRAMES;
    m_lowered_platform = 0;
}

void daObjCvNewsLift_c::platform1_callback(dBgW* clsn, dActor_c* owner, dActor_c* other)
{
    int isPlayer = other->actor_id_value == ACTOR_PLAYER;
    if (isPlayer)
        static_cast<daObjCvNewsLift_c*>(owner)->on_platform1_ride(other);
}

void daObjCvNewsLift_c::on_platform1_ride(dActor_c* player)
{
    m_reset_timer = OBJ_CV_NEWS_LIFT_ON_PLATFORM1_RIDE_RESET_TIMER_FRAMES;
    m_lowered_platform = 1;
}

void daObjCvNewsLift_c::platform2_callback(dBgW* clsn, dActor_c* owner, dActor_c* other)
{
    int isPlayer = other->actor_id_value == ACTOR_PLAYER;
    if (isPlayer)
        static_cast<daObjCvNewsLift_c*>(owner)->on_platform2_ride(other);
}

void daObjCvNewsLift_c::on_platform2_ride(dActor_c* player)
{
    m_reset_timer = OBJ_CV_NEWS_LIFT_ON_PLATFORM2_RIDE_RESET_TIMER_FRAMES;
    m_lowered_platform = OBJ_CV_NEWS_LIFT_PLATFORM_2;
}

void daObjCvNewsLift_c::platform3_callback(dBgW* clsn, dActor_c* owner, dActor_c* other)
{
    int isPlayer = other->actor_id_value == ACTOR_PLAYER;
    if (isPlayer)
        static_cast<daObjCvNewsLift_c*>(owner)->on_platform3_ride(other);
}

void daObjCvNewsLift_c::on_platform3_ride(dActor_c* player)
{
    m_reset_timer = OBJ_CV_NEWS_LIFT_ON_PLATFORM3_RIDE_RESET_TIMER_FRAMES;
    m_lowered_platform = OBJ_CV_NEWS_LIFT_PLATFORM_3;
}

s32 daObjCvNewsLift_c::init_resources()
{
    dExtSimpleModel_c::load_file(g_cv_news_lift_model_file);
    dBgW_Kc::load_file(g_cv_news_lift_collision_file);
    dExtSimpleModel_c::load_file(g_cv_lift_button_model_file);
    dBgW_Kc::load_file(g_cv_lift_button_collision_file);

    m_model.set_file((BMDFile*)g_cv_news_lift_model_file.file_ptr, 1, -1);
    for (int i = 0; i < OBJ_CV_NEWS_LIFT_NUM_PLATFORM_MODELS; i++)
        m_platform_models[i].set_file((BMDFile*)g_cv_lift_button_model_file.file_ptr, 1, -1);

    m_lowered_platform = -1;
    update_model_transforms();
    update_clsn_transforms();

    m_mesh_collider.set_file(
            (KCLFile*)g_cv_news_lift_collision_file.file_ptr,
            m_clsn_mat,
            OBJ_CV_NEWS_LIFT_CLSN_SCALE,
            m_angle.y,
            s_obj_cv_news_lift_clps0
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_mesh_collider.set_stood_on_callback(&main_mesh_callback);
    m_mesh_collider.enable_for(this);

    for (int i = 0; i < OBJ_CV_NEWS_LIFT_NUM_PLATFORM_COLLIDERS; i++) {
        m_platform_colliders[i].set_file(
                (KCLFile*)g_cv_lift_button_collision_file.file_ptr,
                m_platform_mats[i],
                OBJ_CV_NEWS_LIFT_CLSN_SCALE,
                m_angle.y,
                s_obj_cv_news_lift_clps1
        );
        m_platform_colliders[i].set_before_clsn_callback(&dBgW::update_pos_with_transform);
    }

    m_platform_colliders[0].set_stood_on_callback(&platform0_callback);
    m_platform_colliders[1].set_stood_on_callback(&platform1_callback);
    m_platform_colliders[2].set_stood_on_callback(&platform2_callback);
    m_platform_colliders[3].set_stood_on_callback(&platform3_callback);

    for (int i = 0; i < OBJ_CV_NEWS_LIFT_NUM_PLATFORM_COLLIDERS; i++)
        m_platform_colliders[i].enable_for(this);

    m_home_pos = m_pos;

    FxVec3 probe_pos;
    probe_pos.x = m_pos.x;
    probe_pos.y = m_pos.y;
    probe_pos.z = m_pos.z;
    probe_pos.y -= FX32_CONST(20);

    dBgCh_Gnd ground;
    ground.set_obj_and_pos(probe_pos, 0);
    m_ground_y = probe_pos.y;
    if (ground.detect_clsn())
        m_ground_y = ground.clsn_y;
    return 1;
}

s32 daObjCvNewsLift_c::behavior()
{
    FxVec3 ray_start[3];
    FxVec3 ray_from[3];
    FxVec3 ray_to[3];
    FxVec3 ahead;
    s32 i;

    if (m_bumped) {
        if (dec_if_above0_short(&m_wobble_timer)) {
            m_wobble_phase += OBJ_CV_NEWS_LIFT_WOBBLE_PHASE_STEP;
            {
                s16 sine = FX_SinIdx((u16)(s16)m_wobble_phase >> 4);
                s32 amp = m_wobble_timer * OBJ_CV_NEWS_LIFT_WOBBLE_AMP;
                s8 which = m_lowered_platform;
                s16 wobble = (s16)FX_MUL(amp, sine);
                switch (which) {
                    case 0:
                        m_angle.x = -wobble;
                        break;
                    case 1:
                        m_angle.x = wobble;
                        break;
                    case OBJ_CV_NEWS_LIFT_PLATFORM_2:
                        m_angle.z = wobble;
                        break;
                    case OBJ_CV_NEWS_LIFT_PLATFORM_3:
                        m_angle.z = -wobble;
                        break;
                }
            }
        } else {
            s8 which = m_lowered_platform;
            if (which == 0 || which == OBJ_CV_NEWS_LIFT_PLATFORM_2)
                m_lowered_platform++;
            else
                m_lowered_platform--;
            m_bumped = 0;
            m_prev_angle.y = s_news_lift_platform_yaws[m_lowered_platform];
            m_angle.x = 0;
            m_angle.z = 0;
            m_pos.y = m_home_pos.y;
        }
        if (m_prev_lowered_platform != m_lowered_platform) {
            m_bumped = 0;
            m_prev_angle.y = s_news_lift_platform_yaws[m_lowered_platform];
            m_angle.x = 0;
            m_angle.z = 0;
            m_pos.y = m_home_pos.y;
        }
    } else {
        if (m_lowered_platform != -1) {
            m_motor_sound = Audio::play_long(
                    m_motor_sound, NCS_SEQARC_SCENE, NCS_SE_SCL_CONVEYOR, m_cam_space_pos, 0
            );
            m_prev_angle.y = s_news_lift_platform_yaws[m_lowered_platform];
            m_horz_speed = FX32_CONST(5);
            ray_start[0].x = 0;
            ray_start[0].y = -FX32_CONST(10);
            ray_start[0].z = FX32_CONST(270);
            {
                FxVec3* ray = &ray_start[1];
                ray->x = FX32_CONST(300);
                ray->y = -FX32_CONST(10);
                ray->z = FX32_CONST(270);
                ray = &ray_start[2];
                ray->x = -FX32_CONST(300);
                ray->y = -FX32_CONST(10);
                ray->z = FX32_CONST(270);
            }
            ray_from[0].x = 0;
            ray_from[0].y = 0;
            ray_from[0].z = 0;
            {
                FxVec3* ray = &ray_from[1];
                ray->x = 0;
                ray->y = 0;
                ray->z = 0;
                ray = &ray_from[2];
                ray->x = 0;
                ray->y = 0;
                ray->z = 0;
            }
            ray_to[0].x = 0;
            ray_to[0].y = 0;
            ray_to[0].z = 0;
            {
                FxVec3* ray = &ray_to[1];
                ray->x = 0;
                ray->y = 0;
                ray->z = 0;
                ray = &ray_to[2];
                ray->x = 0;
                ray->y = 0;
                ray->z = 0;
            }
            matrix4_x3_from_rotation_y(&g_scratch_mtx, m_prev_angle.y);
            {
                FxVec3* start = ray_start;
                FxVec3* from = ray_from;
                FxVec3* to = ray_to;
                for (i = 0; i < OBJ_CV_NEWS_LIFT_NUM_RAYS; i++) {
                    ahead = *start;
                    ahead.z += FX32_CONST(40);
                    MTX_MultVec43(start, &g_scratch_mtx, from);
                    MTX_MultVec43(&ahead, &g_scratch_mtx, to);
                    VEC_Add(from, &m_pos, from);
                    VEC_Add(to, &m_pos, to);
                    start++;
                    from++;
                    to++;
                }
            }
            {
                dBgCh_Lin l0;
                dBgCh_Lin l1;
                dBgCh_Lin l2;
                {
                    s32 j = 0;
                    FxVec3* to = ray_to;
                    FxVec3* from = ray_from;
                    dBgCh_Lin* line = &l0;
                    u32 hit_sound = OBJ_CV_NEWS_LIFT_BUMP_SOUND;
                    for (; j < OBJ_CV_NEWS_LIFT_NUM_RAYS; j++) {
                        line->set_obj_and_line(*from, *to, this);
                        if (line->detect_clsn() && line->clsn_dist <= FX32_CONST(31)) {
                            m_horz_speed = 0;
                            m_bumped = 1;
                            m_wobble_timer = OBJ_CV_NEWS_LIFT_BEHAVIOR_WOBBLE_TIMER_FRAMES;
                            Audio::play_bank3(hit_sound, m_cam_space_pos);
                        }
                        to++;
                        from++;
                        line++;
                    }
                }
                update_pos(0);
            }
        }
        if (!dec_if_above0_byte(&m_tilt_hold_timer)) {
            m_target_rotation = g_identity_quaternion;
        }
    }
    quaternion_s_lerp(
            (int*)&m_rotation, (int*)&m_target_rotation, OBJ_CV_NEWS_LIFT_TILT_SLERP, (int*)&m_rotation
    );
    if (vec3_equal(&m_pos, &m_home_pos))
        m_reset_timer = OBJ_CV_NEWS_LIFT_BEHAVIOR_RESET_TIMER_FRAMES;
    if (!dec_if_above0_short(&m_reset_timer)) {
        m_pos = m_home_pos;
        m_rotation = g_identity_quaternion;
        m_target_rotation = g_identity_quaternion;
        m_lowered_platform = -1;
        m_wobble_phase = 0;
        m_bumped = 0;
        m_wobble_timer = 0;
        m_angle.x = 0;
        m_angle.z = 0;
        m_horz_speed = 0;
    }
    if (!m_bumped && m_reset_timer < OBJ_CV_NEWS_LIFT_BEHAVIOR_RESET_TIMER_FRAMES_LIMIT) {
        m_lowered_platform = -1;
        m_horz_speed = 0;
    }
    update_model_transforms();
    update_clsn_transforms();
    m_player_on_mesh = 0;
    m_horz_speed = 0;
    if (m_prev_lowered_platform != m_lowered_platform)
        Audio::play_bank3(NCS_SE_SCT_RAFTSWITCH, m_cam_space_pos);
    m_prev_lowered_platform = m_lowered_platform;
    return 1;
}

s32 daObjCvNewsLift_c::render()
{
    if (m_reset_timer < OBJ_CV_NEWS_LIFT_RENDER_RESET_TIMER_FRAMES_LIMIT && (m_reset_timer & 1))
        return 1;
    m_model.render(0);
    for (int i = 0; i < OBJ_CV_NEWS_LIFT_NUM_PLATFORM_MODELS; i++)
        m_platform_models[i].render(0);
    return 1;
}

s32 daObjCvNewsLift_c::cleanup_resources()
{
    m_mesh_collider.disable();
    for (int i = 0; i < OBJ_CV_NEWS_LIFT_NUM_PLATFORM_COLLIDERS; i++)
        m_platform_colliders[i].disable();
    g_cv_lift_button_model_file.release();
    g_cv_lift_button_collision_file.release();
    g_cv_news_lift_model_file.release();
    g_cv_news_lift_collision_file.release();
    return 1;
}

void daObjCvNewsLift_c::update_model_transforms()
{
    Mat4x3 tilt;
    int i;
    Mat4x3* main_mat;
    const FxVec3* offset;
    FxVec3 hang;
    FxVec3 pos;
    FxVec3 scaled;

    matrix4_x3_from_quaternion(&m_rotation, &tilt);
    vec3_asr(&pos, &m_pos, OBJ_CV_NEWS_LIFT_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, pos.x, pos.y, pos.z);
    MatrixStack::concat(tilt);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
    matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, m_angle.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
    m_model.mat4x3 = g_scratch_mtx;
    main_mat = &m_model.mat4x3;
    offset = g_news_lift_platform_offsets;
    for (i = 0; i < OBJ_CV_NEWS_LIFT_NUM_PLATFORM_YAWS; i++) {
        hang = *offset;
        if (m_lowered_platform == i && !m_bumped)
            hang.y -= FX32_CONST(30.0);
        g_scratch_mtx = *main_mat;
        vec3_asr(&scaled, &hang, OBJ_CV_NEWS_LIFT_POS_SHIFT);
        matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, scaled.x, scaled.y, scaled.z);
        matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, s_news_lift_platform_yaws[i]);
        m_platform_models[i].mat4x3 = g_scratch_mtx;
        offset++;
    }

    if (m_reset_timer < OBJ_CV_NEWS_LIFT_UPDATE_MODEL_TRANSFORMS_RESET_TIMER_FRAMES_LIMIT
        && (m_reset_timer & 1))
        return;
}

void daObjCvNewsLift_c::update_clsn_transforms()
{
    Mat4x3 tilt;
    int i;
    const FxVec3* offset;
    daObjCvNewsLift_c* cursor;
    Mat4x3* platform_mat;
    dBgW_KcMbg* platform_collider;
    FxVec3 hang;

    matrix4_x3_from_quaternion(&m_rotation, &tilt);
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
    MatrixStack::concat(tilt);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
    matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, m_angle.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
    m_clsn_mat = g_scratch_mtx;
    m_mesh_collider.transform(m_clsn_mat, m_angle.y);

    offset = g_news_lift_platform_offsets;
    i = 0;
    cursor = this;
    platform_mat = m_platform_mats;
    platform_collider = m_platform_colliders;
    for (; i < OBJ_CV_NEWS_LIFT_NUM_PLATFORM_MODELS; i++) {
        hang = *offset;
        if (m_lowered_platform == i && !m_bumped)
            hang.y -= FX32_CONST(30.0);
        g_scratch_mtx = m_clsn_mat;
        matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, hang.x, hang.y, hang.z);
        matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, s_news_lift_platform_yaws[i]);
        cursor->m_platform_mats[0] = g_scratch_mtx;
        platform_collider->transform(*platform_mat, m_angle.y);
        offset++;
        cursor = (daObjCvNewsLift_c*)((Mat4x3*)cursor + 1);
        platform_mat++;
        platform_collider++;
    }
}

extern "C" SpawnInfo<daObjCvNewsLift_c> g_profile_cv_news_lift
        = { da_obj_cv_news_lift_c_class_init, 0x44, 0x8b, 6, 0, 0x2a8000, 0x1900000, 0x1900000 };
