#ifndef DCAPENEMY_C_H
#define DCAPENEMY_C_H

#define CAP_ID_MASK           7
#define CAP_ID_BANK_MASK      15
#define CAP_ID_NONE           6
#define CAPS_PER_BANK         3
#define CAP_ID_RELEASED_BANK1 0x08
#define CAP_ID_HIDDEN         0x80
#define CAP_STATE_DORMANT 0
#define CAP_STATE_WOKEN   1
#define CAP_STATE_ACTIVE  2

#include "base_types.h"
#include "game/actor/enemy.h"
#include "menu/hud/cap_status_icon.h"
#include "engine/model/model_simple.h"

struct Vector3;
struct Vector316;

struct dCapEnemy_c : dEnemyBase_c {
    u8  m_cap_bank;

    u8  m_is_dormant;

    u8  m_had_bank1_cap;

    u8  m_cap_id;
    dExtSimpleModel_c m_model;
    dCapIcon_c m_cap_icon;

    dCapEnemy_c();
    virtual ~dCapEnemy_c();

    int add_cap(unsigned int param);
    int destroy_if_cap_not_needed();
    int get_cap_eaten_off_it(const Vector3 & v_);
    int get_cap_state();
    struct dActor_c * release_cap(const Vector3 & v_);
    struct dActor_c * respawn_if_has_cap();
    void render_cap_model(const Vector3 * v);
    void unload_cap_model();
    void refresh_cap_ownership();
    void update_cap_pos(const Vector3 & pos, const Vector316 & rot);

    int is_cap_character_in_play();
    void unlink_cap_icon();
};

typedef char DCapEnemyCSizeMustBe0x180[sizeof(dCapEnemy_c) == 0x180 ? 1 : -1];

#endif
