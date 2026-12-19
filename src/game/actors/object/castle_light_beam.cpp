enum DAObjC1HikariAssetId {
    ASSET_C1_HIKARI_BMD = 0x05ad
};

#include "game/actor/spawn_params.h"
#include "game/actors/object/castle_light_beam.h"
#include "menu/message/message_screen.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_types.h"
#include "engine/save/save_section.h"
#include "game/player/player_dialog_ids.h"

#define OBJ_C1_HIKARI_C1_HIKARI_POLYGON_ID 0x13
#define OBJ_C1_HIKARI_MIN_STARS 14

#define OBJ_C1_HIKARI_MSG_BEHAVIOR 0x192

enum DAObjC1HikariActorId {
    ACTOR_PLAYER = 191,
};

extern ModelFileRef g_c1_hikari_model_file;

extern "C" {
extern int angle_delta(int a, int b);
}
extern unsigned char count_stars(void);

namespace Audio {
int play_small_secret_sound(dActor_c* actor, u16* counter);
}

daObjC1Hikari_c* da_obj_c1_hikari_c_class_init()
{
    return new daObjC1Hikari_c();
}

int daObjC1Hikari_c::init_resources()
{
    dExtSimpleModel_c::load_file(g_c1_hikari_model_file);
    if (count_stars() < OBJ_C1_HIKARI_MIN_STARS)
        return 0;
    if (g_save_block.file.flags1 & FILE_FLAGS1_QUESTION_SWITCH_PRESSED)
        return 0;
    m_model.set_file((BMDFile*)g_c1_hikari_model_file.file_ptr, 1, OBJ_C1_HIKARI_C1_HIKARI_POLYGON_ID);
    m_cylinder.init(
            this,
            m_pos,
            FX32_CONST(240),
            FX32_CONST(140),
            DCC_TOUCH | DCC_PLAYER_INTERACT | DCC_CHAR_MOVEMENT,
            0
    );
    update_model_transform();
    return 1;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

int daObjC1Hikari_c::behavior()
{
    FxVec3 v_in, v_mid;
    FxVec3 v_res;
    FxVec3 hv;
    FxVec3 v_in2, v_mid2;
    FxVec3 v_res2;

    if (m_talk_player != 0) {
        daPly_c* p;
        if (!Audio::play_small_secret_sound(this, m_sound_timers))
            return 1;
        p = m_talk_player;

        v_in.x = -FX32_CONST(944);
        v_in.y = FX32_CONST(512);
        v_in.z = FX32_CONST(288);
        v_mid.x = 0;
        v_mid.y = 0;
        v_mid.z = 0;
        matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
        MTX_MultVec43(&v_in, &g_scratch_mtx, &v_mid);
        vec3_add(&v_res, &m_pos, &v_mid);

        switch (p->get_talk_state()) {
            case PLAYER_TALK_STARTING:
                if (approach_linear(p->m_angle.y, m_angle.y + DEG(180), DEG(11.25))) {
                    DialogMessage::prepare_talk();
                    p->show_message(*this, OBJ_C1_HIKARI_MSG_BEHAVIOR, &v_res, 0, 0);
                }
                break;
            case PLAYER_TALK_ACTIVE:
                break;
            default:
                DialogMessage::end_talk();
                m_talk_player = 0;
                break;
        }
    } else {
        if (m_cylinder.hit_flags & DCC_TOUCHED) {
            dActor_c* o = dActor_c::find_with_id(m_cylinder.other_owner);
            if (o) {
                if (is_player_actor(o)) {
                    FxVec3* op = &o->m_pos;
                    hv = *op;
                    if (angle_delta(vec3_horz_angle(&m_pos, &hv), m_angle.y) < DEG(90)) {
                        daPly_c* player = static_cast<daPly_c*>(o);
                        if (player->m_surface_type == SURFACE_TYPE_LIGHT_BEAM) {
                            if (player->start_talk(*this, false)) {
                                m_talk_player = player;
                                m_sound_timers[0] = 0;
                            }
                        }
                    }
                }
            }
        }
    }

    v_in2.x = -FX32_CONST(944);
    v_in2.y = 0;
    v_in2.z = FX32_CONST(800);
    v_mid2.x = 0;
    v_mid2.y = 0;
    v_mid2.z = 0;
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    MTX_MultVec43(&v_in2, &g_scratch_mtx, &v_mid2);
    vec3_add(&v_res2, &m_pos, &v_mid2);
    m_cylinder.pos.x = v_res2.x;
    m_cylinder.pos.y = v_res2.y;
    m_cylinder.pos.z = v_res2.z;
    m_cylinder.radius = FX32_CONST(240);
    m_cylinder.clear();
    m_cylinder.refresh_frame();
    return 1;
}

int daObjC1Hikari_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjC1Hikari_c::cleanup_resources()
{
    g_c1_hikari_model_file.release();
    return 1;
}

void daObjC1Hikari_c::update_model_transform()
{
    matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

ModelFileRef g_c1_hikari_model_file(ASSET_C1_HIKARI_BMD);

extern "C" SpawnInfo<daObjC1Hikari_c> g_profile_c1_hikari = {
    da_obj_c1_hikari_c_class_init, 37, 324, 0x00000003, 0x00000000, 0x007d0000, 0x00fa0000, 0x00000000
};
