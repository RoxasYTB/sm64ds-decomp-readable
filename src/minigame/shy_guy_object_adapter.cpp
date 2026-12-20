#define HEYHO_MOVE_HOVER           0
#define HEYHO_MOVE_PATROL_BOB      1
#define HEYHO_MOVE_BOB_VERTICAL    2
#define HEYHO_MOVE_BOUNCE_NEAR     3
#define HEYHO_MOVE_V_SHAPE         4
#define HEYHO_MOVE_BOUNCE_IN_RANGE 5
#define HEYHO_MOVE_DIAGONAL        6
#define HEYHO_MOVE_DIAGONAL_MIRROR 7
#define HEYHO_MOVE_CIRCLE_UPPER    8
#define HEYHO_MOVE_CIRCLE_LOWER    9
#define HEYHO_MOVE_CHASE           10
#define HEYHO_LEAN_MAX             DEG(67.5)
#define HEYHO_LEAN_STEP            DEG(2.8125)
#define HEYHO_PHASE_STEP           DEG(2.8125)
#define HEYHO_EASE                 FX32_CONST(0.0625)
#define HEYHO_SIDE_OFFSET          FX32_CONST(256)
#define HEYHO_ENTER_DELAY          8
#define HEYHO_LEAVE_DELAY_RAND     45
#define HEYHO_LEAVE_DELAY_MIN      15
#define HEYHO_ARRIVE_SPEED         0x10
#define HEYHO_REGROUP_ARRIVE_SPEED 0x18
#define HEYHO_LEAVE_STOP_SPEED     0x20
#define HEYHO_NUM_JUMPERS          3
#define HEYHO_NUM_LAYOUT_HEYHOS    3
#define HEYHO_GRID_SIZE            4
#define HEYHO_SETTLE_ROWS          9
#define HEYHO_SETTLE_COLS          5
#define HEYHO_AVOID_RANGE          FX32_CONST(32)
#define HEYHO_FLEE_DISTANCE        FX32_CONST(64)
#define HEYHO_AREA_MAX_X           FX32_CONST(104)
#define HEYHO_AREA_MIN_Y           (-FX32_CONST(168))
#define HEYHO_AREA_MAX_Y           FX32_CONST(160)
#define HEYHO_DIAG_SCALE           0xb50
#define HEYHO_HIT_SPIN_END         DEG(90)
#define HEYHO_HIT_SPIN_STEP        DEG(5.625)
#define HEYHO_HIT_SCALE            FX32_CONST(1.25)
#define HEYHO_HIT_RANGE            FX32_CONST(18)
#define HEYHO_SUB_SCREEN_H         192
#define HEYHO_POPUP_DY             32
#define HEYHO_CMD_HIT              1
#define HEYHO_CMD_HOLD             2

#include "game/game_common.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "minigame/minigame_camera.h"
#include "game/game_decls.h"
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/file/shared_file_ref.h"
#include "game/framework/process_root.h"
#include "minigame/bounce_mario_model.h"
#include "minigame/shy_guy_host.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "audio/sound_ids.h"
#include "engine/animation/frame_control.h"
#include "minigame/minigame_limits.h"
#include "minigame/minigame_profile_ids.h"

#define ASSET_MG_P_HEYHO_MINI_BMD 0x0217
#define ASSET_MG_P_HEYHO_WAIT_BCA 0x0218

extern ModelFileRef g_mg_p_heyho_mini_model_file;
extern AnimationFileRef g_mg_p_heyho_wait_anim_file;

struct BMDFile;
struct BCAFile;

extern fBase_c* g_current_scene;

typedef void (HostShyGuy::*heyho_motion)();

extern "C" {
extern int s_heyho_unsettled_count;
extern int s_jump_combo_count;
extern int s_heyho_score_popups;
extern int s_heyho_layout;
extern HostShyGuy* s_heyhos;
extern int s_heyho_count;
extern int s_heyho_taken_rows[];
extern char* s_jump_adapters[];
extern void* s_heyho_spawn_owner;
extern const ShyGuyPath s_heyho_fly_in_paths[4][4] = {
    {
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x68000, 0x78000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0x60000, 0x60000 },
                    { 0x68000, 0x78000, 0 },
                    2,
            },
            {
                    0x1000,
                    { 0x1000, 0x1000, 0 },
                    { -0x68000, 0x68000, 0x18000, 0x78000 },
                    { 0x68000, 0x78000, 0 },
                    4,
            },
            {
                    0x1000,
                    { 0, -0x1000, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x68000, 0x78000, 0 },
                    8,
            },
    },
    {
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x68000, 0x78000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0x60000, 0x60000 },
                    { -0x68000, 0x78000, 0 },
                    2,
            },
            {
                    0x1000,
                    { 0x1000, 0x1000, 0 },
                    { -0x68000, 0x68000, 0x18000, 0x78000 },
                    { -0x68000, 0x78000, 0 },
                    4,
            },
            {
                    0x1000,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x68000, 0x78000, 0 },
                    8,
            },
    },
    {
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x68000, 0x18000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0x60000, 0x60000 },
                    { 0x68000, 0x18000, 0 },
                    2,
            },
            {
                    0x1000,
                    { 0x1000, 0x1000, 0 },
                    { -0x68000, 0x68000, -0x18000, 0x18000 },
                    { 0x68000, 0x18000, 0 },
                    4,
            },
            {
                    0x1000,
                    { -0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x68000, 0x18000, 0 },
                    8,
            },
    },
    {
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x68000, 0x18000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0x60000, 0x60000 },
                    { -0x68000, 0x18000, 0 },
                    2,
            },
            {
                    0x1000,
                    { 0x1000, 0x1000, 0 },
                    { -0x68000, 0x68000, -0x18000, 0x18000 },
                    { -0x68000, 0x18000, 0 },
                    4,
            },
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x68000, 0x18000, 0 },
                    8,
            },
    },
};

