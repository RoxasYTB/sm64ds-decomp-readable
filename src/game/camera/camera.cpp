#include "game/cutscene/cutscene_script.h"
#include "game/camera/camera.h"
#include "game/cutscene/cutscene_camera_path.h"
#include "game/player/player_actor.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/heap/memory_api.h"
#include "game/game_decls.h"
#include "engine/link/wireless_session.h"
#include "engine/particle/particle_decls.h"
#include "engine/collision/view_culling.h"
#include "msl/msl_core.h"
#include "engine/math/approach.h"
#include "game/player/player_controls.h"
#include "engine/input/controller_state.h"
#include "engine/path/path_cursor.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_vector.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "engine/render/sprite_oam.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_3d_util.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "nitro/fx/fx_coprocessor.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define CAM_NUM_SCRIPT_OPS      39
#define CAM_SCRIPT_OP_BYTE      6
#define CAM_GRAND_STAR_FOLLOW_RATE 0x28

#define CAMMODE_FLAG_STAR_ZOOM  0x2
#define CAMMODE_FLAG_WALL_CHECK 0x8
#define CAMMODE_FLAG_KEEP_YAW   0x100
#define CAMMODE_FLAG_KEEP_HEIGHT 0x80
#define CAM_STAR_ZOOM_SCALE     0x14cc
#define CAM_PITCH_LIMIT         DEG(89.296875)
#define CAM_DIST_MIN_STEP       0x100
#define CAM_STICK_TURN_SCALE    0x200
#define CAM_STICK_TURN_SCALE_DUAL_HAND    0x240
#define CAM_FX_ROUND            0x800
#define CAM_NUM_STAR_MARKERS    12
#define CAM_STAR_MARKER_RANGE_SQ 0x40000000LL
#define CAM_SPLINE_WINDOW       4
#define CAM_INPUT_SCALE_SLOW    0xa0

#define CAM_FOV_BLEND_RATE      0x88
#define CAM_ROLL_SHAKE_DECAY    0x10
#define CAM_VIEW_SCALE_SHIFT    3
#define CAM_VIEW_SCALE_ROUND    4
#define CAM_RETICLE_BLEND_BACK  (GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD)
#define CAM_RETICLE_EV_OBJ      0xc
#define CAM_RETICLE_EV_BACK     6
#define CAM_FOV_SHAKE_AMPLITUDE 0x360
#define CAM_SCALE_W_BOSS        0x10
#define CAM_VIEW_PARAM_NONE     0xff
#define CAM_HEIGHT_NONE         0x80000000
#define CAM_CEIL_NONE           0x7fffffff
#define CAMMODE_FLAG_KEEP_CHOSEN 0x4
#define CAMMODE_FLAG_USE_AREA   0x10
#define CAMMODE_FLAG_NO_FRAMING 0x20
#define CAMMODE_FLAG_FIXED_RATE 0x40
#define CAM_FLAG_FIXED_LIMIT_BITS 0xc00

#define CAM_MODE_UNDERWATER     0x00
#define CAM_MODE_WATER_SURFACE  0x01
#define CAM_MODE_CARRIED        0x02
#define CAM_MODE_SPIN           0x03
#define CAM_MODE_FLOAT          0x04
#define CAM_MODE_CLIMB_LOW      0x05
#define CAM_MODE_FLY            0x06
#define CAM_MODE_CLIMB          0x07
#define CAM_MODE_HEADSTAND      0x08
#define CAM_MODE_START          0x09
#define CAM_MODE_BEHIND_PLAYER  0x0a
#define CAM_MODE_SLIDE          0x10
#define CAM_MODE_NO_CONTROL     0x13
#define CAM_MODE_NO_CONTROL_END 0x14
#define CAM_MODE_ENTER_CANNON   0x17
#define CAM_MODE_INSIDE_CANNON  0x18
#define CAM_MODE_LOOK_AT_EXIT   0x1d
#define CAM_MODE_FOCUS_PLAYER   0x1f

#define VIEW_TYPE_RADIAL            0
#define VIEW_TYPE_RADIAL_FAR        1
#define VIEW_TYPE_8_DIRECTIONS      2
#define VIEW_TYPE_FRAME_POINT       3
#define VIEW_TYPE_FIXED             4
#define VIEW_TYPE_SPIRAL_STAIRS     5
#define VIEW_TYPE_PARALLEL_TRACKING 6
#define VIEW_TYPE_FIXED_POS         7
#define VIEW_ID_NONE       0x3f
#define CAM_BYTE_MASK      0xff
#define CAM_SCREEN_MAX_X   0xff
#define CAM_SCREEN_MAX_Y   0xbf
#define CAM_SCREEN_CENTER_X 0x80
#define CAM_SCREEN_CENTER_Y 0x60
#define CAM_TURN_ARROW_LEFT_X  0x14
#define CAM_TURN_ARROW_RIGHT_X 0xec
#define CAM_WALL_MAX_NORMAL_Y FX32_CONST(0.7071)
#define ENTRANCE_VIEW_NONE 0xf

#define CAM_AREA_FRAME        7
#define CAM_AREA_DEFAULT      8
#define CAM_AREA_8_DIRECTIONS 9

#define WEATHER_PTCL_SNOW       0x112
#define WEATHER_PTCL_RAIN       0xbc
#define WEATHER_PTCL_EX_WARIO_A 0x86
#define WEATHER_PTCL_EX_WARIO_B 0x87

#define DEMO_ACTOR_CAMERA_TARGET 0x13
#define CAM_ACTOR_ID_PLAYER      0xbf

extern dCamera_c::MachineState s_camera_default_state;
extern dCamera_c::MachineState s_camera_water_surface_state;
extern dCamera_c::MachineState s_camera_underwater_state;
extern dCamera_c::MachineState s_camera_fly_state;
extern dCamera_c::MachineState s_camera_carried_state;
extern dCamera_c::MachineState s_camera_spin_state;
extern dCamera_c::MachineState s_camera_float_state;
extern dCamera_c::MachineState s_camera_climb_state;
extern dCamera_c::MachineState s_camera_slide_state;
extern dCamera_c::MachineState s_camera_camera_zoom_state;
extern dCamera_c::MachineState s_camera_no_control_state;
extern dCamera_c::MachineState s_camera_enter_cannon_state;
extern dCamera_c::MachineState s_camera_inside_cannon_state;
extern dCamera_c::MachineState s_camera_look_target_state;
extern dCamera_c::MachineState s_camera_behind_player_state;
extern dCamera_c::MachineState s_camera_look_at_exit_state;
extern dCamera_c::MachineState s_camera_talk_state;
extern dCamera_c::MachineState s_camera_focus_player_state;
extern dCamera_c::MachineState s_camera_grab_bowser_tail_state;
extern Mat4x3 g_inv_view_mtx;
extern unsigned int g_next_actor_update_mask;

extern void* s_camera_up_vector;
extern void* s_camera_up_vector_overhead;
extern FxVec3 s_snap_pos_offset;
extern FxVec3 s_place_behind_pos_offset;
extern FxVec3 s_look_at_offset;
struct CamMode;
extern struct CamMode s_camera_mode_water_surface;
extern struct CamMode s_camera_mode_climb_low;
extern struct CamMode s_camera_mode_float;
extern struct CamMode s_camera_mode_default;
extern int s_camera_mode_for_area6;
extern int s_camera_mode_for_area_a;
extern int s_camera_mode_for_area_b;
extern int s_camera_mode_frame_target;
extern int s_camera_mode_for_area2;
extern struct CamMode s_camera_mode_hold;
extern struct CamMode s_camera_mode_radial;
extern struct CamMode s_camera_mode_radial_far;
extern struct CamMode s_camera_mode_spiral_stairs;
extern struct CamMode s_camera_mode8_directions;
extern struct CamMode s_camera_mode_fixed;
extern struct CamMode s_camera_mode_parallel_tracking;
extern u8 s_camera_mode_inside_cannon;
extern s8 g_next_sublevel;
extern s32 g_debug_settings[];
extern u8 g_num_view_objs;
extern u8 g_level_clear_screen_active;
extern u8 g_local_player_id;
extern u8 g_vs_exit_screen_active;
extern u8 g_game_paused;
extern s8 g_current_sublevel;
extern s32 g_water_height;
extern daPly_c* g_players[];
extern dClipper g_clipper;
extern s32 g_running_kuppa_script;
extern Mat4x3 g_scratch_mtx;
extern struct OamEntry s_cannon_reticle_sprite;
extern OamEntry* g_camera_turn_arrows[2];

extern "C" {
extern int camera_ease_out_toward(void* cam, FxVec3* output, const FxVec3* target);
extern s32 approach_asymptotic_min_step(s32* p, s32 tgt, s32 rate, s32 lim, s32 step);
}

extern int start_with_far_camera();
extern "C" {
extern dCamera_c* d_camera_c_class_init();
}

extern struct ViewObj* get_view_obj(int idx);

extern "C" s16 vec3_horz_angle(const FxVec3* v0, const FxVec3* v1);
extern s16 vec3_vert_angle(const FxVec3* v1, const FxVec3* v0);
extern "C" int vec3_horz_dist(const FxVec3* a, const FxVec3* b);
extern "C" int vec3_horz_len(const FxVec3* v);
extern "C" {
int angle_delta(int, int);
void approach_asymptotic(int*, int, int, int);
void vec3_cross(FxVec3*, FxVec3*, FxVec3*);
extern void vec3_add(VecFx32* output, const VecFx32* a, const VecFx32* b);
extern void vec3_sub(FxVec3* output, const FxVec3* a, const FxVec3* b);
extern void vec3_mul_scalar(FxVec3* output, const FxVec3* in, int scale);
extern void vec3_mul_scalar_in_place(void* v, int s);
extern int* vec3_lsl_in_place(FxVec3* v, int sh);
extern int* vec3_asr_in_place(FxVec3*, int);
extern void vec3_rotate_y_and_translate(FxVec3* output, const FxVec3* in, short angle, const FxVec3* src);
extern void MTX_MultVec43(void* dst, const Mat4x3* src, void* output);
}

extern "C" s32 vec3_dist(const VecFx32* a, const VecFx32* b);
extern "C" {
extern void matrix4_x3_from_rotation_z(void* m, int angle);
extern void MTX_Concat43(const Mat4x3* a, const Mat4x3* b, Mat4x3* output);
extern void MTX_Identity43_(Mat4x3* matrix);
}

typedef struct FixedCameraLimit {
    int max_dist, max_dist_alt, follow_ratio;
} FixedCameraLimit;
extern FixedCameraLimit s_fixed_camera_limits[];

#define CAM_DIST_UNLIMITED 0x07ffffff
#define CAM_DIST_NONE ((s32)0xf8000000)

typedef struct CamMode {
    s32 near_dist;
    s32 far_dist;

    s32 min_rise_slope;
    s32 max_rise_slope;

    s32 look_at_height;

    s32 look_at_dist;

    s32 follow_rise;
    s32 min_dist;

    s32 pos_dist;
    s16 fov_angle;

    u16 flags;
} CamMode;
CamMode s_camera_modes[32] = {
    { 0x00000000,
      CAM_DIST_UNLIMITED,
      0xfffff0f7,
      0x00000f09,
      0x00060000,
      0x00000000,
      CAM_DIST_UNLIMITED,
      0x000dfe60,
      0x00131d00,
      0x105b,
      0x00a2 },
    { 0x00000000,
      CAM_DIST_UNLIMITED,
      0x00000fc2,
      0x00000400,
      0x00094780,
      0x0001b4e0,
      CAM_DIST_UNLIMITED,
      0x000dfe60,
      0x00131d00,
      0x105b,
      0x00a2 },
    { 0x00000000,
      0x000aec00,
      0x00000f21,
      0x00000f21,
      0x00024780,
      0x0001b4e0,
      CAM_DIST_UNLIMITED,
      0x00130000,
      0x00150000,
      0x105b,
      0x00a6 },
    { CAM_DIST_NONE,
      0x000aec00,
      0x0000083e,
      0x0000083e,
      0x00002000,
      0x00000000,
      0x00000000,
      0x00130000,
      0x00150000,
      0x105b,
      0x0006 },
    { CAM_DIST_NONE,
      0x000aec00,
      0xfffffc21,
      0x00000a49,
      0x00002000,
      0x00000000,
      CAM_DIST_UNLIMITED,
      0x00150000,
      0x00170000,
      0x105b,
      0x008e },
    { CAM_DIST_UNLIMITED,
      0x000aec00,
      0xfffff5b7,
      0x00000000,
      0x00000000,
      0xfffa8a00,
      CAM_DIST_UNLIMITED,
      0x00130000,
      0x001c0000,
      0x105b,
      0x01e2 },
    { 0x00000000,
      CAM_DIST_UNLIMITED,
      0x00000000,
      0x00000800,
      0x00024780,
      0x0001b4e0,
      CAM_DIST_UNLIMITED,
      0x00000000,
      0x00131d00,
      0x11c7,
      0x00a6 },
    { CAM_DIST_UNLIMITED,
      0x000aec00,
      0x00000000,
      0x00000000,
      0x00000000,
      0xfffa8a00,
      CAM_DIST_UNLIMITED,
      0x00130000,
      0x00160000,
      0x105b,
      0x0162 },
    { CAM_DIST_UNLIMITED,
      0x000aec00,
      0x00000000,
      0x00000000,
      0x00094780,
      0x00057600,
      CAM_DIST_UNLIMITED,
      0x00130000,
      0x00160000,
      0x105b,
      0x0162 },
    { 0x00000000,
      CAM_DIST_UNLIMITED,
      0xfffff800,
      0x00000800,
      0x00094780,
      0x0001b4e0,
      0x00000000,
      0x000dfe60,
      0xffece300,
      0x105b,
      0x0021 },
    { 0x00000000,
      0x000aec00,
      0xfffff800,
      0x00000800,
      0x00094780,
      0x0001b4e0,
      0x00000000,
      0x000dfe60,
      0x00131d00,
      0x105b,
      0x001a },
    { CAM_DIST_NONE,
      0x000aec00,
      0xfffff800,
      0x00000800,
      0x00094780,
      0x0001b4e0,
      0x00000000,
      0x000dfe60,
      0x00131d00,
      0x105b,
      0x001a },
    { 0x00000000,
      CAM_DIST_UNLIMITED,
      0x00000354,
      0x00000800,
      0x00094780,
      0x0005b4e0,
      0x00000000,
      0x0013fe60,
      0x00161d00,
      0x105b,
      0x001a },
    { 0x00000000,
      CAM_DIST_UNLIMITED,
      0x00000600,
      0x00000700,
      0x00094780,
      0x00070000,
      0x00000000,
      0x0016fe5f,
      0x0019ff62,
      0x105b,
      0x0012 },
    { CAM_DIST_UNLIMITED,
      0x000aec00,
      0x00000354,
      0x00000800,
      0x00094780,
      0x0003b4e0,
      0x00000000,
      0x000ffe60,
      0x00151d00,
      0x105b,
      0x011a },
    { CAM_DIST_UNLIMITED,
      0x00050000,
      0xfffffcf2,
      0x0000030e,
      0x00050000,
      0x00002000,
      0x00000000,
      0x00070000,
      0x00080000,
      0x105b,
      0x0112 },
    { 0x00000000,
      CAM_DIST_UNLIMITED,
      0xfffff800,
      0x00000800,
      0x00094780,
      0x0001b4e0,
      0x00000000,
      0x000afe60,
      0x00101d00,
      0x127d,
      0x0012 },
    { CAM_DIST_NONE,
      0x000aec00,
      0x00000800,
      0x00000800,
      0x00000000,
      0x00000000,
      0x00000000,
      0x000dfe60,
      0x00131d00,
      0x105b,
      0x0012 },
    { 0x00000000,
      0x00000000,
      0xfffff800,
      0x00000800,
      0x00094780,
      0x0001b4e0,
      0x00000000,
      0x000dfe60,
      0x00131d00,
      0x105b,
      0x0021 },
    { CAM_DIST_NONE,
      CAM_DIST_NONE,
      0x000002c7,
      0x000002c7,
      0x000b4780,
      0x00000000,
      0x00000000,
      CAM_DIST_NONE,
      0x00100000,
      0x105b,
      0x0061 },
    { CAM_DIST_NONE,
      CAM_DIST_NONE,
      0x000002c7,
      0x000002c7,
      0x000b4780,
      0x00000000,
      0x00000000,
      CAM_DIST_NONE,
      0x000c0000,
      0x105b,
      0x0061 },
    { 0x00000000,
      0x000aec00,
      0x00000a49,
      0x00000a49,
      0x00094780,
      0x0001b4e0,
      0x00000000,
      0x00160000,
      0x00180000,
      0x105b,
      0x001a },
    { 0x00000000,
      CAM_DIST_UNLIMITED,
      0x00000400,
      0x00000400,
      0x00094780,
      0x00090000,
      0x00000000,
      0x00160000,
      0x00180000,
      0x105b,
      0x0012 },
    { CAM_DIST_NONE,
      CAM_DIST_NONE,
      0x00000000,
      0x00000000,
      0x000a0000,
      0x00000000,
      CAM_DIST_UNLIMITED,
      0x00100000,
      0x00120000,
      0x105b,
      0x0061 },
    { 0x00000000,
      0x00000000,
      0xfffff800,
      0x00000800,
      0x00094780,
      0x0001b4e0,
      0x00000000,
      0x000dfe60,
      0x00131d00,
      0x105b,
      0x0061 },
    { CAM_DIST_NONE,
      0x000aec00,
      0x00000800,
      0x00000800,
      0x00094780,
      0x0001b4e0,
      CAM_DIST_UNLIMITED,
      0x000dfe60,
      0x00131d00,
      0x105b,
      0x0061 },
    { CAM_DIST_NONE,
      0x000aec00,
      0xfffff800,
      0x00000800,
      0x00080000,
      0x00030000,
      0x00000000,
      0x000dfe60,
      0x00131d00,
      0x105b,
      0x0011 },
    { CAM_DIST_NONE,
      0x000aec00,
      0xfffff800,
      0x00000800,
      0x00080000,
      0x00000000,
      0x00000000,
      0x000dfe60,
      0x00131d00,
      0x105b,
      0x0011 },
    { CAM_DIST_NONE,
      0x000aec00,
      0xfffff800,
      0x00000800,
      0x00080000,
      0x00000000,
      0x00000000,
      0x000dfe60,
      0x00131d00,
      0x105b,
      0x0011 },
    { CAM_DIST_NONE,
      0x000aec00,
      0x00000800,
      0x00000800,
      0x00094780,
      0x0001b4e0,
      0x00000000,
      0x000dfe60,
      0x00131d00,
      0x105b,
      0x0021 },
    { CAM_DIST_NONE,
      0x000aec00,
      0x00000000,
      0x00000100,
      0x00078000,
      0x00000000,
      0x00000000,
      0x00080000,
      0x000c0000,
      0x105b,
      0x0021 },
    { CAM_DIST_NONE,
      CAM_DIST_NONE,
      0x000002c7,
      0x000002c7,
      0x0007d000,
      0x00000000,
      0x00000000,
      CAM_DIST_NONE,
      0x00100000,
      0x105b,
      0x0061 },
};

