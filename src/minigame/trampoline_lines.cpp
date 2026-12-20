#define TRMP_LINE_LAST            (TRMP_LINE_GRID - 1)
#define TRMP_LINE_NORMAL_COMPONENT 0x3ff
#define TRMP_LINE_NORMAL_SCALE     0xff8
#define TRMP_LINE_NORMAL_REG_MASK  0x3fffffff
#define TRMP_LINE_SCREEN_HALF_W    0x80
#define TRMP_LINE_NUM_JUMPERS      5
#define TRMP_LINE_MAX_DOUBLINGS   6
#define TRMP_LINE_RING_B_POLYGON_ID 2
#define TRMP_LINE_RING_C_POLYGON_ID 3
#define TRMP_LINE_POLY_ATTR       0x82
#define TRMP_LINE_STATUS_SETTLING 3
#define TRMP_LINE_NUM_COLUMN_STEPS 3
#define TRMP_LINE_START_SLOT      3
#define TRMP_LINE_START_BOUNCES   3
#define TRMP_LINE_START_Y         0xb0
#define TRMP_LINE_T2_START_X      0x10
#define TRMP_LINE_T2_END_X        0xf0
#define TRMP_LINE_T1_START_X      0x18
#define TRMP_LINE_T1_END_X        0xe8
#define TRMP_LINE_MIN_SPAN_PX     8
#define TRMP_LINE_MIN_DIRECTION_X 1401

#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/gx/gx_3d_immediate.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "nitro/hw/io_registers.h"
#include "minigame/minigame_camera.h"
#include "game/game_decls.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_coprocessor.h"
#include "minigame/trampoline_line.h"
#include "minigame/trampoline_item.h"
#include "engine/math/vector_2d.h"
#include "engine/math/vector2_s16.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_texture_srt.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "engine/math/quaternion_ops.h"
#include "engine/math/matrix_stack.h"
#include "minigame/minigame_camera.h"
#include "audio/sound_ids.h"
#include "engine/animation/frame_control.h"
#include "minigame/minigame_limits.h"

#define ASSET_RINGA_BMD 0x021a
#define ASSET_RINGB_BMD 0x021b
#define ASSET_RINGC_BMD 0x021c

#define TRMP_LINE_NUM_SLOTS  4
#define TRMP_LINE_NUM_PLAYER_SLOTS 3
#define TRMP_LINE_GRID       4
#define TRMP_LINE_MAX_ALPHA  0x1f
#define TRMP_LINE_SCREEN_H   0xc0
#define TRMP_LINE_MAX_SCORE  999999
#define TRMP_LINE_SCORE_STEP 100
#define TRMP_LINE_LIFE_FRAMES 600
#define TRMP_LINE_TEX_BYTES  0x400
#define TRMP_LINE_PLTT_BYTES 0x20
#define TRMP_LINE_SIZE       0x32c

#define TRMP_CONTACT_NONE     0
#define TRMP_CONTACT_HIT      1
#define TRMP_CONTACT_HARD_HIT 2
#define TRMP_CONTACT_LINE_END 3

#pragma defer_codegen off

struct TrampolineObjectCallbacks {
    virtual FxVec3* get_pos();
    virtual FxVec3* get_prev_pos();
    virtual FxVec3* get_velocity();
    virtual int is_active();
    virtual void clear();
};

struct TrampolineJumperCounts : TrampolineObjectCallbacks {
    char pad_04[0x20 - 0x04];
    u16 m_item_hit_count;
    s16 m_item_push_count;
};

struct TrampolineContactView : TrampolineObjectCallbacks {
    FxVec3 line_normal;
    int along_line;
    int line_half_length;
    u16 contact_state;
};

extern ModelFileRef s_trmp_item_ring_a_model_file;
extern ModelFileRef s_trmp_item_ring_b_model_file;
extern ModelFileRef s_trmp_item_ring_c_model_file;

extern TrampolineLine s_trmp_lines[TRMP_LINE_NUM_SLOTS];

void* s_trmp_line_pltt_addr;
void* s_trmp_line_tex_addr;
int s_trmp_items_hit;
int s_trmp_items_active;
TrampolineItem* s_trmp_items;
int s_trmp2_score;
int s_trmp_item_count;
void* s_trmp2_mario_ptrs[5];
void* s_trmp_jumpers[5];

extern MinigameCamera* s_mg_sub_camera;
extern int s_trmp_item_hits_off;
extern const unsigned short s_trmp_line_diffuse[4] = { 0x7fff, 0x13ff, 0x011f, 0x0000 };
extern const unsigned short s_trmp_line_ambient[4] = { 0x3def, 0x018c, 0x318c, 0x0000 };
extern const int s_trmp_item_hit_widths[3] = { 0x16000, 0x20000, 0x30000 };
extern const int s_trmp_item_patrol_limits[3] = { 0x48000, 0x40000, 0x38000 };
extern const int s_trmp_item_patrol_speed[3] = { 0x1200, 0x1000, 0x0e00 };
extern int s_trmp_line_flex_weights[];
extern int s_trmp_line_tex_coords[];
char s_trmp_line_pltt[32] = {
    0x1f, 0x00, 0x3f, 0x00, 0x5f, 0x04, 0x9f, 0x0c, 0xff, 0x14, 0x1f, 0x1d, 0x5f, 0x25, 0x9f, 0x31,
    0x1f, 0x42, 0x5f, 0x4a, 0xbf, 0x52, 0xff, 0x5e, 0x7f, 0x6f, 0x9f, 0x73, 0xdf, 0x7b, 0xff, 0x7f,
};
char s_trmp_line_tex[0x400] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xbd, 0x78, 0x34, 0x01, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xcf, 0x69, 0x12, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xbf, 0x27, 0x01, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xbf, 0x17, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xdf, 0x28, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x5b,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x9f, 0x13, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x18, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x30, 0x86, 0xca, 0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0x8f, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x61, 0xda, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x08, 0x00, 0x00, 0x00, 0x00, 0x71, 0xfb,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x9f, 0x01, 0x00, 0x00, 0x00, 0x50, 0xfa, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x3b, 0x01, 0x00, 0x00, 0x00, 0xc7, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xdf, 0x05, 0x00, 0x00, 0x00, 0x81, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0x8f, 0x00, 0x00, 0x00, 0x10, 0xf8, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0x2b, 0x01, 0x00, 0x00, 0x80, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0x07, 0x00, 0x00, 0x00, 0xf7, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xbf, 0x01, 0x00, 0x00, 0x50, 0xfc, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x7f,
    0x00, 0x00, 0x00, 0xa1, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x2c, 0x01,
    0x00, 0x00, 0xf7, 0xff, 0xff, 0xff, 0xff, 0xff, 0xa7, 0xff, 0xff, 0xff, 0xff, 0xff, 0x09, 0x00, 0x00,
    0x10, 0xfb, 0xff, 0xff, 0xff, 0xff, 0x9f, 0x41, 0xfb, 0xff, 0xff, 0xff, 0xff, 0x06, 0x00, 0x00, 0x60,
    0xff, 0xff, 0xff, 0xff, 0xff, 0x6f, 0x00, 0xa3, 0xff, 0xff, 0xff, 0xdf, 0x12, 0x00, 0x00, 0xa0, 0xff,
    0xff, 0xff, 0xff, 0xff, 0x19, 0x00, 0x30, 0xfb, 0xff, 0xff, 0xbf, 0x00, 0x00, 0x00, 0xd3, 0xff, 0xff,
    0xff, 0xff, 0xff, 0x06, 0x00, 0x10, 0xb5, 0xff, 0xff, 0x8f, 0x00, 0x00, 0x00, 0xf6, 0xff, 0xff, 0xff,
    0xff, 0x8f, 0x02, 0x00, 0x00, 0x41, 0xe9, 0xff, 0x7f, 0x00, 0x00, 0x00, 0xf8, 0xff, 0xff, 0xff, 0xff,
    0x3b, 0x00, 0x00, 0x10, 0x00, 0x63, 0xff, 0x4f, 0x00, 0x00, 0x00, 0xfa, 0xff, 0xff, 0xff, 0xff, 0x06,
    0x00, 0x62, 0x04, 0x00, 0x00, 0xff, 0x3f, 0x00, 0x00, 0x00, 0xfc, 0xff, 0xff, 0xff, 0xbf, 0x13, 0x00,
    0xb4, 0x1a, 0x11, 0x00, 0xff, 0x2f, 0x00, 0x00, 0x00, 0xfe, 0xff, 0xff, 0xff, 0x6f, 0x02, 0x01, 0xf7,
    0x9f, 0x03, 0x00, 0xff, 0x0f, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xef, 0x18, 0x00, 0x30, 0xfa, 0xff,
    0x28, 0x00, 0xff, 0x0f, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xcf, 0x14, 0x00, 0x50, 0xfc, 0xff, 0x7f,
    0x00, 0xff, 0x2f, 0x01, 0x00, 0x00, 0xfe, 0xff, 0xff, 0x8f, 0x01, 0x00, 0x70, 0xff, 0xff, 0xff, 0x36,
    0xff, 0x3f, 0x00, 0x00, 0x00, 0xfc, 0xff, 0xff, 0x3b, 0x00, 0x10, 0x90, 0xff, 0xff, 0xff, 0x1d, 0xff,
    0x4f, 0x00, 0x00, 0x00, 0xfa, 0xff, 0xff, 0x17, 0x00, 0x00, 0xb4, 0xff, 0xff, 0xff, 0xcf, 0xff, 0x7f,
    0x00, 0x00, 0x00, 0xf8, 0xff, 0xbf, 0x13, 0x00, 0x00, 0xd6, 0xfe, 0xff, 0xff, 0xff, 0xff, 0x8f, 0x00,
    0x00, 0x00, 0xf6, 0xff, 0x7f, 0x00, 0x00, 0x00, 0xe8, 0xff, 0xff, 0xff, 0xff, 0xff, 0xbf, 0x00, 0x00,
    0x10, 0xd3, 0xff, 0xaf, 0x00, 0x01, 0x30, 0xfb, 0xff, 0xff, 0xff, 0xff, 0xff, 0xdf, 0x02, 0x00, 0x00,
    0xa0, 0xff, 0xef, 0x3a, 0x00, 0x50, 0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x06, 0x00, 0x00, 0x60,
    0xff, 0xff, 0xbe, 0x06, 0x80, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x09, 0x00, 0x00, 0x10, 0xfb,
    0xff, 0xff, 0x9d, 0xf6, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x2c, 0x00, 0x00, 0x00, 0xf7, 0xff,
    0xff, 0xff, 0xfb, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x7f, 0x00, 0x00, 0x00, 0xa1, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xbf, 0x01, 0x00, 0x00, 0x50, 0xfc, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x07, 0x00, 0x00, 0x00, 0xf7, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x2b, 0x00, 0x00, 0x00, 0x80, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x8f, 0x00, 0x00, 0x00, 0x10, 0xf8, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xdf, 0x05, 0x00, 0x00, 0x00, 0x81, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x3b, 0x00, 0x00, 0x00, 0x00, 0xc7, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0x9f, 0x01, 0x00, 0x00, 0x00, 0x50, 0xfa, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0x08, 0x00, 0x00, 0x00, 0x00, 0x71, 0xfb, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0x8f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x61, 0xda, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x31, 0x86, 0xca, 0xfe, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0x9f, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0x5b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xdf, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xbf, 0x17, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xbf, 0x27, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xcf, 0x69, 0x02, 0x00, 0x00, 0x01, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xbd, 0x78, 0x34, 0x02, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff,
};
extern BTAFile s_trmp_item_texture_anim;
int s_trmp_line_push_strong_pitch_mid = 0x118;
int s_trmp_line_strong_pitch_end = 0xfffffeca;
int s_trmp_line_weak_pitch_end = 0xfffffeca;
int s_trmp_line_weak_pitch_mid = 0x118;
int s_trmp_line_strong_pitch_mid = 0x118;
int s_trmp_line_push_strong_pitch_end = 0xfffffeca;
int s_trmp_line_push_weak_pitch_mid = 0x118;
int s_trmp_line_push_weak_pitch_end = 0xfffffeca;
extern FxVec3 g_zero_vector3;
extern Mat4x3 g_view_mtx;
extern QuatFx g_identity_quaternion;
extern int g_global_timer;

