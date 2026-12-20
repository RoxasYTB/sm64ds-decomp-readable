#ifndef DSCMGSMARTBALL_C_H
#define DSCMGSMARTBALL_C_H
#include "minigame/minigame_scene_base.h"
#include "runtime/cxx_runtime.h"
#include "engine/math/vector_2d.h"

void smartball_obj_elem_dtor(void);

#define SMARTBALL_NUM_BALLS 13
#define SMARTBALL_NUM_KINOKOS 25
#define SMARTBALL_NUM_ANAS 8
#define SMARTBALL_NUM_PROPELLERS 3
#define SMARTBALL_NUM_DOKANS 6
#define SMARTBALL_NUM_PAKKUNS 3
#define SMARTBALL_NUM_PUSHSWITCHES 2
#define SMARTBALL_NUM_POPUPS 5
#define SMARTBALL_NUM_DUST 16
#define SMARTBALL_NUM_SPARKS 64
#define SMARTBALL_NUM_LINE_KINDS 4
#define SMARTBALL_NUM_AWARDS 3

struct cMgSmartball_spring_c;
struct cMgSmartball_ball_c;
struct cMgSmartball_kinoko_c;
struct cMgSmartball_ana_c;
struct cMgSmartball_propeller_c;
struct cMgSmartball_dokan_c;
struct cMgSmartball_pakkun_c;
struct cMgSmartball_pushswitch_c;
struct cMgSmartball_slot_c;
struct cMgSmartball_board_c;
struct cMgSmartball_wing_c;

struct BingoSpark {
    s32 m_origin[2];
    s32 m_pos[2];
    s32 m_vel[2];
    s32 m_frame;
    s32 m_bursts;
    u8 m_active;
    u8 m_alt;
};

struct dScMgSmartball_c : dScMgBase_c {
    virtual ~dScMgSmartball_c();

    dScMgSmartball_c();

    virtual void start_round(int arg);
    virtual int on_graph_callback3();
    virtual void init_sub_screen_bg();
    s32 init_resources();
    void after_cleanup_resources(u32 vf_success);
    s32 behavior();
    s32 render();

    int sparks_active();
    void emit_sparks(FxVec2* pair, int a3);
    void render_sparks();
    void update_sparks();
    void reset_sparks();
    void end_round();
    void serve_next_ball();
    void count_out();
    void count_award(int ix);
    void count_dokan();
    void count_ana();
    void count_kinoko();
    void count_bingo();
    int count_line(int ix);
    void count_cell();
    unsigned short get_tile(int* pos);
    void update_dust();
    void spawn_dust(int* origin);
    void update_scores();
    void emit_score(FxVec2* src, int v2, int v3, int v5);
    void kick_gate(int idx);
    int is_table_at_rest();
    void resolve_ball_pair(int first_index, int second_index, u8* first_object, u8* second_object);
    void collide_balls();
    void spawn_objects();

    s32 m_phase;

    s32 m_serve_index;

    s32 m_ball_count;
    s32 m_ana_count;
    s32 m_kinoko_count;
    s32 m_propeller_count;
    s32 m_dokan_count;
    s32 m_pakkun_count;
    s32 m_push_switch_count;
    cMgSmartball_spring_c* mp_spring;
    cMgSmartball_ball_c* mp_balls[SMARTBALL_NUM_BALLS];
    cMgSmartball_kinoko_c* mp_kinokos[SMARTBALL_NUM_KINOKOS];
    cMgSmartball_ana_c* mp_anas[SMARTBALL_NUM_ANAS];
    cMgSmartball_propeller_c* mp_propellers[SMARTBALL_NUM_PROPELLERS];
    cMgSmartball_dokan_c* mp_dokans[SMARTBALL_NUM_DOKANS];
    cMgSmartball_pakkun_c* mp_pakkuns[SMARTBALL_NUM_PAKKUNS];
    cMgSmartball_pushswitch_c* mp_push_switches[SMARTBALL_NUM_PUSHSWITCHES];
    cMgSmartball_slot_c* mp_slot;
    cMgSmartball_board_c* mp_board;
    cMgSmartball_wing_c* mp_wing;

    s32 m_gate_lamp_timer[2];

    s32 m_popup_score[SMARTBALL_NUM_POPUPS];
    s32 m_popup_multiplier[SMARTBALL_NUM_POPUPS];
    s32 m_popup_age[SMARTBALL_NUM_POPUPS];
    FxVec2 m_popup_pos[SMARTBALL_NUM_POPUPS];
    s32 m_popup_delay[SMARTBALL_NUM_POPUPS];

    u8 m_dust_active[SMARTBALL_NUM_DUST];
    s32 m_dust_age[SMARTBALL_NUM_DUST];
    FxVec2 m_dust_pos[SMARTBALL_NUM_DUST];
    FxVec2 m_dust_vel[SMARTBALL_NUM_DUST];

    u16 m_bg1_map[0x400];
    u16 m_bg2_map[0x400];
    s32 m_rest_frames;

    s32 m_drain_timer;

    u8 m_draining;

    u8 m_round_ended;
    s32 m_result_timer;

    s32 m_cell_tally;
    s32 m_line_tally[SMARTBALL_NUM_LINE_KINDS];
    s32 m_bingo_tally;
    s32 m_kinoko_tally;
    s32 m_ana_tally;
    s32 m_dokan_tally;
    s32 m_award_tally[SMARTBALL_NUM_AWARDS];
    s32 m_out_tally;
    s32 m_result_slide_x;
    BingoSpark m_sparks[SMARTBALL_NUM_SPARKS];
};

typedef char SmartballSparkSizeMustBe0x24[sizeof(BingoSpark) == 0x24 ? 1 : -1];
typedef char DScMgSmartballCSizeMustBe0x629c[sizeof(dScMgSmartball_c) == 0x629c ? 1 : -1];

#endif
