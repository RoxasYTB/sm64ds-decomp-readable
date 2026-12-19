#pragma defer_codegen off

#include "game/actors/platform/floating_board.h"
#include "game/game_common.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "msl/msl_core.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/stage/area_ids.h"

#define OBJ_FLOAT_BOARD_CLSN_SCALE 0x199
#define OBJ_FLOAT_BOARD_BOB_PHASE_STEP DEG(14.0625)
#define OBJ_FLOAT_BOARD_BOB_AMP 10
#define OBJ_FLOAT_BOARD_TILT_DIV_X 2200
#define OBJ_FLOAT_BOARD_TILT_DIV_Z 1500
#define OBJ_FLOAT_BOARD_TILT_STEP 0xc0
#define OBJ_FLOAT_BOARD_PLAYER_ACTOR 0xbf
#define OBJ_FLOAT_BOARD_RIDER_FRAMES 5

extern "C" {
extern s8 g_current_sublevel;
extern int g_water_height;
}
int surface_info_test_flag0_x20(int* p);

void da_obj_float_board_c_emit_deleting_destructor(daObjFloatBoard_c* p)
{
    delete p;
}

void da_obj_float_board_c_emit_destructor(daObjFloatBoard_c* p)
{
    p->~daObjFloatBoard_c();
}

int daObjFloatBoard_c::update_water_y()
{
    if (g_current_sublevel == SUBLEVEL_WATER_CITY) {
        s32 fallback = m_fallback_water_y;
        m_water_y = fallback;
        s32 tide = g_water_height;
        if (tide > fallback) {
            m_water_y = tide;
            return 1;
        }
        return 0;
    }

    FxVec3 vec;
    dBgCh_Gnd rg;
    int vx = m_pos.x;
    int vz = m_pos.z;
    int vy = m_pos.y + FX32_CONST(100);
    vec.x = vx;
    vec.y = vy;
    vec.z = vz;
    rg.start_detecting_water();
    rg.set_obj_and_pos(vec, this);
    if (rg.detect_clsn() != 0) {
        m_water_y = rg.clsn_y;
        if (surface_info_test_flag0_x20((int*)&rg.surface) != 0) {
            return 1;
        }
    }
    return 0;
}

void daObjFloatBoard_c::update_model_matrix()
{
    matrix4_x3_from_rotation_zxy_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

int daObjFloatBoard_c::cleanup_resources()
{
    DaObjFloatBoardCResources* files;

    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    files = m_file_table;
    files->model->release();
    files = m_file_table;
    files->collision->release();
    return 1;
}

s32 daObjFloatBoard_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjFloatBoard_c::behavior()
{
    FxVec3 tpos;
    int dist;
    short atanRes;
    short angleDiff;
    short s, co;
    short val1, val2;

    m_mesh_collider.set_clip_radius(FX32_CONST(768));

    if (update_water_y() != 0) {
        if (approach_linear(m_sink_offset, m_rider != 0 ? -FX32_CONST(40) : 0, FX32_CONST(5)) != 0) {
            m_bob_phase += OBJ_FLOAT_BOARD_BOB_PHASE_STEP;
            m_bob_offset = OBJ_FLOAT_BOARD_BOB_AMP * FX_SinIdx((unsigned short)m_bob_phase >> 4);
        }

        if (m_rider == 0) {
            val2 = 0;
            val1 = val2;
        } else {
            FxVec3* rider_pos = &m_rider->m_pos;
            tpos.x = rider_pos->x;
            tpos.y = rider_pos->y;
            tpos.z = rider_pos->z;
            dist = vec3_horz_dist(&m_pos, &tpos) >> 12;
            atanRes = CoreLib::atan2(m_pos.x - tpos.x, m_pos.z - tpos.z);
            angleDiff = atanRes - m_angle.y;
            s = FX_SinIdx((u16)angleDiff >> 4);
            co = FX_CosIdx((u16)angleDiff >> 4);
            val1 = (short)((-dist * co) / OBJ_FLOAT_BOARD_TILT_DIV_X);
            val2 = (short)((dist * s) / OBJ_FLOAT_BOARD_TILT_DIV_Z);
        }

        approach_linear(m_angle.x, val1, OBJ_FLOAT_BOARD_TILT_STEP);
        approach_linear(m_angle.z, val2, OBJ_FLOAT_BOARD_TILT_STEP);

        m_pos.y = m_water_y + m_sink_offset + m_bob_offset;
    } else {
        m_pos.y = m_water_y;
        m_angle.z = 0;
        m_angle.x = m_angle.z;
    }

    update_model_matrix();
    if (is_clsn_in_range_on_screen(0, 0) != 0)
        update_clsn_pos_and_rot();

    if (dec_if_above0_short(&m_rider_timeout) == 0)
        m_rider = 0;

    return 1;
}

int daObjFloatBoard_c::init_resources_from(DaObjFloatBoardCResources* fp)
{
    FxVec3 v;
    BMDFile* bmd;
    KCLFile* kcl;
    int vy, vz, vx;

    bmd = dExtSimpleModel_c::load_file(*fp->model);
    m_model.set_file(bmd, 1, -1);
    m_file_table = fp;
    update_model_matrix();
    update_clsn_pos_and_rot();
    kcl = dBgW_Kc::load_file(*fp->collision);
    m_mesh_collider.set_file(kcl, m_clsn_mat, OBJ_FLOAT_BOARD_CLSN_SCALE, m_angle.y, *fp->clps);
    m_mesh_collider.set_stood_on_callback(&on_stood_upon);
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);

    m_sink_offset = 0;
    m_bob_offset = 0;
    m_bob_phase = 0;
    m_rest_pos_x = m_pos.x;
    m_water_y = m_pos.y;
    m_rest_pos_z = m_pos.z;
    m_rider = 0;
    pad_340[0] = 0;
    m_fallback_water_y = m_pos.y;

    if (g_current_sublevel == SUBLEVEL_WATER_CITY) {
        dBgCh_Gnd rg;
        vy = m_pos.y;
        vz = m_pos.z;
        vx = m_pos.x;
        {
            int t = vy + FX32_CONST(80);
            v.x = vx;
            v.y = t;
            v.z = vz;
        }
        rg.set_obj_and_pos(v, this);
        if (rg.detect_clsn()) {
            m_fallback_water_y = rg.clsn_y + FX32_CONST(62);
        }
    }
    return 1;
}

void daObjFloatBoard_c::on_stood_on(dActor_c* rider)
{
    enum Bool {
        FALSE,
        TRUE
    };
    unsigned short t = rider->actor_id_value;
    enum Bool eq = (enum Bool)(t == OBJ_FLOAT_BOARD_PLAYER_ACTOR);
    if (eq) {
        m_rider = rider;
        m_rider_timeout = OBJ_FLOAT_BOARD_RIDER_FRAMES;
    }
}

void daObjFloatBoard_c::on_stood_upon(dBgW* collider, dActor_c* board, dActor_c* other)
{
    static_cast<daObjFloatBoard_c*>(board)->on_stood_on(other);
}
