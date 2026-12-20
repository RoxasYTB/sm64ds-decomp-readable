enum DaObjKanbanCAssetId {
    ASSET_OBJ_KANBAN_BMD = 0x0474
};

#include "game/actors/object/wall_sign.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "game/player/player_dialog_ids.h"

#define OBJ_KANBAN_STAND_DIST FX32_CONST(90)
#define OBJ_KANBAN_STATE_TURN_TO_SIGN 2
#define OBJ_KANBAN_NO_MESSAGE 0xffff
enum DaObjKanbanCActorId {
    ACTOR_PLAYER = 191,
};

extern ModelFileRef g_obj_kanban_model_file;

typedef struct {
    fx32 x;
    fx32 y;
    fx32 z;
} kanban_collider_offset;
extern const kanban_collider_offset s_kanban_collider_offset = { 0, -0x28000, 0 };

extern "C" {
extern int angle_delta(int a, int b);
}

#pragma defer_codegen off

daObjKanban_c::~daObjKanban_c()
{ }

int daObjKanban_c::cleanup_resources()
{
    g_obj_kanban_model_file.release();
    return 1;
}

int daObjKanban_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjKanban_c::behavior()
{
    daPly_c* tgt = m_talking_player;
    FxVec3 mine, pos, tpos;

    if (tgt != 0) {
        mine = m_pos;
        pos = m_pos;
        pos.x += FX_MUL(FX_SinIdx((u16)m_angle.y >> 4), OBJ_KANBAN_STAND_DIST);
        pos.z += FX_MUL(FX_CosIdx((u16)m_angle.y >> 4), OBJ_KANBAN_STAND_DIST);
        {
            const FxVec3& ply_pos = tgt->m_pos;
            tpos = ply_pos;
        }

        switch (tgt->get_talk_state()) {
            case PLAYER_TALK_STARTING:
                switch (m_state) {
                    case 0:
                        if (vec3_horz_dist(&tpos, &pos) < FX32_CONST(50)) {
                            m_state += 1;
                        } else if (approach_linear(
                                           tgt->m_angle.y, vec3_horz_angle(&tpos, &pos), DEG(11.25)
                                   )) {
                            m_state += 1;
                            tgt->set_sign_anim(SIGN_ANIM_WALK, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                        }
                        break;
                    case 1:
                        if (vec3_approach_horz(&tgt->m_pos, &pos, FX32_CONST(10))) {
                            tgt->set_sign_anim(SIGN_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                            m_state += 1;
                        }
                        break;
                    case OBJ_KANBAN_STATE_TURN_TO_SIGN:
                        if (approach_linear(tgt->m_angle.y, (s16)(m_angle.y + DEG(180)), DEG(11.25))) {
                            mMessageID = 0;
                            if (create_param != OBJ_KANBAN_NO_MESSAGE)
                                mMessageID = create_param;
                            tgt->show_message2(*this, mMessageID, &mine, 0, 1);
                            m_state = 0;
                        }
                        break;
                    default:
                        break;
                }
                break;
            case PLAYER_TALK_ACTIVE:
                break;
            default:
                m_talking_player = 0;
                break;
        }
    } else {
        dActor_c* other;
        FxVec3 opos;
        int isPlayer;

        if ((md_cc_ac_pos_c.hit_flags & DCC_TOUCHED) != 0) {
            other = dActor_c::find_with_id(md_cc_ac_pos_c.other_owner);
            if (other != 0) {
                isPlayer = (other->actor_id_value == ACTOR_PLAYER);
                if (isPlayer != 0) {
                    const FxVec3& ply_pos = other->m_pos;
                    opos = ply_pos;
                    if (angle_delta(vec3_horz_angle(&m_pos, &opos), m_angle.y) < DEG(90)) {
                        if (static_cast<daPly_c*>(other)->start_talk(*this, 0))
                            m_talking_player = static_cast<daPly_c*>(other);
                    }
                }
            }
        }
    }
    md_cc_ac_pos_c.clear();
    md_cc_ac_pos_c.refresh_frame();
    return 1;
}

int daObjKanban_c::init_resources()
{
    struct FxVec3 v;
    BMDFile* file = dExtSimpleModel_c::load_file(g_obj_kanban_model_file);
    m_model.set_file(file, 1, -1);
    update_model_pos_and_rot_y();
    v.x = s_kanban_collider_offset.x;
    v.y = s_kanban_collider_offset.y;
    v.z = s_kanban_collider_offset.z;
    md_cc_ac_pos_c.init(
            this, v, FX32_CONST(120), FX32_CONST(100), DCC_TOUCH | DCC_PLAYER_INTERACT | DCC_CHAR_MOVEMENT, 0
    );
    return 1;
}

daObjKanban_c* da_obj_kanban_c_class_init(void)
{
    return new daObjKanban_c();
}

extern "C" SpawnInfo<daObjKanban_c> g_profile_kanban
        = { da_obj_kanban_c_class_init, 0x00b7, 0x00a6, 0x00000002, 0x00060000, 0x00300000, 0x01000000, 0 };

ModelFileRef g_obj_kanban_model_file(ASSET_OBJ_KANBAN_BMD);
