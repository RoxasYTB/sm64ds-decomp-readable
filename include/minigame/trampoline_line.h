#ifndef TRMPLINE_H
#define TRMPLINE_H

#include "base_types.h"

struct Vec2S {
    s16 x, y;
};
typedef char Vec2SSizeMustBe0x4[sizeof(Vec2S) == 0x4 ? 1 : -1];

struct TrampolineLine {
    typedef void (TrampolineLine::*state_fn)();

    TrampolineLine();
    ~TrampolineLine();

    void point_distance(FxVec3* reference_point, const FxVec3* offset_vector);
    void compute_normals();
    void draw_self();
    void refresh_frame();
    void state_fade();
    void set_state_fade();
    void state_settle();
    void set_state_settle();
    void state_flex();
    void set_state_flex();
    int push_jumper();
    void build(short* start_point, short* end_point);

    static int create(s16* start_point, s16* end_point);
    static void draw_all();
    static void update_all();
    static void clear_all(u32);
    static void load_textures();
    static void create_start_line_t2();
    static void create_start_line_t1();

    void (TrampolineLine::*m_state)();
    FxVec3 m_center;
    FxVec3 m_normal;
    FxVec3 m_axis;
    FxVec3 m_scale;
    FxVec3 m_contact_point;
    FxVec3 m_contact_motion;
    s16 m_start[2];
    s16 m_end[2];
    s32 m_half_width;
    VecFx32 m_verts[16];
    VecFx32 m_rest_verts[16];
    VecFx32 m_normals[16];
    s32 m_flex_amplitude[16];
    s32 m_packed_normals[16];
    s16 m_life_timer;
    s16 m_slot_index;

    u16 m_wobble_phase;
    u16 m_wobble_speed;
    u16 m_bounces_left;
    u16 m_bounce_count;
    u8 m_status;
    u8 m_alpha;
    u8 pad_32a[0x2];
};

typedef char TrmpLineSizeMustBe0x32c[sizeof(TrampolineLine) == 0x32c ? 1 : -1];

#endif