void TrampolineItem::grow_scale_step()
{
    approach_linear(m_scale.x, FX32_CONST(1.125), FX32_CONST(0.03125));
    approach_linear(m_scale.z, FX32_CONST(1.125), FX32_CONST(0.03125));
    approach_linear(m_scale.y, FX32_CONST(32), FX32_CONST(0.25));
    if (approach_linear2(m_alpha, 0, 1) == 0)
        return;
    m_active = 0;
    approach_linear(s_trmp_items_active, 0, 1);
}

void TrampolineItem::project_to_screen(unsigned short score_value)
{
    int screen_x, screen_y;
    if (m_pos.y > 0) {
        camera_project_to_screen(s_mg_sub_camera, &m_pos, &screen_x, &screen_y);
        screen_y = screen_y - (mg_get_top_screen_y_offset() + TRMP_LINE_SCREEN_H);
    } else {
        camera_project_to_screen(s_mg_main_camera, &m_pos, &screen_x, &screen_y);
    }
    jump2_popup_spawn(screen_x << 0xc, screen_y << 0xc, (short)score_value);
    m_state = &TrampolineItem::grow_scale_step;
}

void TrampolineItem::motion_spin_hover()
{
    static FxVec3 s_unit_y(0, FX32_ONE, 0);
    static FxVec3 s_unit_z(0, 0, FX32_ONE);

    struct FxVec3 normal_copy;
    struct FxVec3 tangent;
    struct FxVec3 tangentCopy;
    vec3_rotate_z(&m_forward, DEG(1.40625));
    vec3_normalize_to(&normal_copy, &m_forward);
    vec3_cross(&tangent, &m_forward, &s_unit_z);
    m_side.x = tangent.x;
    m_side.y = tangent.y;
    m_side.z = tangent.z;
    vec3_normalize_to(&tangentCopy, &m_side);
    quaternion_from_vector3(m_rotation, &s_unit_y, &m_forward);
    quaternion_normalize(m_rotation);
    motion_hover();
}

void TrampolineItem::set_motion_spin_hover()
{
    m_phase = 0;
    m_state = &TrampolineItem::motion_spin_hover;
}

void TrampolineItem::motion_spin_drift()
{
    static FxVec3 s_unit_y(0, FX32_ONE, 0);
    static FxVec3 s_unit_z(0, 0, FX32_ONE);

    struct FxVec3 normal_copy, tangent, tangentCopy;

    vec3_rotate_z(&m_forward, DEG(1.40625));
    vec3_normalize_to(&normal_copy, &m_forward);
    vec3_cross(&tangent, &m_forward, &s_unit_z);
    m_side.x = tangent.x;
    m_side.y = tangent.y;
    m_side.z = tangent.z;
    vec3_normalize_to(&tangentCopy, &m_side);
    quaternion_from_vector3(m_rotation, &s_unit_y, &m_forward);
    quaternion_normalize(m_rotation);
}

void TrampolineItem::set_motion_spin_drift()
{
    m_state = &TrampolineItem::motion_spin_drift;
}

void TrampolineItem::motion_spin_sway()
{
    static FxVec3 s_unit_y(0, FX32_ONE, 0);
    static FxVec3 s_unit_z(0, 0, FX32_ONE);

    struct FxVec3 normal_copy;
    struct FxVec3 tangent;
    struct FxVec3 tangentCopy;
    vec3_rotate_z(&m_forward, DEG(1.40625));
    vec3_normalize_to(&normal_copy, &m_forward);
    vec3_cross(&tangent, &m_forward, &s_unit_z);
    m_side.x = tangent.x;
    m_side.y = tangent.y;
    m_side.z = tangent.z;
    vec3_normalize_to(&tangentCopy, &m_side);
    quaternion_from_vector3(m_rotation, &s_unit_y, &m_forward);
    quaternion_normalize(m_rotation);
    motion_sway();
}

void TrampolineItem::set_motion_spin_sway()
{
    m_phase = DEG(45);
    m_state = &TrampolineItem::motion_spin_sway;
}

void TrampolineItem::motion_hover()
{
    m_phase += DEG(1.40625);
    if (m_phase & 0x8000) {
        m_vel.y = FX32_CONST(0.75);
    } else {
        m_vel.y = -FX32_CONST(0.75);
    }
}

void TrampolineItem::set_motion_hover()
{
    m_phase = 0;
    m_state = &TrampolineItem::motion_hover;
}

void TrampolineItem::motion_sway()
{
    int distance_from_center_y;
    int x_speed = FX32_CONST(0.25);

    m_phase += DEG(0.3515625);

    distance_from_center_y = m_pos.y - FX32_CONST(116);
    if (distance_from_center_y < 0)
        distance_from_center_y = -distance_from_center_y;
    x_speed += FX_Div(distance_from_center_y, FX32_CONST(76)) >> 3;

    if (m_phase & 0x4000)
        m_vel.x = x_speed;
    else
        m_vel.x = -x_speed;
}

void TrampolineItem::set_motion_sway()
{
    m_phase = DEG(45);
    m_state = &TrampolineItem::motion_sway;
}

void TrampolineItem::motion_spin()
{
    static FxVec3 s_unit_y(0, FX32_ONE, 0);
    static FxVec3 s_unit_z(0, 0, FX32_ONE);

    struct FxVec3 normal_copy, tangent, tangentCopy;

    vec3_rotate_z(&m_forward, DEG(1.40625));
    vec3_normalize_to(&normal_copy, &m_forward);
    vec3_cross(&tangent, &m_forward, &s_unit_z);
    m_side.x = tangent.x;
    m_side.y = tangent.y;
    m_side.z = tangent.z;
    vec3_normalize_to(&tangentCopy, &m_side);
    quaternion_from_vector3(m_rotation, &s_unit_y, &m_forward);
    quaternion_normalize(m_rotation);
}

void TrampolineItem::set_motion_spin()
{
    m_vel.y = 0;
    m_state = &TrampolineItem::motion_spin;
}

void TrampolineItem::motion_bob()
{
    int y = m_pos.y;
    if (y > FX32_CONST(128)) {
        m_vel.y = -FX32_ONE;
        return;
    }
    if (y < -FX32_CONST(96))
        m_vel.y = FX32_ONE;
}

void TrampolineItem::set_motion_bob()
{
    m_vel.y = FX32_ONE;
    m_state = &TrampolineItem::motion_bob;
}