typedef struct CamViewObj {
    u8 type;
    u8 p1;
    s16 x, y, z;
    u8 pad_8[2];
    s16 angle_y;
} CamViewObj;

struct CamPmfHost;
typedef int (CamPmfHost::*cam_pmf)();
struct CamState {
    cam_pmf enter;
    cam_pmf exec;
};
struct CamPmfHost {
    char pad138[0x138];
    cam_pmf* pp;
    char pad13c[0x154 - 0x13c];
    unsigned int flags;
};

struct dCamera_c::MachineState {
    cam_pmf enter;
    cam_pmf exec;
};

enum Bool {
    FALSE,
    TRUE
};
enum {
    CAM_FAR_SCALE = 0x1800,
    CAM_PROBE_RISE = 0x100000,
    CAM_TARGET_HEAD = 0x82500,
    CAM_MIN_ABOVE_TARGET = 0x25bc8,
    CAM_FRAMING_DIST = 0xdfe60,
    CAM_LOOK_PITCH_MAX = 0x1c00,
    CAM_NO_STEP_LIMIT = 0x7fffffff
};

enum {
    CAM_BUTTON_TURN_RIGHT = 0x100,
    CAM_BUTTON_TURN_LEFT = 0x200,
    CAM_BUTTON_TURN = CAM_BUTTON_TURN_LEFT | CAM_BUTTON_TURN_RIGHT,
    CAM_BUTTON_BEHIND = 0x4000
};

enum {
    CAM_FLAG_UNDERWATER = 0x1,
    CAM_FLAG_ZOOMED_OUT = 0x2,
    CAM_FLAG_SNAP_POS = 0x4,
    CAM_FLAG_SCRIPT_HOLD = 0x8,
    CAM_FLAG_STATE_LOCKED = 0x10,
    CAM_FLAG_TURN_LEFT = 0x20,
    CAM_FLAG_TURN_RIGHT = 0x40,
    CAM_FLAG_TURNING = CAM_FLAG_TURN_LEFT | CAM_FLAG_TURN_RIGHT,
    CAM_FLAG_KEEP_AREA = 0x400,
    CAM_FLAG_HOLD_MODE = 0x100,
    CAM_FLAG_WALL_STEEP = 0x200,
    CAM_FLAG_USER_TURN = 0x1000,
    CAM_FLAG_FOV_BLEND = 0x2000,
    CAM_FLAG_TALK_SAVED = 0x4000,
    CAM_FLAG_TALK_RESTORE = 0x8000,
    CAM_FLAG_SLOPE_LOW = 0x10000,
    CAM_FLAG_SLOPE_HIGH = 0x20000,
    CAM_FLAG_WALL_HIT = 0x40000,
    CAM_FLAG_WALL_REVERSE = 0x80000,
    CAM_FLAG_PER_FRAME = CAM_FLAG_SNAP_POS | CAM_FLAG_WALL_STEEP | CAM_FLAG_SLOPE_LOW | CAM_FLAG_SLOPE_HIGH
            | CAM_FLAG_WALL_HIT
};

dCamera_c* d_camera_c_class_init()
{
    return new dCamera_c;
}

int dCamera_c::init_resources()
{
    u32 i;
    for (i = 0; i < g_num_view_objs; i = (u8)(i + 1)) {
        CamViewObj* v = (CamViewObj*)get_view_obj(i);
        if (v->type == VIEW_TYPE_FIXED_POS) {
            s32* p;
            s16 x, y, z;
            this->m_fixed_view_pos = ::operator new(sizeof(FxVec3));
            x = v->x;
            z = v->z;
            y = v->y;
            p = (s32*)this->m_fixed_view_pos;
            p[0] = x << 0xc;
            p[1] = y << 0xc;
            p[2] = z << 0xc;
        }
    }
    this->m_fov_blend = 0;
    this->m_target_player = g_players[g_local_player_id];
    change_area(this->m_target_player->m_area_id);
    this->m_framed_actor = 0;
    this->m_focus_actor = 0;
    change_state(&s_camera_default_state);
    reset_camera();
    if (start_with_far_camera() != 0)
        zoom_out(g_local_player_id);
    return this->render();
}

static inline int is_kuppa_script_running()
{
    return g_running_kuppa_script != 0;
}

static inline int IsPlayer(dActor_c* actor)
{
    return actor->actor_id_value == CAM_ACTOR_ID_PLAYER;
}

static inline int is_snow_weather_level()
{
    return g_current_sublevel == SUBLEVEL_SNOW_MT || g_current_sublevel == SUBLEVEL_SNOW_LAND;
}

static inline int is_rain_weather_level()
{
    return g_current_sublevel == SUBLEVEL_KAIZOKU_IRIE || g_current_sublevel == SUBLEVEL_WATER_LAND
            || g_current_sublevel == SUBLEVEL_WATER_CITY || g_current_sublevel == SUBLEVEL_SUISOU;
}

int dCamera_c::behavior()
{
    FxVec3 weather_pos;
    s32 flags;
    s32 weather;

    m_prev_look_at = lookAt;
    m_prev_pos = pos;
    m_flags &= ~CAM_FLAG_USER_TURN;
    if (m_area_mode != &s_camera_mode8_directions) {
        m_flags &= ~CAM_FLAG_TURNING;
    }
    flags = m_flags;
    if ((flags & CAM_FLAG_SCRIPT_HOLD) || is_kuppa_script_running()) {
        if (flags & (CAM_FLAG_TALK_SAVED | CAM_FLAG_TALK_RESTORE)) {
            m_flags &= ~(CAM_FLAG_TALK_SAVED | CAM_FLAG_TALK_RESTORE);
            change_state(&s_camera_default_state);
        }
        m_angle_y = vec3_horz_angle(&lookAt, &pos);
        m_angle_x = vec3_vert_angle(&lookAt, &pos);
        update_target_pos();
    }

    if ((u8)(g_vs_exit_screen_active | (g_game_paused | g_level_clear_screen_active)) == 0
        && !(g_next_actor_update_mask & ACTOR_UPDATE_MASK_STAGE_ENDING)) {
        if (!is_kuppa_script_running()) {
            if (m_flags & CAM_FLAG_FOV_BLEND)
                approach_asymptotic(&m_fov_blend, FX32_CONST(1), CAM_FOV_BLEND_RATE, CAM_NO_STEP_LIMIT);
            else
                approach_asymptotic(&m_fov_blend, 0, CAM_FOV_BLEND_RATE, CAM_NO_STEP_LIMIT);
            update_state();
            if (m_shake_y != 0) {
                approach_linear(m_shake_y, 0, FX32_CONST(1));
                m_shake_y = -m_shake_y;
            }
            if (m_roll_shake != 0) {
                if (approach_linear2(m_roll_shake, 0, CAM_ROLL_SHAKE_DECAY) != 0) {
                    m_roll_shake_phase = 0;
                } else {
                    m_roll_shake_phase += DEG(67.5);
                }
            }
        }
        if (m_fov_shake != 0) {
            m_fov_shake_phase += m_fov_shake_phase_step;
            approach_linear2(m_fov_shake, 0, m_fov_shake_decay);
        }
        if (is_snow_weather_level())
            weather = WEATHER_PTCL_SNOW;
        else if (is_rain_weather_level())
            weather = WEATHER_PTCL_RAIN;
        else if (g_current_sublevel == SUBLEVEL_EX_WARIO)
            weather = WEATHER_PTCL_EX_WARIO_A;
        else
            weather = -1;
        if (weather >= 0) {
            MTX_MultVec43(&g_cam_space_cam_pos_asr_3, &g_inv_view_mtx, &weather_pos);
            vec3_lsl_in_place(&weather_pos, CAM_VIEW_SCALE_SHIFT);
            int flag;
            if (weather != WEATHER_PTCL_RAIN)
                flag = 1;
            else
                flag = is_underwater();
            m_weather = ParticleFx::EffectSystem::new_weather(
                    m_weather, weather, weather_pos.x, weather_pos.y, weather_pos.z, 0, flag
            );
            if (weather == WEATHER_PTCL_EX_WARIO_A) {
                m_weather2 = ParticleFx::EffectSystem::new_weather(
                        m_weather2, WEATHER_PTCL_EX_WARIO_B, weather_pos.x, weather_pos.y, weather_pos.z, 0, 1
                );
            }
        }
    }

    {
        if (IsPlayer(m_target_player)) {
            daPly_c* player = (daPly_c*)m_target_player;
            s32 water_line = g_water_height - FX_SinIdx((u16)m_angle_x >> 4) * 0x10;
            if (!(m_flags & CAM_FLAG_UNDERWATER)) {
                if (player->m_is_underwater != 0 || player->m_is_in_shallow_water != 0) {
                    if (pos.y <= water_line) {
                        m_flags |= CAM_FLAG_UNDERWATER;
                    }
                }
            } else if (pos.y > water_line) {
                m_flags &= ~CAM_FLAG_UNDERWATER;
            }
        }
    }
    m_flags &= ~CAM_FLAG_PER_FRAME;
    if (m_focus_actor != 0) {
        m_focus_actor = 0;
        m_flags |= CAM_FLAG_SNAP_POS;
    }
    m_framed_actor = 0;
    link_set_local_input_yaw((short)(m_angle_y + m_input_yaw_lag));
    approach_linear2(m_input_yaw_lag, 0, DEG(5.625));
    return 1;
}

static inline void set_vec(FxVec3& v, s32 x, s32 y, s32 z)
{
    v.x = x;
    v.y = y;
    v.z = z;
}

static inline void to_camera_units(FxVec3& v)
{
    set_vec(v,
            (v.x + CAM_VIEW_SCALE_ROUND) >> CAM_VIEW_SCALE_SHIFT,
            (v.y + CAM_VIEW_SCALE_ROUND) >> CAM_VIEW_SCALE_SHIFT,
            (v.z + CAM_VIEW_SCALE_ROUND) >> CAM_VIEW_SCALE_SHIFT);
}

int dCamera_c::render()
{
    FxVec3 target;
    FxVec3 eye;
    s16 fov;
    s16 roll;

    target = lookAt;
    eye = pos;
    fov = m_fov_angle;
    roll = m_angle_z;

    if (vec3_dist(&target, &m_prev_look_at) < FX32_CONST(1.0)
        && vec3_dist(&eye, &m_prev_pos) < FX32_CONST(1.0)) {
        target = m_prev_look_at;
        eye = m_prev_pos;
    }

    if (!is_kuppa_script_running()) {
        s32 flags = m_flags;
        if (!(flags & CAM_FLAG_SCRIPT_HOLD)) {
            if ((u8*)m_mode == &s_camera_mode_inside_cannon) {
                g_oam::render(
                        0,
                        &s_cannon_reticle_sprite,
                        CAM_SCREEN_CENTER_X,
                        CAM_SCREEN_CENTER_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        FX32_ONE,
                        0,
                        -1
                );
                G2_SetBlendAlpha(
                        GX_WND_PLANEMASK_OBJ, CAM_RETICLE_BLEND_BACK, CAM_RETICLE_EV_OBJ, CAM_RETICLE_EV_BACK
                );
            } else {
                if (flags & CAM_FLAG_TURN_LEFT) {
                    g_oam::render(
                            0,
                            g_camera_turn_arrows[0],
                            CAM_TURN_ARROW_LEFT_X,
                            CAM_SCREEN_CENTER_Y,
                            -1,
                            -1,
                            FX32_ONE,
                            FX32_ONE,
                            0,
                            -1
                    );
                }
                if (m_flags & CAM_FLAG_TURN_RIGHT) {
                    g_oam::render(
                            0,
                            g_camera_turn_arrows[1],
                            CAM_TURN_ARROW_RIGHT_X,
                            CAM_SCREEN_CENTER_Y,
                            -1,
                            -1,
                            FX32_ONE,
                            FX32_ONE,
                            0,
                            -1
                    );
                }
            }
            s32 blend = m_fov_blend;
            if (blend != FX32_ONE) {
                fov += (s16)FX_MUL(0xaaa - fov, blend);
            }
            if (g_level_clear_screen_active == 0 && g_vs_exit_screen_active == 0
                && (u8)(g_vs_exit_screen_active | (g_game_paused | g_level_clear_screen_active)) != 0) {
                calc_pause_view(&target, &eye, &fov);
            }
        }
    }

    target.y += m_shake_y;
    eye.y += m_shake_y;

    s16 roll_shake = m_roll_shake;
    if (roll_shake != 0) {
        s16 sin = FX_SinIdx((u16)m_roll_shake_phase >> 4);
        roll += (s16)FX_MUL(roll_shake, sin);
    }

    s16 fov_shake = m_fov_shake;
    if (fov_shake != 0) {
        s16 cos = FX_CosIdx((u16)m_fov_shake_phase >> 4);
        s32 scaled = FX_MUL(cos, CAM_FOV_SHAKE_AMPLITUDE);
        fov += (fov_shake * scaled) << 4 >> 16;
    }

    set_fov_angle(fov);

    G3_ViewPort(m_viewport[0], m_viewport[1], m_viewport[2], m_viewport[3]);

    s32 scale_w;
    if (g_current_sublevel == SUBLEVEL_KOOPA3_BOSS) {
        scale_w = CAM_SCALE_W_BOSS;
    } else {
        scale_w = g_debug_settings[0x44 / 4];
    }

    G3i_PerspectiveW_(
            FX_SinIdx((u16)fov >> 4), FX_CosIdx((u16)fov >> 4), m_aspect, m_near, m_far, scale_w, 1, 0
    );

    to_camera_units(target);
    to_camera_units(eye);

    void* up = &s_camera_up_vector;
    if (vec3_horz_dist(&target, &eye) == 0) {
        up = &s_camera_up_vector_overhead;
    }
    G3i_LookAt_(&eye, (FxVec3*)up, &target, 1, &view_mat);

    if (roll != 0) {
        matrix4_x3_from_rotation_z(&g_scratch_mtx, roll);
        MTX_Concat43(&view_mat, &g_scratch_mtx, &view_mat);
    }

    dView_c::render();
    return 1;
}

void dCamera_c::on_pending_destroy()
{ }

int dCamera_c::cleanup_resources()
{
    void* owned = m_fixed_view_pos;
    if (owned) {
        if (owned)
            ::operator delete(owned);
    }
    return 1;
}

void dCamera_c::set_fov_angle(short arg)
{
    int idx = (u16)arg >> 4;
    m_inv_sin_fov = FX_Inv(FX_SinIdx(idx));
    m_inv_cos_fov = FX_Inv(FX_CosIdx(idx));
    g_clipper.set_projection(m_aspect, arg, m_near, m_far);
}

void dCamera_c::shake_from_point(const FxVec3* point, int strength)
{
    fx32 dist;
    fx32 offset;

    dist = vec3_dist(&pos, point);
    if (strength <= dist)
        return;

    offset = FX_MUL(FX_Div(strength, dist), FX32_CONST(9));

    if (offset <= m_shake_y)
        return;

    if (offset > FX32_CONST(12))
        offset = FX32_CONST(12);

    m_shake_y = offset;
}

void dCamera_c::set_fov_shake(int amplitude, int decay, int shake_speed)
{
    short current;

    current = m_fov_shake;
    if (amplitude > current) {
        m_fov_shake = amplitude;
        m_fov_shake_decay = decay;
        m_fov_shake_phase_step = shake_speed;
    }
}

void dCamera_c::start_roll_shake()
{
    m_roll_shake = DEG(2.109375);
}

int dCamera_c::is_underwater() const
{
    return m_flags & CAM_FLAG_UNDERWATER;
}

void dCamera_c::warp(const FxVec3* offset)
{
    VEC_Add(&lookAt, offset, &lookAt);
    VEC_Add(&pos, offset, &pos);
}

void dCamera_c::set_default_state(int player_id)
{
    if (player_id != g_local_player_id)
        return;
    change_state(&s_camera_default_state);
}

void dCamera_c::set_camera_zoom_state(int player_id)
{
    if (player_id != g_local_player_id)
        return;
    change_state(&s_camera_camera_zoom_state);
}

void dCamera_c::set_talk_state(u8 player_id)
{
    if (player_id != g_local_player_id)
        return;
    change_state(&s_camera_talk_state);
}

void dCamera_c::set_water_surface_state(unsigned char player_id)
{
    if (player_id != g_local_player_id)
        return;
    change_state(&s_camera_water_surface_state);
}

void dCamera_c::set_underwater_state(unsigned char player_id)
{
    if (player_id == g_local_player_id)
        change_state(&s_camera_underwater_state);
}

void dCamera_c::set_fly_state(unsigned char player_id)
{
    if (player_id == g_local_player_id) {
        change_state(&s_camera_fly_state);
    }
}

void dCamera_c::set_carried_state(unsigned char player_id)
{
    if (player_id != g_local_player_id)
        return;
    change_state(&s_camera_carried_state);
}

void dCamera_c::set_spin_state(unsigned char player_id)
{
    if (player_id != g_local_player_id)
        return;
    change_state(&s_camera_spin_state);
}

void dCamera_c::set_float_state(unsigned char player_id)
{
    if (player_id != g_local_player_id)
        return;
    change_state(&s_camera_float_state);
}

void dCamera_c::set_climb_low_state(int player_id)
{
    if (player_id == g_local_player_id) {
        change_state(&s_camera_climb_state);
        set_mode(CAM_MODE_CLIMB_LOW);
    }
}

void dCamera_c::set_climb_state(unsigned char player_id)
{
    if (player_id != g_local_player_id)
        return;
    change_state(&s_camera_climb_state);
}

void dCamera_c::set_headstand_state(int player_id)
{
    if (player_id != g_local_player_id)
        return;
    change_state(&s_camera_climb_state);
    set_mode(CAM_MODE_HEADSTAND);
}

void dCamera_c::set_slide_state(unsigned char player_id)
{
    if (player_id != g_local_player_id)
        return;
    change_state(&s_camera_slide_state);
}

void dCamera_c::set_no_control_state(unsigned char player_id)
{
    if (player_id != g_local_player_id)
        return;
    change_state(&s_camera_no_control_state);
}

void dCamera_c::start_dance_cutscene(unsigned int player_id, int setting)
{
    unsigned char local_id = g_local_player_id;
    if (player_id == local_id) {
        struct dActor_c* player;
        m_orbit_target_yaw = m_angle_y;
        player = m_target_player;
        player->m_flags |= ACTOR_UPDATE_MASK_KUPPA_SCRIPT;
        CutsceneScript::start_dance_cutscene(setting);
    }
}

