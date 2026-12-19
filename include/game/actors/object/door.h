#ifndef DADOOR_C_H
#define DADOOR_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"

class daPly_c;
struct ModelFile;

struct daDoor_c : dActor_c {
    dExtAnmModel_c m_model;

    dExtSimpleModel_c *m_key_model;
    ModelFile *m_key_file;

    void *m_state;
    s8   m_key_model_idx;

    u8   m_timer;
    u8   pad_146[0x2];

    virtual ~daDoor_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void on_pending_destroy();

    u32 get_param1() const;

    int st_char_intro_main(int p);
    int st_wait_main(int a1);
    int st_char_change_main(daPly_c *pl);
    void st_char_change_init(daPly_c *r1);
    int st_open_close_main(daPly_c *player);
    int st_open_close_init_near_end();
    int st_open_close_init(daPly_c *pl, int unused);
    int st_unlocking_with_key_main(daPly_c *a2);
    int st_unlocking_with_key_init(daPly_c *p);
    int st_unlocking_with_star_main(daPly_c *a2);
    int st_unlocking_with_star_init();
    int st_talking_to_player_main(daPly_c *r1);
    int st_talking_to_player_init();
    int st_stay_closed_main(daPly_c *b);
    static int is_kuppa_msg_bgm_over();
    static int fade_out_kuppa_msg_bgm();
    static int update_kuppa_msg_bgm();
    static void start_kuppa_msg_bgm(int v);
    int update_char_intro(daPly_c *player);
    void place_player(daPly_c *pl, Vector3 *a, Vector3 *b);
    int try_open_door(void *r5, daPly_c *r4);
    int is_in_front_of_player(daPly_c *r1);
    daPly_c *calculate_relative_player_pos();
    int set_state(void *p, int a2);
};

typedef char DaDoorCSizeMustBe0x148[sizeof(daDoor_c) == 0x148 ? 1 : -1];

#endif