void TrampolineItem::motion_patrol()
{
    int item_type = m_size_idx;
    if (m_pos.x > s_trmp_item_patrol_limits[item_type]) {
        m_vel.x = -s_trmp_item_patrol_speed[item_type];
        return;
    }
    if (m_pos.x < -s_trmp_item_patrol_limits[item_type]) {
        m_vel.x = s_trmp_item_patrol_speed[item_type];
    }
}

void TrampolineItem::set_motion_patrol()
{
    int item_type = m_size_idx;
    m_vel.x = s_trmp_item_patrol_speed[item_type];
    m_state = &TrampolineItem::motion_patrol;
}

void TrampolineItem::motion_still()
{ }

void TrampolineItem::set_motion_still()
{
    m_state = &TrampolineItem::motion_still;
}

void TrampolineItem::state_appear()
{
    int y_scale_ready = approach_linear(m_scale.y, FX32_ONE, FX32_CONST(0.046875));
    int x_scale_ready = approach_linear(m_scale.x, FX32_ONE, FX32_CONST(0.09375));
    int z_scale_ready = approach_linear(m_scale.z, FX32_ONE, FX32_CONST(0.09375));
    int response_scale_ready = approach_linear(m_appear_scale, FX32_CONST(0.5), FX32_CONST(0.0234375));
    if (y_scale_ready == 0)
        return;
    if (x_scale_ready == 0)
        return;
    if ((z_scale_ready & response_scale_ready) == 0)
        return;
    switch (m_motion_kind) {
        case TRMP_MOTION_PATROL:
            set_motion_patrol();
            break;
        case TRMP_MOTION_BOB:
            set_motion_bob();
            break;
        case TRMP_MOTION_SPIN:
            set_motion_spin();
            break;
        case TRMP_MOTION_STILL:
            set_motion_still();
            break;
        case TRMP_MOTION_SWAY:
            set_motion_sway();
            break;
        case TRMP_MOTION_HOVER:
            set_motion_hover();
            break;
        case TRMP_MOTION_SPIN_DRIFT:
            set_motion_spin_drift();
            break;
        case TRMP_MOTION_SPIN_SWAY:
            set_motion_spin_sway();
            break;
        case TRMP_MOTION_SPIN_HOVER:
            set_motion_spin_hover();
            break;
    }
}

void TrampolineItem::start_appear()
{
    approach_linear(s_trmp_items_active, s_trmp_item_count, 1);
    m_alpha = TRMP_LINE_MAX_ALPHA;
    m_vel.x = 0;
    m_vel.y = 0;
    m_vel.z = 0;
    m_state = &TrampolineItem::state_appear;
}

void TrampolineItem::reflect_off_line(TrampolineObjectCallbacks* jumper)
{
    FxVec3 negative_end_offset;
    FxVec3 positive_end_offset;
    FxVec3 item_to_jumper;
    FxVec3 push_sum;
    FxVec3 half_span;
    FxVec3 normal_velocity_change;
    FxVec3 relative_position;
    FxVec3 negative_end_correction;
    FxVec3 positive_end_correction;
    FxVec3 end_velocity_change;
    FxVec3* position;
    int along;
    FxVec3* velocity;
    int negative_end_distance;
    int positive_end_distance;
    int across;

    if (m_state == &TrampolineItem::grow_scale_step)
        return;

    position = jumper->get_pos();
    velocity = jumper->get_velocity();

    push_sum = g_zero_vector3;
    vec3_sub(&relative_position, position, &m_pos);
    positive_end_offset = relative_position;
    negative_end_offset = relative_position;
    item_to_jumper = relative_position;

    vec3_mul_scalar(&half_span, &m_side, s_trmp_item_hit_widths[m_size_idx]);
    VEC_Add(&negative_end_offset, &half_span, &negative_end_offset);
    VEC_Subtract(&positive_end_offset, &half_span, &positive_end_offset);

    negative_end_offset.y += FX32_CONST(14);
    positive_end_offset.y += FX32_CONST(14);
    negative_end_offset.y >>= 1;
    positive_end_offset.y >>= 1;

    negative_end_distance = VEC_Mag(&negative_end_offset);
    positive_end_distance = VEC_Mag(&positive_end_offset);
    along = VEC_DotProduct(&item_to_jumper, &m_side);
    across = VEC_DotProduct(&item_to_jumper, &m_forward);

    if (negative_end_distance < FX32_CONST(14) && normalize_vec3_if_non_zero(&negative_end_offset) != 0) {
        vec3_mul_scalar_in_place(&negative_end_offset, FX32_CONST(14) - negative_end_distance);
        negative_end_offset.y <<= 1;
        vec3_mul_scalar(&negative_end_correction, &negative_end_offset, m_appear_scale);
        VEC_Add(position, &negative_end_correction, position);
        VEC_Add(&push_sum, &negative_end_offset, &push_sum);
        ((TrampolineJumperCounts*)jumper)->m_item_push_count += 1;
    } else if (positive_end_distance < FX32_CONST(14)
               && normalize_vec3_if_non_zero(&positive_end_offset) != 0) {
        vec3_mul_scalar_in_place(&positive_end_offset, FX32_CONST(14) - positive_end_distance);
        positive_end_offset.y <<= 1;
        vec3_mul_scalar(&positive_end_correction, &positive_end_offset, m_appear_scale);
        VEC_Add(position, &positive_end_correction, position);
        VEC_Add(&push_sum, &positive_end_offset, &push_sum);
        ((TrampolineJumperCounts*)jumper)->m_item_push_count += 1;
    }

    vec3_mul_scalar(&end_velocity_change, &push_sum, FX32_CONST(0.0625));
    VEC_Add(velocity, &end_velocity_change, velocity);

    {
        int x = velocity->x;
        if (x < -FX32_CONST(1))
            x = -FX32_CONST(1);
        else if (x > FX32_CONST(1))
            x = FX32_CONST(1);
        velocity->x = x;
    }

    {
        int max_y_velocity = s_trmp2_rise_speed_max;
        int min_y_velocity = s_trmp2_fall_speed;
        int y = velocity->y;
        if (y >= min_y_velocity) {
            if (y <= max_y_velocity)
                max_y_velocity = y;
            min_y_velocity = max_y_velocity;
        }
        velocity->y = min_y_velocity;
    }

    if ((across < 0 ? -across : across) >= FX32_CONST(14))
        return;

    if (along < 0)
        along = -along;
    if (along >= s_trmp_item_hit_widths[m_size_idx])
        return;

    vec3_mul_scalar(&normal_velocity_change, &m_forward, FX32_CONST(0.02734375));
    if (across > 0)
        vec3_mul_scalar_in_place(&normal_velocity_change, -FX32_CONST(1));
    {
        int y_change = normal_velocity_change.y;
        if (y_change > FX32_CONST(0.03125))
            y_change = FX32_CONST(0.03125);
        normal_velocity_change.y = y_change;
    }
    VEC_Add(velocity, &normal_velocity_change, velocity);
}

void TrampolineItem::update_with_jumper(TrampolineObjectCallbacks* jumper_object, int hit_flags)
{
    TrampolineJumperCounts* jumper = (TrampolineJumperCounts*)jumper_object;
    int item_index;
    int doubling;
    int score_increment;
    int hit_count;
    int score_doublings;

    if (s_trmp_item_hits_off != 0)
        return;
    jumper->m_item_push_count = 0;

    for (item_index = 0; item_index < s_trmp_item_count; item_index++) {
        if (s_trmp_items[item_index].m_active == 0)
            continue;
        s_trmp_items[item_index].reflect_off_line(jumper);
        if (s_trmp_items[item_index].hit_test2_d(jumper, hit_flags) == 0)
            continue;
        approach_linear(s_trmp_items_hit, MG_COUNTER_MAX, 1);
        hit_count = jumper->m_item_hit_count;
        score_increment = TRMP_LINE_SCORE_STEP;
        score_doublings = (hit_count > TRMP_LINE_MAX_DOUBLINGS) ? TRMP_LINE_MAX_DOUBLINGS : hit_count;
        for (doubling = 0; doubling < score_doublings; doubling++)
            score_increment <<= 1;
        switch (hit_count) {
            case 0:
                d3_d_play_se_at_x(NCS_SE_MGM_RING1, s_trmp_items[item_index].m_pos.x);
                break;
            case 1:
                d3_d_play_se_at_x(NCS_SE_MGM_RING2, s_trmp_items[item_index].m_pos.x);
                break;
            case 2:
                d3_d_play_se_at_x(NCS_SE_MGM_RING3, s_trmp_items[item_index].m_pos.x);
                break;
            case 3:
                d3_d_play_se_at_x(NCS_SE_MGM_RING4, s_trmp_items[item_index].m_pos.x);
                break;
            case 4:
            default:
                d3_d_play_se_at_x(NCS_SE_MGM_RING5, s_trmp_items[item_index].m_pos.x);
                break;
        }
        approach_linear(s_trmp2_score, TRMP_LINE_MAX_SCORE, score_increment);
        trmp2_spinner_init_all(jumper->m_item_hit_count);
        s_trmp_items[item_index].project_to_screen((short)score_increment);
        jumper->m_item_hit_count++;
    }
}