void dCamera_c::set_enter_cannon_state(unsigned char player_id)
{
    if (player_id != g_local_player_id)
        return;
    change_state(&s_camera_enter_cannon_state);
}

void dCamera_c::set_inside_cannon_state(unsigned char player_id)
{
    if (player_id != g_local_player_id)
        return;
    change_state(&s_camera_inside_cannon_state);
}

void dCamera_c::set_look_target_state(unsigned char player_id, FxVec3* target)
{
    unsigned char local_id = g_local_player_id;
    if (player_id != local_id)
        return;
    m_look_target = target;
    change_state(&s_camera_look_target_state);
}

void dCamera_c::go_behind_player(unsigned int j)
{
    int mode, view, framed;

    if (j != g_local_player_id)
        return;
    if (g_next_sublevel >= 0)
        return;

    m_flags &= ~(CAM_FLAG_SCRIPT_HOLD | CAM_FLAG_HOLD_MODE | CAM_FLAG_KEEP_AREA);
    set_mode(CAM_MODE_BEHIND_PLAYER);
    m_flags |= CAM_FLAG_SNAP_POS;

    mode = (int)m_mode;
    framed = 0;
    choose_area_mode(&m_target_player->m_pos, &view, &mode, &framed);
    if (mode == (int)&s_camera_mode_fixed)
        return;
    if (mode == (int)&s_camera_mode_parallel_tracking)
        return;
    change_state(&s_camera_behind_player_state);
}

void dCamera_c::snap_to_player()
{
    unsigned int look_at_dist;
    FxVec3 look_at_offset;
    unsigned int look_at_height;
    unsigned int pos_dist;
    FxVec3 pos_offset;

    m_target_pos = m_target_player->m_pos;

    look_at_dist = scale_dist_by_fov(m_mode->look_at_dist);

    look_at_offset.x = s_look_at_offset.x;
    look_at_offset.y = s_look_at_offset.y;
    look_at_offset.z = look_at_dist;
    s_look_at_offset.z = look_at_dist;

    vec3_rotate_y_and_translate(&lookAt, &m_target_pos, m_target_player->m_angle.y, &look_at_offset);

    look_at_height = scale_height_by_fov(m_mode->look_at_height);
    lookAt.y += look_at_height;

    pos_dist = scale_dist_by_fov(m_mode->pos_dist);

    s_snap_pos_offset.z = pos_dist;
    pos_offset.x = s_snap_pos_offset.x;
    pos_offset.y = s_snap_pos_offset.y;
    pos_offset.z = pos_dist;

    vec3_rotate_y_and_translate(&pos, &lookAt, m_target_player->m_angle.y, &pos_offset);

    pos.y += (look_at_height - FX32_CONST(139));

    set_vec(m_look_at_offset, 0, 0xc3f9d, 0);

    change_area(m_target_player->m_area_id);
}

void dCamera_c::look_at_exit(dActor_c& actor)
{
    m_look_target = &actor.m_pos;
    m_look_target_pos = *m_look_target;
    m_target_angle_y = -actor.m_angle.y;
    change_state(&s_camera_look_at_exit_state);
    m_flags |= CAM_FLAG_STATE_LOCKED;
}

void dCamera_c::set_focus_player_state(unsigned char player_id)
{
    if (player_id != g_local_player_id)
        return;
    change_state(&s_camera_focus_player_state);
}

void dCamera_c::set_grab_bowser_tail_state(unsigned char player_id)
{
    if (player_id != g_local_player_id)
        return;
    change_state(&s_camera_grab_bowser_tail_state);
}

int dCamera_c::zoom_out(unsigned int player_id)
{
    if (player_id == g_local_player_id) {
        unsigned short area_flags = m_area_mode->flags;
        if (area_flags & 1) {
            return 0;
        }
        m_flags |= CAM_FLAG_ZOOMED_OUT;
        sound_play_bank2_2_d(NCS_SE_SYS_ZOOM_OUT);
    }
    return 1;
}

void dCamera_c::zoom_in(unsigned char player_id)
{
    if (player_id == g_local_player_id) {
        m_flags &= ~CAM_FLAG_ZOOMED_OUT;
        sound_play_bank2_2_d(NCS_SE_SYS_ZOOM_IN);
    }
}

void dCamera_c::hold_for_script()
{
    u32* p = &m_flags;
    u32 v = *p | CAM_FLAG_SCRIPT_HOLD;
    *p = v;
    ((void (*)(u32))end_cannon_view_wipe)(v);
}

void dCamera_c::reset_camera()
{
    m_viewport[0] = 0;
    m_viewport[1] = 0;
    m_viewport[2] = CAM_SCREEN_MAX_X;
    m_viewport[3] = CAM_SCREEN_MAX_Y;
    m_aspect = 0x1555;
    m_near = FX32_CONST(1);
    m_far = FX32_CONST(5000);
    m_area_mode = &s_camera_mode_default;
    m_view_obj = 0;
    if (create_param != ENTRANCE_VIEW_NONE) {
        CamViewObj* view;
        set_mode(CAM_MODE_BEHIND_PLAYER);
        m_fov_angle = m_mode->fov_angle;
        set_fov_angle(m_fov_angle);
        place_behind_target_player();
        view = (CamViewObj*)get_view_obj(create_param & CAM_BYTE_MASK);
        set_vec(pos, view->x << 12, view->y << 12, view->z << 12);
        m_base_angle_y = view->angle_y + DEG(180);
        return;
    }
    set_mode(CAM_MODE_START);
    m_fov_angle = m_mode->fov_angle;
    set_fov_angle(m_fov_angle);
    place_behind_target_player();
}

void dCamera_c::place_behind_target_player()
{
    FxVec3 above;
    FxVec3 look_at_offset;
    FxVec3 pos_offset;
    u32 look_at_height;

    if (m_target_player != 0) {
        m_target_pos = m_target_player->m_pos;

        {
            u32 look_at_dist = scale_dist_by_fov(m_mode->look_at_dist);
            look_at_offset.z = look_at_dist;
            look_at_offset.x = s_look_at_offset.x;
            look_at_offset.y = s_look_at_offset.y;
            s_look_at_offset.z = look_at_dist;
        }
        vec3_rotate_y_and_translate(&lookAt, &m_target_pos, m_target_player->m_angle.y, &look_at_offset);

        look_at_height = scale_height_by_fov(m_mode->look_at_height);
        lookAt.y += look_at_height;

        {
            u32 pos_dist = scale_dist_by_fov(-m_mode->pos_dist);
            pos_offset.z = pos_dist;
            s_place_behind_pos_offset.z = pos_dist;
            pos_offset.x = s_place_behind_pos_offset.x;
            pos_offset.y = s_place_behind_pos_offset.y;
        }
        vec3_rotate_y_and_translate(&pos, &lookAt, m_target_player->m_angle.y, &pos_offset);

        dBgCh_Lin line;
        prepare_bg_ch(line);
        set_vec(above, pos.x, pos.y + CAM_PROBE_RISE, pos.z);
        line.set_obj_and_line(pos, above, 0);
        if (line.detect_clsn() != 0) {
            above = line.get_clsn_pos();
        }
        dBgCh_Gnd ground;
        prepare_bg_ch(ground);
        ground.set_obj_and_pos(above, 0);
        if (ground.detect_clsn() != 0) {
            pos.y = look_at_height + ground.clsn_y;
        }
        pos.y += scale_height_by_fov(0x3c286);
        {
            int difference;
            int base;
            int absDiff;
            base = lookAt.y;
            difference = pos.y - base;
            absDiff = (difference < 0) ? -difference : difference;
            if (absDiff > FX32_CONST(1000)) {
                if (difference < -FX32_CONST(1000))
                    difference = -FX32_CONST(1000);
                else if (difference > FX32_CONST(1000))
                    difference = FX32_CONST(1000);
                pos.y = base + difference;
            }
        }
        set_vec(m_look_at_offset, 0, scale_height_by_fov(m_mode->look_at_height), 0);
        update_angles();
        change_area(m_target_player->m_area_id);
    }
    m_flags |= CAM_FLAG_SNAP_POS;
}

void dCamera_c::set_look_at(const FxVec3& look_at_)
{
    lookAt = look_at_;
}

void dCamera_c::set_pos(const FxVec3& pos_)
{
    pos = pos_;
}

void dCamera_c::save_camera_state_before_talk()
{
    if (m_flags & CAM_FLAG_TALK_SAVED)
        return;
    saved_look_at = lookAt;
    saved_pos = pos;
    m_flags |= CAM_FLAG_TALK_SAVED;
}

void dCamera_c::restore_camera_state_after_talk()
{
    int look_done = camera_ease_out_toward(this, &lookAt, &saved_look_at);
    int pos_done = camera_ease_out_toward(this, &pos, &saved_pos);

    if (pos_done != 0 && look_done != 0) {
        m_flags &= ~CAM_FLAG_TALK_RESTORE;
    }

    m_angle_y = vec3_horz_angle(&lookAt, &pos);
    m_angle_x = vec3_vert_angle(&lookAt, &pos);
}

int dCamera_c::change_state(MachineState* state)
{
    if ((m_flags & CAM_FLAG_STATE_LOCKED) != 0)
        return 0;
    if (state != m_state) {
        if (m_state == &s_camera_inside_cannon_state) {
            end_cannon_view_wipe();
            update_target_pos();
        }
        m_state = state;
        m_turning_to_target = 0;
    }
    return enter_state();
}

void dCamera_c::set_mode(int index)
{
    m_mode = (CamMode*)(index * sizeof(CamMode) + (int)&s_camera_modes);
}

int dCamera_c::enter_state()
{
    CamPmfHost* host = (CamPmfHost*)this;
    if (host->flags & CAM_FLAG_TALK_SAVED) {
        unsigned int& flags = host->flags;
        flags &= ~CAM_FLAG_TALK_SAVED;
        flags |= CAM_FLAG_TALK_RESTORE;
    }
    cam_pmf* enter_pmf = host->pp;
    if (*enter_pmf == 0)
        return 1;
    return (host->**enter_pmf)();
}

int dCamera_c::update_state()
{
    CamPmfHost* host = (CamPmfHost*)this;
    int flags;
    int result;
    {
        CamMode* mode = m_mode;
        approach_linear2(m_fov_angle, mode->fov_angle, DEG(0.703125));
    }
    result = 1;
    flags = m_flags;
    if (flags & CAM_FLAG_SCRIPT_HOLD) {
        ;
    } else if (flags & CAM_FLAG_TALK_RESTORE) {
        restore_camera_state_after_talk();
    } else {
        MachineState* state = m_state;
        if (state->exec != 0)
            result = (host->*state->exec)();
    }
    return result;
}

void dCamera_c::set_rise_slope_flag(unsigned char player_id, int clps_behavior)
{
    if (player_id != g_local_player_id)
        return;

    if (clps_behavior == 0)
        m_flags |= CAM_FLAG_SLOPE_HIGH;
    else
        m_flags |= CAM_FLAG_SLOPE_LOW;
}

void dCamera_c::apply_rise_slope_flags(s32* min_rise, s32* max_rise)
{
    unsigned int v = m_flags;
    if (v & CAM_FLAG_SLOPE_LOW) {
        *min_rise = -FX32_CONST(0.1736);
        *max_rise = -FX32_CONST(0.1736);
        return;
    }
    if (v & CAM_FLAG_SLOPE_HIGH) {
        *min_rise = FX32_CONST(0.819);
        *max_rise = FX32_CONST(0.819);
    }
}

int dCamera_c::choose_area_mode(FxVec3* pos, int* view_arg, int* mode_arg, int* out_framed)
{
    void** out_view = (void**)view_arg;
    void** out_mode = (void**)mode_arg;
    FxVec3 above;
    int floorY;
    int area_type;
    int viewId;
    daPly_c* target;
    daPly_c* player;
    int ground_y;

    target = (daPly_c*)m_target_player;
    player = 0;
    if (IsPlayer(target)) {
        ground_y = target->m_ground_y;
        if (ground_y == CAM_HEIGHT_NONE)
            ground_y = target->m_pos.y;
        player = target;
    }

    if (player != 0 && g_current_sublevel != SUBLEVEL_RAINBOW_CRUISE) {
        area_type = player->m_floor_camera_behavior & CAM_BYTE_MASK;
        viewId = player->m_floor_view_id & CAM_BYTE_MASK;
        floorY = ground_y;
    } else {
        dBgCh_Lin line;
        prepare_bg_ch(line);
        set_vec(above, pos->x, pos->y + CAM_PROBE_RISE, pos->z);
        line.set_obj_and_line(*pos, above, 0);
        if (line.detect_clsn() != 0) {
            above = line.get_clsn_pos();
        }
        dBgCh_Gnd ground;
        prepare_bg_ch(ground);
        ground.set_obj_and_pos(above, 0);
        if (ground.detect_clsn() == 0) {
            floorY = pos->y;
            area_type = 0;
            viewId = VIEW_ID_NONE;
        } else {
            floorY = ground.clsn_y;
            area_type = ground.surface.clps.get_camera_behavior() & CAM_BYTE_MASK;
            viewId = ground.surface.clps.get_view_id() & CAM_BYTE_MASK;
        }
    }

    if (area_type == 0 || (m_flags & CAM_FLAG_KEEP_AREA) != 0) {
        if (m_mode->flags & CAMMODE_FLAG_USE_AREA) {
            if (m_area_mode)
                *out_mode = m_area_mode;
            if (m_view_obj)
                *out_view = m_view_obj;
        }
    } else {
        if (viewId != VIEW_ID_NONE)
            *out_view = get_view_obj(viewId);
        if (choose_mode_for_area_type(area_type, *out_view, pos, out_mode, out_framed) == 0) {
            if ((u32)m_mode <= (u32)&s_camera_mode_water_surface
                || *out_mode == &s_camera_mode_frame_target) {
                if (*out_view != 0 && ((CamViewObj*)*out_view)->type == VIEW_TYPE_PARALLEL_TRACKING)
                    *out_mode = &s_camera_mode_parallel_tracking;
            }
        } else if (viewId != VIEW_ID_NONE) {
            int type = ((CamViewObj*)*out_view)->type;
            if (type == VIEW_TYPE_FIXED) {
                *out_mode = &s_camera_mode_fixed;
                if (((CamViewObj*)*out_view)->p1 == 2) {
                    if (m_area_mode != *out_mode)
                        m_flags |= CAM_FLAG_SNAP_POS;
                }
                ground_y = floorY;
            } else if (type == VIEW_TYPE_PARALLEL_TRACKING) {
                *out_mode = &s_camera_mode_parallel_tracking;
            } else if ((m_mode->flags & CAMMODE_FLAG_KEEP_CHOSEN) == 0) {
                if (type == VIEW_TYPE_RADIAL) {
                    if (*out_mode == &s_camera_mode_frame_target && g_current_sublevel == SUBLEVEL_EX_MARIO) {
                        m_look_target_pos = m_target_pos;
                    }
                    *out_mode = &s_camera_mode_radial;
                } else if (type == VIEW_TYPE_RADIAL_FAR) {
                    *out_mode = &s_camera_mode_radial_far;
                } else if (type == VIEW_TYPE_SPIRAL_STAIRS) {
                    *out_mode = &s_camera_mode_spiral_stairs;
                }
            }
            m_flags &= ~CAM_FLAG_HOLD_MODE;
        }
        if (*out_mode != &s_camera_mode_climb_low)
            m_area_mode = (CamMode*)*out_mode;
        if (*out_mode != &s_camera_mode8_directions) {
            if (*out_view != 0 && ((CamViewObj*)*out_view)->type != VIEW_TYPE_8_DIRECTIONS)
                m_view_obj = *out_view;
        }
    }

    return ground_y;
}

int dCamera_c::choose_mode_for_area_type(
        int area_type, void* view_arg, FxVec3* pos, void** out_mode, int* out_framed
)
{
    CamViewObj* view = (CamViewObj*)view_arg;
    CamMode* mode = m_mode;
    FxVec3 to_focus;
    FxVec3 focus;
    int mode_flags = mode->flags;
    int locked;

    if ((mode_flags & CAMMODE_FLAG_NO_FRAMING) || (locked = m_flags & CAM_FLAG_HOLD_MODE) != 0)
        return 0;

    if (area_type == CAM_AREA_FRAME
        && (m_framed_actor != 0 || (view != 0 && view->type == VIEW_TYPE_FRAME_POINT))) {
        *out_framed = 1;
        if (m_framed_actor != 0) {
            m_look_target_pos = m_framed_actor->m_pos;
        } else {
            set_vec(m_look_target_pos, view->x << 12, view->y << 12, view->z << 12);
        }
        vec3_sub(&to_focus, &m_look_target_pos, pos);
        m_focus_dist = VEC_Mag(&to_focus) >> 1;
        signed char level = g_current_sublevel;
        int in_level2_d = level == SUBLEVEL_EX_MARIO;
        if (in_level2_d) {
            if (m_focus_dist < FX32_CONST(256))
                m_focus_dist = FX32_CONST(256);
            else if (m_focus_dist > FX32_CONST(384))
                m_focus_dist = FX32_CONST(384);
        } else if (m_focus_dist < FX32_CONST(384)) {
            m_focus_dist = FX32_CONST(384);
        }
        if (m_flags & CAM_FLAG_ZOOMED_OUT) {
            m_focus_dist = FX_MUL(m_focus_dist, CAM_FAR_SCALE);
        }
        if (level == SUBLEVEL_EX_LUIGI && m_focus_dist > FX32_CONST(192)) {
            vec3_mul_scalar_in_place(&to_focus, FX_Div(FX32_CONST(192), m_focus_dist << 1));
            vec3_add(&focus, pos, &to_focus);
            m_look_target_pos = focus;
            m_focus_dist = FX32_CONST(192);
        } else {
            VEC_Add(&m_look_target_pos, pos, &m_look_target_pos);
            vec3_asr_in_place(&m_look_target_pos, 1);
        }
        *out_mode = &s_camera_mode_frame_target;
        return in_level2_d;
    }

    if (mode_flags & CAMMODE_FLAG_KEEP_CHOSEN)
        return mode != &s_camera_mode_float;
    if (mode == &s_camera_mode_default) {
        if (locked)
            *out_mode = &s_camera_mode_hold;
        else if (area_type == CAM_AREA_DEFAULT)
            *out_mode = &s_camera_mode_default;
        else if (area_type == 6)
            *out_mode = &s_camera_mode_for_area6;
        else if (area_type == 0xa)
            *out_mode = &s_camera_mode_for_area_a;
        else if (area_type == 0xb)
            *out_mode = &s_camera_mode_for_area_b;
        else if (area_type == CAM_AREA_8_DIRECTIONS)
            *out_mode = &s_camera_mode8_directions;
        else if (area_type == 2)
            *out_mode = &s_camera_mode_for_area2;
    }
    return 1;
}

