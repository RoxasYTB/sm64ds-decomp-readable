#ifndef DADEMO_C_H
#define DADEMO_C_H

#ifdef __cplusplus

#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/particle/particle_effects.h"

struct dExtAnmTexPat_c;

struct daDemo_c : dActor_c {
    struct param_c {
        FxVec3 m_scale[1];

        param_c();
    };

    struct anmModel_c : param_c, dExtAnmModel_c {
        struct CutsceneAnimEntry {
            u8 anim;
            s8 tex_seq;

            u8 loop;
            s8 next;
        };

        SharedFileRef* m_model_file;
        SharedFileRef** m_anim_files;
        SharedFileRef** m_tex_seq_files;
        dExtAnmTexPat_c* m_tex_seq;
        u8 m_num_anim_files;
        u8 m_num_tex_seq_files;

        u8 m_anim_entry;

        u8 m_snap_to_floor;

        void update_anim(const CutsceneAnimEntry* table);
        void set_anim_entry(const CutsceneAnimEntry* table, unsigned char entry);
        void update_tex_seq();
        void advance_tex_seq();
        int load_files(
                SharedFileRef* mdl,
                int n_anims,
                SharedFileRef** anims,
                int snapToFloor,
                unsigned char tex_byte,
                SharedFileRef** texs,
                int ts_data
        );
        virtual ~anmModel_c();
    };

    struct simpleModel_c : param_c, dExtSimpleModel_c {
        SharedFileRef* m_file;

        int load_model(SharedFileRef* fp, int n);
        virtual ~simpleModel_c();
    };

    struct CreditScroll {
        s16 bg0_x;
        s16 bg1_x;
        s16 bg0_y;
        s16 bg1_y;
        u16 center_sprite_y[2];
        s16 sprite_x[4];
        s16 sprite_y[4];
        s16 sprite_vel_x[4];
        u16 sprite_delay[4];
        u16 fade_timer;
        u16 fade_level;
        u8 sprite_active[4];
        u8 state;
    };

    struct StaffRollState {
        struct CreditStar {
            s32 x;
            s32 y;

            s32 speed;
            s32 speed_y;
            s32 radius;
            u8 pad_14[8];
            s32 target_x;
            s32 target_y;
            s32 orbit_travel;

            s32 kira_def_param;
            s16 kira_sys_param;
            u16 heading;
            u16 delay;
            u16 frame_timer;
            u16 kira_timer;
            u16 fly_timer;
            u16 spare;
            u16 frame;

            u16 loops;
            u16 kira_periods;
            u8 pad_40[2];
            u16 ang_speed;
            u8 active;
            u8 visible;
            u8 state;
            u8 step;
            u8 phase;
            u8 sparkling;
            u8 hold_frame;
            u8 pad_4b;
        };

        struct CreditWindow {
            s32 bg_x;
            s32 bg_y;
            u8 pad_08[8];
            s32 left;
            s32 top;
            s32 right;
            s32 bottom;
            s32 step_x;
            s32 step_y;
            u16 delay;
            u8 pad_2a[2];
            u8 active;
            u8 kind;

            u8 step;
            u8 pad_2f;
        };

        struct StaffRollDoll {
            s32 x;
            s32 y;
            u8 pad_08[8];
            u8 active;
            u8 visible;
            u8 frame;
            u8 priority;
        };

        struct StaffCredit {
            u16 timer;
            u16 blend_timer;
            u8 active;
            u8 step;
            u8 blend;
            u8 message;
        };

        CreditStar stars[4];
        CreditWindow window[1];
        StaffRollDoll dolls[5];
        StaffCredit credit[1];

        s32 end_x;
        s32 end_y;
        u8 pad_1d4[4];

        u8 end_active;
        u8 end_visible;
        u8 pad_1da[10];

        s32 burst_def_param;
        s16 burst_sys_param;
        u16 burst_periods;
        u8 burst_timer;
        u8 burst_active;
        u8 pad_1ee[2];
        s32 unused_word_a;
        s32 unused_word_b;
        s32 kira_star;
        u32 kira_particle;
        dPa_c::level_c::edStarKiraCallback_c kira;
        u8* star_chars;

        u8 hold_orbit;
        u8 pad_515[3];