extern const ShyGuyPath s_heyho_settle_paths[9][5] = {
    {
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x68000, 0x78000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0x60000, 0x60000 },
                    { 0x68000, 0x78000, 0 },
                    2,
            },
            {
                    0x1000,
                    { 0x1000, 0x1000, 0 },
                    { -0x68000, 0x68000, 0x18000, 0x78000 },
                    { 0x68000, 0x78000, 0 },
                    4,
            },
            {
                    0x1000,
                    { 0, -0x1000, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x68000, 0x78000, 0 },
                    8,
            },
            {
                    0x1000,
                    { -0x1000, -0x1000, 0 },
                    { -0x68000, 0x68000, 0x30000, 0x78000 },
                    { 0x68000, 0x78000, 0 },
                    7,
            },
    },
    {
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x68000, 0x78000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0x60000, 0x60000 },
                    { -0x68000, 0x78000, 0 },
                    2,
            },
            {
                    0x1000,
                    { 0x1000, 0x1000, 0 },
                    { -0x68000, 0x68000, 0x18000, 0x78000 },
                    { -0x68000, 0x78000, 0 },
                    4,
            },
            {
                    0x1000,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x68000, 0x78000, 0 },
                    8,
            },
            {
                    0x1000,
                    { -0x1000, -0x1000, 0 },
                    { -0x68000, 0x68000, 0x30000, 0x78000 },
                    { -0x68000, 0x78000, 0 },
                    6,
            },
    },
    {
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x68000, 0x18000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0x60000, 0x60000 },
                    { 0x68000, 0x18000, 0 },
                    2,
            },
            {
                    0x1000,
                    { 0x1000, 0x1000, 0 },
                    { -0x68000, 0x68000, -0x18000, 0x18000 },
                    { 0x68000, 0x18000, 0 },
                    4,
            },
            {
                    0x1000,
                    { -0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x68000, 0x18000, 0 },
                    8,
            },
            {
                    0x1000,
                    { -0x1000, -0x1000, 0 },
                    { -0x68000, 0x68000, 0x18000, 0x90000 },
                    { 0x68000, 0x18000, 0 },
                    6,
            },
    },
    {
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x68000, 0x18000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0x60000, 0x60000 },
                    { -0x68000, 0x18000, 0 },
                    2,
            },
            {
                    0x1000,
                    { 0x1000, 0x1000, 0 },
                    { -0x68000, 0x68000, -0x18000, 0x18000 },
                    { -0x68000, 0x18000, 0 },
                    4,
            },
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x68000, 0x18000, 0 },
                    8,
            },
            {
                    0x1000,
                    { -0x1000, -0x1000, 0 },
                    { -0x68000, 0x68000, 0x18000, 0x90000 },
                    { -0x68000, 0x18000, 0 },
                    7,
            },
    },
    {
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x68000, -0x18000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0x60000, 0x60000 },
                    { 0x68000, -0x18000, 0 },
                    2,
            },
            {
                    0x1000,
                    { 0x1000, 0x1000, 0 },
                    { -0x68000, 0x68000, -0x48000, -0x18000 },
                    { 0x68000, -0x18000, 0 },
                    4,
            },
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x68000, -0x18000, 0 },
                    9,
            },
            {
                    0x1000,
                    { -0x1000, -0x1000, 0 },
                    { -0x68000, 0x68000, -0xc0000, -0x18000 },
                    { 0x68000, -0x18000, 0 },
                    7,
            },
    },
    {
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x68000, -0x18000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0x60000, 0x60000 },
                    { -0x68000, -0x18000, 0 },
                    2,
            },
            {
                    0x1000,
                    { 0x1000, 0x1000, 0 },
                    { -0x68000, 0x68000, -0x48000, -0x18000 },
                    { -0x68000, -0x18000, 0 },
                    4,
            },
            {
                    0x1000,
                    { -0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x68000, -0x18000, 0 },
                    9,
            },
            {
                    0x1000,
                    { -0x1000, -0x1000, 0 },
                    { -0x68000, 0x68000, -0xc0000, -0x18000 },
                    { -0x68000, -0x18000, 0 },
                    6,
            },
    },
    {
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x68000, -0xc0000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0x8000, 0x60000 },
                    { 0x68000, -0xc0000, 0 },
                    2,
            },
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x68000, -0xc0000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x68000, -0xc0000, 0 },
                    9,
            },
            {
                    0x1000,
                    { -0x1000, -0x1000, 0 },
                    { -0x68000, 0x68000, -0xc0000, -0x18000 },
                    { 0x68000, -0xc0000, 0 },
                    6,
            },
    },
    {
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x68000, -0xc0000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0x1000, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0x8000, 0x60000 },
                    { -0x68000, -0xc0000, 0 },
                    2,
            },
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x68000, -0xc0000, 0 },
                    1,
            },
            {
                    0x1000,
                    { -0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x68000, -0xc0000, 0 },
                    9,
            },
            {
                    0x1000,
                    { -0x1000, -0x1000, 0 },
                    { -0x68000, 0x68000, -0xc0000, -0x18000 },
                    { -0x68000, -0xc0000, 0 },
                    7,
            },
    },
    {
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0, -0xc0000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0, -0x90000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0, -0x60000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0x2000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0, -0x60000, 0 },
                    10,
            },
            {
                    0x1000,
                    { 0x2000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0, -0x30000, 0 },
                    10,
            },
    },
};

extern const ShyGuyPath s_heyho_layout_fly_in_paths[15][3] = {
    {
            {
                    0x1998,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x40000, -0xcb000, 0 },
                    0,
            },
            {
                    0x1998,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0, -0xcb000, 0 },
                    0,
            },
            {
                    0x1998,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x40000, -0xcb000, 0 },
                    0,
            },
    },
    {
            {
                    0x1998,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x60000, -0xcb000, 0 },
                    0,
            },
            {
                    0x1998,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x40000, -0xcb000, 0 },
                    0,
            },
            {
                    0x1998,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x60000, -0xcb000, 0 },
                    0,
            },
    },
    {
            {
                    0x1998,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x40000, -0xcb000, 0 },
                    0,
            },
            {
                    0x1998,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0, -0x90000, 0 },
                    1,
            },
            {
                    0x1998,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x40000, -0xcb000, 0 },
                    0,
            },
    },
    {
            {
                    0x1998,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x40000, -0xcb000, 0 },
                    1,
            },
            {
                    0x1998,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x20000, -0x9b000, 0 },
                    1,
            },
            {
                    0x1998,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0, -0x6b000, 0 },
                    1,
            },
    },
    {
            {
                    0x1998,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0x60000, 0x60000 },
                    { -0x60000, -0x70000, 0 },
                    2,
            },
            {
                    0x1998,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0, -0xcb000, 0 },
                    1,
            },
            {
                    0x1998,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0x60000, 0x60000 },
                    { 0x60000, -0x70000, 0 },
                    2,
            },
    },
    {
            {
                    0x1000,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x40000, -0xcb000, 0 },
                    0,
            },
            {
                    0x1000,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0, -0xcb000, 0 },
                    0,
            },
            {
                    0x1000,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x40000, -0xcb000, 0 },
                    0,
            },
    },
    {
            {
                    0x1000,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x60000, -0xcb000, 0 },
                    0,
            },
            {
                    0x1000,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x40000, -0xcb000, 0 },
                    0,
            },
            {
                    0x1000,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x60000, -0xcb000, 0 },
                    0,
            },
    },
    {
            {
                    0x1000,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x40000, -0xcb000, 0 },
                    0,
            },
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0, -0x90000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x40000, -0xcb000, 0 },
                    0,
            },
    },
    {
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x40000, -0xcb000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x20000, -0x9b000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0, -0x6b000, 0 },
                    1,
            },
    },
    {
            {
                    0x1000,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0x60000, 0x60000 },
                    { -0x60000, -0x70000, 0 },
                    2,
            },
            {
                    0x1000,
                    { 0x1000, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0, -0xcb000, 0 },
                    1,
            },
            {
                    0x1000,
                    { 0, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0x60000, 0x60000 },
                    { 0x60000, -0x70000, 0 },
                    2,
            },
    },
    {
            {
                    0x1998,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x60000, 0x68000, 0 },
                    0,
            },
            {
                    0x1000,
                    { 0x800, 0x400, 0 },
                    { -0x20000, 0x20000, 0, 0x80000 },
                    { 0, -0xcb000, 0 },
                    5,
            },
            {
                    0x1998,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x60000, 0x68000, 0 },
                    0,
            },
    },
    {
            {
                    0x1998,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x60000, -0xd0000, 0 },
                    0,
            },
            {
                    0x1000,
                    { 0x1000, 0x1000, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0, -0x20000, 0 },
                    3,
            },
            {
                    0x1998,
                    { 0, 0, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x60000, -0xd0000, 0 },
                    0,
            },
    },
    {
            {
                    0x1000,
                    { 0x1000, -0x1000, 0 },
                    { -0x60000, 0x60000, -0xc0000, -0x18000 },
                    { -0x60000, -0x18000, 0 },
                    6,
            },
            {
                    0x1000,
                    { 0, 0x1000, 0 },
                    { 0xc0000, 0xc0000, -0x60000, 0x60000 },
                    { 0x60000, 0x68000, 0 },
                    2,
            },
            {
                    0x1000,
                    { -0x1000, -0x1000, 0 },
                    { -0x60000, 0x60000, -0xc0000, -0x18000 },
                    { 0x60000, -0x18000, 0 },
                    7,
            },
    },
    {
            {
                    0x1000,
                    { 0x1000, 0x800, 0 },
                    { -0x20000, 0x20000, 0, 0x100000 },
                    { -0x40000, -0xcb000, 0 },
                    5,
            },
            {
                    0x1000,
                    { 0x1000, 0x800, 0 },
                    { -0x20000, 0x20000, 0, 0x100000 },
                    { 0, -0xcb000, 0 },
                    5,
            },
            {
                    0x1000,
                    { 0x1000, 0x800, 0 },
                    { -0x20000, 0x20000, 0, 0x100000 },
                    { 0x40000, -0xcb000, 0 },
                    5,
            },
    },
    {
            {
                    0x1000,
                    { 0, 0x1400, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x68000, 0x78000, 0 },
                    8,
            },
            {
                    0x1000,
                    { 0, -0x1400, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { -0x68000, -0x68000, 0 },
                    9,
            },
            {
                    0x1000,
                    { 0, 0x1400, 0 },
                    { -0xc0000, 0xc0000, -0xc0000, 0xc0000 },
                    { 0x68000, -0x68000, 0 },
                    9,
            },
    },
};
extern MinigameCamera* s_mg_sub_camera;
}
extern void jump2_popup_spawn(int x, int y, int number);