int dCamera_c::update_follow_look_at(FxVec3* target, int base_y, char* mode_arg, int speed)
{
    FxVec3 goal;
    FxVec3 to;
    FxVec3 from;
    FxVec3 above;
    FxVec3 delta;
    FxVec3 offset;
    int ground_y;
    int height;
    int horz_dist;
    CamMode* mode = (CamMode*)mode_arg;

    offset.z = scale_dist_by_fov(mode->look_at_dist);
    s_look_at_offset.z = offset.z;
    offset.x = s_look_at_offset.x;
    offset.y = s_look_at_offset.y;
    vec3_rotate_y_and_translate(&goal, target, m_target_player->m_angle.y, &offset);
    dBgCh_Lin line;
    set_vec(to, goal.x, goal.y + FX32_CONST(50), goal.z);
    set_vec(from, target->x, target->y + FX32_CONST(50), target->z);
    prepare_bg_ch(line);
    line.set_obj_and_line(from, to, 0);
    if (line.detect_clsn() != 0) {
        FxVec3 hit = line.get_clsn_pos();
        goal = hit;
    }
    set_vec(above, goal.x, goal.y + CAM_PROBE_RISE, goal.z);
    prepare_bg_ch(line);
    line.set_obj_and_line(goal, above, 0);
    if (line.detect_clsn() != 0) {
        FxVec3 hit = line.get_clsn_pos();
        above = hit;
    }
    dBgCh_Gnd ground;
    prepare_bg_ch(ground);
    ground.set_obj_and_pos(above, 0);
    ground_y = goal.y;
    if (ground.detect_clsn() != 0) {
        int rise;
        ground_y = ground.clsn_y;
        rise = ground_y - goal.y;
        if (rise > 0) {
            if (rise > FX32_CONST(48))
                rise = FX32_CONST(48);
            goal.y += rise;
        }
    }
    VEC_Subtract(&goal, target, &goal);
    height = mode->look_at_height;
    if (m_flags & CAM_FLAG_SLOPE_HIGH) {
        height = FX_MUL(height, FX32_CONST(3));
    }
    goal.y += scale_height_by_fov(height);
    horz_dist = vec3_horz_len(&goal);
    FxVec3 focus;
    vec3_mul_scalar(&focus, &m_look_target_pos, m_focus_blend);
    VEC_Add(&goal, &focus, &goal);
    if (m_flags & CAM_FLAG_SNAP_POS) {
        m_look_at_offset = goal;
    } else {
        int shrink = vec3_horz_len(&m_look_at_offset) - horz_dist;
        if (mode->flags & CAMMODE_FLAG_FIXED_RATE) {
            speed = FX32_CONST(16);
        } else if (shrink > 0) {
            speed += FX_MUL(shrink, FX32_CONST(0.25));
        }
        vec3_sub(&delta, &goal, &m_look_at_offset);
        horz_dist = vec3_horz_len(&delta);
        {
            int left = horz_dist;
            int frac;
            if (horz_dist != 0) {
                approach_asymptotic_min_step(
                        &left, 0, 0x100, FX_MUL(speed, FX32_CONST(0.375)), FX32_CONST(1)
                );
                frac = FX_Div(left, horz_dist);
                m_look_at_offset.x = goal.x - FX_MUL(delta.x, frac);
                m_look_at_offset.z = goal.z - FX_MUL(delta.z, frac);
            }
        }
        m_look_at_offset.y = goal.y - FX_MUL(goal.y - m_look_at_offset.y, FX32_CONST(0.96875));
        if (m_flags & CAM_FLAG_KEEP_AREA) {
            return ground_y;
        }
    }
    lookAt.x = target->x + m_look_at_offset.x;
    lookAt.z = target->z + m_look_at_offset.z;
    {
        int goal_y = target->y + m_look_at_offset.y;
        int climb = goal_y - lookAt.y;
        if (climb < (int)scale_height_by_fov(mode->follow_rise)) {
            approach_linear(lookAt.y, goal_y, FX32_CONST(100));
        } else {
            int drop = base_y - target->y;
            if (drop >= 0) {
                drop = 0;
            } else {
                int lim = scale_height_by_fov(-FX32_CONST(240.625));
                if (drop < lim)
                    drop = lim;
            }
            if (drop + climb > 0) {
                lookAt.y = goal_y - (climb - FX_MUL(drop + climb, FX32_CONST(0.375)));
            }
        }
    }
    return ground_y;
}

dActor_c* CutsceneScript::find_script_player(u32 character);
dActor_c* CutsceneScript::find_demo_actor(u32 create_param);

extern "C" s32 approach_angle(s16* cur, s32 target, s32 div, s32 band, s32 step);
extern "C" {
extern unsigned short dec_if_above0_short(unsigned short* p);
extern void matrix4_x3_from_translation(Mat4x3* m, int x, int y, int z);
extern void matrix4_x3_apply_in_place_to_rotation_x(Mat4x3* m, short angle);
extern void matrix4_x3_apply_in_place_to_rotation_y(Mat4x3* m, short angle);

extern int normalize_vec3_if_non_zero(FxVec3* v);
extern long long vec3_distance_squared(int* a, int* b);
}

extern void
evaluate_cubic_spline(FxVec3* output, s32 t, FxVec3* point0, FxVec3* point1, FxVec3* point2, FxVec3* point3);

extern void start_cannon_view_wipe(void);
extern int sound_play_if_not_active(int handle, int bank, int id, short arg);
extern void camera_approach_orbit_around_target(
        dCamera_c* cam,
        int dist_target,
        int dist_step,
        short vert_target,
        short vert_div,
        short horz_target,
        short horz_div
);
extern void star_dance_bound_yaw(dCamera_c* cam, short ang, int threshold);

extern dActor_c* g_star_markers[12];
extern Mat4x3 g_scratch_mtx;
extern u8 g_last_collected_star_id;

extern PadInputState g_controller_inputs[];
extern u8 g_game_mode;
extern int s_cam_rise_height_and_slope[2];
extern int s_cam_zoomed_out_rise_height_and_slope[2];
extern FxVec3 s_spiral_stairs_offset;
extern FxVec3 s_zoom_turn_offset;
extern FxVec3 s_talk_turn_offset;
extern FxVec3 s_look_at_exit_offset;
extern FxVec3 s_focus_player_pos_offset;
extern FxVec3 s_grand_star_start_look_at_offset;
extern FxVec3 s_grand_star_fly_look_at_goal;
extern int s_pause_view_bounds_bomb_hei[4];
extern int s_pause_view_bounds_water_city[4];
extern struct CamMode s_camera_mode_climb;
extern struct CamMode s_camera_mode_headstand;
extern struct CamMode s_camera_mode_slide;
extern struct CamMode s_camera_mode_zoom;
extern struct CamMode s_camera_mode_grab_bowser_tail_turn;
extern "C" void
vec3_f_set_dist_and_angle(FxVec3* res, const FxVec3* trans, int mag, short ang, short ang_y);
extern "C" void vec3_f_get_dist_and_angle(
        const FxVec3* v0, const FxVec3* v1, int* out_dist, short* out_vert_ang, short* out_horz_ang
);
void approach_vec3_f_asymptotic(FxVec3* self, const FxVec3* src, int step_x, int step_y, int step_z);

void dCamera_c::mode8_directions_camera(CamViewObj* view)
{
    s32 behind_held;
    s32 rise_slope;
    struct FxVec3 vsrc;
    struct FxVec3 vin;
    struct FxVec3 vout;
    s32* tbl;
    s32 height;

    m_flags |= CAM_FLAG_USER_TURN;

    behind_held = g_controller_inputs[g_active_player_slot].held & CAM_BUTTON_BEHIND;

    if (behind_held != 0 || m_recentering != 0) {
        if (g_controller_inputs[g_active_player_slot].pressed & CAM_BUTTON_BEHIND) {
            sound_play_bank2_2_d(NCS_SE_SYS_CAMERA_CHANGE);
        }
        if (behind_held != 0) {
            m_behind_angle_y = (m_target_player->m_angle.y + DEG(180));
        }
        m_recentering
                = (approach_angle(&m_eased_angle_y, m_behind_angle_y, 4, DEG(5.625), DEG(1.40625)) != 0);
        m_base_angle_offset = (m_eased_angle_y - m_base_angle_y);
        m_base_angle_offset = ((m_base_angle_offset + DEG(22.5)) & -DEG(45));
        m_flags |= CAM_FLAG_TURNING;
    } else {
        if (view != 0) {
            if (view->type == VIEW_TYPE_8_DIRECTIONS && view != m_view_obj) {
                m_base_angle_y = (view->angle_y + DEG(180));
                if (view->p1 == 0) {
                    m_eased_angle_y = m_base_angle_y;
                    m_flags |= CAM_FLAG_SNAP_POS;
                }
                m_base_angle_offset = 0;
                m_view_obj = view;
            }
        } else {
            m_view_obj = 0;
        }
        if (!(m_flags & CAM_FLAG_TURNING)) {
            s32 held;

            dec_if_above0_short(&m_state_timer);
            held = g_controller_inputs[g_active_player_slot].held & CAM_BUTTON_TURN;
            if (held != 0) {
                s32 pressed = g_controller_inputs[g_active_player_slot].pressed & CAM_BUTTON_TURN;
                if (pressed != 0) {
                    m_turn_buttons = pressed;
                } else if (!(m_turn_buttons & held)) {
                    pressed = held;
                    m_turn_buttons = held;
                }
                if (pressed != 0 || m_state_timer == 0) {
                    u32 dir = m_turn_buttons;
                    if (dir & CAM_BUTTON_TURN_LEFT) {
                        m_base_angle_offset -= DEG(45);
                        m_flags |= CAM_FLAG_TURN_LEFT;
                    } else if (dir & CAM_BUTTON_TURN_RIGHT) {
                        m_base_angle_offset += DEG(45);
                        m_flags |= CAM_FLAG_TURN_RIGHT;
                    }
                    m_state_timer = 20;
                }
            }
        }
        approach_linear(m_eased_angle_y, (m_base_angle_y + m_base_angle_offset), DEG(11.25));
    }

    tbl = (m_flags & CAM_FLAG_ZOOMED_OUT) ? s_cam_zoomed_out_rise_height_and_slope
                                          : s_cam_rise_height_and_slope;
    rise_slope = tbl[1];
    apply_rise_slope_flags(&rise_slope, &rise_slope);
    height = FX_MUL(tbl[0], rise_slope);
    vsrc.x = 0;
    vsrc.z = 0;
    vsrc.y = height;
    {
        s32 radius = tbl[0];
        vsrc.z = CoreLib::sqrt((s64)radius * radius - (s64)height * height);
    }
    set_vec(vin, m_target_pos.x, lookAt.y, m_target_pos.z);
    vec3_rotate_y_and_translate(&vout, &vin, m_eased_angle_y, &vsrc);
    if (m_flags & CAM_FLAG_SNAP_POS) {
        pos = vout;
    }
    approach_asymptotic_min_step(&pos.y, vout.y, 0x300, FX32_CONST(24), 0x100);
    vout.y = pos.y;
    if (approach_linear(pos, vout, behind_held != 0 ? FX32_CONST(192) : FX32_CONST(64)) != 0
        && behind_held == 0) {
        m_flags &= ~CAM_FLAG_TURNING;
    }
    m_angle_y = m_eased_angle_y;
}

void dCamera_c::update_radial_camera(CamViewObj* obj, int speed)
{
    FxVec3 v;
    s16 angle;
    u8 b0, b1;
    int step;
    int rate;

    set_vec(v, obj->x << 12, obj->y << 12, obj->z << 12);
    angle = vec3_horz_angle(&v, &lookAt);

    rate = 8;
    b0 = obj->type;
    if (b0 == 0) {
        b1 = obj->p1;
        if (b1 == CAM_VIEW_PARAM_NONE) {
            signed char zone = g_current_sublevel;
            if (zone != SUBLEVEL_HIGH_MT && zone != SUBLEVEL_SNOW_MT && zone != SUBLEVEL_DESERT_LAND) {
                dBgCh_Lin rc;
                FxVec3 line_b;
                prepare_bg_ch(rc);
                line_b.y = lookAt.y;
                line_b.x = v.x;
                line_b.z = v.z;
                rc.set_obj_and_line(lookAt, line_b, 0);
                if (rc.detect_clsn() != 0) {
                    FxVec3 normal;
                    s16 a2;
                    rc.surface.copy_normal_to(normal);
                    a2 = CoreLib::atan2(normal.x, normal.z);
                    if (angle_delta(a2, angle) < DEG(33.75))
                        angle = a2;
                }
            }
            step = DEG(45);
        } else {
            step = 0;
            rate = (g_current_sublevel == SUBLEVEL_EX_MARIO) ? 0x12 : 0xf;
        }
    } else {
        step = DEG(146.25);
    }

    {
        dActor_c* ptr = m_target_player;
        s16 target = ptr->m_angle.y;
        s16 difference = (angle - target);
        if (difference < 0) {
            angle -= step;
        } else {
            angle += step;
        }
    }

    {
        int fixmul = FX_MUL(speed, rate);
        approach_linear(m_angle_y, angle, fixmul);
    }
}

void dCamera_c::update_fixed_camera(CamViewObj* obj, int floorY)
{
    FxVec3 view_pos;
    FxVec3 v1;
    FxVec3 v2;
    FxVec3 v3;
    FxVec3 v4;
    int idx;
    FixedCameraLimit* e;
    int len;
    int limit;
    int scale;
    int c;
    int sum;

    idx = obj->p1;
    if (idx == CAM_VIEW_PARAM_NONE)
        idx = 0;

    e = &s_fixed_camera_limits[idx];
    set_vec(view_pos, obj->x << 12, obj->y << 12, obj->z << 12);

    dBgCh_Gnd ray;
    ray.set_obj_and_pos(view_pos, 0);
    if (ray.detect_clsn() != 0) {
        view_pos.y -= ray.clsn_y;
    }

    sum = floorY + view_pos.y;
    {
        int sz = m_target_pos.z;
        int sx = m_target_pos.x;
        int dz = sz - view_pos.z;
        int dx = sx - view_pos.x;
        int dy = sum - view_pos.y;
        v1.x = dx;
        v1.y = dy;
        v1.z = dz;
    }
    c = e->follow_ratio;
    v2.y = sum;
    v2.x = view_pos.x + FX_MUL(v1.x, c);
    v2.z = view_pos.z + FX_MUL(v1.z, c);

    len = VEC_Mag(&v1);
    if (len < FX32_CONST(544)) {
        v2.y += FX32_CONST(544) - len;
    }

    vec3_sub(&v3, &v2, &lookAt);
    v1 = v3;
    len = VEC_Mag(&v1);

    limit = e->max_dist;
    if (m_flags & CAM_FLAG_FIXED_LIMIT_BITS)
        limit = e->max_dist_alt;

    if (len > limit) {
        scale = FX_Div(limit, len);
        vec3_mul_scalar_in_place(&v1, scale);
        vec3_add(&v4, &lookAt, &v1);
        v2 = v4;
    }

    if (m_flags & CAM_FLAG_SNAP_POS) {
        pos = v2;
    } else {
        camera_ease_out_toward(this, &pos, &v2);
    }

    m_angle_y = vec3_horz_angle(&lookAt, &pos);
}

void dCamera_c::update_spiral_stairs_camera(CamViewObj* obj, int floorY)
{
    FxVec3 v0;
    FxVec3 rotated;
    short angle1;
    short angle2;
    int difference;
    short new_angle;
    FxVec3 pos;
    FxVec3 base;
    int dx, dz;
    int hit_y;
    int dist;
    int rem;
    int self_z;
    int self_x;

    set_vec(v0, obj->x << 12, obj->y << 12, obj->z << 12);

    angle1 = vec3_horz_angle(&m_target_pos, &v0);
    angle2 = vec3_horz_angle(&this->pos, &v0);
    difference = (short)(angle2 - angle1);
    if (difference < -DEG(90))
        difference = -DEG(90);
    else if (difference > DEG(90))
        difference = DEG(90);
    new_angle = (angle1 + difference);

    base = s_spiral_stairs_offset;
    vec3_rotate_y_and_translate(&rotated, &v0, new_angle, &base);
    rotated.y = floorY;

    self_z = lookAt.z;
    dz = rotated.z - self_z;
    self_x = lookAt.x;
    dx = rotated.x - self_x;
    pos.y = floorY + FX32_CONST(256);

    pos.x = self_x + FX_MUL(dx, FX32_CONST(0.7));
    pos.z = self_z + FX_MUL(dz, FX32_CONST(0.7));

    dBgCh_Gnd rg;
    prepare_bg_ch(rg);
    rg.set_obj_and_pos(pos, 0);
    if (rg.detect_clsn()) {
        hit_y = rg.clsn_y;
        rotated.y = hit_y;
        if (hit_y < floorY)
            rotated.y = floorY;
    }
    rotated.y = rotated.y + FX32_CONST(125);
    dist = vec3_horz_dist(&this->pos, &m_target_pos);
    rem = FX32_CONST(256) - dist;
    if (rem > 0)
        rotated.y += rem;
    if (m_flags & CAM_FLAG_SNAP_POS) {
        this->pos = rotated;
    } else {
        camera_ease_out_toward(this, &this->pos, &rotated);
    }

    m_angle_y = vec3_horz_angle(&lookAt, &this->pos);
}