int TrampolineItem::hit_test2_d(TrampolineObjectCallbacks* jumper, int)
{
    FxVec2 current_projection, previous_projection, line_start, line_end;
    FxVec2 test_direction, first_offset, second_offset;
    FxVec2 movement_direction, to_end, to_start;
    int current_side, previous_side, end_side, start_side;
    int result;

    if (m_state == &TrampolineItem::state_appear || m_state == &TrampolineItem::grow_scale_step)
        return 0;

    result = 0;
    project_on_line(jumper, &current_projection, &previous_projection);

    {
        const int* half_lengths = s_trmp_item_hit_widths;
        line_start.x = -half_lengths[m_size_idx];
        line_start.y = 0;
        line_end.x = half_lengths[m_size_idx];
        line_end.y = 0;
    }

    test_direction.set_diff(&line_end, &line_start);
    first_offset.set_diff(&current_projection, &line_start);
    second_offset.set_diff(&previous_projection, &line_start);
    current_side = test_direction.Cross(&first_offset);
    previous_side = test_direction.Cross(&second_offset);
    if (current_side < -1)
        current_side = -1;
    else if (current_side > 1)
        current_side = 1;
    if (previous_side < -1)
        previous_side = -1;
    else if (previous_side > 1)
        previous_side = 1;
    if (current_side * previous_side <= 0 && (current_side != 0 || previous_side != 0)) {
        movement_direction.set_diff(&current_projection, &previous_projection);
        test_direction = movement_direction;
        to_end.set_diff(&line_end, &current_projection);
        first_offset = to_end;
        to_start.set_diff(&line_start, &current_projection);
        second_offset = to_start;
        end_side = test_direction.Cross(&first_offset);
        start_side = test_direction.Cross(&second_offset);
        if (end_side < -1)
            end_side = -1;
        else if (end_side > 1)
            end_side = 1;
        if (start_side < -1)
            start_side = -1;
        else if (start_side > 1)
            start_side = 1;
        if (end_side * start_side < 0 && (end_side != 0 || start_side != 0))
            result = 1;
    }
    return result;
}

void TrampolineItem::project_on_line(
        TrampolineObjectCallbacks* jumper, FxVec2* current_projection, FxVec2* previous_projection
)
{
    struct FxVec3 current_position, previous_position, current_relative, previous_relative;
    struct FxVec3* position;
    int across;

    position = jumper->get_pos();
    current_position.x = position->x;
    current_position.y = position->y;
    current_position.z = position->z;
    position = jumper->get_prev_pos();
    previous_position.x = position->x;
    previous_position.y = position->y;
    previous_position.z = position->z;
    vec3_sub(&current_relative, &current_position, &m_pos);
    vec3_sub(&previous_relative, &previous_position, &m_prev_pos);
    current_relative.y += FX32_CONST(12);
    across = VEC_DotProduct(&m_forward, &current_relative);
    current_projection->x = VEC_DotProduct(&m_side, &current_relative);
    current_projection->y = across;
    across = VEC_DotProduct(&m_prev_forward, &previous_relative);
    previous_projection->x = VEC_DotProduct(&m_prev_side, &previous_relative);
    previous_projection->y = across;
}

void TrampolineItem::update_matrix()
{
    Mat4x3 rotation;
    matrix4_x3_from_quaternion(reinterpret_cast<const QuatFx*>(m_rotation), &rotation);
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
    MTX_Concat43(&rotation, &g_scratch_mtx, &g_scratch_mtx);
    m_model->mat4x3 = g_scratch_mtx;
    m_tex_anim.refresh_frame(m_model->data);
    m_model->apply_opacity(m_alpha, 0);
    m_model->render(&m_scale);
}

void TrampolineItem::refresh_frame()
{
    (this->*m_state)();
    VEC_Add(&m_pos, &m_vel, &m_pos);
    m_tex_anim.advance();
    m_prev_pos.x = m_pos.x;
    m_prev_pos.y = m_pos.y;
    m_prev_pos.z = m_pos.z;
    m_prev_forward.x = m_forward.x;
    m_prev_forward.y = m_forward.y;
    m_prev_forward.z = m_forward.z;
    m_prev_side.x = m_side.x;
    m_prev_side.y = m_side.y;
    m_prev_side.z = m_side.z;
}

void TrampolineItem::init(const VecFx32* pos, const FxVec3* normal, int item_type, short motion)
{
    static FxVec3 s_unit_y(0, FX32_ONE, 0);

    m_pos.x = pos->x;
    m_pos.y = pos->y;
    m_pos.z = pos->z;
    m_forward.x = normal->x;
    m_forward.y = normal->y;
    m_forward.z = normal->z;
    {
        FxVec3* normal_components = &m_forward;
        m_side.x = normal_components->x;
        m_side.y = normal_components->y;
        m_side.z = normal_components->z;
    }
    vec3_rotate_z(&m_side, -DEG(90));
    m_prev_pos.x = m_pos.x;
    m_prev_pos.y = m_pos.y;
    m_prev_pos.z = m_pos.z;
    {
        FxVec3* cached_position = &m_prev_pos;
        m_spawn_pos.x = cached_position->x;
        m_spawn_pos.y = cached_position->y;
        m_spawn_pos.z = cached_position->z;
    }
    m_prev_forward.x = m_forward.x;
    m_prev_forward.y = m_forward.y;
    m_prev_forward.z = m_forward.z;
    m_prev_side.x = m_side.x;
    m_prev_side.y = m_side.y;
    m_prev_side.z = m_side.z;
    m_rotation[0] = g_identity_quaternion.x;
    m_rotation[1] = g_identity_quaternion.y;
    m_rotation[2] = g_identity_quaternion.z;
    m_rotation[3] = g_identity_quaternion.w;
    quaternion_from_vector3(m_rotation, &s_unit_y, &m_forward);
    m_size_idx = item_type;
    m_motion_kind = motion;
    m_active = 1;
    switch (m_size_idx) {
        case TRMP_ITEM_RING_A:
            m_model = &m_ring_a;
            break;
        case TRMP_ITEM_RING_B:
            m_model = &m_ring_b;
            break;
        case TRMP_ITEM_RING_C:
        default:
            m_model = &m_ring_c;
            break;
    }
    m_scale.x = g_zero_vector3.x;
    m_scale.y = g_zero_vector3.y;
    m_scale.z = g_zero_vector3.z;
    m_appear_scale = 0;
    m_unused_init = 0x5a;
    start_appear();
}

void TrampolineItem::hide()
{
    m_active = 0;
}

void TrampolineItem::load()
{
    m_ring_a.set_file((BMDFile*)s_trmp_item_ring_a_model_file.file_ptr, 1, -1);
    m_ring_b.set_file((BMDFile*)s_trmp_item_ring_b_model_file.file_ptr, 1, -1);
    m_ring_c.set_file((BMDFile*)s_trmp_item_ring_c_model_file.file_ptr, 1, -1);
    m_ring_a.set_polygon_id(1);
    m_ring_b.set_polygon_id(TRMP_LINE_RING_B_POLYGON_ID);
    m_ring_c.set_polygon_id(TRMP_LINE_RING_C_POLYGON_ID);
    dExtAnmTexSRT_c::prepare(*(BMDFile*)s_trmp_item_ring_a_model_file.file_ptr, s_trmp_item_texture_anim);
    m_tex_anim.set_file(s_trmp_item_texture_anim, ANIM_LOOP, FX32_ONE, 0);
    hide();
}

void TrampolineItem::update_matrices_all()
{
    int item_index;
    for (item_index = 0; item_index < s_trmp_item_count; item_index++) {
        TrampolineItem* p = &s_trmp_items[item_index];
        if (p->m_active != 0)
            p->update_matrix();
    }
}

void TrampolineItem::update_all()
{
    int item_index;
    for (item_index = 0; item_index < s_trmp_item_count; item_index++) {
        TrampolineItem* p = &s_trmp_items[item_index];
        if (p->m_active != 0)
            p->refresh_frame();
    }
}

void TrampolineItem::hide_all(u32)
{
    int item_index;
    for (item_index = 0; item_index < s_trmp_item_count; item_index++)
        s_trmp_items[item_index].hide();
    s_trmp_items_active = 0;
    s_trmp_items_hit = 0;
    s_trmp2_score = 0;
}

void TrampolineItem::release_files()
{
    s_trmp_item_ring_a_model_file.release();
    s_trmp_item_ring_b_model_file.release();
    s_trmp_item_ring_c_model_file.release();
}

void TrampolineItem::load_all(char* items, int count)
{
    int item_index;
    dExtSimpleModel_c::load_file(s_trmp_item_ring_a_model_file);
    dExtSimpleModel_c::load_file(s_trmp_item_ring_b_model_file);
    dExtSimpleModel_c::load_file(s_trmp_item_ring_c_model_file);
    s_trmp_items = (TrampolineItem*)items;
    s_trmp_item_count = count;
    for (item_index = 0; item_index < s_trmp_item_count; item_index++)
        s_trmp_items[item_index].load();
}

TrampolineItem* TrampolineItem::spawn(const VecFx32* pos, const FxVec3* normal, int item_type, short motion)
{
    int item_index = 0;
    TrampolineItem* base;
    if (s_trmp_item_count > 0) {
        base = s_trmp_items;
        do {
            if (base->m_active == 0) {
                s_trmp_items[item_index].init(pos, normal, item_type, motion);
                return &s_trmp_items[item_index];
            }
            item_index++;
            base++;
        } while (item_index < s_trmp_item_count);
    }
    return 0;
}

