#include "game/actor/capturable_enemy.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/enemy_decls.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "game/game_mode.h"

#define CAP_POS_TO_MODEL_SHIFT 3
#define CAP_SPAWN_PARAM_BASE 0x1012

#define ACTOR_FLAG_OFF_SCREEN 0x8
#define ACTOR_FLAG_IN_MOUTH   0x20000
#define CAP_ACTOR_ID          0x10d

extern "C" {
extern SharedFileRef* g_cap_model_files[];

extern unsigned char g_game_mode;
extern unsigned char g_match_player_count;
extern daPly_c* g_players[];
}

static inline int IsVsMode(void)
{
    return g_game_mode == GAME_MODE_VS;
}

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & ACTOR_FLAG_OFF_SCREEN) != 0;
}

dCapEnemy_c::dCapEnemy_c()
{ }

void force_destructor_emission(dCapEnemy_c* self)
{
    self->~dCapEnemy_c();
}

#pragma never_inline on
inline dCapEnemy_c::~dCapEnemy_c()
{ }
#pragma never_inline off

void dCapEnemy_c::unload_cap_model()
{
    s32 idx = m_cap_id & CAP_ID_MASK;
    if (idx >= CAP_ID_NONE)
        return;
    g_cap_model_files[idx]->release();
}

int dCapEnemy_c::add_cap(unsigned int param)
{
    m_is_dormant = 0;
    if (param >= CAP_ID_NONE) {
        m_cap_id = CAP_ID_NONE;
        return CAP_ID_NONE;
    }

    m_cap_id = (int)param % CAPS_PER_BANK;

    if (param >= CAPS_PER_BANK) {
        m_cap_bank = 1;
        if (m_had_bank1_cap == 0)
            m_had_bank1_cap = 1;
    } else {
        m_cap_bank = 0;
    }

    BMDFile* file = dExtSimpleModel_c::load_file(*g_cap_model_files[m_cap_id]);
    int ok = m_model.set_file(file, 1, -1);
    if (ok == 0) {
        m_cap_id = CAP_ID_NONE;
        g_cap_model_files[m_cap_id]->release();
        return;
    }

    m_flags &= ~1;
    m_cap_icon.attach_to(this, m_cap_id, m_had_bank1_cap, m_cap_bank != 0);

    int result = is_cap_character_in_play();
    if (result != 0) {
        unsigned char* p = (unsigned char*)(&m_cap_id);
        result = *p | CAP_ID_HIDDEN;
        *p = result;
    }
    return result;
}

void dCapEnemy_c::update_cap_pos(const FxVec3& pos, const Vector316& rot)
{
    struct CapFlags {
        unsigned char bank : 1;
        unsigned char real : 1;
        unsigned char unlinked : 1;
        unsigned char rest : 5;
    };
    if (((CapFlags*)&m_cap_icon.m_flags)->unlinked != 0 || ((CapFlags*)&m_cap_icon.m_flags)->real == 0) {
        if ((m_cap_id & CAP_ID_BANK_MASK) < CAP_ID_NONE) {
            m_cap_id |= CAP_ID_HIDDEN;
        }
    } else {
        m_cap_id &= CAP_ID_MASK;
    }
    if (m_cap_id >= CAP_ID_NONE)
        return;

    FxVec3 sum, asr;
    vec3_add(&sum, &m_pos, &pos);
    vec3_asr(&asr, &sum, CAP_POS_TO_MODEL_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, asr.x, asr.y, asr.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, rot.x, rot.y, rot.z);
    m_model.mat4x3 = g_scratch_mtx;
}

void dCapEnemy_c::render_cap_model(const FxVec3* v)
{
    if (m_cap_id >= CAP_ID_NONE)
        return;
    m_model.render(v);
}

struct dActor_c* dCapEnemy_c::release_cap(const FxVec3& v)
{
    struct dActor_c* ret = 0;