void dCamera_c::update_parallel_tracking_camera(CamViewObj* obj, int floorY)
{
    PathRef path;
    struct FxVec3 node0;
    struct FxVec3 node1;
    struct FxVec3 dir;
    struct FxVec3 to_pos;
    struct FxVec3 to_target;
    struct FxVec3 cross1;
    struct FxVec3 side;
    int idx;
    int proj_side;
    int proj_dir;
    int difference;
    int max_delta;
    int neg_max;
    int clamped;
    int seg_len;
    struct FxVec3 node2;
    struct FxVec3 next_step;
    struct FxVec3 diff_back;
    int len_fwd;
    int len_back;
    struct FxVec3 diff_fwd2;
    struct FxVec3 prev_node;
    struct FxVec3 diff_prev;
    int len_a;
    int len_b;
    struct FxVec3 target_pos;
    struct FxVec3 far_point;
    struct FxVec3 diff_far;
    struct FxVec3 back;
    struct FxVec3 far_back;
    struct FxVec3 vec_fwd2;
    struct FxVec3 far_fwd2;
    struct FxVec3 far_prev;
    struct FxVec3 diff_far_prev;
    struct FxVec3 offset;
    int pull_factor;
    int side_scale;

    path.from_id(obj->p1);

    if (m_flags & CAM_FLAG_SNAP_POS) {
        m_path_node = 0;
    }
    idx = m_path_node + 1;

    path.get_node(node0, m_path_node);
    path.get_node(node1, idx);
    vec3_sub(&dir, &node1, &node0);
    seg_len = VEC_Mag(&dir);
    normalize_vec3_if_non_zero(&dir);

    vec3_sub(&to_pos, &lookAt, &node0);
    vec3_sub(&to_target, &pos, &node0);
    vec3_cross(&cross1, &to_pos, &dir);
    vec3_cross(&side, &dir, &cross1);
    normalize_vec3_if_non_zero(&side);

    proj_side = VEC_DotProduct(&to_pos, &side);
    proj_dir = VEC_DotProduct(&to_pos, &dir);
    difference = proj_dir - VEC_DotProduct(&to_target, &dir);

    if (path.get_param() == CAM_VIEW_PARAM_NONE) {
        max_delta = 0;
    } else {
        max_delta = path.get_param() << 12;
    }
    neg_max = -max_delta;
    if (difference < neg_max) {
        clamped = neg_max;
    } else {
        if (difference <= max_delta)
            max_delta = difference;
        clamped = max_delta;
    }
    proj_dir -= clamped;

    if (idx + 1 < (int)path.count_points()) {
        path.get_node(node2, idx + 1);
        vec3_sub(&next_step, &node2, &node1);
        vec3_mul_scalar_in_place(&next_step, FX_Div(FX32_CONST(400), VEC_Mag(&next_step)));
        vec3_add(&far_point, &node1, &next_step);
        vec3_sub(&diff_far, &far_point, &lookAt);
        next_step = diff_far;

        vec3_mul_scalar(&back, &dir, -FX32_CONST(400));
        vec3_add(&far_back, &node1, &back);
        vec3_sub(&diff_back, &far_back, &lookAt);

        len_back = VEC_Mag(&diff_back);
        len_fwd = VEC_Mag(&next_step);
        if (len_fwd < len_back) {
            m_path_node++;
        }
    } else if (path.is_looping() != 0) {
        if (proj_dir > seg_len)
            proj_dir = seg_len;
    }

    if (m_path_node != 0 && m_path_node != idx) {
        vec3_mul_scalar(&vec_fwd2, &dir, FX32_CONST(700));
        vec3_add(&far_fwd2, &node0, &vec_fwd2);
        vec3_sub(&diff_fwd2, &far_fwd2, &lookAt);

        path.get_node(prev_node, m_path_node - 1);
        vec3_sub(&diff_prev, &prev_node, &node0);
        vec3_mul_scalar_in_place(&diff_prev, FX_Div(FX32_CONST(400), VEC_Mag(&diff_prev)));
        vec3_add(&far_prev, &node0, &diff_prev);
        vec3_sub(&diff_far_prev, &far_prev, &lookAt);
        diff_prev = diff_far_prev;

        len_a = VEC_Mag(&diff_fwd2);
        len_b = VEC_Mag(&diff_prev);
        if (len_b < len_a) {
            m_path_node--;
        }
    } else if (path.is_looping() != 0) {
        if (proj_dir < 0)
            proj_dir = 0;
    }

    vec3_mul_scalar(&offset, &dir, proj_dir);
    vec3_add(&target_pos, &node0, &offset);

    if (path.get_pull_factor() == CAM_VIEW_PARAM_NONE) {
        pull_factor = 0;
    } else {
        pull_factor = path.get_pull_factor() << 4;
    }

    if (g_current_sublevel == SUBLEVEL_EX_LUIGI) {
        proj_side = proj_side - FX_MUL(m_focus_dist, FX32_CONST(5));
        if (proj_side < 0) {
            target_pos.y -= FX_MUL(proj_side, FX32_CONST(0.25));
            proj_side = 0;
        }
    } else {
        proj_side = FX_MUL(proj_side, pull_factor);
    }

    vec3_mul_scalar_in_place(&side, proj_side);
    VEC_Add(&target_pos, &side, &target_pos);

    if (m_flags & CAM_FLAG_SNAP_POS) {
        pos = target_pos;
    } else {
        camera_ease_out_toward(this, &pos, &target_pos);
    }

    m_angle_y = vec3_horz_angle(&lookAt, &pos);
}

void dCamera_c::calc_pause_view(FxVec3* v1, FxVec3* v2, short* output)
{
    FxVec3* f = (FxVec3*)m_fixed_view_pos;
    int* b;
    unsigned short ang;
    int y;
    int z;

    if (f == 0)
        return;

    b = 0;
    {
        signed char g = g_current_sublevel;
        if (g == SUBLEVEL_BOMBHEI_MAP) {
            b = s_pause_view_bounds_bomb_hei;
        } else if (g == SUBLEVEL_WATER_CITY) {
            if (m_target_pos.y < 0)
                return;
            b = s_pause_view_bounds_water_city;
        }
    }

    z = f->z;
    y = f->y;
    y = y + m_target_pos.y;
    v1->x = f->x;
    v1->y = y >> 1;
    v1->z = z;
    ang = vec3_horz_angle(v1, &m_target_pos);

    v2->y = m_target_pos.y + 0x8f7690;
    v2->x = m_target_pos.x + FX_MUL(FX_SinIdx(ang >> 4), 0x15a6f80);
    v2->z = m_target_pos.z + FX_MUL(FX_CosIdx(ang >> 4), 0x15a6f80);

    if (b != 0) {
        {
            int low_bound = b[1];
            int high_bound = b[0];
            int x = v2->x;
            if (x >= low_bound) {
                if (x <= high_bound)
                    high_bound = x;
                low_bound = high_bound;
            }
            v2->x = low_bound;
        }
        {
            int low_bound = b[3];
            int high_bound = b[2];
            int x = v2->z;
            if (x >= low_bound) {
                if (x <= high_bound)
                    high_bound = x;
                low_bound = high_bound;
            }
            v2->z = low_bound;
        }
    }

    *output = 0xe38;
    g_clipper.set_projection(m_aspect, *output, m_near, m_far);
    m_flags &= ~CAM_FLAG_UNDERWATER;
}

int dCamera_c::default_state_init()
{
    m_mode = &s_camera_mode_default;
    return 1;
}

static inline int check_mode(void)
{
    return g_game_mode == 1;
}

static inline s32 collision_ceiling(dBgCh_Lin& line, s32 floorHeight)
{
    FxVec3 pos = line.get_clsn_pos();
    s32 height = pos.y - FX32_CONST(128);
    if (height < floorHeight)
        height = floorHeight;
    return height;
}

static inline void set_collision_position(dCamera_c* cam, dBgCh_Lin& line)
{
    cam->m_wall_pos = line.get_clsn_pos();
}

static inline void move_camera_position(dCamera_c* cam, const FxVec3& offset)
{
    FxVec3 pos;
    vec3_add(&pos, &cam->lookAt, &offset);
    cam->pos = pos;
}

static inline s32 limit_camera_ceiling(dBgCh_Lin& line, FxVec3& endpoint, s32 ceiling)
{
    FxVec3 pos = line.get_clsn_pos();
    endpoint.y = pos.y;
    if (ceiling > pos.y - FX32_CONST(128))
        ceiling = pos.y - FX32_CONST(128);
    return ceiling;
}

static inline s32 limit_midpoint_ceiling(dBgCh_Lin& line, FxVec3& endpoint, s32 ceiling)
{
    FxVec3 pos = line.get_clsn_pos();
    endpoint.y = pos.y - FX32_CONST(128);
    if (ceiling > endpoint.y)
        ceiling = endpoint.y;
    return ceiling;
}

s32 dCamera_c::update_default_camera()
{
    static s32 s_prev_turn_input;
    s32 look_at_ground_y;
    s32 near_dist;
    s32 far_dist;
    s32 min_y;
    s32 prev_dist;
    u16 pitch;
    struct CamMode* mode;
    CamViewObj* view;
    s32 framing;
    s32 dist;
    s32 min_rise;
    s32 max_rise;
    struct FxVec3 target_move;
    struct FxVec3 offset;
    s32 move_dist;
    s32 area_result;
    s32 sb;
    s32 goal_dist;
    s16 sba;
    s32 pos_dist;
    s32 fp;
    u32 goal_y;
    struct CamMode* m;
    s32 t0;
    s32 turn_input;
    s16 difference;
    s32 ceil;

    if (m_target_player == 0) {
        m_angle_y = vec3_horz_angle(&lookAt, &pos);
    } else {
        mode = (m_flags & CAM_FLAG_HOLD_MODE) ? &s_camera_mode_hold : m_mode;
        vec3_sub(&target_move, &m_target_player->m_pos, &m_target_pos);
        m_target_pos = m_target_player->m_pos;
        move_dist = vec3_horz_len(&target_move);
        view = 0;
        framing = 0;
        if (m_focus_actor != 0) {
            framing = 1;
            m_framed_actor = 0;
            m_look_target_pos = m_focus_actor->m_pos;
            m_focus_dist = CAM_FRAMING_DIST;
        }
        area_result = choose_area_mode(&m_target_pos, (int*)&view, (int*)&mode, &framing);
        goal_dist = 0;
        if (framing != 0) {
            goal_dist = FX32_ONE;
            VEC_Subtract(&m_look_target_pos, &m_target_pos, &m_look_target_pos);
        }
        approach_asymptotic_min_step(&m_focus_blend, goal_dist, 0x100, 0x80, 0x10);

        fp = mode->flags;
        goal_dist = mode->min_dist;
        pos_dist = mode->pos_dist;
        if ((fp & 1) == 0 && (m_flags & CAM_FLAG_ZOOMED_OUT) != 0) {
            goal_dist = FX_MUL(goal_dist, CAM_FAR_SCALE);
            pos_dist = FX_MUL(pos_dist, CAM_FAR_SCALE);
        }
        if (check_mode() && (fp & CAMMODE_FLAG_STAR_ZOOM) != 0 && is_target_near_star_marker() != 0) {
            goal_dist = FX_MUL(goal_dist, CAM_STAR_ZOOM_SCALE);
            pos_dist = FX_MUL(pos_dist, CAM_STAR_ZOOM_SCALE);
        }
        if (m_flags & CAMERA_FLAG_MEGA) {
            goal_dist = FX_MUL(goal_dist, CAM_FAR_SCALE);
            pos_dist = FX_MUL(pos_dist, CAM_FAR_SCALE);
        }

        t0 = m_focus_dist - goal_dist;
        fp = scale_dist_by_fov(goal_dist + FX_MUL(t0, m_focus_blend));
        if (framing != 0) {
            goal_dist = fp;
        } else {
            if (pos_dist < 0)
                pos_dist = -pos_dist;
            goal_dist = scale_dist_by_fov(pos_dist);
        }
        look_at_ground_y = update_follow_look_at(&m_target_pos, area_result, (char*)mode, move_dist);
        turn_input
                = g_controller_inputs[g_active_player_slot].pressed & (CAM_BUTTON_BEHIND | CAM_BUTTON_TURN);
        if (m_focus_actor != 0) {
            m_angle_y = vec3_horz_angle(&lookAt, &pos);
        } else if (mode == &s_camera_mode8_directions) {
            mode8_directions_camera(view);
            turn_input = 0;
        } else if (mode == &s_camera_mode_fixed) {
            update_fixed_camera(view, area_result);
        } else if ((m_flags & CAM_FLAG_KEEP_AREA) == 0) {
            if (mode == &s_camera_mode_spiral_stairs) {
                update_spiral_stairs_camera(view, area_result);
            } else if (mode == &s_camera_mode_parallel_tracking) {
                update_parallel_tracking_camera(view, area_result);
            } else {
                m_flags |= CAM_FLAG_USER_TURN;
                near_dist = scale_dist_by_fov(mode->near_dist);
                far_dist = scale_dist_by_fov(mode->far_dist);
                if (view != 0 && view->type == VIEW_TYPE_8_DIRECTIONS) {
                    if (view->p1 == 0) {
                        set_vec(pos, view->x << 12, view->y << 12, view->z << 12);
                    } else {
                        s16 a = (view->angle_y + DEG(180));
                        if (m_target_angle_y != a) {
                            m_target_angle_y = a;
                            m_turning_to_target = 1;
                        }
                    }
                } else {
                    if (m_turning_to_target == 0) {
                        m_target_angle_y += DEG(180);
                    }
                }
                vec3_sub(&offset, &pos, &lookAt);
                dist = VEC_Mag(&offset);
                {
                    min_y = CAM_HEIGHT_NONE;
                    FxVec3 probe(m_target_pos.x, m_target_pos.y + FX32_CONST(1000), m_target_pos.z);
                    FxVec3 wall_from;
                    FxVec3 wall_normal;
                    ceil = CAM_CEIL_NONE;
                    sb = m_target_pos.y + CAM_TARGET_HEAD;
                    {
                        dBgCh_Lin line;
                        prepare_bg_ch(line);
                        line.set_obj_and_line(m_target_pos, probe, 0);
                        if (line.detect_clsn() != 0) {
                            ceil = collision_ceiling(line, sb);
                        }
                        if ((m_flags & CAM_FLAG_HOLD_MODE) == 0
                            && (mode->flags & CAMMODE_FLAG_WALL_CHECK) != 0) {
                            set_vec(wall_from, m_target_pos.x, sb, m_target_pos.z);
                            if (sb <= ceil) {
                                line.set_obj_and_line(wall_from, pos, 0);
                                if (line.detect_clsn() != 0) {
                                    line.surface.copy_normal_to(wall_normal);
                                    set_collision_position(this, line);
                                    m_wall_normal = wall_normal;
                                    t0 = wall_normal.y;
                                    if (t0 < 0)
                                        t0 = -t0;
                                    if (t0 > CAM_WALL_MAX_NORMAL_Y) {
                                        m_flags |= (CAM_FLAG_WALL_REVERSE | CAM_FLAG_WALL_STEEP);
                                    } else {
                                        FxVec3 wall_hit = line.get_clsn_pos();
                                        sba = CoreLib::atan2(wall_normal.x, wall_normal.z) + DEG(180);
                                        difference = sba - m_angle_y;
                                        sba += (difference < 0) ? DEG(90) : -DEG(90);
                                        if (m_turning_to_target != 0) {
                                            if (angle_delta(sba, m_target_angle_y) >= DEG(90))
                                                sba = m_target_angle_y;
                                        }
                                        m_target_angle_y = sba;
                                        m_turning_to_target = 1;
                                        t0 = (s16)(m_angle_y - m_target_angle_y);
                                        if (turn_input & CAM_BUTTON_TURN_LEFT)
                                            t0 = (s16)(-t0);
                                        if (t0 > 0)
                                            turn_input = 0;
                                        m_flags |= CAM_FLAG_WALL_HIT;
                                    }
                                }
                            }
                        }
                        FxVec3 mid;
                        FxVec3 mid_above;
                        if (turn_input != 0) {
                            if (turn_input & CAM_BUTTON_BEHIND)
                                sound_play_bank2_2_d(NCS_SE_SYS_CAMERA_CHANGE);
                            m_turning_to_target = 0;
                        } else {
                            if (m_turning_to_target == 0) {
                                turn_input = g_controller_inputs[g_active_player_slot].held
                                        & (CAM_BUTTON_BEHIND | CAM_BUTTON_TURN);
                            }
                        }
                        if (m_flags & CAM_FLAG_HOLD_MODE) {
                            if (dist > (s32)scale_dist_by_fov(CAM_FRAMING_DIST))
                                m_flags &= ~CAM_FLAG_HOLD_MODE;
                        }

                        if (turn_input != 0 || m_recentering != 0 || m_turning_to_target != 0
                            || move_dist <= near_dist || (sb = dist) < fp || sb <= far_dist) {
                            sb = m_angle_y;
                            m_angle_y = vec3_horz_angle(&lookAt, &pos);
                            if (turn_input != 0 || m_recentering != 0) {
                                if ((turn_input & CAM_BUTTON_BEHIND) || m_recentering != 0) {
                                    if (turn_input != 0) {
                                        m_behind_angle_y = m_target_player->m_angle.y + DEG(180);
                                    }
                                    m_recentering
                                            = approach_angle(
                                                      &m_angle_y, m_behind_angle_y, 4, DEG(11.25), DEG(5.625)
                                              )
                                            != 0;
                                    if (m_recentering != 0)
                                        m_flags |= CAM_FLAG_TURNING;
                                } else {
                                    if (turn_input & CAM_BUTTON_TURN_LEFT) {
                                        m_angle_y -= DEG(5.625);
                                        m_flags |= CAM_FLAG_TURN_LEFT;
                                    } else {
                                        m_angle_y += DEG(5.625);
                                        m_flags |= CAM_FLAG_TURN_RIGHT;
                                    }
                                }
                                turn_input = 0;
                            } else if (m_turning_to_target != 0) {
                                if (approach_angle(
                                            &m_angle_y, m_target_angle_y, 0x10, DEG(2.8125), DEG(1.40625)
                                    )
                                    == 0)
                                    m_turning_to_target = 0;
                            } else {
                                m = mode;
                                if (m == &s_camera_mode_radial || m == &s_camera_mode_radial_far) {
                                    update_radial_camera(view, move_dist);
                                } else if (framing == 0) {
                                    if (m == &s_camera_mode_slide)
                                        t0 = m_target_player->m_prev_angle.y;
                                    else
                                        t0 = m_target_player->m_angle.y;
                                    t0 = (s16)(t0 + DEG(180));
                                    if (m == &s_camera_mode_grab_bowser_tail_turn) {
                                        m_angle_y = t0 + m_base_angle_offset;
                                    } else if (dist <= far_dist) {
                                        approach_angle(&m_angle_y, t0, 0x14, DEG(8.4375), 0x28);
                                    } else if (m->flags & CAMMODE_FLAG_KEEP_YAW) {
                                        m_angle_y = sb;
                                    } else if (move_dist <= near_dist) {
                                        approach_angle(&m_angle_y, t0, 0x14, DEG(0.55), 0x28);
                                    }
                                }
                            }

                            prev_dist = dist;
                            if (dist > goal_dist) {
                                if (move_dist != 0 && mode == s_camera_modes) {
                                    sb = CoreLib::atan2(target_move.y, vec3_horz_len(&target_move));
                                    if (sb < -CAM_PITCH_LIMIT)
                                        sb = -CAM_PITCH_LIMIT;
                                    else if (sb > CAM_PITCH_LIMIT)
                                        sb = CAM_PITCH_LIMIT;
                                    fp = vec3_horz_len(&offset);
                                    pitch = CoreLib::atan2(-offset.y, fp);
                                    approach_angle((s16*)&pitch, sb, 0x20, DEG(11.25), 0);
                                    offset.y = FX_MUL(dist, -FX_SinIdx(pitch >> 4));
                                    t0 = FX_Div(FX_MUL(dist, FX_CosIdx(pitch >> 4)), fp);
                                    offset.x = FX_MUL(offset.x, t0);
                                    offset.z = FX_MUL(offset.z, t0);
                                }
                                approach_asymptotic_min_step(
                                        &dist,
                                        goal_dist,
                                        FX32_CONST(0.25),
                                        move_dist + FX32_CONST(32),
                                        CAM_DIST_MIN_STEP
                                );
                                vec3_mul_scalar_in_place(&offset, FX_Div(dist, prev_dist));
                            } else if (dist < fp) {
                                approach_asymptotic_min_step(
                                        &dist,
                                        fp,
                                        FX32_CONST(0.25),
                                        move_dist + FX32_CONST(32),
                                        CAM_DIST_MIN_STEP
                                );
                                {
                                    s64 distance_sq = dist;
                                    distance_sq *= dist;
                                    distance_sq -= (s64)offset.y * offset.y;
                                    move_dist = CoreLib::sqrt(distance_sq);
                                }
                                t0 = FX_Div(move_dist, vec3_horz_len(&offset));
                                offset.x = FX_MUL(offset.x, t0);
                                offset.z = FX_MUL(offset.z, t0);
                                m_input_yaw_lag -= m_angle_y - sb;
                            }
                            t0 = vec3_horz_len(&offset);
                            if (t0 < FX32_CONST(1))
                                t0 = FX32_CONST(1);
                            offset.z = t0;
                            offset.x = 0;
                            vec3_rotate_y_and_translate(&pos, &lookAt, m_angle_y, &offset);
                        } else {
                            if (sb > goal_dist) {
                                approach_asymptotic_min_step(
                                        &dist,
                                        goal_dist,
                                        FX32_CONST(0.25),
                                        move_dist + FX32_CONST(32),
                                        CAM_DIST_MIN_STEP
                                );
                                vec3_mul_scalar_in_place(&offset, FX_Div(dist, sb));
                                move_camera_position(this, offset);
                            }
                        }
                        if (keep_pos_out_of_walls() != 0) {
                            if (m_flags & CAM_FLAG_TURNING) {
                                turn_input = 1;
                                m_flags &= ~CAM_FLAG_TURNING;
                            }
                        }
                        set_vec(probe, pos.x, pos.y + CAM_PROBE_RISE, pos.z);
                        line.set_obj_and_line(pos, probe, 0);
                        if (line.detect_clsn() != 0) {
                            ceil = limit_camera_ceiling(line, probe, ceil);
                        }
                        vec3_add(&mid, &pos, &lookAt);
                        vec3_asr_in_place(&mid, 1);
                        set_vec(mid_above, mid.x, mid.y + CAM_PROBE_RISE, mid.z);
                        line.set_obj_and_line(mid, mid_above, 0);
                        if (line.detect_clsn() != 0) {
                            ceil = limit_midpoint_ceiling(line, mid_above, ceil);
                        }
                        s32 y = m_target_pos.y;
                        dBgCh_Gnd ground;
                        ground.m_probe_height = FX32_CONST(1500);
                        prepare_bg_ch(ground);
                        ground.set_obj_and_pos(probe, 0);
                        if (mode > s_camera_modes)
                            ground.start_detecting_water();
                        sb = (ground.detect_clsn() != 0) ? ground.clsn_y : y;
                        if (mode == &s_camera_mode_water_surface) {
                            if (sb < g_water_height)
                                sb = g_water_height;
                            goal_y = sb + FX32_CONST(100);
                        } else {
                            goal_y = sb;
                            if (sb < area_result)
                                goal_y = area_result;
                            goal_y = goal_y
                                    + scale_height_by_fov(
                                             (area_result - look_at_ground_y)
                                             + ((m_flags & CAM_FLAG_ZOOMED_OUT) ? FX32_CONST(488)
                                                                                : FX32_CONST(312))
                                    );
                            if (mode->flags & CAMMODE_FLAG_KEEP_HEIGHT) {
                                if (pos.y > (s32)goal_y)
                                    goal_y = pos.y;
                            }
                            min_rise = mode->min_rise_slope;
                            max_rise = mode->max_rise_slope;
                            apply_rise_slope_flags(&min_rise, &max_rise);
                            offset.y = goal_y - lookAt.y;
                            if (mode == &s_camera_mode_float && target_move.y < 0)
                                t0 = 0xa49;
                            else
                                t0 = min_rise;
                            area_result = FX_MUL(dist, t0);
                            t0 = FX_MUL(dist, max_rise);
                            if (offset.y < area_result)
                                goal_y = lookAt.y + area_result;
                            else if (offset.y > t0)
                                goal_y = lookAt.y + t0;
                            if (g_current_sublevel == SUBLEVEL_KOOPA2_BOSS) {
                                if (pos.y < sb + CAM_MIN_ABOVE_TARGET)
                                    pos.y = sb + CAM_MIN_ABOVE_TARGET;
                            }
                            if (ceil < sb + CAM_MIN_ABOVE_TARGET)
                                ceil = probe.y;
                            if (sb + CAM_MIN_ABOVE_TARGET > (s32)CAM_HEIGHT_NONE)
                                min_y = sb + CAM_MIN_ABOVE_TARGET;
                        }
                        if (mode != &s_camera_mode_climb_low && mode != &s_camera_mode_climb
                            && mode != &s_camera_mode_headstand) {
                            if ((s32)goal_y < min_y)
                                goal_y = min_y;
                            else if ((s32)goal_y > ceil)
                                goal_y = ceil;
                        }
                        approach_asymptotic_min_step(&pos.y, goal_y, 0x300, FX32_CONST(20), 0x100);
                        m_angle_y = vec3_horz_angle(&lookAt, &pos);
                    }
                }
            }
        }
        if (turn_input != 0) {
            if (s_prev_turn_input == 0)
                sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
            s_prev_turn_input = turn_input;
        } else {
            s_prev_turn_input = 0;
            if (m_flags & CAM_FLAG_TURNING) {
                m_turn_sound
                        = sound_play_if_not_active(m_turn_sound, NCS_SEQARC_SYSTEM, NCS_SE_SYS_CAMERA_LV, 0);
            }
        }
    }
    m_angle_x = vec3_vert_angle(&lookAt, &pos);
    return 1;
}

