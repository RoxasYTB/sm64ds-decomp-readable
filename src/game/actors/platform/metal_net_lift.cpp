enum DaObjFlAmiliftCAssetId {
    ASSET_FL_AMILIFT_BMD = 0x05ef,
    ASSET_FL_AMILIFT_KCL = 0x05f0
};

#include "engine/collision/surface_params.h"
#include "game/actors/platform/metal_net_lift.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/approach.h"
#include "msl/msl_core.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"

#define OBJ_FL_AMILIFT_CLSN_SCALE 0x199
#define OBJ_FL_AMILIFT_PATH_ID_PARAM_MASK 15
#define OBJ_FL_AMILIFT_TURN_BACK_NODES 2
#define OBJ_FL_AMILIFT_START_DELAY_FRAMES 20
#define OBJ_FL_AMILIFT_SINK_DEPTH FX32_CONST(40)
#define OBJ_FL_AMILIFT_BOB_PHASE_STEP DEG(14.0625)
#define OBJ_FL_AMILIFT_BOB_AMP 10

enum DaObjFlAmiliftCActorId {
    ACTOR_PLAYER = 191,
};

typedef void (daObjFl_Amilift_c::*lift_state_fn)();
struct LiftState {
    lift_state_fn pmf;
};

struct BMDFile;
struct KCLFile;