        void draw_sparkles();
        void spawn_sparkle(int x, int y, int definition_param, s16 system_param);
        int update_burst();
        void start_burst();
        int stop_burst();
        void draw_the_end();
        void show_the_end();
        void hide_the_end();
        void finish_credit(int);
        void wait_credit_before_finish(int);
        void fade_in_credit(int);
        void fade_out_credit(int);
        void wait_credit_before_fade_out(int);
        void wait_credit_start(int);
        void update_credit();
        void stop_credit();
        void draw_dolls();
        void move_dolls(int a, int b);
        void advance_doll_frames();
        void place_dolls(int count);
        void clear_dolls();
        void widen_window(int);
        void setup_widen_window(int);
        void update_widen_window(int);
        void shrink_window_top_unused(int);
        void shrink_window_top(int);
        void grow_window(int);
        void begin_open_window(int);
        void update_open_window(int);
        void reset_window_step(int);
        void update_window();
        void start_widen_window();
        void setup_window();
        void start_open_window();
        void stop_window();
        void draw_stars();
        void update_star_frame(int idx);
        void orbit_star_at_swoop_end(int);
        void fly_star_to_target(int);
        void start_star_swoop(int);
        void update_star_swoop(int);
        void star_step8_fly_in_and_orbit(int);
        void star_step7_orbit_and_leave(int);
        void star_step6_fly_in_and_orbit(int);
        void star_step5_orbit_and_leave(int);
        void star_step4_fly_in_and_orbit(int);
        void star_step3_orbit_and_leave(int);
        void star_step2_fly_in_and_orbit(int);
        void star_step1_orbit_and_leave(int);
        void rearm_star_orbit(int);
        void update_star_orbit(int);
        void dim_star_sparkle(int);
        void move_star_to_target(int);
        void start_star_fly_in(int);
        void update_star_fly_in(int);
        void ease_star_sparkle(int);
        void update_stars();
        void deactivate_stars();
        int count_unlocked_characters();
        void reset();
        void end_staff_roll();
        void empty_star_cue11();
        void empty_star_cue10();
        void empty_star_cue9();
        void empty_star_cue8();
        void set_hold_orbit();
        void orbit_active_stars();
        void hold_star_frames();
        void center_star3();
        void center_star2();
        void center_star1();
        void center_star0();
        void activate_stars();
        void set_cue(int);
        void widen_window_place_dolls4();
        void setup_window_place_dolls4();
        void setup_window_place_dolls3();
        void setup_window_place_dolls2();
        void setup_window_place_dolls1();
        void setup_window_place_dolls0();
        void setup_window_cue3();
        void setup_window_cue2();
        void open_window_cue();
        void load_font_cue();
        void apply_cue(int);
        void free_star_chars();
        void draw_self();
        int refresh_frame();
        void init();
        void start_credit(int);
    };

    CreditScroll* m_scroll;
    StaffRollState* m_staff_roll;
    dExtSimpleModel_c* m_model;
    dExtAnmModel_c* m_anm_model;
    u32 m_sound_handle;
    u32 mParticleID[3];

    s32 m_magnitude;

    s32 m_rate;

    s16 m_phase;
    s16 m_phase_step;

    u8 m_cue;
    u8 pad_101;
    u8 m_opacity;

    u8 m_ground_flags;

    virtual ~daDemo_c();
    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();
    virtual void on_pending_destroy();

    void run_command(unsigned char* command, int first, int last);
    void step_fade();
    void step_sprites();
    void respawn_sprites();
    void draw_center_sprites();
    void scroll_backgrounds();
    int free_scroll();
    int update_scroll();
    int create_scroll();
    int set_cue(unsigned char* src);
    int start_scroll();
    int free_staff_roll();
    int update_staff_roll();
    int set_staff_roll_cue(unsigned char* src);
    int apply_staff_roll_cue();
    int create_staff_roll(unsigned char* src);
    int despawn();
    int play_bank1_sound(unsigned char* p);
    int play_long_sound(unsigned char* p);
    int play_bank3_sound(unsigned char* p);
    int face_target_and_move(unsigned char* p);
    s32 set_pose_from_record(unsigned char* data);
    int set_opacity(unsigned char* src);
    int play_animation_entry(unsigned char* src);
    int fly_from_camera(void* src, int first, int last);
    int place_from_record(unsigned char* p);
    void steer_toward_point(FxVec3* v, int amt);
    int disable_render_clip();
    int update_descent(int a, int arg);
    int update_fade_in(int a, int arg);
    int update_spin();
    int update_rise_or_sink(unsigned char* flag, int val);
    int update_view_space_message(unsigned char* in, int sel);
    int update_view_space_slide(unsigned char* src, int first);
    int fly_out_behind_player(void* unused, int mode);
    int update_orbit(void* unused, int mode);
    int move_along_splines(unsigned char* p, u16 id);
};

typedef char DaDemoCSizeMustBe0x104[sizeof(daDemo_c) == 0x104 ? 1 : -1];
typedef char DaDemoCAnmModelCSizeMustBe0x84[sizeof(daDemo_c::anmModel_c) == 0x84 ? 1 : -1];
typedef char DaDemoCAnmModelCAnimEntrySizeMustBe0x4[sizeof(daDemo_c::anmModel_c::CutsceneAnimEntry) == 0x4 ? 1 : -1];
typedef char DaDemoCSimpleModelCSizeMustBe0x60[sizeof(daDemo_c::simpleModel_c) == 0x60 ? 1 : -1];
typedef char DaDemoCScrollStateSizeMustBe0x36[sizeof(daDemo_c::CreditScroll) == 0x36 ? 1 : -1];
typedef char DaDemoCStaffRollSizeMustBe0x518[sizeof(daDemo_c::StaffRollState) == 0x518 ? 1 : -1];
typedef char DaDemoCStaffRollStarSizeMustBe0x4c[sizeof(daDemo_c::StaffRollState::CreditStar) == 0x4c ? 1 : -1];
typedef char DaDemoCStaffRollWindowSizeMustBe0x30[sizeof(daDemo_c::StaffRollState::CreditWindow) == 0x30 ? 1 : -1];
typedef char DaDemoCStaffRollDollSizeMustBe0x14[sizeof(daDemo_c::StaffRollState::StaffRollDoll) == 0x14 ? 1 : -1];

#endif

#endif