int dCamera_c::water_surface_state_init()
{
    set_mode(CAM_MODE_WATER_SURFACE);
    return 1;
}

int dCamera_c::underwater_state_init()
{
    this->set_mode(CAM_MODE_UNDERWATER);
    return 1;
}

int dCamera_c::fly_state_init()
{
    this->set_mode(CAM_MODE_FLY);
    return 1;
}

int dCamera_c::carried_state_init()
{
    this->set_mode(CAM_MODE_CARRIED);
    return 1;
}

int dCamera_c::spin_state_init()
{
    this->set_mode(CAM_MODE_SPIN);
    return 1;
}

int dCamera_c::float_state_init()
{
    this->set_mode(CAM_MODE_FLOAT);
    return 1;
}

int dCamera_c::climb_state_init()
{
    this->set_mode(CAM_MODE_CLIMB);
    return 1;
}

int dCamera_c::slide_state_init()
{
    this->set_mode(CAM_MODE_SLIDE);
    return 1;
}

int dCamera_c::camera_zoom_state_init()
{
    m_mode = &s_camera_mode_zoom;
    m_turning_to_target = 1;
    m_target_angle_y = m_target_player->m_angle.y + DEG(180);
    m_flags &= ~CAM_FLAG_HOLD_MODE;
    return 1;
}

int dCamera_c::camera_zoom_state_main()
{
    FxVec3 look_at_goal;
    FxVec3 delta;
    FxVec3 src;

    src = s_zoom_turn_offset;

    vec3_rotate_y_and_translate(
            &look_at_goal, &this->m_target_player->m_pos, this->m_target_player->m_angle.y, &src
    );

    if (this->m_turning_to_target != 0) {
        int arrived;

        vec3_sub(&delta, &this->m_target_player->m_pos, &this->m_target_pos);
        VEC_Add(&this->lookAt, &delta, &this->lookAt);
        VEC_Add(&this->pos, &delta, &this->pos);

        this->m_target_pos = this->m_target_player->m_pos;

        arrived = this->approach_look_at_and_angles(&look_at_goal, this->m_target_angle_y, 0);
        if (arrived != 0)
            this->m_turning_to_target = 0;

        this->m_look_at_offset.x = 0;
        this->m_look_at_offset.z = 0;
    } else {
        s16 new_angle;
        s16 yaw_input, pitch_input;
        s16 excess;
        int yaw_delta;
        int clamped;
        s16 pitch;

        new_angle = this->m_target_player->m_angle.y + DEG(180);
        this->m_angle_y += new_angle - this->m_target_angle_y;
        this->m_target_angle_y = new_angle;

        this->lookAt = look_at_goal;

        yaw_input = g_controller_inputs[g_active_player_slot].nx;
        this->m_angle_y -= FX_MUL(yaw_input, CAM_STICK_TURN_SCALE);

        yaw_delta = (s16)(this->m_angle_y - new_angle);
        if (yaw_delta < -DEG(45)) {
            clamped = -DEG(45);
        } else {
            if (yaw_delta > DEG(45)) {
                clamped = DEG(45);
            } else {
                clamped = yaw_delta;
            }
        }
        excess = yaw_delta - clamped;

        this->m_target_player->m_angle.y += excess;
        this->m_target_angle_y += excess;

        pitch_input = g_controller_inputs[g_active_player_slot].ny;
        this->m_angle_x += FX_MUL(pitch_input, CAM_STICK_TURN_SCALE);

        pitch = this->m_angle_x;
        if (pitch < -CAM_LOOK_PITCH_MAX) {
            pitch = -CAM_LOOK_PITCH_MAX;
        } else if (pitch > CAM_LOOK_PITCH_MAX) {
            pitch = CAM_LOOK_PITCH_MAX;
        }
        this->m_angle_x = pitch;
    }

    this->approach_dist(this->scale_dist_by_fov(FX32_CONST(72)));
    this->m_flags |= CAM_FLAG_WALL_REVERSE;
    this->clamp_pos_above_target();

    return 1;
}

int dCamera_c::talk_state_init()
{
    save_camera_state_before_talk();
    return camera_zoom_state_init();
}

int dCamera_c::talk_state_main()
{
    if (m_turning_to_target != 0) {
        FxVec3 goal;
        FxVec3 offset = s_talk_turn_offset;

        vec3_rotate_y_and_translate(&goal, &m_target_player->m_pos, m_target_player->m_angle.y, &offset);

        if (approach_look_at_and_angles(&goal, m_target_angle_y, 0) != 0) {
            m_turning_to_target = 0;
        }
    } else {
        s16 t1 = g_controller_inputs[g_active_player_slot].nx;
        int scaled1 = FX_MUL(t1, CAM_STICK_TURN_SCALE);

        m_angle_y -= scaled1;

        {
            s16 target_yaw = m_target_angle_y;
            s16 difference = (m_angle_y - target_yaw);
            if (difference < -DEG(112.5))
                difference = -DEG(112.5);
            else if (difference > DEG(112.5))
                difference = DEG(112.5);
            m_angle_y = (target_yaw + difference);
        }

        {
            s16 t2 = g_controller_inputs[g_active_player_slot].ny;
            int scaled2 = FX_MUL(t2, CAM_STICK_TURN_SCALE);
            m_angle_x += scaled2;
        }

        {
            s16 clamped = m_angle_x;
            if (clamped < -CAM_LOOK_PITCH_MAX)
                clamped = -CAM_LOOK_PITCH_MAX;
            else if (clamped > CAM_LOOK_PITCH_MAX)
                clamped = CAM_LOOK_PITCH_MAX;
            m_angle_x = clamped;
        }
    }

    {
        unsigned int dist = scale_dist_by_fov(FX32_CONST(72));
        approach_dist(dist);
    }
    clamp_pos_above_target();
    return 1;
}

int dCamera_c::no_control_state_init()
{
    this->set_mode(CAM_MODE_NO_CONTROL);
    this->m_state_timer = 28;
    return 1;
}

void dCamera_c::no_control_state_main()
{
    if (dec_if_above0_short(&this->m_state_timer) == 0) {
        this->set_mode(CAM_MODE_NO_CONTROL_END);
    }
    this->update_default_camera();
}

int dCamera_c::enter_cannon_state_init()
{
    this->set_mode(CAM_MODE_ENTER_CANNON);
    return 1;
}

int dCamera_c::inside_cannon_state_init()
{
    this->set_mode(CAM_MODE_INSIDE_CANNON);
    this->pos = this->m_target_player->m_pos;
    this->m_behind_angle_y = this->m_target_player->m_angle.y + DEG(180);
    this->m_angle_y = this->m_behind_angle_y;
    this->m_target_angle_y = 0;
    this->m_angle_x = this->m_target_player->m_angle.x;
    this->m_input_scale = 0;
    return 1;
}

int dCamera_c::inside_cannon_state_main()
{
    FxVec3 v;
    int step;
    short prev_target_yaw, prev_pitch;

    start_cannon_view_wipe();
    this->update_input_scale();

    if (g_controller_inputs[g_active_player_slot].mag != 0) {
        step = (g_controller_inputs[g_active_player_slot].mode == CONTROLLER_MODE_DUAL_HAND)
                ? CAM_STICK_TURN_SCALE_DUAL_HAND
                : CAM_STICK_TURN_SCALE;
        prev_target_yaw = this->m_target_angle_y;
        {
            int a = this->get_scaled_input_x();
            this->m_target_angle_y -= FX_MUL(step, a);
        }
        {
            int angle = this->m_target_angle_y;
            if (angle < -DEG(90))
                angle = -DEG(90);
            else if (angle > DEG(90))
                angle = DEG(90);
            this->m_target_angle_y = angle;
        }
        this->m_angle_y = this->m_behind_angle_y + this->m_target_angle_y;
        prev_pitch = this->m_angle_x;
        this->m_angle_x += FX_MUL(step, this->get_scaled_input_y());
        {
            int angle = this->m_angle_x;
            if (angle < 0)
                angle = 0;
            else if (angle > DEG(79.997))
                angle = DEG(79.997);
            this->m_angle_x = angle;
        }
        if (this->m_target_angle_y != prev_target_yaw || this->m_angle_x != prev_pitch) {
            this->m_turn_sound
                    = sound_play_if_not_active(this->m_turn_sound, NCS_SEQARC_SCENE, NCS_SE_SCL_THO_AIM, 0);
        }
    }

    set_vec(v, 0, 0, -FX32_CONST(640));
    matrix4_x3_from_translation(&g_scratch_mtx, this->pos.x, this->pos.y, this->pos.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, this->m_angle_y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, this->m_angle_x);
    MTX_MultVec43(&v, &g_scratch_mtx, &this->lookAt);
    this->m_target_player->m_angle.y = this->m_angle_y - DEG(180);
    return 1;
}

int dCamera_c::look_at_exit_state_init()
{
    this->set_mode(CAM_MODE_LOOK_AT_EXIT);
    return 1;
}

int dCamera_c::look_at_exit_state_main()
{
    this->approach_look_at_and_angles(&this->m_look_target_pos, this->m_target_angle_y, 0);

    FxVec3 goal;
    FxVec3 offset = s_look_at_exit_offset;

    vec3_rotate_y_and_translate(&goal, this->m_look_target, this->m_target_angle_y, &offset);

    approach_linear(this->m_look_target_pos, goal, FX32_CONST(8));

    this->approach_dist(FX32_CONST(768.0));

    return 1;
}

int dCamera_c::focus_player_state_init()
{
    this->set_mode(CAM_MODE_FOCUS_PLAYER);
    FxVec3 offset = s_focus_player_pos_offset;
    vec3_rotate_y_and_translate(&this->pos, &this->m_target_pos, this->m_target_player->m_angle.y, &offset);
    return 1;
}

void dCamera_c::focus_player_state_main()
{
    this->m_focus_actor = this->m_target_player;
    this->m_flags |= CAM_FLAG_SNAP_POS;
    this->update_default_camera();
}

int dCamera_c::reset_path_progress()
{
    this->m_path_index = 0;
    this->m_path_progress = 0;
    return 1;
}

int dCamera_c::move_along_paths()
{
    int ok = 1;
    CameraSpline* pos_path = this->m_pos_path;

    if (pos_path != 0) {
        ok = move_point_along_spline(&this->pos, &this->m_path_index, &this->m_path_progress, pos_path);
    }

    CameraSpline* look_at_path = this->m_look_at_path;
    if (look_at_path != 0) {
        if (move_point_along_spline(&this->lookAt, &this->m_path_index, &this->m_path_progress, look_at_path)
            == 0) {
            ok = 0;
        }
    }

    this->m_angle_y = vec3_horz_angle(&this->lookAt, &this->pos);
    this->m_angle_x = vec3_vert_angle(&this->lookAt, &this->pos);

    this->update_target_pos();
    return ok;
}

unsigned int dCamera_c::scale_dist_by_fov(int x)
{
    long long prod = x * (long long)m_inv_sin_fov;
    long long sum = prod + CAM_FX_ROUND;
    unsigned int low_bound = sum;
    unsigned int high_bound = (sum >> 32);
    return (low_bound >> 12) | (high_bound << 20);
}

unsigned int dCamera_c::scale_height_by_fov(int a)
{
    unsigned long long prod = a * (unsigned long long)m_inv_cos_fov;
    unsigned long long sum = prod + CAM_FX_ROUND;
    unsigned int low_bound = sum;
    unsigned int high_bound = (sum >> 32);
    return (low_bound >> 12) | (high_bound << 20);
}

int dCamera_c::is_target_near_star_marker()
{
    int i;
    for (i = 0; i < CAM_NUM_STAR_MARKERS; i++) {
        dActor_c* marker = g_star_markers[i];
        if (marker != 0) {
            if (vec3_distance_squared(&m_target_pos.x, &marker->m_pos.x) < CAM_STAR_MARKER_RANGE_SQ) {
                return 1;
            }
        }
    }
    return 0;
}

int camera_ease_out_toward(void* cam, FxVec3* output, const FxVec3* target)
{
    struct FxVec3 offset;
    int len;
    int arrived;
    int remaining;
    vec3_sub(&offset, output, target);
    len = VEC_Mag(&offset);
    if (len == 0)
        return 1;
    remaining = len;
    arrived = approach_asymptotic_min_step(&remaining, 0, 0x200, FX32_CONST(64), FX32_CONST(8));
    vec3_mul_scalar_in_place(&offset, FX_Div(remaining, len));
    {
        struct FxVec3 res;
        vec3_add(&res, target, &offset);
        *output = res;
    }
    return arrived == 0;
}

