#ifndef DAOBJMARUTA_C_H
#define DAOBJMARUTA_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

#ifdef __cplusplus

struct ResourceDescriptor;

struct daObjMaruta_c : dBgActor_c {
    u8 pad_31e[0x2];
    Vector3 m_rest_pos;
    Vector3 m_hit_pos;
    s32 m_path_ang_diff;
    s16 m_roll_ang_vel;
    u8 m_hit_timer;
    u8 pad_33f;
    u16 m_sound_timer;
    u8 m_hit_by_player;
    u8 pad_343;

    virtual ~daObjMaruta_c()
    { }

    void on_hit_by_mega_char(daPly_c& player);

    s32 render();

    void update_model_transform();

    void handle_player_contact(dActor_c*);
    static void StoodOnCallback(dBgW*, dActor_c*, dActor_c*);
    int cleanup_resources_from(ResourceDescriptor* arg);
    int update_rolling(const int* max_dist);
    int init_resources_from(ResourceDescriptor* arg);

    virtual s32 init_resources() = 0;
    virtual s32 cleanup_resources() = 0;
    virtual s32 behavior() = 0;
};

typedef char DaObjMarutaCSizeMustBe0x344[sizeof(daObjMaruta_c) == 0x344 ? 1 : -1];

#endif

#endif