void TrampolineLine::point_distance(FxVec3* reference_point, const FxVec3* offset_vector)
{
    int row;
    int negated_projection = -VEC_DotProduct(offset_vector, &m_normal);
    int* amplitude = m_flex_amplitude;
    VecFx32* rest_vertex = m_rest_verts;
    int weighted_amplitude;
    int* grid_weight = s_trmp_line_flex_weights;
    for (row = 0; row < TRMP_LINE_GRID; row++) {
        int column;
        for (column = 0; column < TRMP_LINE_GRID; column++) {
            FxVec3 delta;
            VEC_Subtract(rest_vertex, reference_point, &delta);

            int half_length = (long long)(m_half_width);
            int distance = VEC_Mag(&delta);
            int distance_weight = FX_Div(half_length, half_length + distance);
            int weighted_projection = FX_MUL(negated_projection, *grid_weight);
            weighted_amplitude = FX_MUL(weighted_projection, distance_weight);
            *amplitude = weighted_amplitude;
            rest_vertex++;
            grid_weight++;
            amplitude++;
        }
    }
}

void TrampolineLine::compute_normals()
{
    FxVec3 column_edge;
    FxVec3 row_edge;
    VecFx32* v;
    VecFx32* normal;
    int* packed_normal;
    int row;
    int column;

    v = m_verts;
    normal = m_normals;
    packed_normal = m_packed_normals;

    for (row = 0; row < TRMP_LINE_GRID; row++) {
        for (column = 0; column < TRMP_LINE_GRID; column++) {
            int* components;

            components = (int*)&column_edge;
            components[0] = 0;
            components[1] = 0;
            components[2] = 0;
            components = (int*)&row_edge;
            components[0] = 0;
            components[1] = 0;
            components[2] = 0;

            if (column == 0)
                VEC_Subtract(v, v + 1, &column_edge);
            else if (column == TRMP_LINE_LAST)
                VEC_Subtract(v - 1, v, &column_edge);
            else
                VEC_Subtract(v - 1, v + 1, &column_edge);

            if (row == 0)
                VEC_Subtract(v, v + TRMP_LINE_GRID, &row_edge);
            else if (row == TRMP_LINE_LAST)
                VEC_Subtract(v - TRMP_LINE_GRID, v, &row_edge);
            else
                VEC_Subtract(v - TRMP_LINE_GRID, v + TRMP_LINE_GRID, &row_edge);

            VEC_CrossProduct(&column_edge, &row_edge, normal);
            VEC_Normalize(normal, normal);

            normal->x = FX_MUL(normal->x, TRMP_LINE_NORMAL_SCALE);
            normal->y = FX_MUL(normal->y, TRMP_LINE_NORMAL_SCALE);
            normal->z = FX_MUL(normal->z, TRMP_LINE_NORMAL_SCALE);

            *packed_normal = ((normal->x >> 3) & TRMP_LINE_NORMAL_COMPONENT)
                    | (((normal->y >> 3) & TRMP_LINE_NORMAL_COMPONENT) << 10)
                    | (((normal->z >> 3) & TRMP_LINE_NORMAL_COMPONENT) << 20);

            normal++;
            packed_normal++;
            v++;
        }
    }
}

void TrampolineLine::draw_self()
{
    int i;
    Mat4x3 m2;
    Mat4x3 view_mtx;
    matrix4_x3_from_translation(&g_scratch_mtx, m_center.x, m_center.y, m_center.z);
    MTX_Concat43(&g_scratch_mtx, &g_view_mtx, &view_mtx);
    matrix4_x3_apply_in_place_to_scale(&g_scratch_mtx, m_scale.x, m_scale.y, m_scale.z);
    MTX_Concat43(&g_scratch_mtx, &g_view_mtx, &m2);
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_LoadMtx43(view_mtx.m);
    G3_MtxMode(GX_MTXMODE_POSITION);
    G3_LoadMtx43(m2.m);
    G3_Scale(FX32_CONST(256), FX32_CONST(256), FX32_CONST(256));
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_TexImageParam(
            GX_TEXFMT_PLTT16,
            GX_TEXGEN_NORMAL,
            GX_TEXSIZE_S32,
            GX_TEXSIZE_T64,
            GX_TEXREPEAT_ST,
            GX_TEXFLIP_S,
            GX_TEXPLTTCOLOR0_USE,
            (u32)s_trmp_line_tex_addr
    );
    G3_TexPlttBase((u32)s_trmp_line_pltt_addr, GX_TEXFMT_PLTT16);
    {
        int polygon_id = m_slot_index;
        const unsigned short* diffuse = s_trmp_line_diffuse;

        volatile unsigned char* alpha = &m_alpha;
        int polygon_alpha = *alpha;
        REG_POLYGON_ATTR = (((polygon_id + 1) << 24) | TRMP_LINE_POLY_ATTR) | (polygon_alpha << 16);
        {
            unsigned bounce = m_bounce_count;
            REG_DIF_AMB = diffuse[bounce] | (s_trmp_line_ambient[bounce] << 16);
        }
    }
    REG_SPE_EMI = 0x8000;

    for (i = 0; i < TRMP_LINE_LAST; i++) {
        VecFx32* v0 = &m_verts[i * 4];
        VecFx32* v1 = &m_verts[(i + 1) * 4];
        int* n0 = &m_packed_normals[i * 4];
        int* n1 = &m_packed_normals[(i + 1) * 4];
        int k;
        G3_Begin(GX_BEGIN_TRIANGLE_STRIP);
        for (k = 0; k < TRMP_LINE_GRID; k++) {
            REG_TEXCOORD = s_trmp_line_tex_coords[i * 4 + k];
            REG_NORMAL = -*n0 & TRMP_LINE_NORMAL_REG_MASK;
            n0++;
            G3_Vtx(v0->x >> 8, v0->y >> 8, v0->z >> 8);
            v0++;
            REG_TEXCOORD = s_trmp_line_tex_coords[(i + 1) * 4 + k];
            REG_NORMAL = -*n1 & TRMP_LINE_NORMAL_REG_MASK;
            n1++;
            G3_Vtx(v1->x >> 8, v1->y >> 8, v1->z >> 8);
            v1++;
        }
        G3_End();
    }

    for (i = 0; i < TRMP_LINE_LAST; i++) {
        VecFx32* v0 = &m_verts[i * 4];
        VecFx32* v1 = &m_verts[(i + 1) * 4];
        int* n0 = &m_packed_normals[i * 4];
        int* n1 = &m_packed_normals[(i + 1) * 4];
        int k;
        G3_Begin(GX_BEGIN_TRIANGLE_STRIP);
        for (k = 0; k < TRMP_LINE_GRID; k++) {
            REG_TEXCOORD = s_trmp_line_tex_coords[(i + 1) * 4 + k];
            REG_NORMAL = *n1;
            n1++;
            G3_Vtx(v1->x >> 8, v1->y >> 8, v1->z >> 8);
            v1++;
            REG_TEXCOORD = s_trmp_line_tex_coords[i * 4 + k];
            REG_NORMAL = *n0;
            n0++;
            G3_Vtx(v0->x >> 8, v0->y >> 8, v0->z >> 8);
            v0++;
        }
        G3_End();
    }
}

void TrampolineLine::refresh_frame()
{
    (this->*m_state)();
}

void TrampolineLine::state_fade()
{
    if (approach_linear2(m_alpha, 0, 1) != 0) {
        m_status = 0;
        return;
    }
    m_scale.x += FX32_CONST(0.03125);
    m_scale.y += FX32_CONST(0.03125);
    m_scale.z += FX32_CONST(0.03125);
    compute_normals();
}

void TrampolineLine::set_state_fade()
{
    m_state = &TrampolineLine::state_fade;
}

void TrampolineLine::state_settle()
{
    int normal_x, normal_y;
    int negative_sine;
    int deflection_x, deflection_y;
    u16 phase;
    int row, column;
    int target_amplitude, decay_step;
    int *rest_position, *position, *amplitude;

    if ((g_global_timer & 1) != 0) {
        if (approach_linear2(m_alpha, 0, 1) != 0) {
            m_status = 0;
        }
    }

    m_wobble_phase += m_wobble_speed;
    phase = m_wobble_phase;

    normal_x = m_normal.x;
    normal_y = m_normal.y;

    negative_sine = -FX_SinIdx(phase >> 4);

    deflection_x = FX_MUL(normal_x, negative_sine);
    deflection_y = FX_MUL(normal_y, negative_sine);

    rest_position = (int*)m_rest_verts;
    position = (int*)m_verts;
    amplitude = m_flex_amplitude;

    target_amplitude = 0;
    decay_step = FX32_CONST(0.0625);

    for (row = 0; row < TRMP_LINE_GRID; row++) {
        for (column = 0; column < TRMP_LINE_GRID; column++) {
            position[0] = rest_position[0];
            position[1] = rest_position[1];
            position[2] = rest_position[2];
            position[0] = position[0] + FX_MUL(*amplitude, deflection_x);
            position[1] = position[1] + FX_MUL(*amplitude, deflection_y);
            approach_linear(*amplitude, target_amplitude, decay_step);
            rest_position += 3;
            position += 3;
            amplitude += 1;
        }
    }

    compute_normals();
}

void TrampolineLine::set_state_settle()
{
    m_state = &TrampolineLine::state_settle;
}