void dCamera_c::update_angles()
{
    m_angle_y = vec3_horz_angle(&lookAt, &pos);
    m_angle_x = vec3_vert_angle(&lookAt, &pos);
}

int dCamera_c::approach_look_at_and_angles(FxVec3* target, int angle_y, int angle_x)
{
    int moving;
    int angle_moving;
    moving = (camera_ease_out_toward(this, &lookAt, target) != 1);
    update_angles();
    angle_moving = approach_angle(&m_angle_y, angle_y, 8, DEG(90), DEG(0.703125));
    if (angle_moving != 0)
        moving = 1;
    angle_moving = approach_angle(&m_angle_x, angle_x, 8, DEG(90), DEG(0.703125));
    return (moving | angle_moving) == 0;
}

int dCamera_c::approach_dist(int dist)
{
    struct FxVec3 v;
    int len;
    int r;
    vec3_sub(&v, &pos, &lookAt);
    len = VEC_Mag(&v);
    r = approach_asymptotic_min_step(&len, dist, 0x300, FX32_CONST(96), 0x200);
    set_vec(v, 0, 0, len);
    matrix4_x3_from_translation(&g_scratch_mtx, lookAt.x, lookAt.y, lookAt.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle_y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle_x);
    MTX_MultVec43(&v, &g_scratch_mtx, &pos);
    return r == 0;
}

int dCamera_c::keep_pos_out_of_walls()
{
    FxVec3 v0;
    FxVec3 dir1;
    FxVec3 end1;
    FxVec3 n1;
    FxVec3 dir2;
    FxVec3 end2;
    FxVec3 n2;
    FxVec3 difference;
    int vy;
    int vz;
    int vx;
    int scale;
    int len;
    int d;

    {
        dActor_c* p = m_target_player;
        int b = p->actor_id_value;
        b = b == CAM_ACTOR_ID_PLAYER;
        if (b != false) {
            if (((daPly_c*)p)->is_falling_out_of_level() != 0)
                return 0;
        }
    }

    scale = FX32_CONST(0.125);
    if (m_flags & (CAM_FLAG_WALL_HIT | CAM_FLAG_WALL_STEEP)) {
        set_vec(v0, m_target_pos.x, m_target_pos.y + CAM_TARGET_HEAD, m_target_pos.z);
        vec3_sub(&dir1, &pos, &v0);
        len = VEC_Mag(&dir1);
        if (len != 0) {
            vec3_mul_scalar_in_place(&dir1, FX_Div(FX32_CONST(256), len));
            vec3_add(&end1, &pos, &dir1);
            dBgCh_Lin rc1;
            prepare_bg_ch(rc1);
            rc1.set_obj_and_line(end1, v0, 0);
            if (rc1.detect_clsn() != 0) {
                rc1.surface.copy_normal_to(n1);
                if (VEC_DotProduct(&m_wall_normal, &n1) > 0) {
                    m_flags &= ~CAM_FLAG_WALL_REVERSE;
                    return 0;
                }
                FxVec3 cp1 = rc1.get_clsn_pos();
                if (vec3_dist(&m_wall_pos, &cp1) < FX32_CONST(128)) {
                    m_flags &= ~CAM_FLAG_WALL_REVERSE;
                    return 0;
                }
                {
                    u32 f = m_flags;
                    if ((f & CAM_FLAG_WALL_HIT) && m_turning_to_target != 0
                        && !(f & (CAM_FLAG_WALL_REVERSE | CAM_FLAG_HOLD_MODE))) {
                        int a = CoreLib::atan2(n1.x, n1.z);
                        if (angle_delta(a, CoreLib::atan2(m_wall_normal.x, m_wall_normal.z)) > DEG(135)) {
                            m_target_angle_y += DEG(180);
                            m_flags |= CAM_FLAG_WALL_REVERSE;
                        }
                    }
                }
            }
        }
        scale = FX32_CONST(1.0);
    }

    {
        u32 f = m_flags;
        if (f & (CAM_FLAG_WALL_REVERSE | CAM_FLAG_HOLD_MODE)) {
            set_vec(v0,
                    m_target_pos.x,
                    (f & CAM_FLAG_HOLD_MODE) ? pos.y : CAM_TARGET_HEAD + m_target_pos.y,
                    m_target_pos.z);
        } else {
            scale = FX32_CONST(1.0);
            v0 = m_prev_pos;
        }
    }

    vec3_sub(&dir2, &pos, &v0);
    len = VEC_Mag(&dir2);
    if (len == 0) {
        m_flags &= ~CAM_FLAG_WALL_REVERSE;
        return 0;
    }
    vec3_mul_scalar_in_place(&dir2, FX_Div(FX32_CONST(96), len));
    vec3_add(&end2, &pos, &dir2);
    dBgCh_Lin rc2;
    prepare_bg_ch(rc2);
    rc2.set_obj_and_line(v0, end2, 0);
    if (rc2.detect_clsn() == 0) {
        m_flags &= ~CAM_FLAG_WALL_REVERSE;
        return 0;
    }
    if (!(m_flags & (CAM_FLAG_WALL_REVERSE | CAM_FLAG_HOLD_MODE))) {
        int t;
        rc2.surface.copy_normal_to(n2);
        t = n2.y;
        if (t < 0)
            t = -t;
        if (t > CAM_WALL_MAX_NORMAL_Y) {
            return 0;
        }
    }
    d = vec3_dist(&pos, &lookAt);
    vec3_mul_scalar_in_place(&dir2, scale);
    FxVec3 cp2 = rc2.get_clsn_pos();
    FxVec3 np;
    vec3_sub(&np, &cp2, &dir2);
    pos = np;
    vec3_sub(&difference, &pos, &lookAt);
    if (VEC_Mag(&difference) >= d) {
        vec3_mul_scalar_in_place(&difference, FX_Div(d, VEC_Mag(&difference)));
        FxVec3 cl;
        vec3_add(&cl, &lookAt, &difference);
        pos = cl;
    }
    if (m_turning_to_target != 0 || m_recentering != 0) {
        m_turning_to_target = 0;
        m_recentering = 0;
    }
    m_flags &= ~CAM_FLAG_WALL_REVERSE;
    return 1;
}

int move_point_along_spline(FxVec3* pos, s16* segment, s32* progress, CameraSpline* spline)
{
    short* seg = segment;
    int* prog_ptr = progress;
    int idx;
    CameraSplinePoint* elem;
    CameraSpline* path = spline;
    int i;
    FxVec3 v[CAM_SPLINE_WINDOW];
    int low_bound, high_bound;
    int prog;

    idx = *seg;
    if (idx + CAM_SPLINE_WINDOW - 1 >= path->num_points) {
        return 1;
    }

    elem = path->points + idx;

    if (elem[0].index < 0 || elem[1].index < 0 || elem[2].index < 0) {
        return 1;
    }

    for (i = 0; i < CAM_SPLINE_WINDOW; i++) {
        set_vec(v[i], elem[i].x << 12, elem[i].y << 12, elem[i].z << 12);
    }

    evaluate_cubic_spline(pos, *prog_ptr, &v[0], &v[1], &v[2], &v[3]);

    low_bound = 0;
    high_bound = 0;
    if (elem[1].speed != 0) {
        low_bound = FX_Inv(elem[1].speed << 12);
    }
    if (elem[2].speed != 0) {
        high_bound = FX_Inv(elem[2].speed << 12);
    }

    {
        int speed_gap = high_bound - low_bound;
        prog = *prog_ptr;
        *prog_ptr = low_bound + FX_MUL(speed_gap, prog) + prog;
    }

    if (*prog_ptr >= FX32_ONE) {
        *seg = *seg + 1;
        *prog_ptr -= FX32_ONE;
    }

    return 0;
}

int dCamera_c::update_input_scale()
{
    s16 dest = g_controller_inputs[g_active_player_slot].mag;
    return approach_linear2(this->m_input_scale, dest, dest != 0 ? CAM_INPUT_SCALE_SLOW : FX32_CONST(0.25));
}

short dCamera_c::get_scaled_input_x()
{
    short axis = g_controller_inputs[g_active_player_slot].nx;
    short scale = this->m_input_scale;
    return FX_MUL(axis, scale);
}

short dCamera_c::get_scaled_input_y()
{
    short axis = g_controller_inputs[g_active_player_slot].ny;
    short scale = this->m_input_scale;
    return FX_MUL(axis, scale);
}

void dCamera_c::update_target_pos()
{
    dActor_c* player;
    FxVec3 offset;

    player = m_target_player;
    if (player == 0) {
        return;
    }
    const FxVec3& player_pos = player->m_pos;
    m_target_pos = player_pos;
    vec3_sub(&offset, &lookAt, &m_target_pos);
    m_look_at_offset = offset;
    m_focus_blend = 0;
}

void dCamera_c::clamp_pos_above_target()
{
    int limit = m_target_pos.y + CAM_MIN_ABOVE_TARGET;
    if (pos.y < limit) {
        pos.y = limit;
    }
}

void dCamera_c::prepare_bg_ch(dBgCh& bg_ch)
{
    daPly_c* owner;
    enum Bool is_type;
    bg_ch.stop_ignoring_vanish_surfaces();
    owner = (daPly_c*)m_target_player;
    is_type = (enum Bool)(owner->actor_id_value == CAM_ACTOR_ID_PLAYER);
    if (is_type && owner->m_is_vanish != 0) {
        bg_ch.start_ignoring_vanish_surfaces();
    }
    bg_ch.enable_camera_mode();
}

typedef int (CamPmfHost::*cam_script_op)(unsigned char*, int, int);

extern cam_script_op s_cam_op_set_look_at_from_record, s_cam_op_set_pos_from_record,
        s_cam_op_set_look_at_and_pos_from_record, s_cam_op_set_fov_from_record, s_cam_op_approach_fov,
        s_cam_op_expand_viewport, s_cam_op_follow_paths, s_cam_op_clamp_look_at_above_script_player,
        s_cam_op_set_look_at_behind_script_player, s_cam_op_approach_heights_above_demo_actor,
        s_cam_op_set_look_at_above_demo_actor, s_cam_op_add_demo_actor_height_to_pos,
        s_cam_op_follow_paths_above_demo_actor, s_cam_op_set_script_param, s_cam_op_approach_script_param,
        s_cam_op_approach_look_at, s_cam_op_approach_pos, s_cam_op_cutscene_dance_fly_away_start,
        s_cam_op_approach_look_at_from_player, s_cam_op_focus_in_front_of_mario, s_cam_op_approach_orbit,
        s_cam_op_cutscene_pan_cvar9, s_cam_op_rotate_and_move_vec3_f, s_cam_op_approach_fov_angle,
        s_cam_op_cutscene_dance_shake_fov, s_cam_op_cutscene_dance_closeup_start,
        s_cam_op_cutscene_dance_closeup_fly_above, s_cam_op_cutscene_key_dance_jump_cvar,
        s_cam_op_cutscene_grand_star_start, s_cam_op_cutscene_grand_star_front_of_mario,
        s_cam_op_cutscene_grand_star_focus_mario, s_cam_op_cutscene_grand_star_mario_jump,
        s_cam_op_cutscene_grand_star_accel_cvar2, s_cam_op_cutscene_grand_star_approach_mario,
        s_cam_op_cutscene_grand_star_move_cvar2, s_cam_op_cutscene_grand_star_fly_start,
        s_cam_op_cutscene_grand_star_fly_move_to_mario, s_cam_op_cutscene_grand_star_fly_mario_offscreen,
        s_cam_op_cutscene_grand_star_fly_app_cvars;

int run_camera_command(dCamera_c* cam, u8* command, int first, int last)
{
    static cam_script_op s_script_ops[CAM_NUM_SCRIPT_OPS]
            = { s_cam_op_set_look_at_from_record,
                s_cam_op_set_pos_from_record,
                s_cam_op_set_look_at_and_pos_from_record,
                s_cam_op_set_fov_from_record,
                s_cam_op_approach_fov,
                s_cam_op_expand_viewport,
                s_cam_op_follow_paths,
                s_cam_op_clamp_look_at_above_script_player,
                s_cam_op_set_look_at_behind_script_player,
                s_cam_op_approach_heights_above_demo_actor,
                s_cam_op_set_look_at_above_demo_actor,
                s_cam_op_add_demo_actor_height_to_pos,
                s_cam_op_follow_paths_above_demo_actor,
                s_cam_op_set_script_param,
                s_cam_op_approach_script_param,
                s_cam_op_approach_look_at,
                s_cam_op_approach_pos,
                s_cam_op_cutscene_dance_fly_away_start,
                s_cam_op_approach_look_at_from_player,
                s_cam_op_focus_in_front_of_mario,
                s_cam_op_approach_orbit,
                s_cam_op_cutscene_pan_cvar9,
                s_cam_op_rotate_and_move_vec3_f,
                s_cam_op_approach_fov_angle,
                s_cam_op_cutscene_dance_shake_fov,
                s_cam_op_cutscene_dance_closeup_start,
                s_cam_op_cutscene_dance_closeup_fly_above,
                s_cam_op_cutscene_key_dance_jump_cvar,
                s_cam_op_cutscene_grand_star_start,
                s_cam_op_cutscene_grand_star_front_of_mario,
                s_cam_op_cutscene_grand_star_focus_mario,
                s_cam_op_cutscene_grand_star_mario_jump,
                s_cam_op_cutscene_grand_star_accel_cvar2,
                s_cam_op_cutscene_grand_star_approach_mario,
                s_cam_op_cutscene_grand_star_move_cvar2,
                s_cam_op_cutscene_grand_star_fly_start,
                s_cam_op_cutscene_grand_star_fly_move_to_mario,
                s_cam_op_cutscene_grand_star_fly_mario_offscreen,
                s_cam_op_cutscene_grand_star_fly_app_cvars };
    return (((CamPmfHost*)cam)->*s_script_ops[command[CAM_SCRIPT_OP_BYTE]])(
            command + CAM_SCRIPT_OP_BYTE + 1, first, last
    );
}

int dCamera_c::set_look_at_from_record(u8* data)
{
    set_vec(this->lookAt,
            read_unaligned_short(data) << 12,
            read_unaligned_short(data + 2) << 12,
            read_unaligned_short(data + 4) << 12);
    return 1;
}

s32 dCamera_c::set_pos_from_record(u8* data, int a, int b)
{
    set_vec(this->pos,
            read_unaligned_short(data) << 12,
            read_unaligned_short(data + 2) << 12,
            read_unaligned_short(data + 4) << 12);
    return 1;
}

int dCamera_c::set_look_at_and_pos_from_record(u8* data, int a, int b)
{
    this->set_look_at_from_record(data);
    return this->set_pos_from_record(data + 6, a, b);
}

int dCamera_c::set_fov_from_record(u8* data)
{
    this->m_fov_angle = read_unaligned_ushort(data);
    return 1;
}

int dCamera_c::approach_fov(u8* data)
{
    short v1 = read_unaligned_short(data);
    short v2 = read_unaligned_short(data + 2);
    approach_linear2(this->m_fov_angle, v1, v2);
    return 1;
}

int dCamera_c::expand_viewport(u8* src, int low_bound, int high_bound)
{
    fx32 slope = FX_Div((g_kuppa_script_frame - low_bound) << 12, (high_bound - low_bound) << 12);
    this->m_viewport[0] = (FX_MUL((src[0] << 12), slope) >> 12);
    this->m_viewport[1] = (FX_MUL((src[1] << 12), slope) >> 12);
    this->m_viewport[2] = ((FX_MUL(((src[2] - 0xff) << 12), slope) >> 12) + 0xff);
    this->m_viewport[3] = ((FX_MUL(((src[3] - 0xbf) << 12), slope) >> 12) + 0xbf);
    this->m_aspect = FX_Div(
            ((this->m_viewport[2] - this->m_viewport[0]) + 1) << 12,
            ((this->m_viewport[3] - this->m_viewport[1]) + 1) << 12
    );
    return 1;
}

int dCamera_c::follow_paths(u8* src, int id)
{
    if (id == g_kuppa_script_frame) {
        this->reset_path_progress();
        this->m_look_at_path = (CameraSpline*)read_unaligned_int(src);
        this->m_pos_path = (CameraSpline*)read_unaligned_int(src + 4);
    }
    this->move_along_paths();
    return 1;
}

int dCamera_c::clamp_look_at_above_script_player(u8* data, int first)
{
    daPly_c* a;
    int difference, val, target;
    if (first == g_kuppa_script_frame)
        this->saved_look_at.y = FX32_CONST(400);
    a = (daPly_c*)CutsceneScript::find_script_player(0);
    difference = a->m_pos.y - a->m_ground_y;
    val = FX_MUL(difference, 0x1199);
    target = a->m_ground_y + FX32_CONST(80) + val;
    approach_asymptotic(&this->saved_look_at.y, target, 0xa3, CAM_NO_STEP_LIMIT);
    if (this->lookAt.y < this->saved_look_at.y)
        this->lookAt.y = this->saved_look_at.y;
    return 1;
}

int dCamera_c::set_look_at_behind_script_player()
{
    dActor_c* a;
    int difference, absdiff, val;
    FxVec3 v;

    a = CutsceneScript::find_script_player(0);
    difference = a->m_pos.y - this->pos.y;
    set_vec(v, 0, FX32_CONST(80), difference);
    absdiff = difference < 0 ? -difference : difference;
    val = FX_MUL(absdiff, -0x199);
    v.z = val;
    if (val > -FX32_CONST(100))
        v.z = -FX32_CONST(100);
    if (difference > -FX32_CONST(768))
        vec3_rotate_y_and_translate(&this->lookAt, &a->m_pos, a->m_angle.y, &v);
    return 1;
}

int dCamera_c::approach_heights_above_demo_actor()
{
    dActor_c* actor = CutsceneScript::find_demo_actor(DEMO_ACTOR_CAMERA_TARGET);
    FxVec3* pos = &actor->m_pos;
    int v1 = pos->y;
    approach_asymptotic(&this->pos.y, v1 + FX32_CONST(35), 0x51, CAM_NO_STEP_LIMIT);
    int v2 = pos->y;
    approach_asymptotic(&this->lookAt.y, v2 + FX32_CONST(125), 0x266, CAM_NO_STEP_LIMIT);
    return 1;
}

int dCamera_c::set_look_at_above_demo_actor()
{
    dActor_c* obj = CutsceneScript::find_demo_actor(DEMO_ACTOR_CAMERA_TARGET);
    FxVec3* base = &obj->m_pos;

    set_vec(this->lookAt, base->x, base->y + this->m_script_param, base->z);
    return 1;
}

