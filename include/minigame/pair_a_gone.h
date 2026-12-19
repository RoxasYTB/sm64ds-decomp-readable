#ifndef DSCMGMCARLO2_C_H
#define DSCMGMCARLO2_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/card_dealer.h"
#include "engine/math/vector_2d.h"

struct dMgMCarlo2CardObj_c {
    dMgMCarlo2CardObj_c();
    ~dMgMCarlo2CardObj_c();

    virtual void render();
    virtual void refresh_frame(int event);

    int hit_test();
    int is_pair_with(dMgMCarlo2CardObj_c* other);
    void flip_away(int n);
    void deal_in(int slot);
    void init(int slot);

    dMgMCarlo2CardObj_c* m_prev;
    dMgMCarlo2CardObj_c* m_next;
    FxVec2 m_pos;
    FxVec2 m_target;
    FxVec2 m_step;
    s32 m_lift;
    s16 m_deal_delay;
    s16 m_slot;
    u8 m_face;
    u8 m_state;
    u8 m_visible;
    u8 pad_2f;
};

typedef char DMgMCarlo2CardObjCSizeMustBe0x30[sizeof(dMgMCarlo2CardObj_c) == 0x30 ? 1 : -1];

struct dScMgMCarlo2_c : dScMgSingle3DBase_c {
    virtual ~dScMgMCarlo2_c()
    { }

    CardDealer m_dealer;
    dMgMCarlo2CardObj_c m_array[0x28];
    s16 m_round_state;
    s16 m_timer;
    u8 pad_592c[0x2];
    s16 m_deal_count;

    s32 init_resources();
    s32 behavior();
    s32 render();
    virtual void start_round(int arg);
    virtual int can_end_state(int mode);
    s32 cleanup_resources();

    static void update_board();
    static void flip_dealt_cards();
    static int draw_card_value();
    static int board_ready();
    static int board_busy();
    static int has_removable_pair();
    static void setup_board(dMgMCarlo2CardObj_c* cards);
};

typedef char DScMgMCarlo2CSizeMustBe0x5930[sizeof(dScMgMCarlo2_c) == 0x5930 ? 1 : -1];

#endif