void TrampolineLine::state_flex()
{
    int row, column;
    int normal_x, normal_y;
    int angle_index;
    s16 sine;
    int negative_sine;
    int deflection_x, deflection_y;
    int target_amplitude;
    int first_column;
    int decay_step;
    VecFx32* rest_position;
    VecFx32* position;
    int* amplitude;

    push_jumper();

    m_wobble_phase += m_wobble_speed;

    normal_x = m_normal.x;
    normal_y = m_normal.y;

    angle_index = m_wobble_phase >> 4;
    sine = FX_SinIdx(angle_index);
    negative_sine = -sine;

    rest_position = m_rest_verts;
    position = m_verts;

    deflection_x = FX_MUL(normal_x, negative_sine);
    deflection_y = FX_MUL(normal_y, negative_sine);

    amplitude = m_flex_amplitude;

    target_amplitude = 0;
    first_column = 0;
    decay_step = FX32_CONST(0.0625);

    for (row = 0; row < TRMP_LINE_GRID; row++) {
        for (column = first_column; column < TRMP_LINE_GRID; column++) {
            position->x = rest_position->x;
            position->y = rest_position->y;
            position->z = rest_position->z;
            position->x += FX_MUL(*amplitude, deflection_x);
            position->y += FX_MUL(*amplitude, deflection_y);

            approach_linear(*amplitude, target_amplitude, decay_step);
            rest_position++;
            position++;
            amplitude++;
        }
    }

    compute_normals();

    if (m_slot_index == TRMP_LINE_START_SLOT)
        return;

    if (approach_linear2(m_life_timer, 0, 1) == 0)
        return;

    set_state_fade();
}

void TrampolineLine::set_state_flex()
{
    m_state = &TrampolineLine::state_flex;
}

#define CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : (v) > (hi) ? (hi) : (v))

int TrampolineLine::push_jumper()
{
    int jumper_index;
    int current_along;

    jumper_index = 0;
    do {
        int current_across, previous_along, previous_across;
        FxVec3 current_pos, previous_pos, movement_delta;
        FxVec2 previous_projection, current_projection;
        FxVec2 line_start, line_end;
        FxVec2 edge_direction, first_offset, second_offset;
        int crossed_line, previous_side, current_side;
        FxVec3 from_start, from_end, half_line_for_start, half_line_for_end;
        FxVec3* current_position_ptr;
        FxVec3* previous_position_ptr;

        if (s_trmp_jumpers[jumper_index] == 0)
            continue;
        if (((TrampolineContactView*)s_trmp_jumpers[jumper_index])->is_active() == 0)
            continue;

        current_position_ptr = ((TrampolineContactView*)s_trmp_jumpers[jumper_index])->get_pos();
        current_pos.x = current_position_ptr->x;
        current_pos.y = current_position_ptr->y;
        current_pos.z = current_position_ptr->z;

        previous_position_ptr = ((TrampolineContactView*)s_trmp_jumpers[jumper_index])->get_prev_pos();
        previous_pos.x = previous_position_ptr->x;
        previous_pos.y = previous_position_ptr->y;
        previous_pos.z = previous_position_ptr->z;

        vec3_sub(&movement_delta, &current_pos, &previous_pos);
        VEC_Subtract(&current_pos, &m_center, &current_pos);
        VEC_Subtract(&previous_pos, &m_center, &previous_pos);

        current_along = VEC_DotProduct(&m_axis, &current_pos);
        current_across = VEC_DotProduct(&m_normal, &current_pos);
        previous_along = VEC_DotProduct(&m_axis, &previous_pos);
        previous_across = VEC_DotProduct(&m_normal, &previous_pos);
        VEC_DotProduct(&m_normal, &movement_delta);
        VEC_DotProduct(&m_axis, &movement_delta);

        current_projection.y = current_across;
        previous_projection.x = previous_along;
        current_projection.x = current_along;
        previous_projection.y = previous_across;

        line_start.x = -(m_half_width);
        line_start.y = 0;
        line_end.x = m_half_width;
        line_end.y = 0;

        edge_direction.set_diff(&line_start, &line_end);
        first_offset.set_diff(&line_start, &previous_projection);
        second_offset.set_diff(&line_start, &current_projection);

        crossed_line = 0;
        previous_side = edge_direction.Cross(&first_offset);
        current_side = edge_direction.Cross(&second_offset);
        previous_side = CLAMP(previous_side, -1, 1);
        current_side = CLAMP(current_side, -1, 1);

        if (previous_side * current_side <= 0 && previous_side > current_side) {
            FxVec2 edge, e1, e2;
            int start_side, end_side;
            edge.set_diff(&previous_projection, &current_projection);
            edge_direction = edge;
            e1.set_diff(&previous_projection, &line_start);
            first_offset = e1;
            e2.set_diff(&previous_projection, &line_end);
            second_offset = e2;

            start_side = edge_direction.Cross(&first_offset);
            end_side = edge_direction.Cross(&second_offset);
            start_side = CLAMP(start_side, -1, 1);
            end_side = CLAMP(end_side, -1, 1);
            if (start_side * end_side <= 0)
                crossed_line = 1;
        }

        if (crossed_line != 0) {
            int offset_times_half_length, edge_ratio;
            m_contact_point.x = current_pos.x;
            m_contact_point.y = current_pos.y;
            m_contact_point.z = current_pos.z;
            m_contact_motion.x = movement_delta.x;
            m_contact_motion.y = movement_delta.y;
            m_contact_motion.z = movement_delta.z;

            edge_ratio = FX_Div((current_along < 0) ? -current_along : current_along, m_half_width);
            {
                int half_length = m_half_width;
                int absoluteAlong = (current_along < 0) ? -current_along : current_along;
                offset_times_half_length = FX_MUL(absoluteAlong, half_length);
            }

            if (offset_times_half_length < FX32_CONST(1024)) {
                ((TrampolineContactView*)s_trmp_jumpers[jumper_index])->contact_state = TRMP_CONTACT_HARD_HIT;
                d3_d_play_se_panned_loop(
                        NCS_SE_MGS_TRP_SUPER,
                        m_center.x,
                        (s_trmp_line_push_weak_pitch_end * edge_ratio
                         + s_trmp_line_push_weak_pitch_mid * (FX32_CONST(1) - edge_ratio))
                                >> FX32_SHIFT
                );
            } else {
                ((TrampolineContactView*)s_trmp_jumpers[jumper_index])->contact_state = TRMP_CONTACT_HIT;
                d3_d_play_se_panned_loop(
                        NCS_SE_MGS_TRPOL1,
                        m_center.x,
                        (s_trmp_line_push_strong_pitch_end * edge_ratio
                         + s_trmp_line_push_strong_pitch_mid * (FX32_CONST(1) - edge_ratio))
                                >> FX32_SHIFT
                );
            }

            {
                FxVec3* line_normal = &((TrampolineContactView*)s_trmp_jumpers[jumper_index])->line_normal;
                line_normal->x = m_normal.x;
                line_normal->y = m_normal.y;
                line_normal->z = m_normal.z;
                ((TrampolineContactView*)s_trmp_jumpers[jumper_index])->along_line = current_along;
                ((TrampolineContactView*)s_trmp_jumpers[jumper_index])->line_half_length = m_half_width;
                m_wobble_phase = 0;
                point_distance(&m_contact_point, &m_contact_motion);

                m_bounces_left -= 1;
                if (m_bounces_left == 0) {
                    m_status = TRMP_LINE_STATUS_SETTLING;
                    set_state_settle();
                    return 1;
                }
                m_bounce_count += 1;
            }
        } else {
            vec3_mul_scalar(&half_line_for_start, &m_axis, m_half_width);
            vec3_add(&from_start, &current_pos, &half_line_for_start);
            vec3_mul_scalar(&half_line_for_end, &m_axis, m_half_width);
            vec3_sub(&from_end, &current_pos, &half_line_for_end);

            if (from_start.y < 0 && from_start.y > -FX32_CONST(48)) {
                if (from_start.x > -FX32_CONST(8) && from_start.x < 0) {
                    if (movement_delta.x > 0) {
                        ((TrampolineContactView*)s_trmp_jumpers[jumper_index])->contact_state
                                = TRMP_CONTACT_LINE_END;
                    }
                }
            } else {
                if (from_end.y < 0 && from_end.y > -FX32_CONST(48) && from_end.x > 0
                    && from_end.x < FX32_CONST(8) && movement_delta.x < 0) {
                    ((TrampolineContactView*)s_trmp_jumpers[jumper_index])->contact_state
                            = TRMP_CONTACT_LINE_END;
                }
            }
        }
    } while (++jumper_index < TRMP_LINE_NUM_JUMPERS);
    return 0;
}

struct Spare4 {
    s32 v;
    ~Spare4()
    { }
};