int dCamera_c::add_demo_actor_height_to_pos()
{
    dActor_c* a;
    int* dst;

    a = CutsceneScript::find_demo_actor(DEMO_ACTOR_CAMERA_TARGET);
    dst = &this->pos.y;
    *dst = *dst + a->m_pos.y;
    return 1;
}

int dCamera_c::follow_paths_above_demo_actor()
{
    fx32 y;
    dActor_c* obj;

    y = this->pos.y;
    this->move_along_paths();
    obj = CutsceneScript::find_demo_actor(DEMO_ACTOR_CAMERA_TARGET);
    approach_asymptotic(&y, this->pos.y + obj->m_pos.y, 0x11e, CAM_NO_STEP_LIMIT);
    this->pos.y = y;
    return 1;
}

int dCamera_c::set_script_param(u8* data)
{
    this->m_script_param = read_unaligned_signed_int(data);
    return 1;
}

int dCamera_c::approach_script_param(u8* data)
{
    int v1 = read_unaligned_signed_int(data);
    int v2 = read_unaligned_signed_int(data + 4);
    approach_linear(this->m_script_param, v1, v2);
    return 1;
}

static inline void approach_vec_asymptotic(FxVec3& cur, const FxVec3& goal, const FxVec3& rate)
{
    approach_asymptotic(&cur.x, goal.x, rate.x, CAM_NO_STEP_LIMIT);
    approach_asymptotic(&cur.y, goal.y, rate.y, CAM_NO_STEP_LIMIT);
    approach_asymptotic(&cur.z, goal.z, rate.z, CAM_NO_STEP_LIMIT);
}

int dCamera_c::approach_look_at(u8* data)
{
    FxVec3 goal;
    FxVec3 rate;
    set_vec(goal,
            read_unaligned_short(data) << 12,
            read_unaligned_short(data + 2) << 12,
            read_unaligned_short(data + 4) << 12);
    set_vec(rate,
            read_unaligned_short(data + 6),
            read_unaligned_short(data + 8),
            read_unaligned_short(data + 0xa));
    approach_vec_asymptotic(this->lookAt, goal, rate);
    return 1;
}

int dCamera_c::approach_pos(u8* data)
{
    FxVec3 goal;
    FxVec3 rate;
    set_vec(goal,
            read_unaligned_short(data) << 12,
            read_unaligned_short(data + 2) << 12,
            read_unaligned_short(data + 4) << 12);
    set_vec(rate,
            read_unaligned_short(data + 6),
            read_unaligned_short(data + 8),
            read_unaligned_short(data + 0xa));
    approach_vec_asymptotic(this->pos, goal, rate);
    return 1;
}

int cutscene_dance_fly_away_start(dCamera_c* cam)
{
    int lvl;
    void* p;
    cam->m_orbit_target_yaw = 0;
    cam->m_pitch_offset = 0;
    cam->m_yaw_offset = 0;
    p = cam->m_fixed_view_pos;
    if (p != 0) {
        cam->m_orbit_target_yaw = vec3_horz_angle((const FxVec3*)p, &cam->pos);
    }
    lvl = sublevel_to_level(g_current_sublevel);
    if (lvl == COURSE_SNOW_MT && g_last_collected_star_id == 4) {
        star_dance_bound_yaw(cam, DEG(120.9375), DEG(11.25));
    } else if (lvl == COURSE_HIGH_MT && g_last_collected_star_id == 2) {
        star_dance_bound_yaw(cam, 0, DEG(11.25));
    } else if (lvl == COURSE_SNOW_LAND && g_last_collected_star_id == 1) {
        star_dance_bound_yaw(cam, DEG(45), DEG(11.25));
    } else if (lvl == COURSE_RAINBOW_CRUISE && g_last_collected_star_id == 3) {
        star_dance_bound_yaw(cam, 0, DEG(11.25));
    }
    return 1;
}

void approach_vec3_f_asymptotic(FxVec3* self, const FxVec3* src, int step_x, int step_y, int step_z)
{
    approach_asymptotic(&self->x, src->x, step_x, CAM_NO_STEP_LIMIT);
    approach_asymptotic(&self->y, src->y, step_y, CAM_NO_STEP_LIMIT);
    approach_asymptotic(&self->z, src->z, step_z, CAM_NO_STEP_LIMIT);
}

extern "C" void approach_vec3_f_asymptotic_uniform(void* dest, const FxVec3* src, int step)
{
    approach_vec3_f_asymptotic((FxVec3*)dest, src, step, step, step);
}

extern "C" void vec3_f_get_dist_and_angle(
        const FxVec3* v0, const FxVec3* v1, int* out_dist, short* out_vert_ang, short* out_horz_ang
)
{
    *out_dist = vec3_dist(v0, v1);
    *out_vert_ang = vec3_vert_angle(v1, v0);
    *out_horz_ang = vec3_horz_angle(v0, v1);
}

extern "C" void
vec3_f_set_dist_and_angle(FxVec3* res, const FxVec3* trans, fx32 mag, short ang, short ang_y)
{
    FxVec3 v;
    unsigned idx = (unsigned short)ang >> 4;

    v.x = 0;
    v.y = FX_MUL(mag, FX_SinIdx(idx));
    v.z = FX_MUL(mag, FX_CosIdx(idx));
    vec3_rotate_y_and_translate(res, trans, ang_y, &v);
}

int dCamera_c::approach_look_at_from_player(u8* data)
{
    struct FxVec3 v;
    int b;
    set_vec(v,
            read_unaligned_short(data) << 12,
            read_unaligned_short(data + 2) << 12,
            read_unaligned_short(data + 4) << 12);
    b = data[6] << 4;
    VEC_Add(&v, &this->m_target_player->m_pos, &v);
    approach_vec3_f_asymptotic_uniform(&this->lookAt, &v, b);
    return 1;
}

int focus_in_front_of_mario(dCamera_c* cam, u8* rec)
{
    FxVec3 v;
    FxVec3 res;
    dActor_c* owner;
    int step;
    set_vec(v,
            read_unaligned_short(rec) << 12,
            read_unaligned_short(rec + 2) << 12,
            read_unaligned_short(rec + 4) << 12);
    step = rec[6] << 4;
    owner = cam->m_target_player;
    vec3_rotate_y_and_translate(&res, &owner->m_pos, owner->m_angle.y + DEG(180), &v);
    approach_vec3_f_asymptotic_uniform(&cam->lookAt, &res, step);
    return 1;
}

int dCamera_c::approach_orbit(u8* data)
{
    fx32 dist_target = read_unaligned_short(data) << 12;
    int dist_step = data[2] << 4;
    short vert_target = read_unaligned_short(data + 3);
    short vert_div = data[5];
    short horz_target = read_unaligned_short(data + 6);
    if (horz_target == -1)
        horz_target = this->m_orbit_target_yaw;
    camera_approach_orbit_around_target(
            this, dist_target, dist_step, vert_target, vert_div, horz_target, data[8]
    );
    return 1;
}

int cutscene_pan_cvar9(dCamera_c* cam, u8* data, int frame)
{
    int dist;
    short vert, horz;
    if (frame == g_kuppa_script_frame) {
        cam->saved_look_at = cam->lookAt;
    }
    cam->m_pitch_offset -= read_unaligned_short(data);
    cam->m_yaw_offset += read_unaligned_short(data + 2);
    vec3_f_get_dist_and_angle(&cam->pos, &cam->saved_look_at, &dist, &vert, &horz);
    vert = (vert + cam->m_pitch_offset);
    horz = (horz + cam->m_yaw_offset);
    vec3_f_set_dist_and_angle(&cam->lookAt, &cam->pos, dist, vert, horz);
    return 1;
}

int rotate_and_move_vec3_f(dCamera_c* cam, u8* p)
{
    FxVec3* v = &cam->m_target_player->m_pos;
    int dist;
    short vert;
    short horz;

    vec3_f_get_dist_and_angle(v, &cam->pos, &dist, &vert, &horz);
    dist = read_unaligned_signed_int(p) + dist;
    vert = (read_unaligned_short(p + 4) + vert);
    horz = (read_unaligned_short(p + 6) + horz);
    vec3_f_set_dist_and_angle(&cam->pos, v, dist, vert, horz);
    return 1;
}

int dCamera_c::approach_fov_angle(u8* data)
{
    short v = read_unaligned_short(data);
    unsigned char b = data[2];
    approach_angle(&this->m_fov_angle, v, b, DEG(90), 0);
    return 1;
}

int cutscene_dance_shake_fov(dCamera_c* cam, u8* data)
{
    int v1 = read_unaligned_short(data);
    int v2 = read_unaligned_short(data + 2);
    int v3 = read_unaligned_short(data + 4);
    cam->set_fov_shake(v1, v2, v3);
    return 1;
}

int cutscene_dance_closeup_start(dCamera_c* cam)
{
    dCamera_c* camera = cam;
    int lvl = sublevel_to_level(g_current_sublevel);

    if (lvl == COURSE_KAIZOKU && g_last_collected_star_id == 5) {
        star_dance_bound_yaw(camera, 0, DEG(90));
    } else if (lvl == COURSE_WATER_LAND && g_last_collected_star_id == 1) {
        star_dance_bound_yaw(camera, DEG(180), DEG(112.5));
    }

    return 1;
}

int cutscene_dance_closeup_fly_above(dCamera_c* cam)
{
    short amt = DEG(33.75);
    int level = sublevel_to_level(g_current_sublevel);
    if ((level == COURSE_SNOW_LAND && g_last_collected_star_id == 6)
        || (level == COURSE_CLOCK_TOWER && g_last_collected_star_id == 4))
        amt = DEG(11.25);
    camera_approach_orbit_around_target(cam, FX32_CONST(800), 0xcc, amt, 0x10, cam->m_orbit_target_yaw, 8);
    return 1;
}

int cutscene_key_dance_jump_cvar(dCamera_c* cam, u8* rec)
{
    FxVec3 v;
    FxVec3 w;
    dActor_c* owner;
    short angle;
    FxVec3* pos;

    set_vec(v,
            read_unaligned_short(rec) << 12,
            read_unaligned_short(rec + 2) << 12,
            read_unaligned_short(rec + 4) << 12);
    set_vec(w,
            read_unaligned_short(rec + 6) << 12,
            read_unaligned_short(rec + 8) << 12,
            read_unaligned_short(rec + 0xa) << 12);

    owner = cam->m_target_player;
    pos = &owner->m_pos;
    angle = owner->m_angle.y + DEG(180);
    vec3_rotate_y_and_translate(&cam->lookAt, pos, angle, &v);
    vec3_rotate_y_and_translate(&cam->pos, pos, angle, &w);
    return 1;
}

int cutscene_grand_star_start(dCamera_c* cam)
{
    FxVec3 offset = s_grand_star_start_look_at_offset;

    short angle = cam->m_target_player->m_angle.y;
    angle = (angle + DEG(180));

    vec3_rotate_y_and_translate(&cam->saved_look_at, &cam->m_target_player->m_pos, angle, &offset);

    cam->saved_look_at.y = FX32_CONST(457);
    return 1;
}

int cutscene_grand_star_front_of_mario(dCamera_c* cam)
{
    int dist;
    short vert_ang;
    short horz_ang;

    vec3_f_get_dist_and_angle(&cam->m_target_player->m_pos, &cam->saved_look_at, &dist, &vert_ang, &horz_ang);
    camera_approach_orbit_around_target(cam, dist, 0x199, vert_ang, 0x20, (horz_ang + DEG(25.3125)), 0x14);
    return 1;
}

int cutscene_grand_star_focus_mario(dCamera_c* cam)
{
    FxVec3* base = &cam->m_target_player->m_pos;
    FxVec3 src;
    set_vec(src, base->x, FX32_CONST(407) + ((base->y - FX32_CONST(307)) >> 1), base->z);
    approach_vec3_f_asymptotic(&cam->lookAt, &src, FX32_CONST(0.5), 0xccc, FX32_CONST(0.5));
    return 1;
}

int cutscene_grand_star_mario_jump(dCamera_c* cam)
{
    int yaw = cam->m_target_player->m_angle.y;
    yaw += DEG(180);
    cam->m_target_angle_y = yaw;
    set_vec(cam->saved_look_at, 0, 0, 0);
    return 1;
}

int cutscene_grand_star_accel_cvar2(dCamera_c* cam)
{
    approach_linear(cam->saved_look_at.z, -FX32_CONST(40), FX32_CONST(2));
    cam->saved_look_at.x = -FX32_CONST(5);
    return 1;
}

int cutscene_grand_star_approach_mario(dCamera_c* cam)
{
    approach_linear(cam->saved_look_at.z, 0, FX32_CONST(2));

    cam->saved_look_at.x = 0;

    FxVec3* target = &cam->m_target_player->m_pos;

    approach_asymptotic(&cam->pos.x, target->x, CAM_GRAND_STAR_FOLLOW_RATE, CAM_NO_STEP_LIMIT);
    approach_asymptotic(&cam->pos.z, target->z, CAM_GRAND_STAR_FOLLOW_RATE, CAM_NO_STEP_LIMIT);

    return 1;
}

int cutscene_grand_star_move_cvar2(dCamera_c* cam)
{
    short angle = cam->m_target_angle_y;
    vec3_rotate_y_and_translate(&cam->pos, &cam->pos, angle, &cam->saved_look_at);
    return 1;
}

int cutscene_grand_star_fly_start(dCamera_c* cam)
{
    set_vec(cam->saved_look_at, 0, 0, 0);
    set_vec(cam->saved_pos, 0, cam->lookAt.y - cam->m_target_player->m_pos.y, 0);
    cam->m_script_param = 0;
    cam->m_ramp_speed = 0;

    return 1;
}

int cutscene_grand_star_fly_move_to_mario(dCamera_c* cam)
{
    FxVec3 offset = s_grand_star_fly_look_at_goal;

    approach_vec3_f_asymptotic_uniform(&cam->saved_look_at, &offset, 0xcc);
    approach_linear(cam->saved_pos.y, 0, FX32_CONST(2));
    approach_linear(cam->saved_pos.z, -FX32_CONST(200), 0x6aaa);
    return 1;
}

int cutscene_grand_star_fly_mario_offscreen(dCamera_c* cam)
{
    approach_linear(cam->m_ramp_speed, FX32_CONST(15), 0x199);
    approach_linear(cam->saved_look_at.x, FX32_CONST(2000), cam->m_ramp_speed);
    approach_linear(cam->saved_look_at.y, FX32_CONST(1200), cam->m_ramp_speed / 10);
    approach_linear(cam->saved_look_at.z, FX32_CONST(1000), cam->m_ramp_speed / 10);
    approach_linear(cam->saved_pos.x, 0, cam->m_ramp_speed);
    approach_linear(cam->saved_pos.y, FX32_CONST(1200), cam->m_ramp_speed >> 1);
    approach_linear(cam->saved_pos.z, FX32_CONST(1000), cam->m_ramp_speed * 10 / 15);
    return 1;
}

extern cam_pmf s_camera_default_state_init, s_camera_default_state_main, s_camera_water_surface_state_init,
        s_camera_water_surface_state_main, s_camera_underwater_state_init, s_camera_underwater_state_main,
        s_camera_fly_state_init, s_camera_fly_state_main, s_camera_carried_state_init,
        s_camera_carried_state_main, s_camera_spin_state_init, s_camera_spin_state_main,
        s_camera_float_state_init, s_camera_float_state_main, s_camera_climb_state_init,
        s_camera_climb_state_main, s_camera_slide_state_init, s_camera_slide_state_main,
        s_camera_camera_zoom_state_init, s_camera_camera_zoom_state_main, s_camera_no_control_state_init,
        s_camera_no_control_state_main, s_camera_enter_cannon_state_init, s_camera_enter_cannon_state_main,
        s_camera_inside_cannon_state_init, s_camera_inside_cannon_state_main, s_camera_look_target_state_init,
        s_camera_look_target_state_main, s_camera_behind_player_state_init, s_camera_behind_player_state_main,
        s_camera_look_at_exit_state_init, s_camera_look_at_exit_state_main, s_camera_talk_state_init,
        s_camera_talk_state_main, s_camera_focus_player_state_init, s_camera_focus_player_state_main,
        s_camera_grab_bowser_tail_state_init, s_camera_grab_bowser_tail_state_main;

dCamera_c::MachineState s_camera_default_state = { s_camera_default_state_init, s_camera_default_state_main };
dCamera_c::MachineState s_camera_water_surface_state
        = { s_camera_water_surface_state_init, s_camera_water_surface_state_main };
dCamera_c::MachineState s_camera_underwater_state
        = { s_camera_underwater_state_init, s_camera_underwater_state_main };
dCamera_c::MachineState s_camera_fly_state = { s_camera_fly_state_init, s_camera_fly_state_main };
dCamera_c::MachineState s_camera_carried_state = { s_camera_carried_state_init, s_camera_carried_state_main };
dCamera_c::MachineState s_camera_spin_state = { s_camera_spin_state_init, s_camera_spin_state_main };
dCamera_c::MachineState s_camera_float_state = { s_camera_float_state_init, s_camera_float_state_main };
dCamera_c::MachineState s_camera_climb_state = { s_camera_climb_state_init, s_camera_climb_state_main };
dCamera_c::MachineState s_camera_slide_state = { s_camera_slide_state_init, s_camera_slide_state_main };
dCamera_c::MachineState s_camera_camera_zoom_state
        = { s_camera_camera_zoom_state_init, s_camera_camera_zoom_state_main };
dCamera_c::MachineState s_camera_no_control_state
        = { s_camera_no_control_state_init, s_camera_no_control_state_main };
dCamera_c::MachineState s_camera_enter_cannon_state
        = { s_camera_enter_cannon_state_init, s_camera_enter_cannon_state_main };
dCamera_c::MachineState s_camera_inside_cannon_state
        = { s_camera_inside_cannon_state_init, s_camera_inside_cannon_state_main };
dCamera_c::MachineState s_camera_look_target_state
        = { s_camera_look_target_state_init, s_camera_look_target_state_main };
dCamera_c::MachineState s_camera_behind_player_state
        = { s_camera_behind_player_state_init, s_camera_behind_player_state_main };
dCamera_c::MachineState s_camera_look_at_exit_state
        = { s_camera_look_at_exit_state_init, s_camera_look_at_exit_state_main };
dCamera_c::MachineState s_camera_talk_state = { s_camera_talk_state_init, s_camera_talk_state_main };
dCamera_c::MachineState s_camera_focus_player_state
        = { s_camera_focus_player_state_init, s_camera_focus_player_state_main };
dCamera_c::MachineState s_camera_grab_bowser_tail_state
        = { s_camera_grab_bowser_tail_state_init, s_camera_grab_bowser_tail_state_main };