    if ((m_cap_id & CAP_ID_MASK) < CAP_ID_NONE) {
        unlink_cap_icon();
        if (m_cap_id < CAP_ID_NONE) {
            FxVec3 out;
            vec3_add(&out, &m_pos, &v);
            ret = dActor_c::spawn(
                    CAP_ACTOR_ID, CAP_SPAWN_PARAM_BASE | (m_cap_id << 8), out, &m_angle, m_area_id, -1
            );
            if (m_cap_bank != 0) {
                m_cap_id |= CAP_ID_RELEASED_BANK1;
            } else {
                m_cap_id |= CAP_ID_HIDDEN;
            }
        } else {
            ret = this;
        }
    }
    return ret;
}

int dCapEnemy_c::get_cap_eaten_off_it(const FxVec3& v)
{
    FxVec3 local = v;
    dActor_c* p;
    p = release_cap(local);
    if (p != 0 && p != this) {
        unsigned char idx;
        p->m_eating_player = m_eating_player;
        m_eating_player->m_obj_in_mouth = p;
        p->m_flags |= ACTOR_FLAG_IN_MOUTH;
        m_flags &= ~ACTOR_FLAG_IN_MOUTH;
        m_eating_player = 0;
        if (m_cap_bank == 0) {
            idx = m_cap_id & CAP_ID_MASK;
            m_cap_icon.attach_to(this, idx, 0, 0);
        }
        return 1;
    }
    return 0;
}

struct dActor_c* dCapEnemy_c::respawn_if_has_cap()
{
    struct dActor_c* r;
    unlink_cap_icon();
    if ((m_cap_id & CAP_ID_BANK_MASK) >= CAP_ID_NONE)
        return 0;
    r = dActor_c::spawn(actor_id_value, create_param, m_pos, &m_angle, m_area_id, -1);
    if (!r)
        return r;
    ((dCapEnemy_c*)r)->m_is_dormant = 1;
    ((dCapEnemy_c*)r)->m_dormant_flags = r->m_flags;
    ((dEnemyBase_c*)r)->m_coin_type = 0;
    {
        r->m_flags &= ~1;
        r->m_flags &= ~0x10000000;
    }
    return r;
}

int dCapEnemy_c::get_cap_state()
{
    if (m_is_dormant == 0) {
        return CAP_STATE_ACTIVE;
    }

    if (!IsVsMode()) {
        daPly_c* p = closest_player();
        if (p != 0) {
            int s = m_cap_id & CAP_ID_MASK;
            int ps = p->create_param;
            if (s == ps) {
                return CAP_STATE_DORMANT;
            }
        }
    }

    unsigned int b = m_cap_icon.m_flags;
    b = (b << 0x1e) >> 0x1f;
    if (b != 0) {
        m_is_dormant = 0;
        m_flags = m_dormant_flags;
        m_cap_id &= CAP_ID_MASK;
        return CAP_STATE_WOKEN;
    }
    return CAP_STATE_DORMANT;
}

int dCapEnemy_c::destroy_if_cap_not_needed()
{
    if (m_cap_id >= CAP_ID_NONE)
        return 1;
    if (IsVsMode())
        return 1;
    daPly_c* p = closest_player();
    if (p == 0) {
        unlink_cap_icon();
        return 0;
    }
    if (m_cap_id != p->m_character)
        return 1;
    unlink_cap_icon();
    return 0;
}

void dCapEnemy_c::unlink_cap_icon()
{
    if (((unsigned)m_cap_icon.m_flags << 29) >> 31)
        return;
    m_cap_icon.unlink();
}

int dCapEnemy_c::is_cap_character_in_play()
{
    int i;
    int n;
    if (IsVsMode()) {
        n = g_match_player_count;
        for (i = 0; i < n; i++) {
            daPly_c* p = g_players[i];
            if (p != 0) {
                if (p->create_param == m_cap_id)
                    return 1;
            }
        }
        return 0;
    } else {
        daPly_c* p = closest_player();
        int r1;
        if (p != 0)
            r1 = p->create_param;
        else
            r1 = m_cap_id;
        return r1 == m_cap_id;
    }
}

void dCapEnemy_c::refresh_cap_ownership()
{
    if (!(m_cap_id & CAP_ID_HIDDEN))
        return;
    if (!is_off_screen(this) && !IsVsMode())
        return;
    m_cap_id &= CAP_ID_MASK;
    if (is_cap_character_in_play())
        m_cap_id |= CAP_ID_HIDDEN;
}