CLPSBlock s_fl_amilift_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    { { CLPS_W0(17, 0, 12, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      { CLPS_W0(17, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY },
};

extern "C" { }

extern LiftState s_fl_amilift_states[];
extern ModelFileRef g_fl_amilift_model_file;
extern CollisionFileRef g_fl_amilift_collision_file;

#pragma defer_codegen off

daObjFl_Amilift_c::~daObjFl_Amilift_c()
{ }

void daObjFl_Amilift_c::face_toward(FxVec3* a, FxVec3* b)
{
    FxVec3 v;
    vec3_sub(&v, a, b);
    m_prev_angle.y = CoreLib::atan2(v.x, v.z);
}

int daObjFl_Amilift_c::move_along_path()
{
    FxVec3 a;
    FxVec3 b;
    int r;
    update_pos(0);
    r = (vec3_horz_dist(&m_pos, &m_to) < FX32_CONST(105)) ? 0 : FX32_CONST(10);
    if (approach_linear(m_horz_speed, r, FX32_CONST(0.5)) != 0 && r == 0) {
        m_from.x = m_to.x;
        m_from.y = m_to.y;
        m_from.z = m_to.z;
        m_pos.x = m_from.x;
        m_pos.y = m_from.y;
        m_pos.z = m_from.z;
        r = 1;
        if (m_state == daObjFl_Amilift_c::STATE_FORWARD) {
            ++m_node_index;
            if (m_node_index >= m_node_count) {
                m_node_index = m_node_count - OBJ_FL_AMILIFT_TURN_BACK_NODES;
                r = -1;
            }
        } else {
            --m_node_index;
            if (m_node_index < 0) {
                m_node_index = r;
                r = -1;
            }
        }
        m_path_ptr.get_node(m_to, m_node_index);
        a.x = m_to.x;
        a.y = m_to.y;
        a.z = m_to.z;
        b.x = m_from.x;
        b.y = m_from.y;
        b.z = m_from.z;
        face_toward(&a, &b);
        return r;
    }
    return 0;
}

void daObjFl_Amilift_c::state_backward()
{
    unsigned short v = m_state_frames;
    if (v < OBJ_FL_AMILIFT_START_DELAY_FRAMES)
        return;
    int r = move_along_path();
    if (r != -1)
        return;
    unsigned char b = m_auto_run;
    if (b == 0) {
        m_state = daObjFl_Amilift_c::STATE_WAIT;
    } else {
        m_state = daObjFl_Amilift_c::STATE_FORWARD;
    }
}

int daObjFl_Amilift_c::state_forward()
{
    unsigned char b = m_auto_run;
    if (b == 1) {
        unsigned short v = m_state_frames;
        if (v < OBJ_FL_AMILIFT_START_DELAY_FRAMES)
            return v;
    }
    int r = move_along_path();
    if (r == -1) {
        r = daObjFl_Amilift_c::STATE_BACKWARD;
        m_state = r;
    }
    return r;
}

void daObjFl_Amilift_c::state_wait()
{
    if (m_rider_on != 0) {
        if (m_auto_run != 1) {
            if (m_state_frames <= OBJ_FL_AMILIFT_START_DELAY_FRAMES)
                return;
        }
        m_state = daObjFl_Amilift_c::STATE_FORWARD;
        FxVec3 v0, v1;
        v0.x = m_to.x;
        v0.y = m_to.y;
        v0.z = m_to.z;
        v1.x = m_from.x;
        v1.y = m_from.y;
        v1.z = m_from.z;
        face_toward(&v0, &v1);
        return;
    }
    m_state_frames = 0;
}

s32 daObjFl_Amilift_c::cleanup_resources()
{
    m_mesh_collider.disable();
    g_fl_amilift_model_file.release();
    g_fl_amilift_collision_file.release();
    return 1;
}

s32 daObjFl_Amilift_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjFl_Amilift_c::behavior()
{
    int idx = m_state;
    (this->*s_fl_amilift_states[idx].pmf)();
    m_state_frames++;
    if (idx != m_state) {
        m_state_frames = 0;
    }
    int target = m_rider_on ? -OBJ_FL_AMILIFT_SINK_DEPTH : 0;
    if (approach_linear(m_sink_offset, target, FX32_CONST(5))) {
        m_bob_phase += OBJ_FL_AMILIFT_BOB_PHASE_STEP;
        m_bob_offset = FX_SinIdx((u16)m_bob_phase >> 4) * OBJ_FL_AMILIFT_BOB_AMP;
    }
    int saved = m_pos.y;
    m_pos.y = m_home.y + m_sink_offset + m_bob_offset;
    update_model_pos_and_rot_y();
    if (is_clsn_in_range(0, 0))
        update_clsn_pos_and_rot();
    m_pos.y = saved;
    m_rider_on = 0;
    return 1;
}

s32 daObjFl_Amilift_c::init_resources()
{
    BMDFile* bmd;
    KCLFile* kcl;
    FxVec3 node_a;
    FxVec3 node_b;
    unsigned char b;

    bmd = dExtSimpleModel_c::load_file(g_fl_amilift_model_file);
    m_model.set_file(bmd, 1, -1);

    b = (create_param >> 8) & 1;
    m_auto_run = b;
    b = m_auto_run;
    if (b == 0)
        m_state = STATE_WAIT;
    else
        m_state = STATE_FORWARD;

    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    kcl = dBgW_Kc::load_file(g_fl_amilift_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, OBJ_FL_AMILIFT_CLSN_SCALE, m_angle.y, s_fl_amilift_clps_block);

    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_mesh_collider.set_stood_on_callback((::on_stood_upon)&on_stood_upon);

    m_path_ptr.from_id(create_param & OBJ_FL_AMILIFT_PATH_ID_PARAM_MASK);
    m_node_count = m_path_ptr.count_points();
    m_node_index = 1;

    m_from.x = m_pos.x;
    m_from.y = m_pos.y;
    m_from.z = m_pos.z;

    m_path_ptr.get_node(m_to, m_node_index);

    node_a.x = m_to.x;
    node_a.y = m_to.y;
    node_a.z = m_to.z;
    node_b.x = m_from.x;
    node_b.y = m_from.y;
    node_b.z = m_from.z;

    face_toward(&node_a, &node_b);

    m_home.x = m_pos.x;
    m_home.y = m_pos.y;
    m_home.z = m_pos.z;

    return 1;
}

ModelFileRef g_fl_amilift_model_file(ASSET_FL_AMILIFT_BMD);
CollisionFileRef g_fl_amilift_collision_file(ASSET_FL_AMILIFT_KCL);

LiftState s_fl_amilift_states[3] = {
    { &daObjFl_Amilift_c::state_wait },
    { (lift_state_fn)&daObjFl_Amilift_c::state_forward },
    { &daObjFl_Amilift_c::state_backward },
};

void daObjFl_Amilift_c::on_stood_on(dActor_c* other)
{
    u8 isPlayer = other->actor_id_value == ACTOR_PLAYER;
    if (isPlayer)
        m_rider_on = 1;
}

#pragma push
#pragma long_calls on
void daObjFl_Amilift_c::on_stood_upon(dBgW* collider, daObjFl_Amilift_c* self, dActor_c* other)
{
    self->on_stood_on(other);
}
#pragma pop

daObjFl_Amilift_c* da_obj_fl_amilift_c_class_init(void)
{
    return new daObjFl_Amilift_c;
}
