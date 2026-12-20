#include "game/actors/trigger/mega_mushroom_tag.h"
#include "game/actor/spawn_params.h"
#include "engine/model/model_simple.h"
#include "engine/file/shared_file_ref.h"
#include "game/actors/object/stump.h"
#include "engine/math/calc.h"

#define ACTOR_SCALEUP_KINOKO 277
#define OBJ_KINOKO_TAG_MUSHROOM_PARAM 0xd
enum DaObjKinokoTagCActorId {
    ACTOR_PILE = 27,
    ACTOR_KINOKO_CREATE_TAG = 319,
    ACTOR_KINOKO_TAG = 320,
};

extern ModelFileRef g_scale_up_kinoko_model_file;

daObjKinokoTag_c* da_obj_kinoko_tag_c_class_init_kinoko_tag()
{
    return new daObjKinokoTag_c();
}

extern "C" SpawnInfo<daObjKinokoTag_c> g_profile_kinoko_tag = { da_obj_kinoko_tag_c_class_init_kinoko_tag,
                                                                0x0140,
                                                                0x013e,
                                                                0x00000003,
                                                                0x00060000,
                                                                0x00200000,
                                                                0x01000000,
                                                                0 };

daObjKinokoTag_c* da_obj_kinoko_tag_c_class_init_kinoko_create_tag()
{
    return new daObjKinokoTag_c();
}

extern "C" SpawnInfo<daObjKinokoTag_c> g_profile_kinoko_create_tag
        = { da_obj_kinoko_tag_c_class_init_kinoko_create_tag, 0x013f, 0x013d, 0, 0, 0, 0, 0 };

s32 daObjKinokoTag_c::init_resources()
{
    m_moving_cylinder_clsn.init(
            this, FX32_CONST(300), FX32_CONST(50), DCC_CHAR_MOVEMENT | DCC_PLAYER_INTERACT, DCC_GROUND_POUND
    );
    m_group_id = create_param;
    dExtSimpleModel_c::load_file(g_scale_up_kinoko_model_file);
    return 1;
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

s32 daObjKinokoTag_c::behavior()
{
    dActor_c* other;
    if (is_actor_id(this, ACTOR_KINOKO_TAG)) {
        if (!m_searched_for_pile) {
            other = find_with_actor_id(ACTOR_PILE, 0);
            while (other != 0) {
                if (vec3_dist(&m_pos, &other->m_pos) < FX32_CONST(150)) {
                    m_has_linked_pile = 1;
                    ((daObjPile_c*)other)->m_linked_tag = this;
                    m_searched_for_pile = 1;
                    return 1;
                }
                other = find_with_actor_id(ACTOR_PILE, other);
            }
            m_searched_for_pile = 1;
        }
    }

    if (!m_has_matching_tag) {
        daObjKinokoTag_c* tag = (daObjKinokoTag_c*)find_with_actor_id(ACTOR_KINOKO_CREATE_TAG, 0);
        while (tag != 0) {
            if (m_group_id == tag->m_group_id)
                m_has_matching_tag = 1;
            tag = (daObjKinokoTag_c*)find_with_actor_id(ACTOR_KINOKO_CREATE_TAG, tag);
        }
        if (!m_has_matching_tag)
            mark_for_destruction();
    }

    if (is_actor_id(this, ACTOR_KINOKO_TAG)) {
        if (m_has_linked_pile == 1) {
            if (m_linked_pile_gone)
                spawn_mega_mushroom();
        } else {
            try_spawn_mega_mushroom();
        }
    }

    m_moving_cylinder_clsn.clear();
    m_moving_cylinder_clsn.refresh_frame();
    return 1;
}

s32 daObjKinokoTag_c::cleanup_resources()
{
    g_scale_up_kinoko_model_file.release();
    return 1;
}

void daObjKinokoTag_c::try_spawn_mega_mushroom()
{
    if (m_moving_cylinder_clsn.other_owner == 0)
        return;
    if ((m_moving_cylinder_clsn.hit_flags & DCC_GROUND_POUND) == 0)
        return;
    spawn_mega_mushroom();
}

void daObjKinokoTag_c::spawn_mega_mushroom()
{
    daObjKinokoTag_c* tag = (daObjKinokoTag_c*)find_with_actor_id(ACTOR_KINOKO_CREATE_TAG, 0);
    while (tag != 0) {
        if (m_group_id == tag->m_group_id) {
            FxVec3* tag_pos = &tag->m_pos;
            FxVec3 spawn_pos;
            spawn_pos.x = tag_pos->x;
            spawn_pos.y = tag_pos->y;
            spawn_pos.z = tag_pos->z;

            landing_dust_at(spawn_pos, true);
            dActor_c* mushroom
                    = spawn(ACTOR_SCALEUP_KINOKO, OBJ_KINOKO_TAG_MUSHROOM_PARAM, tag->m_pos, 0, m_area_id, -1
                    );
            mushroom->m_speed.y = FX32_CONST(40);

            tag->kill_and_track_in_death_table();
            kill_and_track_in_death_table();
            return;
        }

        tag = (daObjKinokoTag_c*)find_with_actor_id(ACTOR_KINOKO_CREATE_TAG, tag);
    }
}
