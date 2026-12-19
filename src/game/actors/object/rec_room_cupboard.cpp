#include "game/actors/object/rec_room_cupboard.h"
#include "audio/sound_ids.h"
#include "game/player/player_actor.h"
#include "menu/message/message_screen.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/player/player_dialog_ids.h"

enum {
    PLAYER_ACTOR = 0xbf,
    CYLINDER_COUNT = 5,
    CYLINDER_MIDDLE = 2,
    CYLINDER_SPACING = 100,
    CYLINDER_RADIUS = 110 << 12,
    CYLINDER_HEIGHT = 140 << 12,
    CYLINDER_FLAGS = 0x4800002,
    FRONT_REACH = 90 << 12,
    QUARTER_TURN = 0x4000,
    HALF_TURN = 0x8000,
    TURN_STEP = 0x800,
    MENU_MESSAGE = 0xb09,
    SAVING_MESSAGE = 0x295,
    MENU_JINGLE = 0x98,
    SAVE_JINGLE = 0x97,
    TOUCHED = 0x8000000,
    kResultFinish = 1,
    RESULT_SAVING = 2
};

extern "C" {
int angle_delta(int a, int b);
}
void start_minigame_menu(unsigned char return_to_rec_room);

extern u8 g_msg_choice_result;
extern u8 g_msg_box_open;

#pragma defer_codegen off

daObjCloset_c::~daObjCloset_c()
{ }

s32 daObjCloset_c::cleanup_resources()
{
    return 1;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == PLAYER_ACTOR;
}

s32 daObjCloset_c::behavior()
{
    FxVec3 self_pos, front_pos, player_pos;
    FxVec3 actorPos;
    FxVec3 collider_pos;
    daPly_c* target = m_talking_player;

    if (target) {
        self_pos = m_pos;
        front_pos = m_pos;
        front_pos.x += FX_MUL(FX_SinIdx((u16)m_angle.y >> 4), FRONT_REACH);
        front_pos.z += FX_MUL(FX_CosIdx((u16)m_angle.y >> 4), FRONT_REACH);
        {
            const FxVec3& ply_pos = target->m_pos;
            player_pos = ply_pos;
        }

        switch (target->get_talk_state()) {
            case PLAYER_TALK_STARTING: {
                short facing = (m_angle.y + HALF_TURN);
                if (approach_linear(target->m_angle.y, facing, TURN_STEP) != 0) {
                    mMessageID = MENU_MESSAGE;
                    DialogMessage::prepare_talk();
                    target->show_message2(*this, (s16)mMessageID, 0, 1, 0);
                }
                break;
            }
            case PLAYER_TALK_ACTIVE:
                break;
            default: {
                u8 result = g_msg_choice_result;
                if (mMessageID == MENU_MESSAGE) {
                    if (result == kResultFinish) {
                        if (m_sound_started == 0) {
                            sound_play_bank2_2_d(MENU_JINGLE);
                            m_sound_started = 1;
                        }
                        if (target->has_finished_talking() != 0) {
                            DialogMessage::end_talk();
                            m_talking_player = 0;
                            m_sound_started = 0;
                        }
                    } else if (result == RESULT_SAVING) {
                        if (m_sound_started == 0) {
                            sound_play_bank2_2_d(SAVE_JINGLE);
                            m_sound_started = 1;
                        }
                        DialogMessage::display_saving(SAVING_MESSAGE);
                    } else if (g_msg_box_open == 0) {
                        start_minigame_menu(1);
                        m_talking_player = 0;
                        m_sound_started = 0;
                    }
                } else {
                    m_talking_player = 0;
                    m_sound_started = 0;
                }
                break;
            }
        }
    } else {
        int i;
        for (i = 0; i < CYLINDER_COUNT; i++) {
            if ((m_colliders[i].hit_flags & TOUCHED) == 0)
                continue;
            u32 id = m_colliders[i].other_owner;
            dActor_c* actor = dActor_c::find_with_id(id);
            if (actor == 0)
                continue;
            if (!is_player_actor(actor))
                continue;
            short angle_to_actor;
            int diff;
            {
                const FxVec3& ap = actor->m_pos;
                actorPos = ap;
            }
            angle_to_actor = vec3_horz_angle(&m_pos, &actorPos);
            diff = angle_delta(angle_to_actor, m_angle.y);
            if (diff < QUARTER_TURN) {
                if (((daPly_c*)actor)->start_talk(*this, 0) != 0) {
                    m_talking_player = (daPly_c*)actor;
                    break;
                }
            }
        }
    }

    {
        int j;
        for (j = 0; j < CYLINDER_COUNT; j++) {
            collider_pos = m_pos;
            {
                int dist = ((CYLINDER_MIDDLE - j) * CYLINDER_SPACING) << 12;
                s16 side = m_angle.y + QUARTER_TURN;
                collider_pos.x += FX_MUL(FX_SinIdx((u16)side >> 4), dist);
                collider_pos.z += FX_MUL(FX_CosIdx((u16)side >> 4), dist);
            }
            m_colliders[j].pos = collider_pos;
            m_colliders[j].clear();
            m_colliders[j].refresh_frame();
        }
    }

    return 1;
}

s32 daObjCloset_c::init_resources()
{
    for (int i = 0; i < CYLINDER_COUNT; i++)
        m_colliders[i].init(this, m_pos, CYLINDER_RADIUS, CYLINDER_HEIGHT, CYLINDER_FLAGS, 0);
    return 1;
}

daObjCloset_c* da_obj_closet_c_class_init()
{
    return new daObjCloset_c();
}