void TrampolineLine::build(short* start_point, short* end_point)
{
    Spare4 spare4;
    FxVec3 start_position, end_position;
    FxVec3 selected_position, selected_velocity;
    FxVec3 relative_position, velocity;
    FxVec3 endpoint_sum, midpoint, line_span, direction_copy, z_axis, line_normal;
    FxVec3 spare_vec;
    short swap_x, swap_y;
    fx32 line_length, row_step;
    s32 row;
    s32 flag;
    VecFx32 *cell, *mirror;
    void* best_obj;
    void* jumper;
    FxVec3 *position_ptr, *velocity_ptr;
    s32 selected_across, selected_along;
    s32 jumper_index;
    s32 along, across, normal_velocity;
    s32 half_length;
    s32 absoluteAlong, offset_times_half_length, edge_ratio;

    m_start[0] = start_point[0];
    m_start[1] = start_point[1];
    m_end[0] = end_point[0];
    m_end[1] = end_point[1];

    start_point[0] = start_point[0] - TRMP_LINE_SCREEN_HALF_W;
    start_point[1] = -start_point[1];
    end_point[0] = end_point[0] - TRMP_LINE_SCREEN_HALF_W;
    end_point[1] = -end_point[1];

    const s16* start_cmp = start_point;
    const s16* end_cmp = end_point;
    if (*start_cmp > *end_cmp) {
        swap_x = start_point[0];
        swap_y = start_point[1];
        start_point[0] = end_point[0];
        start_point[1] = end_point[1];
        end_point[0] = swap_x;
        end_point[1] = swap_y;
    }

    {
        s32 angle_x = start_point[0] << 12;
        s32 angle_y = start_point[1] << 12;
        start_position.x = angle_x;
        start_position.y = angle_y;
        start_position.z = 0;
    }
    {
        s32 bx = end_point[0] << 12;
        s32 by = end_point[1] << 12;
        end_position.x = bx;
        end_position.y = by;
        end_position.z = 0;
    }

    vec3_add(&endpoint_sum, &start_position, &end_position);
    vec3_mul_scalar(&midpoint, &endpoint_sum, FX32_CONST(0.5));
    m_center.x = midpoint.x;
    m_center.y = midpoint.y;
    m_center.z = midpoint.z;

    vec3_sub(&line_span, &end_position, &start_position);
    m_axis.x = line_span.x;
    m_axis.y = line_span.y;
    m_axis.z = line_span.z;

    vec3_normalize_to(&direction_copy, &m_axis);

    z_axis.x = 0;
    z_axis.y = 0;
    z_axis.z = FX32_ONE;
    vec3_cross(&line_normal, &m_axis, &z_axis);
    m_normal.x = line_normal.x;
    m_normal.y = line_normal.y;
    m_normal.z = line_normal.z;

    if (m_normal.y < 0) {
        m_normal.x = 0 - m_normal.x;
        m_normal.y = 0 - m_normal.y;
    }

    m_contact_point.x = 0;
    m_contact_point.y = 0;
    m_contact_point.z = 0;
    m_contact_motion.x = 0 - m_normal.x;
    m_contact_motion.y = 0 - m_normal.y;
    m_contact_motion.z = 0 - m_normal.z;
    vec3_mul_scalar_in_place(&m_contact_motion, FX32_CONST(0.5));

    VEC_Subtract(&start_position, &m_center, &start_position);
    VEC_Subtract(&end_position, &m_center, &end_position);
    line_length = vec3_dist(&start_position, &end_position);
    m_half_width = line_length >> 1;
    row_step = line_length / TRMP_LINE_NUM_COLUMN_STEPS;

    {
        s32 column;
        s32 row_frac, col_weight, col_frac;
        s32 accum;
        s32 neg_row_frac;
        s32 row_abs, col_abs;
        s32 col_w, inv_col_weight, row_w, corner_w, weight_a, weight_b, weight_sq;

        row = 0;
        accum = 0;
        row_frac = -FX32_CONST(0.09375);
        cell = m_verts;
        mirror = m_rest_verts;
        do {
            column = 0;
            neg_row_frac = 0 - row_frac;
            col_frac = -FX32_CONST(0.09375);
            col_weight = 0;
            do {
                col_abs = (col_frac < 0) ? (0 - col_frac) : col_frac;
                col_w = FX32_CONST(1) - (FX32_CONST(0.09375) - col_abs);
                inv_col_weight = FX32_CONST(1) - col_weight;
                row_abs = (row_frac < 0) ? neg_row_frac : row_frac;
                row_w = FX32_CONST(1) - (FX32_CONST(0.09375) - row_abs);
                corner_w = FX_MUL(col_w, row_w);
                flag = 0;
                weight_a = FX_MUL(inv_col_weight, corner_w);
                weight_sq = FX_MUL(corner_w, corner_w);
                weight_b = FX_MUL(col_weight, corner_w);

                cell->x = FX_MUL(end_position.x, weight_b);
                cell->x += FX_MUL(start_position.x, weight_a);
                cell->y = FX_MUL(end_position.y, weight_b);
                cell->y += FX_MUL(start_position.y, weight_a);

                cell->z = accum - m_half_width;
                cell->z = FX_MUL(cell->z, weight_sq);

                mirror->x = cell->x;
                mirror->y = cell->y;
                mirror->z = cell->z;

                column++;
                col_frac += FX32_CONST(0.0625);
                col_weight += FX32_CONST(1.0 / 3.0);
                cell++;
                mirror++;
            } while (column < TRMP_LINE_GRID);
            row++;
            accum += row_step;
            row_frac += FX32_CONST(0.0625);
        } while (row < TRMP_LINE_GRID);
    }

    m_wobble_phase = (s16)flag;
    m_wobble_speed = FX32_CONST(1.25);
    m_alpha = TRMP_LINE_MAX_ALPHA;
    point_distance(&m_contact_point, &m_contact_motion);
    compute_normals();

    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;

    best_obj = 0;
    selected_across = 0;
    selected_along = 0;
    selected_position.x = 0;
    selected_position.y = 0;
    selected_position.z = 0;
    selected_velocity.x = 0;
    selected_velocity.y = 0;
    selected_velocity.z = 0;

    jumper_index = 0;
    do {
        jumper = s_trmp_jumpers[jumper_index];
        if (jumper != 0) {
            if (((TrampolineObjectCallbacks*)jumper)->is_active() != 0) {
                jumper = s_trmp_jumpers[jumper_index];
                position_ptr = ((TrampolineObjectCallbacks*)jumper)->get_pos();
                relative_position.x = position_ptr->x;
                relative_position.y = position_ptr->y;
                relative_position.z = position_ptr->z;
                jumper = s_trmp_jumpers[jumper_index];
                velocity_ptr = ((TrampolineObjectCallbacks*)jumper)->get_velocity();
                velocity.x = velocity_ptr->x;
                velocity.y = velocity_ptr->y;
                velocity.z = velocity_ptr->z;

                VEC_Subtract(&relative_position, &m_center, &relative_position);
                along = VEC_DotProduct(&m_axis, &relative_position);
                across = VEC_DotProduct(&m_normal, &relative_position);
                normal_velocity = VEC_DotProduct(&m_normal, &velocity);
                VEC_DotProduct(&m_axis, &velocity);

                if (normal_velocity < FX32_CONST(0.0625) && across <= selected_across
                    && across > -FX32_CONST(36)) {
                    s32 half_length = m_half_width;
                    if (along > -half_length && along < half_length) {
                        selected_position = relative_position;
                        selected_velocity = velocity;
                        best_obj = s_trmp_jumpers[jumper_index];
                        selected_across = across;
                        selected_along = along;
                    }
                }
            }
        }
        jumper_index++;
    } while (jumper_index < TRMP_LINE_NUM_JUMPERS);

    if (best_obj != 0) {
        m_contact_point.x = selected_position.x;
        m_contact_point.y = selected_position.y;
        m_contact_point.z = selected_position.z;
        m_contact_motion.x = selected_velocity.x;
        m_contact_motion.y = selected_velocity.y;
        m_contact_motion.z = selected_velocity.z;

        absoluteAlong = (selected_along < 0) ? (0 - selected_along) : selected_along;
        edge_ratio = FX_Div(absoluteAlong, m_half_width);
        half_length = m_half_width;
        absoluteAlong = (selected_along < 0) ? (0 - selected_along) : selected_along;
        offset_times_half_length = FX_MUL(absoluteAlong, half_length);
        if (offset_times_half_length < FX32_CONST(1024)) {
            ((TrampolineContactView*)best_obj)->contact_state = TRMP_CONTACT_HARD_HIT;
            d3_d_play_se_panned_loop(
                    NCS_SE_MGS_TRP_SUPER,
                    m_center.x,
                    (s_trmp_line_weak_pitch_end * edge_ratio
                     + s_trmp_line_weak_pitch_mid * (FX32_CONST(1) - edge_ratio))
                            >> FX32_SHIFT
            );
        } else {
            ((TrampolineContactView*)best_obj)->contact_state = TRMP_CONTACT_HIT;
            d3_d_play_se_panned_loop(
                    NCS_SE_MGS_TRPOL1,
                    m_center.x,
                    (s_trmp_line_strong_pitch_end * edge_ratio
                     + s_trmp_line_strong_pitch_mid * (FX32_CONST(1) - edge_ratio))
                            >> FX32_SHIFT
            );
        }
        ((TrampolineContactView*)best_obj)->line_normal.x = m_normal.x;
        ((TrampolineContactView*)best_obj)->line_normal.y = m_normal.y;
        ((TrampolineContactView*)best_obj)->line_normal.z = m_normal.z;
        ((TrampolineContactView*)best_obj)->along_line = selected_along;
        ((TrampolineContactView*)best_obj)->line_half_length = m_half_width;
        m_status = TRMP_LINE_STATUS_SETTLING;
        point_distance(&m_contact_point, &m_contact_motion);
        set_state_settle();
        return;
    }

    m_life_timer = TRMP_LINE_LIFE_FRAMES;
    m_status = 1;
    set_state_flex();
}

