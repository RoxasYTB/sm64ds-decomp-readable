#include "game/actors/trigger/secret_spot.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_simple.h"
#include "game/actors/item/power_star.h"
#include "game/actors/item/star_marker.h"
#include "game/actors/object/question_block.h"
#include "game/actors/object/push_block.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define S_COIN_COLLECT_DEATH_TIMER_FRAMES 30

#define S_COIN_STAR_ID_PARAM_MASK 0xf
#define S_COIN_GROUP_ID_PARAM_SHIFT 8
#define S_COIN_GROUP_ID_PARAM_MASK 0xf
#define S_COIN_GROUP_ANY_ORDER 0xf
#define S_COIN_ROLE_LEADER 1
#define S_COIN_ROLE_FOLLOWER 2
#define S_COIN_SET_SIZE 5
#define S_COIN_STAR_NO_MARKER 0x40

#define ACTOR_HATENA_BLOCK 20
#define ACTOR_ITEM_BLOCK 21
#define ACTOR_STAR 178
#define ACTOR_STARBASE 180
#define ACTOR_PUSHBLOCK 192
#define ACTOR_SECRET_COIN 329

extern ModelFileRef g_number_model_file;

static inline int has_actor_id(dActor_c* actor, unsigned int id)
{
    return actor->actor_id_value == id;
}

daSCoin_c* da_s_coin_c_class_init()
{
    return new daSCoin_c();
}

extern "C" SpawnInfo<daSCoin_c> g_profile_secret_coin = {
    da_s_coin_c_class_init, 0x0149, 0x014a, 0x00000000, 0x00000000, 0x00320000, 0x01f40000, 0x00050000
};

s32 daSCoin_c::init_resources()
{
    md_cc_ac_c.init(this, FX32_CONST(100), FX32_CONST(64), DCC_CHAR_MOVEMENT | DCC_PLAYER_INTERACT, 0);
    mStarID = create_param & S_COIN_STAR_ID_PARAM_MASK;
    m_group_id = (create_param >> S_COIN_GROUP_ID_PARAM_SHIFT) & S_COIN_GROUP_ID_PARAM_MASK;
    m_group_role = 0;
    m_leader_unique_id = 0;
    m_collected_count = 0;
    m_death_timer = 0;
    dExtSimpleModel_c::load_file(g_number_model_file);
    return 1;
}

s32 daSCoin_c::behavior()
{
    if (m_death_timer) {
        if (dec_if_above0_byte(&m_death_timer) == 0) {
            spawn_star();
            mark_for_destruction();
        }
        return 1;
    }
    if (m_group_role == 0) {
        u8 group = m_group_id;
        if (group == 0 || group == S_COIN_GROUP_ANY_ORDER) {
            m_group_role = S_COIN_ROLE_LEADER;
            m_leader_unique_id = unique_id;
            daSCoin_c* other = 0;
            for (;;) {
                other = (daSCoin_c*)dActor_c::find_with_actor_id(ACTOR_SECRET_COIN, other);
                if (other == 0)
                    break;
                if (other != this) {
                    other->m_group_role = S_COIN_ROLE_FOLLOWER;
                    other->m_leader_unique_id = unique_id;
                }
            }
        }
    }
    if (m_group_role == S_COIN_ROLE_LEADER && m_collected_count == S_COIN_SET_SIZE) {
        mark_for_destruction();
        return 1;
    }
    link_to_block();
    if (md_cc_ac_c.other_owner) {
        collect();
    }
    md_cc_ac_c.clear();
    if (m_clsn_disabled == 0) {
        md_cc_ac_c.refresh_frame();
    }
    return 1;
}

s32 daSCoin_c::cleanup_resources()
{
    g_number_model_file.release();
    return 1;
}

void daSCoin_c::spawn_star()
{
    daStarBase_c* marker = 0;
    for (;;) {
        marker = (daStarBase_c*)dActor_c::find_with_actor_id(ACTOR_STARBASE, marker);
        if (marker == 0)
            return;
        if (mStarID == marker->mStarID) {
            int* base = &marker->m_pos.x;
            FxVec3 pos;
            pos.x = base[0];
            pos.y = base[1];
            pos.z = base[2];
            pos.y += FX32_CONST(300);
            daStar_c* star = (daStar_c*)dActor_c::spawn(
                    ACTOR_STAR, mStarID | S_COIN_STAR_NO_MARKER, pos, 0, m_area_id, -1
            );
            if (star != 0) {
                star->add_star_marker();
            }
            return;
        }
    }
}

void daSCoin_c::link_to_block()
{
    if (m_block_scan_done != 0)
        return;
    for (dActor_c* other = dActor_c::next_after(0); other != 0; other = dActor_c::next_after(other)) {
        if (has_actor_id(other, ACTOR_HATENA_BLOCK) || has_actor_id(other, ACTOR_ITEM_BLOCK)) {
            if (vec3_dist(&m_pos, &other->m_pos) < FX32_CONST(200)) {
                m_clsn_disabled = 1;
                ((daObjHatenaBlock_c*)other)->m_held_actor = this;
                break;
            }
        } else if (has_actor_id(other, ACTOR_PUSHBLOCK)) {
            if (vec3_dist(&m_pos, &other->m_pos) < FX32_CONST(200)) {
                m_clsn_disabled = 1;
                ((daObjPushblock_c*)other)->m_linked_actor = this;
                break;
            }
        }
    }
    m_block_scan_done = 1;
}

void daSCoin_c::collect()
{
    daSCoin_c* leader = (daSCoin_c*)dActor_c::find_with_id(m_leader_unique_id);
    if (!leader)
        return;
    if (m_group_id != S_COIN_GROUP_ANY_ORDER && m_group_id != leader->m_collected_count)
        return;
    sound_play_bank2_2_d(NCS_SE_SYS_SECRETPOINT);
    leader->m_collected_count++;
    {
        FxVec3 v = m_pos;
        spawn_number(v, leader->m_collected_count, false, 0, 0);
    }
    md_cc_ac_c.flags |= DCC_DISABLED;
    if (leader->m_collected_count == S_COIN_SET_SIZE) {
        m_death_timer = S_COIN_COLLECT_DEATH_TIMER_FRAMES;
        return;
    }
    if (m_group_role != S_COIN_ROLE_FOLLOWER)
        return;
    mark_for_destruction();
}
