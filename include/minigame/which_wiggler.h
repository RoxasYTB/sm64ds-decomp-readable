#ifndef DSCMGHANACHAN_C_H
#define DSCMGHANACHAN_C_H
#include "minigame/minigame_scene_base.h"

#include "engine/math/vector_2d.h"

struct dScMgHanachan_c : dScMgBase_c {
    virtual ~dScMgHanachan_c();
    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void start_round(int arg);

    typedef void (dScMgHanachan_c::*Phase)();
    Phase m_phase;
    s32 m_delay;
    s32 m_phase_timer;

    s32 m_time_left;
    s32 m_time_tick;

    struct WigglerCard {
        typedef void (WigglerCard::*MachineState)();
        MachineState state;
        MachineState saved;
        MachineState sub;
        FxVec2 seg[5];
        int speed;
        int speed_target;
        int flower;
        int stretch[5];
        int pop_count;
        int index;
        int voice;
        int voice_id;
        int decoy;
        u16 color;
        s16 aim;
        s16 timer;
        s16 ang[5];
        s16 bob;
        s16 bob_rate;
        int round;
        s16 tries;
        s16 flash;
        s16 hold;
        u8 alive;
        u8 busy;
        u8 bloom;
        u8 face_test;
        u8 pad96[2];

        WigglerCard()
        { }
        ~WigglerCard()
        { }

        void refresh_frame();
        void state_hold();
        void state_move_a();
        void state_wait();
        void state_move_b();
        void move_bounce();
        void check_off_left_a();
        void check_off_left_b();
        void turn_toward_aim();

        void update_sway();
        void move();
        int hit_test(const FxVec2*);
        int is_star_visible();
        void stop_if_idle();
        void on_touched();
        void set_cruise_speed();
        void retarget(int);
        int get_frame(int);
        int get_flag(int);
        int clamp_to_screen();
        void draw_target();
        void draw_field();
        void step_segments_a();
        void step_segments_b();
        void step_segments_c();
        void start_path_a(int);
        void start_bounce(int);
        void start_path_b(int);
        void start_path_c(int);
        void spawn(int, int);
    };
    WigglerCard m_wiggler[15];
    WigglerCard* m_target;
    u8 m_hit;

    void phase_none_a();
    void phase_none_b();
    void phase_wait_touch();
    void begin_result_wait();
    void set_phase_idle();
    void phase_result();
    void begin_result();
    void phase_play();
    void begin_play();
    void phase_wait_intro();
    void phase_setup_round();
};

typedef char DScMgHanachanCPhaseSizeMustBe0x08[sizeof(dScMgHanachan_c::Phase) == 0x08 ? 1 : -1];
typedef char DScMgHanachanCWigglerSizeMustBe0x98[sizeof(dScMgHanachan_c::WigglerCard) == 0x98 ? 1 : -1];
typedef char DScMgHanachanCSizeMustBe0x4f68[sizeof(dScMgHanachan_c) == 0x4f68 ? 1 : -1];

#endif