void TrampolineLine::draw_all()
{
    FxVec3 light;
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_LoadMtx43(&g_view_mtx);
    light.x = 0;
    light.y = 0;
    light.z = -FX32_CONST(0.998);
    vec3_rotate_x(&light, -DEG(45));
    G3_LightVector(GX_LIGHTID_1, light.x, light.y, light.z);
    G3_LightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));
    int i;
    for (i = 0; i < TRMP_LINE_NUM_SLOTS; i++) {
        if (s_trmp_lines[i].m_status != 0) {
            s_trmp_lines[i].draw_self();
        }
    }
}

void TrampolineLine::update_all()
{
    int i;
    for (i = 0; i < TRMP_LINE_NUM_SLOTS; i++) {
        if (s_trmp_lines[i].m_status != 0)
            s_trmp_lines[i].refresh_frame();
    }
}

void TrampolineLine::clear_all(u32)
{
    int i;
    for (i = 0; i < TRMP_LINE_NUM_PLAYER_SLOTS; i++) {
        s_trmp_lines[i].m_status = 0;
    }
}

void TrampolineLine::load_textures()
{
    s_trmp_line_tex_addr
            = (void*)dExtSimpleModel_c::load_texture_to_vram(s_trmp_line_tex, TRMP_LINE_TEX_BYTES);
    s_trmp_line_pltt_addr = (void*)vram_alloc_palette_from_end(s_trmp_line_pltt, TRMP_LINE_PLTT_BYTES);
}

void TrampolineLine::create_start_line_t2()
{
    short start[2];
    short end[2];
    start[0] = TRMP_LINE_T2_START_X;
    start[1] = TRMP_LINE_START_Y;
    end[0] = TRMP_LINE_T2_END_X;
    end[1] = TRMP_LINE_START_Y;
    s_trmp_lines[TRMP_LINE_START_SLOT].build(start, end);
    s_trmp_lines[TRMP_LINE_START_SLOT].m_bounces_left = TRMP_LINE_START_BOUNCES;
    s_trmp_lines[TRMP_LINE_START_SLOT].m_bounce_count = 0;
    s_trmp_lines[TRMP_LINE_START_SLOT].m_slot_index = TRMP_LINE_START_SLOT;
}

void TrampolineLine::create_start_line_t1()
{
    short start[2];
    short end[2];
    start[0] = TRMP_LINE_T1_START_X;
    start[1] = TRMP_LINE_START_Y;
    end[0] = TRMP_LINE_T1_END_X;
    end[1] = TRMP_LINE_START_Y;
    s_trmp_lines[TRMP_LINE_START_SLOT].build(start, end);
    s_trmp_lines[TRMP_LINE_START_SLOT].m_bounces_left = TRMP_LINE_START_BOUNCES;
    s_trmp_lines[TRMP_LINE_START_SLOT].m_bounce_count = 0;
    s_trmp_lines[TRMP_LINE_START_SLOT].m_slot_index = TRMP_LINE_START_SLOT;
}

int TrampolineLine::create(s16* start_point, s16* end_point)
{
    ShortVec2 delta_pixels;
    FxVec2 delta;
    FxVec2 direction;
    FxVec2 midpoint;
    FxVec2 scaled_direction;
    FxVec2 adjusted_start;
    FxVec2 adjusted_end;
    ShortVec2 test_direction;
    ShortVec2 first_offset;
    ShortVec2 second_offset;
    ShortVec2 other_direction;
    ShortVec2 first_endpoint_offset;
    ShortVec2 second_endpoint_offset;
    s16 start_copy[2];
    s16 end_copy[2];
    s16 delta_x;
    s16 delta_y;
    int absoluteX;
    int slot_index;
    int other_slot_index;
    TrampolineLine* candidate_slot;
    TrampolineLine* p;
    int first_cross;
    int second_cross;
    long long weighted_y_product;
    int weighted_y;
    int scaled_direction_length;
    int slot_offset;
    TrampolineLine* new_line;

    delta_pixels.set_diff(start_point, end_point);

    delta_x = delta_pixels.x;
    if (delta_x < 0)
        absoluteX = (s16)(-delta_x);
    else
        absoluteX = delta_x;
    if (absoluteX < TRMP_LINE_MIN_SPAN_PX)
        return 0;

    delta_y = delta_pixels.y;
    delta.x = delta_x << 12;
    delta.y = delta_y << 12;
    direction.x = (delta_x >> 1) << 12;
    direction.y = (delta_y >> 1) << 12;

    {
        int angle_y = start_point[1];
        int by = end_point[1];
        int angle_x = start_point[0];
        int bx = end_point[0];
        int y = (angle_y + by) >> 1;
        int x = (angle_x + bx) >> 1;
        int fx_x = x << 12;
        int fx_y = y << 12;
        midpoint.x = fx_x;
        midpoint.y = fx_y;
    }

    if (direction.normalize() == 0)
        return 0;

    {
        int absoluteDirectionX = direction.x;
        if (absoluteDirectionX < 0)
            absoluteDirectionX = -absoluteDirectionX;
        if (absoluteDirectionX < TRMP_LINE_MIN_DIRECTION_X)
            return 0;
    }

    if (delta.vec_length() < FX32_CONST(48)) {
        weighted_y_product = (long long)direction.y * FX32_CONST(0.75) + FX32_CONST(0.5);
        weighted_y = (int)(weighted_y_product >> 12);
        scaled_direction.x = direction.x;
        scaled_direction.y = direction.y;
        scaled_direction.y = weighted_y;
        scaled_direction_length = scaled_direction.vec_length();
        direction.scale_by(FX_Div(FX32_CONST(24), scaled_direction_length));

        adjusted_start.set_sum(&midpoint, &direction);
        adjusted_end.set_diff(&midpoint, &direction);

        start_point[0] = (s16)(adjusted_start.x >> 12);
        start_point[1] = (s16)(adjusted_start.y >> 12);
        end_point[0] = (s16)(adjusted_end.x >> 12);
        end_point[1] = (s16)(adjusted_end.y >> 12);
    }

    candidate_slot = s_trmp_lines;
    slot_index = 0;
    do {
        if (candidate_slot->m_status == 0) {
            p = s_trmp_lines;
            other_slot_index = 0;
            do {
                if (slot_index != other_slot_index) {
                    if (p->m_status == 1) {
                        test_direction.set_diff(end_point, start_point);
                        first_offset.set_diff(p->m_start, start_point);
                        second_offset.set_diff(p->m_end, start_point);

                        {
                            s16 angle_x = test_direction.x;
                            s16 angle_y = test_direction.y;
                            s16 bx = first_offset.x;
                            s16 by = first_offset.y;
                            s16 cy = second_offset.y;
                            first_cross = (int)angle_x * (int)by - (int)angle_y * (int)bx;
                            {
                                s16 cx = second_offset.x;
                                second_cross = (int)angle_x * (int)cy - (int)angle_y * (int)cx;
                            }
                        }
                        if (first_cross * second_cross <= 0) {
                            other_direction.set_diff(p->m_end, p->m_start);
                            test_direction.x = other_direction.x;
                            test_direction.y = other_direction.y;
                            first_endpoint_offset.set_diff(start_point, p->m_start);
                            first_offset.x = first_endpoint_offset.x;
                            first_offset.y = first_endpoint_offset.y;
                            second_endpoint_offset.set_diff(end_point, p->m_start);
                            second_offset.x = second_endpoint_offset.x;
                            second_offset.y = second_endpoint_offset.y;

                            {
                                s16 angle_x = test_direction.x;
                                s16 angle_y = test_direction.y;
                                s16 bx = first_offset.x;
                                s16 by = first_offset.y;
                                s16 cy = second_offset.y;
                                first_cross = (int)angle_x * (int)by - (int)angle_y * (int)bx;
                                {
                                    s16 cx = second_offset.x;
                                    second_cross = (int)angle_x * (int)cy - (int)angle_y * (int)cx;
                                }
                            }
                            if (first_cross * second_cross <= 0)
                                return 0;
                        }
                    }
                }
                other_slot_index++;
                p++;
            } while (other_slot_index < TRMP_LINE_NUM_SLOTS);

            start_copy[0] = start_point[0];
            start_copy[1] = start_point[1];
            end_copy[0] = end_point[0];
            end_copy[1] = end_point[1];
            slot_offset = slot_index * TRMP_LINE_SIZE;
            new_line = &s_trmp_lines[slot_index];
            new_line->build(start_copy, end_copy);
            *(s16*)((int)&s_trmp_lines[0].m_bounces_left + slot_offset) = 1;
            *(u16*)((int)&s_trmp_lines[0].m_bounce_count + slot_offset) = 0;
            *(s16*)((int)&s_trmp_lines[0].m_slot_index + slot_offset) = (s16)slot_index;
            return (int)new_line;
        }
        slot_index++;
        candidate_slot++;
    } while (slot_index < TRMP_LINE_NUM_PLAYER_SLOTS);

    return 0;
}

TrampolineLine s_trmp_lines[TRMP_LINE_NUM_SLOTS];

inline TrampolineLine::~TrampolineLine()
{ }

inline TrampolineLine::TrampolineLine()
{
    m_status = 0;
}

ModelFileRef s_trmp_item_ring_a_model_file(ASSET_RINGA_BMD);
ModelFileRef s_trmp_item_ring_b_model_file(ASSET_RINGB_BMD);
ModelFileRef s_trmp_item_ring_c_model_file(ASSET_RINGC_BMD);

int s_amida_lane_targets[8];