static inline dMg3DHeyhoObjAdapter_c* jump_adapter(int i)
{
    return (dMg3DHeyhoObjAdapter_c*)s_jump_adapters[i];
}

static inline void set_anchor(dMg3DHeyhoObjAdapter_c* adapter, const FxVec3& pos)
{
    adapter->m_anchor.x = pos.x;
    adapter->m_anchor.y = pos.y;
    adapter->m_anchor.z = pos.z;
}

HostShyGuy::HostShyGuy()
{ }

HostShyGuy::~HostShyGuy()
{
    g_mg_p_heyho_mini_model_file.release();
    g_mg_p_heyho_wait_anim_file.release();
}

int HostShyGuy::load_resources()
{
    BMDFile* m = dExtSimpleModel_c::load_file(g_mg_p_heyho_mini_model_file);
    BCAFile* a = dExtFrameCtrl_c::load_file(g_mg_p_heyho_wait_anim_file);
    if (m_anm_model.set_file(m, 1, -1) == 0) {
        return 0;
    }
    m_anm_model.set_anim(a, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_anm_model.clear_material_flags(1);
    m_anm_model.set_material_flags(2);
    int b = g_current_scene->actor_id_value == MG_PROFILE_JUMP2;
    if (b != 0) {
        m_anm_model.set_diffuse_color(GX_RGB(31, 31, 31));
        m_anm_model.set_ambient_color(GX_RGB(0, 10, 31));
    }
    update_matrix();
    set_idle();
    return 1;
}

static inline int GoalX(const ShyGuyPath* path)
{
    return path->goal.x;
}

void HostShyGuy::start_motion_fly_in(const ShyGuyPath* path)
{
    static FxVec3 s_heyho_start_motion_fly_in_left256(-HEYHO_SIDE_OFFSET, 0, 0);
    static FxVec3 s_heyho_start_motion_fly_in_right256(HEYHO_SIDE_OFFSET, 0, 0);

    m_path = *path;

    if (GoalX(&m_path) > 0) {
        m_pos.x = m_path.goal.x;
        m_pos.y = m_path.goal.y;
        m_pos.z = m_path.goal.z;
        VEC_Add(&m_pos, &s_heyho_start_motion_fly_in_right256, &m_pos);
    } else {
        m_pos.x = m_path.goal.x;
        m_pos.y = m_path.goal.y;
        m_pos.z = m_path.goal.z;
        VEC_Add(&m_pos, &s_heyho_start_motion_fly_in_left256, &m_pos);
    }

    m_scale.x = FX32_CONST(1.25);
    m_scale.y = FX32_CONST(1.25);
    m_scale.z = FX32_CONST(1.25);
    m_size = m_path.base_size;
    m_lean = 0;
    m_delay = HEYHO_ENTER_DELAY;
    m_separated = 0;
    m_motion = &HostShyGuy::motion_fly_in;
}

void HostShyGuy::motion_fly_in()
{
    m_phase += HEYHO_PHASE_STEP;

    m_vel.x = FX_MUL(m_path.goal.x - m_pos.x, HEYHO_EASE);
    m_vel.y = FX_MUL(m_path.goal.y - m_pos.y, HEYHO_EASE);
    m_vel.z = FX_MUL(m_path.goal.z - m_pos.z, HEYHO_EASE);
    VEC_Add(&m_pos, &m_vel, &m_pos);

    if ((m_vel.x < 0 ? -m_vel.x : m_vel.x) < HEYHO_ARRIVE_SPEED
        && (m_vel.y < 0 ? -m_vel.y : m_vel.y) < HEYHO_ARRIVE_SPEED) {
        m_pos.x = m_path.goal.x;
        m_pos.y = m_path.goal.y;
        m_pos.z = m_path.goal.z;

        switch (m_path.move_kind) {
            case HEYHO_MOVE_HOVER:
                start_motion_hover();
                break;
            case HEYHO_MOVE_PATROL_BOB:
                start_motion_patrol_bob();
                break;
            case HEYHO_MOVE_BOB_VERTICAL:
                start_motion_bob_vertical();
                break;
            case HEYHO_MOVE_BOUNCE_NEAR:
                start_motion_bounce_near();
                break;
            case HEYHO_MOVE_V_SHAPE:
                start_motion_v_shape();
                break;
            case HEYHO_MOVE_BOUNCE_IN_RANGE:
                start_motion_bounce_in_range();
                break;
            case HEYHO_MOVE_DIAGONAL:
                start_motion_diagonal();
                break;
            case HEYHO_MOVE_DIAGONAL_MIRROR:
                start_motion_diagonal_mirror();
                break;
            case HEYHO_MOVE_CIRCLE_UPPER:
                start_motion_circle_upper();
                break;
            case HEYHO_MOVE_CIRCLE_LOWER:
                start_motion_circle_lower();
                break;
            case HEYHO_MOVE_CHASE:
                start_motion_chase();
                break;
            default:
                start_motion_hover();
                break;
        }
    }

    approach_linear2(m_delay, 0, 1);
    if (m_delay != 1)
        return;
    d3_d_play_se_at_x(NCS_SE_MGS_HEIHOFLY, m_pos.x);
}

void HostShyGuy::start_motion_regroup(const ShyGuyPath* path)
{
    static FxVec3 s_heyho_start_motion_regroup_left256(-HEYHO_SIDE_OFFSET, 0, 0);
    static FxVec3 s_heyho_start_motion_regroup_right256(HEYHO_SIDE_OFFSET, 0, 0);

    m_path = *path;

    if (GoalX(&m_path) > 0) {
        m_pos.x = m_path.goal.x;
        m_pos.y = m_path.goal.y;
        m_pos.z = m_path.goal.z;
        VEC_Add(&m_pos, &s_heyho_start_motion_regroup_right256, &m_pos);
    } else {
        m_pos.x = m_path.goal.x;
        m_pos.y = m_path.goal.y;
        m_pos.z = m_path.goal.z;
        VEC_Add(&m_pos, &s_heyho_start_motion_regroup_left256, &m_pos);
    }

    m_delay = HEYHO_ENTER_DELAY;
    m_scale.x = FX32_CONST(1.25);
    m_scale.y = FX32_CONST(1.25);
    m_scale.z = FX32_CONST(1.25);
    m_size = m_path.base_size;
    m_lean = 0;
    m_separated = 0;
    m_motion = &HostShyGuy::motion_regroup;
}

void HostShyGuy::motion_regroup()
{
    int vx, vy;

    m_phase += HEYHO_PHASE_STEP;

    m_vel.x = FX_MUL(m_path.goal.x - m_pos.x, HEYHO_EASE);
    m_vel.y = FX_MUL(m_path.goal.y - m_pos.y, HEYHO_EASE);
    m_vel.z = FX_MUL(m_path.goal.z - m_pos.z, HEYHO_EASE);

    VEC_Add(&m_pos, &m_vel, &m_pos);

    vx = m_vel.x;
    if (vx < 0)
        vx = -vx;
    if (vx < HEYHO_REGROUP_ARRIVE_SPEED) {
        vy = m_vel.y;
        if (vy < 0)
            vy = -vy;
        if (vy < HEYHO_REGROUP_ARRIVE_SPEED) {
            m_pos.x = m_path.goal.x;
            m_pos.y = m_path.goal.y;
            m_pos.z = m_path.goal.z;

            switch (m_path.move_kind) {
                case HEYHO_MOVE_HOVER:
                    start_motion_hover();
                    break;
                case HEYHO_MOVE_PATROL_BOB:
                    start_motion_patrol_bob();
                    break;
                case HEYHO_MOVE_BOB_VERTICAL:
                    start_motion_bob_vertical();
                    break;
                case HEYHO_MOVE_BOUNCE_NEAR:
                    start_motion_bounce_near();
                    break;
                case HEYHO_MOVE_V_SHAPE:
                    start_motion_v_shape();
                    break;
                case HEYHO_MOVE_BOUNCE_IN_RANGE:
                    start_motion_bounce_in_range();
                    break;
                case HEYHO_MOVE_DIAGONAL:
                    start_motion_diagonal();
                    break;
                case HEYHO_MOVE_DIAGONAL_MIRROR:
                    start_motion_diagonal_mirror();
                    break;
                case HEYHO_MOVE_CIRCLE_UPPER:
                    start_motion_circle_upper();
                    break;
                case HEYHO_MOVE_CIRCLE_LOWER:
                    start_motion_circle_lower();
                    break;
                case HEYHO_MOVE_CHASE:
                    start_motion_chase();
                    break;
                default:
                    start_motion_hover();
                    break;
            }

            d3_d_play_se_at_x(NCS_SE_MGS_HEIHOFLY, m_pos.x);
        }
    }

    approach_linear2(m_delay, 0, 1);

    if (m_delay == 1) {
        d3_d_play_se_at_x(NCS_SE_MGS_HEIHOFLY, m_pos.x);
    }

    if (VEC_Mag(&m_vel) < FX32_ONE) {
        check_hit_b();
    } else {
        check_hit_a();
    }
}

void HostShyGuy::react()
{
    FxVec3 locals[3];

    if (m_motion == &HostShyGuy::run_idle)
        return;
    if (m_motion == &HostShyGuy::motion_hit_spin)
        return;

    static FxVec3 s_heyho_react_left256(-HEYHO_SIDE_OFFSET, 0, 0);
    static FxVec3 s_heyho_react_right256(HEYHO_SIDE_OFFSET, 0, 0);

    if (m_pos.x > 0) {
        vec3_add(&locals[1], &m_pos, &s_heyho_react_right256);
        m_waypoint.x = locals[1].x;
        m_waypoint.y = locals[1].y;
        m_waypoint.z = locals[1].z;
    } else {
        vec3_add(&locals[2], &m_pos, &s_heyho_react_left256);
        m_waypoint.x = locals[2].x;
        m_waypoint.y = locals[2].y;
        m_waypoint.z = locals[2].z;
    }

    m_scale.x = FX32_CONST(1.25);
    m_scale.y = FX32_CONST(1.25);
    m_scale.z = FX32_CONST(1.25);
    m_motion = &HostShyGuy::motion_leave;
}

void HostShyGuy::motion_leave()
{
    FxVec3 diff, scaled;
    int x, y;
    m_phase += HEYHO_PHASE_STEP;
    vec3_sub(&diff, &m_waypoint, &m_pos);
    vec3_mul_scalar(&scaled, &diff, HEYHO_EASE);
    m_vel.x = scaled.x;
    m_vel.y = scaled.y;
    m_vel.z = scaled.z;
    VEC_Add(&m_pos, &m_vel, &m_pos);
    if (m_vel.x > 0)
        approach_linear(m_lean, HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
    else
        approach_linear(m_lean, -HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
    x = m_vel.x;
    if (x < 0)
        x = -x;
    if (x >= HEYHO_LEAVE_STOP_SPEED)
        return;
    y = m_vel.y;
    if (y < 0)
        y = -y;
    if (y >= HEYHO_LEAVE_STOP_SPEED)
        return;
    set_idle();
}

void HostShyGuy::start_motion_hover()
{
    m_lean = 0;
    m_motion = &HostShyGuy::motion_hover;
}

void HostShyGuy::motion_hover()
{
    m_phase += HEYHO_PHASE_STEP;
    m_vel.x = 0;
    m_vel.y = FX_SinIdx((u16)m_phase >> 4) >> 3;
    m_pos.y += m_vel.y;
    check_hit_b();
}

void HostShyGuy::start_motion_patrol_bob()
{
    m_vel.x = FX32_CONST(0.5);
    m_vel.y = 0;
    m_vel.z = 0;
    m_motion = &HostShyGuy::motion_patrol_bob;
}

void HostShyGuy::motion_patrol_bob()
{
    int v, w;
    m_phase += HEYHO_PHASE_STEP;
    m_vel.y = FX_SinIdx((u16)m_phase >> 4) >> 3;
    VEC_Add(&m_pos, &m_vel, &m_pos);
    v = m_vel.x;
    if (v < 0 && m_pos.x < -FX32_CONST(104))
        m_vel.x = -v;
    else if (v > 0 && m_pos.x > FX32_CONST(104))
        m_vel.x = -v;
    w = m_vel.x;
    if (w > 0)
        approach_linear(m_lean, HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
    else
        approach_linear(m_lean, -HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
    check_hit_b();
}

void HostShyGuy::start_motion_bob_vertical()
{
    m_vel.x = 0;
    m_vel.y = FX32_CONST(0.5);
    m_vel.z = 0;
    m_motion = &HostShyGuy::motion_bob_vertical;
    m_lean = 0;
}

void HostShyGuy::motion_bob_vertical()
{
    int goal_y = m_path.goal.y;
    int pos_y = m_pos.y;
    if (pos_y < goal_y + m_path.range.bottom && m_vel.y < 0) {
        m_vel.y = -m_vel.y;
        m_phase = 0;
    } else if (pos_y > goal_y + m_path.range.top && m_vel.y > 0) {
        m_vel.y = -m_vel.y;
        m_phase = 0;
    }
    VEC_Add(&m_pos, &m_vel, &m_pos);
    check_hit_b();
}

void HostShyGuy::start_motion_bounce_near()
{
    m_lean = 0;
    m_vel.x = m_path.start_vel.x;
    m_vel.y = m_path.start_vel.y;
    m_vel.z = m_path.start_vel.z;
    m_motion = &HostShyGuy::motion_bounce_near;
}

void HostShyGuy::motion_bounce_near()
{
    int goal_y = m_path.goal.y;
    int pos_y = m_pos.y;
    if (pos_y < goal_y && m_vel.y < 0) {
        m_vel.y = -m_vel.y;
        m_phase = 0;
    } else if (pos_y > goal_y + FX32_CONST(96) && m_vel.y > 0) {
        m_vel.y = -m_vel.y;
        m_phase = 0;
    }

    int goalX = m_path.goal.x;
    int pos_x = m_pos.x;
    if (pos_x < goalX - FX32_CONST(96) && m_vel.x < 0) {
        m_vel.x = -m_vel.x;
        m_phase = 0;
    } else if (pos_x > goalX + FX32_CONST(96) && m_vel.x > 0) {
        m_vel.x = -m_vel.x;
        m_phase = 0;
    }

    VEC_Add(&m_pos, &m_vel, &m_pos);
    if (m_vel.x > 0)
        approach_linear(m_lean, HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
    else
        approach_linear(m_lean, -HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
    check_hit_b();
}

void HostShyGuy::start_motion_v_shape()
{
    FxVec3 v0, v1, v2, d0, d1, d2, diff;
    int len0, len1, len2;

    m_lean = 0;
    m_vel.x = m_path.start_vel.x;
    m_vel.y = m_path.start_vel.y;
    m_vel.z = m_path.start_vel.z;
    m_speed = VEC_Mag(&m_vel);

    {
        int y = m_path.range.top;
        int x = m_path.range.left;
        v0.x = x;
        v0.y = y;
        v0.z = 0;
    }
    {
        int y = m_path.range.top;
        int x = m_path.range.right;
        v1.x = x;
        v1.y = y;
        v1.z = 0;
    }
    {
        int a = m_path.range.left;
        int b = m_path.range.right;
        int c = m_path.range.bottom;
        v2.x = (a + b) >> 1;
        v2.y = c;
        v2.z = 0;
    }

    vec3_sub(&d0, &v0, &m_pos);
    len0 = VEC_Mag(&d0);
    vec3_sub(&d1, &v1, &m_pos);
    len1 = VEC_Mag(&d1);
    vec3_sub(&d2, &v2, &m_pos);
    len2 = VEC_Mag(&d2);

    if (len2 < len1 && len2 < len0) {
        m_waypoint.x = v2.x;
        m_waypoint.y = v2.y;
        m_waypoint.z = v2.z;
    } else if (len1 < len0) {
        m_waypoint.x = v1.x;
        m_waypoint.y = v1.y;
        m_waypoint.z = v1.z;
    } else {
        m_waypoint.x = v0.x;
        m_waypoint.y = v0.y;
        m_waypoint.z = v0.z;
    }

    vec3_sub(&diff, &m_waypoint, &m_pos);
    m_vel.x = diff.x;
    m_vel.y = diff.y;
    m_vel.z = diff.z;
    if (normalize_vec3_if_non_zero(&m_vel) == 0) {
        m_vel.x = m_path.start_vel.x;
        m_vel.y = m_path.start_vel.y;
        m_vel.z = m_path.start_vel.z;
    } else {
        vec3_mul_scalar_in_place(&m_vel, m_speed);
    }

    m_motion = &HostShyGuy::motion_v_shape;
}

void HostShyGuy::motion_v_shape()
{
    FxVec3 to_top, up_dir, to_bottom, down_dir;
    int x_moving, r0v;
    int t;

    t = m_vel.x;
    x_moving = approach_linear(m_pos.x, m_waypoint.x, t < 0 ? -t : t);
    t = m_vel.y;
    r0v = approach_linear(m_pos.y, m_waypoint.y, t < 0 ? -t : t);

    if (x_moving != 0 && r0v != 0 && m_waypoint.y == m_path.range.bottom) {
        int vel_x = m_vel.x;
        if (vel_x > 0) {
            m_waypoint.x = m_path.range.right;
            m_waypoint.y = m_path.range.top;
        } else {
            m_waypoint.x = m_path.range.left;
            m_waypoint.y = m_path.range.top;
        }
        vec3_sub(&to_top, &m_waypoint, &m_pos);
        m_vel.x = to_top.x;
        m_vel.y = to_top.y;
        m_vel.z = to_top.z;
        vec3_normalize_to(&up_dir, &m_vel);
        vec3_mul_scalar_in_place(&m_vel, m_speed);
        m_phase = 0;
    } else if (x_moving != 0 && r0v != 0 && m_waypoint.y == m_path.range.top) {
        m_waypoint.x = (m_path.range.left + m_path.range.right) >> 1;
        m_waypoint.y = m_path.range.bottom;
        vec3_sub(&to_bottom, &m_waypoint, &m_pos);
        m_vel.x = to_bottom.x;
        m_vel.y = to_bottom.y;
        m_vel.z = to_bottom.z;
        vec3_normalize_to(&down_dir, &m_vel);
        vec3_mul_scalar_in_place(&m_vel, m_speed);
        m_phase = 0;
    }

    if (m_vel.x > 0)
        approach_linear(m_lean, HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
    else
        approach_linear(m_lean, -HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);

    check_hit_b();
}

void HostShyGuy::start_motion_bounce_in_range()
{
    m_vel.x = m_path.start_vel.x;
    m_vel.y = m_path.start_vel.y;
    m_vel.z = m_path.start_vel.z;
    m_motion = &HostShyGuy::motion_bounce_in_range;
}

void HostShyGuy::motion_bounce_in_range()
{
    int vx = m_vel.x;
    if (vx < 0 && m_pos.x < m_path.goal.x + m_path.range.left) {
        m_vel.x = -vx;
    } else if (vx > 0 && m_pos.x > m_path.goal.x + m_path.range.right) {
        m_vel.x = -vx;
    }
    int vy = m_vel.y;
    if (vy < 0 && m_pos.y < m_path.goal.y + m_path.range.bottom) {
        m_vel.y = -vy;
    } else if (vy > 0 && m_pos.y > m_path.goal.y + m_path.range.top) {
        m_vel.y = -vy;
    }
    VEC_Add(&m_pos, &m_vel, &m_pos);
    if (m_vel.x > 0)
        approach_linear(m_lean, HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
    else
        approach_linear(m_lean, -HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
    check_hit_b();
}

void HostShyGuy::start_motion_diagonal()
{
    FxVec3 a, b, da, db, t;
    int la;
    int ay, ax, by, bx;
    m_vel.x = m_path.start_vel.x;
    m_vel.y = m_path.start_vel.y;
    m_vel.z = m_path.start_vel.z;
    m_speed = VEC_Mag(&m_vel);
    m_lean = 0;
    ay = m_path.range.top;
    ax = m_path.range.left;
    a.x = ax;
    a.y = ay;
    a.z = 0;
    by = m_path.range.bottom;
    bx = m_path.range.right;
    b.x = bx;
    b.y = by;
    b.z = 0;
    vec3_sub(&da, &a, &m_pos);
    la = VEC_Mag(&da);
    vec3_sub(&db, &b, &m_pos);
    if (VEC_Mag(&db) < la) {
        m_waypoint.x = a.x;
        m_waypoint.y = a.y;
        m_waypoint.z = a.z;
    } else {
        m_waypoint.x = b.x;
        m_waypoint.y = b.y;
        m_waypoint.z = b.z;
    }
    vec3_sub(&t, &m_waypoint, &m_pos);
    m_vel.x = t.x;
    m_vel.y = t.y;
    m_vel.z = t.z;
    if (normalize_vec3_if_non_zero(&m_vel) == 0) {
        m_vel.x = m_path.start_vel.x;
        m_vel.y = m_path.start_vel.y;
        m_vel.z = m_path.start_vel.z;
    } else {
        vec3_mul_scalar_in_place(&m_vel, m_speed);
    }
    m_motion = &HostShyGuy::motion_diagonal;
}

void HostShyGuy::motion_diagonal()
{
    FxVec3 to_top, up_dir, to_bottom, down_dir;
    int x_moving, r0v;
    int t;

    t = m_vel.x;
    x_moving = approach_linear(m_pos.x, m_waypoint.x, t < 0 ? -t : t);
    t = m_vel.y;
    r0v = approach_linear(m_pos.y, m_waypoint.y, t < 0 ? -t : t);

    if (x_moving != 0 && r0v != 0 && m_waypoint.y == m_path.range.bottom) {
        m_waypoint.x = m_path.range.left;
        m_waypoint.y = m_path.range.top;
        vec3_sub(&to_top, &m_waypoint, &m_pos);
        m_vel.x = to_top.x;
        m_vel.y = to_top.y;
        m_vel.z = to_top.z;
        vec3_normalize_to(&up_dir, &m_vel);
        vec3_mul_scalar_in_place(&m_vel, m_speed);
        m_phase = 0;
    } else if (x_moving != 0 && r0v != 0 && m_waypoint.y == m_path.range.top) {
        m_waypoint.x = m_path.range.right;
        m_waypoint.y = m_path.range.bottom;
        vec3_sub(&to_bottom, &m_waypoint, &m_pos);
        m_vel.x = to_bottom.x;
        m_vel.y = to_bottom.y;
        m_vel.z = to_bottom.z;
        vec3_normalize_to(&down_dir, &m_vel);
        vec3_mul_scalar_in_place(&m_vel, m_speed);
        m_phase = 0;
    }

    if (m_vel.x > 0)
        approach_linear(m_lean, HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
    else
        approach_linear(m_lean, -HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);

    check_hit_b();
}

void HostShyGuy::start_motion_diagonal_mirror()
{
    FxVec3 a, b, da, db, t;
    int la;
    int ay, ax, by, bx;
    m_vel.x = m_path.start_vel.x;
    m_vel.y = m_path.start_vel.y;
    m_vel.z = m_path.start_vel.z;
    m_speed = VEC_Mag(&m_vel);
    m_lean = 0;
    ay = m_path.range.top;
    ax = m_path.range.right;
    a.x = ax;
    a.y = ay;
    a.z = 0;
    by = m_path.range.bottom;
    bx = m_path.range.left;
    b.x = bx;
    b.y = by;
    b.z = 0;
    vec3_sub(&da, &a, &m_pos);
    la = VEC_Mag(&da);
    vec3_sub(&db, &b, &m_pos);
    if (VEC_Mag(&db) < la) {
        m_waypoint.x = a.x;
        m_waypoint.y = a.y;
        m_waypoint.z = a.z;
    } else {
        m_waypoint.x = b.x;
        m_waypoint.y = b.y;
        m_waypoint.z = b.z;
    }
    vec3_sub(&t, &m_waypoint, &m_pos);
    m_vel.x = t.x;
    m_vel.y = t.y;
    m_vel.z = t.z;
    if (normalize_vec3_if_non_zero(&m_vel) == 0) {
        m_vel.x = m_path.start_vel.x;
        m_vel.y = m_path.start_vel.y;
        m_vel.z = m_path.start_vel.z;
    } else {
        vec3_mul_scalar_in_place(&m_vel, m_speed);
    }
    m_motion = &HostShyGuy::motion_diagonal_mirror;
}

void HostShyGuy::motion_diagonal_mirror()
{
    FxVec3 to_top, up_dir, to_bottom, down_dir;
    int x_moving, r0v;
    int t;

    t = m_vel.x;
    x_moving = approach_linear(m_pos.x, m_waypoint.x, t < 0 ? -t : t);
    t = m_vel.y;
    r0v = approach_linear(m_pos.y, m_waypoint.y, t < 0 ? -t : t);

    if (x_moving != 0 && r0v != 0 && m_waypoint.y == m_path.range.bottom) {
        m_waypoint.x = m_path.range.right;
        m_waypoint.y = m_path.range.top;
        vec3_sub(&to_top, &m_waypoint, &m_pos);
        m_vel.x = to_top.x;
        m_vel.y = to_top.y;
        m_vel.z = to_top.z;
        vec3_normalize_to(&up_dir, &m_vel);
        vec3_mul_scalar_in_place(&m_vel, m_speed);
        m_phase = 0;
    } else if (x_moving != 0 && r0v != 0 && m_waypoint.y == m_path.range.top) {
        m_waypoint.x = m_path.range.left;
        m_waypoint.y = m_path.range.bottom;
        vec3_sub(&to_bottom, &m_waypoint, &m_pos);
        m_vel.x = to_bottom.x;
        m_vel.y = to_bottom.y;
        m_vel.z = to_bottom.z;
        vec3_normalize_to(&down_dir, &m_vel);
        vec3_mul_scalar_in_place(&m_vel, m_speed);
        m_phase = 0;
    }

    if (m_vel.x > 0)
        approach_linear(m_lean, HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
    else
        approach_linear(m_lean, -HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);

    check_hit_b();
}

void HostShyGuy::start_motion_circle_upper()
{
    m_lean = 0;
    m_vel.x = m_path.start_vel.x;
    m_vel.y = m_path.start_vel.y;
    m_vel.z = m_path.start_vel.z;
    m_motion = &HostShyGuy::motion_circle_upper;
}

void HostShyGuy::motion_circle_upper()
{
    int vx = m_vel.x;
    if (vx < 0 && m_pos.x < -FX32_CONST(104)) {
        m_vel.y = -vx;
        m_vel.x = 0;
    } else if (vx > 0 && m_pos.x > FX32_CONST(104)) {
        m_vel.y = -vx;
        m_vel.x = 0;
    }
    int vy = m_vel.y;
    if (vy < 0 && m_pos.y < FX32_CONST(32)) {
        m_vel.x = vy;
        m_vel.y = 0;
    } else if (vy > 0 && m_pos.y > FX32_CONST(192)) {
        m_vel.x = vy;
        m_vel.y = 0;
    }
    VEC_Add(&m_pos, &m_vel, &m_pos);
    if (m_vel.x > 0)
        approach_linear(m_lean, HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
    else
        approach_linear(m_lean, -HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
    check_hit_b();
}

void HostShyGuy::start_motion_circle_lower()
{
    m_lean = 0;
    m_vel.x = m_path.start_vel.x;
    m_vel.y = m_path.start_vel.y;
    m_vel.z = m_path.start_vel.z;
    m_motion = &HostShyGuy::motion_circle_lower;
}

void HostShyGuy::motion_circle_lower()
{
    int vx = m_vel.x;
    if (vx < 0 && m_pos.x < -FX32_CONST(104)) {
        m_vel.y = vx;
        m_vel.x = 0;
    } else if (vx > 0 && m_pos.x > FX32_CONST(104)) {
        m_vel.y = vx;
        m_vel.x = 0;
    }
    int vy = m_vel.y;
    if (vy < 0 && m_pos.y < -FX32_CONST(200)) {
        m_vel.x = -vy;
        m_vel.y = 0;
    } else if (vy > 0 && m_pos.y > -FX32_CONST(32)) {
        m_vel.x = -vy;
        m_vel.y = 0;
    }
    VEC_Add(&m_pos, &m_vel, &m_pos);
    if (m_vel.x > 0)
        approach_linear(m_lean, HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
    else
        approach_linear(m_lean, -HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
    check_hit_b();
}

void HostShyGuy::start_motion_chase()
{
    m_lean = 0;
    m_delay = RAND_FX_SCALE(HEYHO_LEAVE_DELAY_RAND) + HEYHO_LEAVE_DELAY_MIN;
    m_waypoint.x = m_pos.x;
    m_waypoint.y = m_pos.y;
    m_waypoint.z = m_pos.z;
    m_vel.x = m_path.start_vel.x;
    m_vel.y = m_path.start_vel.y;
    m_vel.z = m_path.start_vel.z;
    m_motion = &HostShyGuy::motion_chase;
}

void HostShyGuy::motion_chase()
{
    dMg3DHeyhoObjAdapter_c* best;
    FxVec3 bp;
    FxVec3 op;
    FxVec3 delta;
    FxVec3 nrm;
    FxVec3 cand;
    FxVec3 dir;
    FxVec3 diff;
    FxVec3 scaled;
    FxVec3 proj;
    FxVec3 sc2;
    FxVec3 tgt;
    FxVec3 vel;
    int bm, i, ra, rb;

    if (m_separated != 0) {
        approach_linear(m_waypoint.x, m_pos.x, FX32_ONE);
        approach_linear(m_waypoint.y, m_pos.y, FX32_ONE);
    }
    {
        int t = m_vel.x;
        if (t < 0)
            t = -t;
        ra = approach_linear(m_pos.x, m_waypoint.x, t);
    }
    {
        int t = m_vel.y;
        if (t < 0)
            t = -t;
        rb = approach_linear(m_pos.y, m_waypoint.y, t);
    }
    if (ra != 0)
        m_vel.x = 0;
    if (rb != 0)
        m_vel.y = 0;
    if (ra != 0 && rb != 0 && approach_linear(m_lean, 0, HEYHO_LEAN_STEP) != 0
        && approach_linear2(m_delay, 0, 1) != 0) {
        best = 0;
        bm = HEYHO_AVOID_RANGE;
        for (i = 0; i < HEYHO_NUM_JUMPERS; i++) {
            if (jump_adapter(i)->is_launched() != 0) {
                int dot;
                const FxVec3* pos = (const FxVec3*)jump_adapter(i)->get_pos();
                op = *pos;
                vec3_sub(&delta, &m_pos, &op);
                const FxVec3* vel = (const FxVec3*)jump_adapter(i)->get_velocity();
                nrm = *vel;
                if (normalize_vec3_if_non_zero(&nrm) != 0) {
                    dot = VEC_DotProduct(&nrm, &delta);
                    if (dot > 0) {
                        int d;
                        vec3_mul_scalar(&scaled, &nrm, dot);
                        vec3_add(&proj, &op, &scaled);
                        cand.x = proj.x;
                        cand.y = proj.y;
                        cand.z = proj.z;
                        d = vec3_dist(&m_pos, &cand);
                        if (d < bm) {
                            best = jump_adapter(i);
                            bp = cand;
                            bm = d;
                        }
                    }
                }
            }
        }
        if (best != 0) {
            vec3_sub(&dir, &m_pos, &bp);
            if (normalize_vec3_if_non_zero(&dir) == 0) {
                dir.x = FX32_ONE;
                dir.y = 0;
                dir.z = 0;
            }
            vec3_mul_scalar(&sc2, &dir, HEYHO_FLEE_DISTANCE);
            vec3_add(&tgt, &m_pos, &sc2);
            m_waypoint.x = tgt.x;
            m_waypoint.y = tgt.y;
            m_waypoint.z = tgt.z;
            {
                int v2 = m_waypoint.x;
                if (v2 < -HEYHO_AREA_MAX_X)
                    v2 = -HEYHO_AREA_MAX_X;
                else if (v2 > HEYHO_AREA_MAX_X)
                    v2 = HEYHO_AREA_MAX_X;
                m_waypoint.x = v2;
            }
            {
                int v3 = m_waypoint.y;
                if (v3 < HEYHO_AREA_MIN_Y)
                    v3 = HEYHO_AREA_MIN_Y;
                else if (v3 > HEYHO_AREA_MAX_Y)
                    v3 = HEYHO_AREA_MAX_Y;
                m_waypoint.y = v3;
            }
            {
                int len;
                vec3_sub(&diff, &m_waypoint, &m_pos);
                len = VEC_Mag(&m_path.start_vel);
                if (normalize_vec3_if_non_zero(&diff) != 0) {
                    vec3_mul_scalar(&vel, &diff, len);
                    m_vel.x = vel.x;
                    m_vel.y = vel.y;
                    m_vel.z = vel.z;
                } else {
                    int w = FX_MUL(len, HEYHO_DIAG_SCALE);
                    m_vel.x = w;
                    m_vel.y = w;
                }
            }
            m_delay = RAND_FX_SCALE(HEYHO_LEAVE_DELAY_RAND) + HEYHO_LEAVE_DELAY_MIN;
        }
    } else {
        int df = m_waypoint.x - m_pos.x;
        if (df > 0)
            approach_linear(m_lean, HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
        else if (df < 0)
            approach_linear(m_lean, -HEYHO_LEAN_MAX, HEYHO_LEAN_STEP);
    }
    check_hit_b();
}

void HostShyGuy::start_motion_hit_spin()
{
    m_phase = 0;
    d3_d_play_se_at_x(NCS_SE_MGS_MUGYU, m_pos.x);
    m_motion = &HostShyGuy::motion_hit_spin;
}

void HostShyGuy::motion_hit_spin()
{
    if (m_phase < HEYHO_HIT_SPIN_END) {
        int ang, scale_x;
        m_phase += HEYHO_HIT_SPIN_STEP;
        ang = (u16)m_phase >> 4;
        scale_x = FX_MUL((FX_SinIdx(ang) >> 1) + FX32_ONE, HEYHO_HIT_SCALE);
        m_scale.x = scale_x;
        m_scale.y = FX_MUL((FX_CosIdx(ang) >> 1) + FX32_CONST(0.5), HEYHO_HIT_SCALE);
        m_scale.z = scale_x;
        return;
    }
    d3_d_play_se_at_x(NCS_SE_MGS_KIERU, m_pos.x);
    settle();
}

void HostShyGuy::settle()
{
    ParticleFx::EffectSystem* a;
    ParticleFx::EffectSystem* b;
    int v0, v1;
    int t;

    a = (ParticleFx::EffectSystem*)ParticleFx::EffectSystem::new_simple(
            PTCL_POOF_DUST_A, m_pos.x << 3, m_pos.y << 3, m_pos.z << 3
    );
    b = (ParticleFx::EffectSystem*)ParticleFx::EffectSystem::new_simple(
            PTCL_POOF_DUST_B, m_pos.x << 3, m_pos.y << 3, m_pos.z << 3
    );
    t = (m_size << 0x1c) >> 0x10;
    if (a)
        a->callback_scale = t;
    if (b)
        a->callback_scale = t;

    approach_linear(s_heyho_unsettled_count, 0, 1);
    approach_linear(s_jump_combo_count, MG_COUNTER_MAX, 1);

    if (s_heyho_score_popups != 0) {
        if (m_pos.y > 0) {
            camera_project_to_screen(s_mg_sub_camera, &m_pos, &v0, &v1);
            v1 = v1 - (mg_get_top_screen_y_offset() + HEYHO_SUB_SCREEN_H);
        } else {
            camera_project_to_screen(s_mg_main_camera, &m_pos, &v0, &v1);
        }
        v1 = v1 - HEYHO_POPUP_DY;
        jump2_popup_spawn(v0 << 12, v1 << 12, (short)s_jump_combo_count);
    }

    set_idle();
}

void HostShyGuy::set_idle()
{
    m_motion = &HostShyGuy::run_idle;
}

void HostShyGuy::run_idle()
{ }

void HostShyGuy::refresh_frame()
{
    (this->*m_motion)();
    m_anm_model.advance();
    update_matrix();
}

void HostShyGuy::draw_self()
{
    FxVec3 v;
    if (m_motion == &HostShyGuy::run_idle)
        return;
    vec3_mul_scalar(&v, &m_scale, m_size);
    m_anm_model.render(&v);
}

void HostShyGuy::update_matrix()
{
    MatrixStack::trans_s(m_pos.x, m_pos.y, m_pos.z);
    MatrixStack::yrot_m(m_lean);
    m_anm_model.mat4x3 = MatrixStack::get();
}

void HostShyGuy::check_hit_b()
{
    int i;
    int lim = FX_MUL(m_size, HEYHO_HIT_RANGE);
    int half = lim >> 1;

    for (i = 0; i < HEYHO_NUM_JUMPERS; i++) {
        FxVec3 a;
        FxVec3 b;
        FxVec3 d;
        FxVec3 c;

        if (jump_adapter(i)->is_launched() == 0)
            continue;

        vec3_sub(&a, (const FxVec3*)jump_adapter(i)->get_pos(), &m_pos);
        a.y -= half;
        if (a.y < 0) {
            if (a.y > -FX32_CONST(24))
                a.y = 0;
            else
                a.y += FX32_CONST(24);
        } else {
            if (a.x > FX32_CONST(2))
                a.x -= FX32_CONST(2);
            else if (a.x < -FX32_CONST(2))
                a.x += FX32_CONST(2);
            else
                a.x = 0;
        }

        vec3_sub(&b, (const FxVec3*)jump_adapter(i)->get_velocity(), &m_vel);
        vec3_add(&c, &a, &b);
        if (VEC_Mag(&c) > lim)
            continue;

        if (normalize_vec3_if_non_zero(&a) == 0) {
            jump_adapter(i)->m_command = 1;
            set_anchor(jump_adapter(i), m_pos);
            start_motion_hit_spin();
        }

        d.x = 0;
        d.y = FX32_ONE;
        d.z = 0;
        if (VEC_DotProduct(&d, &a) > 0) {
            jump_adapter(i)->m_command = 1;
            set_anchor(jump_adapter(i), m_pos);
            start_motion_hit_spin();
            return;
        } else {
            jump_adapter(i)->m_command = HEYHO_CMD_HOLD;
            set_anchor(jump_adapter(i), m_pos);
        }
    }
}

void HostShyGuy::check_hit_a()
{
    int i;
    int thresh = FX_MUL(m_size, HEYHO_HIT_RANGE);

    for (i = 0; i < HEYHO_NUM_JUMPERS; i++) {
        FxVec3 disp, rel, up, sum;

        if (jump_adapter(i)->is_launched() == 0)
            continue;

        vec3_sub(&disp, (const FxVec3*)jump_adapter(i)->get_pos(), &m_pos);

        disp.y -= thresh >> 1;
        if (disp.y < 0) {
            if (disp.y > -FX32_CONST(24))
                disp.y = 0;
            else
                disp.y += FX32_CONST(24);
        } else {
            if (disp.x > FX32_CONST(2))
                disp.x -= FX32_CONST(2);
            else if (disp.x < -FX32_CONST(2))
                disp.x += FX32_CONST(2);
            else
                disp.x = 0;
        }

        vec3_sub(&rel, (const FxVec3*)jump_adapter(i)->get_velocity(), &m_vel);
        vec3_add(&sum, &disp, &rel);

        if (VEC_Mag(&sum) > thresh)
            continue;

        if (normalize_vec3_if_non_zero(&disp) == 0) {
            jump_adapter(i)->m_command = 1;
            set_anchor(jump_adapter(i), m_pos);
            start_motion_hit_spin();
        }

        up.x = 0;
        up.y = FX32_ONE;
        up.z = 0;
        if (VEC_DotProduct(&up, &disp) <= 0)
            continue;

        if (rel.y >= 0)
            continue;

        jump_adapter(i)->m_command = 1;
        set_anchor(jump_adapter(i), m_pos);
        start_motion_hit_spin();
        return;
    }
}

int HostShyGuy::is_chasing()
{
    return m_motion != &HostShyGuy::motion_leave && (m_motion != &HostShyGuy::motion_chase || m_lean == 0);
}

int heyho_init_pool(HostShyGuy* heyhos, int count)
{
    int i;
    s_heyho_score_popups = 0;
    s_heyho_count = count;
    s_heyho_unsettled_count = count;
    s_heyhos = heyhos;
    for (i = 0; i < s_heyho_count; i++) {
        if (s_heyhos[i].load_resources() == 0)
            return 0;
    }
    return 1;
}

void heyho_spawn_all(void* owner, int layout)
{
    int i;
    s_heyho_layout = layout;
    s_heyho_spawn_owner = owner;
    s_heyho_unsettled_count = s_heyho_count;
    s_jump_combo_count = 0;
    for (i = 0; i < s_heyho_count; i++) {
        if (i < HEYHO_NUM_LAYOUT_HEYHOS) {
            s_heyhos[i].m_phase = 0;
            s_heyhos[i].start_motion_fly_in(&s_heyho_layout_fly_in_paths[s_heyho_layout][i]);
            s_heyhos[i].update_matrix();
        } else {
            int row = RAND_FX_SCALE(HEYHO_GRID_SIZE);
            int col = RAND_FX_SCALE(HEYHO_GRID_SIZE);
            int j;
            for (j = 0; j < i - HEYHO_NUM_LAYOUT_HEYHOS; j++) {
                if (row == s_heyho_taken_rows[j]) {
                    row = RAND_FX_SCALE(HEYHO_GRID_SIZE);
                    j = 0;
                }
            }
            s_heyho_taken_rows[i - HEYHO_NUM_LAYOUT_HEYHOS] = row;
            s_heyhos[i].m_phase = 0;
            s_heyhos[i].start_motion_fly_in(&s_heyho_fly_in_paths[row][col]);
            s_heyhos[i].update_matrix();
        }
    }
}

void heyho_separate_all(void)
{
    FxVec3 v1;
    FxVec3 v2;
    HostShyGuy* oi;
    HostShyGuy* oj;
    FxVec3* pi;
    FxVec3* pj;
    int i, j, k, t;
    FxVec3* ai;

    for (i = 0; i < s_heyho_count; i++) {
        s_heyhos[i].refresh_frame();
    }
    for (k = 0; k < s_heyho_count; k++) {
        s_heyhos[k].m_separated = 0;
    }
    for (t = 0; t < s_heyho_count; t++) {
        if (s_heyhos[t].is_chasing() != 0) {
            oi = &s_heyhos[t];
            pi = &oi->m_pos;
            ai = &oi->m_vel;
            for (j = t + 1; j < s_heyho_count; j++) {
                if (s_heyhos[j].is_chasing() != 0) {
                    oj = (HostShyGuy*)((long long)(int)&s_heyhos[j]);
                    pj = &oj->m_pos;
                    vec3_sub(&v1, pi, pj);
                    vec3_sub(&v2, ai, &oj->m_vel);
                    if (VEC_Mag(&v1) >= FX32_CONST(18))
                        continue;
                    if (VEC_Mag(&v2) >= FX32_CONST(0.0625))
                        continue;
                    if (normalize_vec3_if_non_zero(&v1) == 0)
                        continue;
                    VEC_Add(pi, &v1, pi);
                    VEC_Subtract(pj, &v1, pj);
                    s_heyhos[t].m_separated = 1;
                    s_heyhos[j].m_separated = 1;
                }
            }
        }
    }
}

void heyho_draw_all(void)
{
    int i;
    for (i = 0; i < s_heyho_count; i++)
        s_heyhos[i].draw_self();
}

void heyho_settle_all(void)
{
    int i;
    for (i = 0; i < s_heyho_count; i++) {
        if (s_heyhos[i].m_motion == &HostShyGuy::run_idle) {
            s_heyhos[i].start_motion_regroup(
                    &s_heyho_settle_paths[RAND_FX_SCALE(HEYHO_SETTLE_ROWS)][RAND_FX_SCALE(HEYHO_SETTLE_COLS)]
            );
            approach_linear(s_heyho_unsettled_count, s_heyho_count, 1);
            return;
        }
    }
}

void heyho_react_all(void)
{
    int i;
    for (i = 0; i < s_heyho_count; i++)
        s_heyhos[i].react();
}

int heyho_all_idle(void)
{
    int i;
    for (i = 0; i < s_heyho_count; i++) {
        if (s_heyhos[i].m_motion != &HostShyGuy::run_idle)
            return 0;
    }
    return 1;
}

dMg3DHeyhoObjAdapter_c::dMg3DHeyhoObjAdapter_c()
    : m_command(0)
{ }

extern "C" {
void* s_heyho_spawn_owner;
int s_heyho_unsettled_count;
int s_jump_combo_count;
int s_heyho_score_popups;
int s_heyho_layout;
HostShyGuy* s_heyhos;
int s_heyho_count;
int s_heyho_taken_rows[3];
char* s_jump_adapters[3];
}

ModelFileRef g_mg_p_heyho_mini_model_file(ASSET_MG_P_HEYHO_MINI_BMD);
AnimationFileRef g_mg_p_heyho_wait_anim_file(ASSET_MG_P_HEYHO_WAIT_BCA);
