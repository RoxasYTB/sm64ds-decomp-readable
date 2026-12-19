#define HOST_BLEND_FRAMES        8
#define HOST_BLEND_FRAMES_QUICK  4
#define HOST_LAMP_ON             0x1f
#define HOST_LAMP_DIM            0x14
#define HOST_LIFE_FRAMES         0xb4
#define HOST_SWAY_DAMPING        0xE00
#define HOST_WALK_SPEED          0x1a9
#define HOST_PAUSE_FRAMES        120
#define HOST_WALK_FRAMES_MIN     0x258
#define HOST_ASPECT              FX32_CONST(4.0 / 3.0)
#define HOST_SCREEN_HALF_H       FX32_CONST(95.5)
#define HOST_SCREEN_HALF_W       FX32_CONST(127.5)
#define HOST_SHUFFLE_FIRST_LEFT  4
#define HOST_SHUFFLE_FIRST_DEAL_AT 3
#define HOST_SHUFFLE_ROUNDS      5
#define HOST_NUM_LAMP_PATTERNS   7
#define HOST_NUM_LAMPS           3
#define HOST_THROW_SOUND_FRAME   0x14
#define HOST_WIN_CLAPS           5
#define HOST_HEAD_BONE           6
#define HOST_TURN_DIVISOR        8
#define HOST_TURN_MAX_STEP       DEG(2.8125)
#define HOST_TURN_MAX_STEP_SLOW  DEG(1.40625)
#define HOST_PATH_LAST           3
#define HOST_CHEER_VOICE         3
#define HOST_SHUFFLE_SOUND_FRAME 4
#define HOST_DEAL_SOUND_FRAME    5
#define HOST_MAT_LIGHT0          1
#define HOST_MAT_LIGHT1          2
#define HOST_DEALER_MAT_DURING_THROW   1
#define HOST_DEALER_MAT_OUTSIDE_THROW  2

#include "base_types.h"
#include "engine/display/fader_brightness.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_controls.h"
#include "nitro/gx/gx_3d_util.h"
#include "engine/collision/view_culling.h"
#include "minigame/minigame_mascot_walker.h"
#include "minigame/minigame_presenter.h"
#include "minigame/card_dealer.h"
#include "minigame/minigame_mascot.h"
#include "minigame/flower_garden_face.h"
#include "engine/model/model_file.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_texture_srt.h"
#include "nitro/gx/gx_background_control.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "minigame/minigame_scene_base.h"
#include "runtime/cxx_runtime.h"
#include "engine/math/course_random.h"
#include "minigame/minigame_camera.h"
#include "engine/math/quaternion_ops.h"
#include "nitro/fx/fx_coprocessor.h"
#include "audio/sound_ids.h"
#include "engine/animation/frame_control.h"

#define ASSET_FACE_LOSE_BCA             0x01f0
#define ASSET_FACE_LOSE_BTP             0x01f1
#define ASSET_FACE_LOSE_ED_BCA          0x01f2
#define ASSET_FACE_LOSE_ED_BTP          0x01f3
#define ASSET_FACE_LOSE_ST_BCA          0x01f4
#define ASSET_FACE_LOSE_ST_BTP          0x01f5
#define ASSET_FACE_MISTAKE_BCA          0x01f6
#define ASSET_FACE_MISTAKE_BTP          0x01f7
#define ASSET_FACE_SMILE_BCA            0x01f8
#define ASSET_FACE_SMILE_BTP            0x01f9
#define ASSET_FACE_SURPRISED_BCA        0x01fa
#define ASSET_FACE_SURPRISED_BTP        0x01fb
#define ASSET_FACE_WAIT_BCA             0x01fc
#define ASSET_FACE_WAIT_BTP             0x01fd
#define ASSET_FACE_WIN_BCA              0x01fe
#define ASSET_FACE_WIN_BTP              0x01ff
#define ASSET_F_DEMO_BACK_BMD           0x0200
#define ASSET_F_PARTS_BMD               0x0201
#define ASSET_KINO_D_BMD                0x0205
#define ASSET_KINO_WAIT_BCA             0x0206
#define ASSET_KINO_WALK_BCA             0x0207
#define ASSET_LUIGI_D_BMD               0x0208
#define ASSET_LUIGI_D_DEAL_BCA          0x0209
#define ASSET_LUIGI_D_DEAL_END_BCA      0x020a
#define ASSET_LUIGI_D_DEAL_END2_BCA     0x020b
#define ASSET_LUIGI_D_DEAL_START_BCA    0x020c
#define ASSET_LUIGI_D_DEAL_WAIT_BCA     0x020d
#define ASSET_LUIGI_D_LOSE_BCA          0x020e
#define ASSET_LUIGI_D_SHUFFLE_BCA       0x020f
#define ASSET_LUIGI_D_SHUFFLE_START_BCA 0x0210
#define ASSET_LUIGI_D_THROW_BCA         0x0211
#define ASSET_LUIGI_D_WAIT_BCA          0x0212
#define ASSET_LUIGI_D_WIN_BCA           0x0213
#define ASSET_LUIGI_D_WIN_END_BCA       0x0214
#define ASSET_LUIGI_D_WIN_START_BCA     0x0215
#define ASSET_YOSHI_HATE_BCA            0x0220
#define ASSET_YOSHI_LIKE_BCA            0x0221
#define ASSET_YOSHI_MODEL_BMD           0x0222
#define ASSET_YOSHI_PICK_BCA            0x0223
#define ASSET_YOSHI_WAIT_BCA            0x0224
#define ASSET_FACE_DEMO_MARIO_BMD       0x0286

struct Audio {
    static void play_bank2_2_d(unsigned int);
};

void copy_to_view_mat(const Mat4x3*);

struct WalkPath {
    int count;
    FxVec3* points;
};

unsigned int play_char_voice2_d(unsigned int, unsigned int);
Mat4x3 s_flower_face_initial_matrix
        = { 0x1000, 0x0, 0x0, 0x0, 0x1000, 0x0, 0x0, 0x0, 0x1000, 0x0, 0x0, 0x0 };
extern FxVec3 g_zero_vector3;
extern Vector316 gZeroRotation;
extern FxVec3 s_petal_up_axis;
extern "C" const VecFx32 s_mascot_walker_offset = { 0, 0x8000, 0x100000 };
extern FxVec3 s_presenter_scale;
Mat4x3 s_dealer_identity_mtx = { 0x1000, 0x0, 0x0, 0x0, 0x1000, 0x0, 0x0, 0x0, 0x1000, 0x0, 0x0, 0x0 };
extern "C" const short s_dealer_lamp_times[8] = { 120, 30, 30, 120, 30, 30, 180, 120 };

extern "C" VecFx32 s_mascot_walker_path0_points[4];
extern "C" VecFx32 s_mascot_walker_path1_points[4];
extern "C" VecFx32 s_mascot_walker_path2_points[3];
extern "C" VecFx32 s_mascot_walker_path3_points[3];
WalkPath s_mascot_walker_paths[] = {
    { 4, (FxVec3*)s_mascot_walker_path0_points },
    { 4, (FxVec3*)s_mascot_walker_path1_points },
    { 3, (FxVec3*)s_mascot_walker_path2_points },
    { 3, (FxVec3*)s_mascot_walker_path3_points },
};

VecFx32 s_mascot_walker_path0_points[4] = {
    { 0x27000, 0, -0x34000 },
    { 0xc000, 0, -0x34000 },
    { -0x4000, 0, -0x11000 },
    { -0x27000, 0, -0x11000 },
};
VecFx32 s_mascot_walker_path1_points[4] = {
    { -0x27000, 0, -0x11000 },
    { -0x4000, 0, -0x11000 },
    { 0xc000, 0, -0x34000 },
    { 0x27000, 0, -0x34000 },
};
VecFx32 s_mascot_walker_path2_points[3] = {
    { 0x27000, 0, -0x11000 },
    { 0xc000, 0, -0x11000 },
    { -0x27000, 0, -0x11000 },
};
VecFx32 s_mascot_walker_path3_points[3] = {
    { -0x27000, 0, -0x11000 },
    { 0xc000, 0, -0x11000 },
    { 0x27000, 0, -0x11000 },
};
extern QuatFx g_identity_quaternion;
extern dClipper g_clipper;
extern dFdBrightness_c* g_scene_fader;
extern BTAFile s_presenter_lose_loop_tex_anim;
extern BTAFile s_presenter_smile_tex_anim;
extern BTAFile s_presenter_lose_tex_anim;
extern BTAFile s_presenter_idle_tex_anim;
extern BTAFile s_presenter_miss_tex_anim;
extern BTAFile s_presenter_texture_anim;
extern BTAFile s_presenter_cheer_tex_anim;
extern BTAFile s_presenter_match_tex_anim;

DriftingPetal::DriftingPetal()
{ }

GardenFlowerFace::GardenFlowerFace()
    : m_model_file(ASSET_YOSHI_MODEL_BMD)
    , m_petal_file(ASSET_F_PARTS_BMD)
    , m_wait_anim(ASSET_YOSHI_WAIT_BCA)
    , m_pick_anim(ASSET_YOSHI_PICK_BCA)
    , m_like_anim(ASSET_YOSHI_LIKE_BCA)
    , m_hate_anim(ASSET_YOSHI_HATE_BCA)
{ }

GardenFlowerFace::~GardenFlowerFace()
{
    m_model_file.release();
    m_petal_file.release();
    m_wait_anim.release();
    m_pick_anim.release();
    m_like_anim.release();
    m_hate_anim.release();
}

DriftingPetal::~DriftingPetal()
{ }

int GardenFlowerFace::load()
{
    BMDFile* bmd = dExtSimpleModel_c::load_file(m_model_file);
    m_model.set_file(bmd, 1, -1);
    dExtFrameCtrl_c::load_file(m_wait_anim);
    dExtFrameCtrl_c::load_file(m_pick_anim);
    dExtFrameCtrl_c::load_file(m_like_anim);
    dExtFrameCtrl_c::load_file(m_hate_anim);
    play_idle();
    BMDFile* petal_file = dExtSimpleModel_c::load_file(m_petal_file);
    for (int i = 0; i < PETAL_NUM; i++) {
        m_petals[i].set_model(petal_file);
        m_petals[i].m_active = 0;
    }
    return 1;
}

void GardenFlowerFace::refresh_frame()
{
    (this->*m_state)();
    m_model.advance();
    int i = 0;
    do {
        if (m_petals[i].m_active != 0)
            m_petals[i].refresh_frame();
        i++;
    } while (i < PETAL_NUM);
}

void GardenFlowerFace::draw_self()
{
    FxVec3 light;
    int i;

    light.x = 0;
    light.y = 0;
    light.z = -FX32_CONST(0.998);
    vec3_rotate_x(&light, 0);
    vec3_rotate_y(&light, DEG(8.4375));

    G3_LightVector(GX_LIGHTID_0, light.x, light.y, light.z);

    m_model.set_diffuse_color(GX_RGB(31, 31, 10));
    m_model.set_ambient_color(GX_RGB(17, 16, 4));

    m_model.mat4x3 = s_flower_face_initial_matrix;

    m_model.render(0);

    for (i = 0; i < PETAL_NUM; i++) {
        if (m_petals[i].m_active != 0)
            m_petals[i].draw_self();
    }
}

void GardenFlowerFace::reset()
{
    for (int i = 0; i < PETAL_NUM; i++)
        m_petals[i].m_active = 0;
    play_idle();
}

int GardenFlowerFace::is_idle()
{
    return m_state == &GardenFlowerFace::run_idle;
}

void camera_init_flower_view(MinigameCamera* camera)
{
    camera->m_look_at.x = FX32_CONST(27);
    camera->m_look_at.y = FX32_CONST(23.375);
    camera->m_look_at.z = -FX32_CONST(34.9375);
    camera->m_pos.x = FX32_CONST(56);
    camera->m_pos.y = FX32_CONST(34.3125);
    camera->m_pos.z = -FX32_CONST(81.125);
    camera->m_fov_angle = DEG(15.732);
    camera_update_matrices(camera);
}

void GardenFlowerFace::play_idle()
{
    m_model.set_anim((BCAFile*)m_wait_anim.file_ptr, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_state = &GardenFlowerFace::run_idle;
}

void GardenFlowerFace::run_idle()
{ }

void GardenFlowerFace::play_petal_pulled()
{
    int i;
    struct PetalSpawn {
        VecFx32 pos, vel;
        VecFx32 pos2, vel2;
    } ball;

    m_model.set_anim((BCAFile*)m_pick_anim.file_ptr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

    m_model.curr_frame = 0;

    for (i = 0; i < PETAL_NUM; i++) {
        if (m_petals[i].m_active == 0) {
            ball.pos.x = FX32_CONST(2);
            ball.pos.y = FX32_CONST(10);
            ball.pos.z = FX32_ONE;
            ball.vel.x = FX32_CONST(0.375);
            ball.vel.y = FX32_CONST(0.625);
            ball.vel.z = FX32_CONST(0.625);
            ball.vel.x += RAND_FX() >> 2;
            ball.vel.y += RAND_FX() >> 2;
            ball.vel.z += RAND_FX() >> 2;
            ball.pos2.x = ball.pos.x;
            ball.pos2.y = ball.pos.y;
            ball.pos2.z = ball.pos.z;
            ball.vel2.x = ball.vel.x;
            ball.vel2.y = ball.vel.y;
            ball.vel2.z = ball.vel.z;
            m_petals[i].spawn(&ball.pos2, &ball.vel2);
            break;
        }
    }

    m_state = &GardenFlowerFace::state_pick;
}

void GardenFlowerFace::state_pick()
{
    if (m_model.finished() == 0)
        return;
    play_idle();
}

void GardenFlowerFace::play_like()
{
    m_model.set_anim((BCAFile*)m_like_anim.file_ptr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_state = &GardenFlowerFace::state_like;
}

void GardenFlowerFace::state_like()
{ }

void GardenFlowerFace::play_hate()
{
    m_model.set_anim((BCAFile*)m_hate_anim.file_ptr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_state = &GardenFlowerFace::state_hate;
}

void GardenFlowerFace::state_hate()
{ }

void DriftingPetal::set_model(BMDFile* model)
{
    m_model.set_file(model, 1, -1);
    m_active = 0;
}

void DriftingPetal::spawn(const VecFx32* pos, const VecFx32* vel)
{
    static FxVec3 s_axis(0, FX32_ONE, 0);

    m_pos.x = pos->x;
    m_pos.y = pos->y;
    m_pos.z = pos->z;
    m_vel.x = vel->x;
    m_vel.y = vel->y;
    m_vel.z = vel->z;
    m_accel.x = 0;
    m_accel.y = -FX32_CONST(0.015625);
    m_accel.z = 0;
    m_life = HOST_LIFE_FRAMES;
    m_axis.x = s_axis.x;
    m_axis.y = s_axis.y;
    m_axis.z = s_axis.z;
    vec3_rotate_x(&m_axis, random_int_internal(&g_actor_rng.value));
    m_rot[0] = g_identity_quaternion.x;
    m_rot[1] = g_identity_quaternion.y;
    m_rot[2] = g_identity_quaternion.z;
    m_rot[3] = g_identity_quaternion.w;
    quaternion_from_vector3(m_rot, &s_axis, &m_axis);
    m_active = 1;
}

void DriftingPetal::refresh_frame()
{
    FxVec3 sway;
    FxVec3 flow;
    FxVec3 drag;
    FxVec3 dir;
    QuatFx target;
    int phase;
    int wave;
    int dot;

    if (approach_linear2(m_life, 0, 1) != 0) {
        m_active = 0;
        return;
    }
    VEC_Add(&m_pos, &m_vel, &m_pos);
    m_accel.y = -FX32_CONST(0.015625);
    VEC_Add(&m_vel, &m_accel, &m_vel);
    phase = ((m_pos.y >> 1) << 16) >> 20;
    wave = FX_SinIdx(phase);
    sway.x = wave;
    sway.y = 0;
    sway.z = wave;
    vec3_mul_scalar_in_place(&sway, FX32_CONST(0.25));
    vec3_add(&flow, &m_vel, &sway);
    dot = VEC_DotProduct(&m_axis, &flow);
    vec3_mul_scalar(&drag, &m_axis, dot);
    vec3_mul_scalar_in_place(&drag, FX32_CONST(0.1875));
    VEC_Subtract(&m_vel, &drag, &m_vel);
    dir.x = flow.x;
    dir.y = flow.y;
    dir.z = flow.z;
    if (normalize_vec3_if_non_zero(&dir) == 0)
        return;
    QuatFx turn = g_identity_quaternion;
    quaternion_from_vector3(&target, &m_axis, &dir);
    quaternion_s_lerp((int*)&turn, (int*)&target, FX32_CONST(0.125), (int*)&turn);
    quaternion_normalize((int*)&turn);
    quaternion_multiply(reinterpret_cast<QuatFx*>(m_rot), &turn, reinterpret_cast<QuatFx*>(m_rot));
}

void DriftingPetal::draw_self()
{
    update_matrix();
    FxVec3 scale;
    scale.z = FX32_ONE;
    scale.y = FX32_ONE;
    scale.x = FX32_ONE;
    m_model.render(&scale);
}

void DriftingPetal::update_matrix()
{
    Mat4x3 rot;
    matrix4_x3_from_quaternion(reinterpret_cast<const QuatFx*>(m_rot), &rot);
    MTX_MultVec33(&s_petal_up_axis, &rot.r, &m_axis);
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
    MTX_Concat43(&rot, &g_scratch_mtx, &g_scratch_mtx);
    m_model.mat4x3 = g_scratch_mtx;
}

MinigamePresenter::MinigamePresenter()
    : m_face_model(ASSET_FACE_DEMO_MARIO_BMD)
    , m_back_model(ASSET_F_DEMO_BACK_BMD)
    , m_wait_anim(ASSET_FACE_WAIT_BCA)
    , m_mistake_anim(ASSET_FACE_MISTAKE_BCA)
    , m_win_anim(ASSET_FACE_WIN_BCA)
    , m_lose_anim(ASSET_FACE_LOSE_BCA)
    , m_lose_start_anim(ASSET_FACE_LOSE_ST_BCA)
    , m_lose_end_anim(ASSET_FACE_LOSE_ED_BCA)
    , m_smile_anim(ASSET_FACE_SMILE_BCA)
    , m_surprised_anim(ASSET_FACE_SURPRISED_BCA)
    , m_wait_tex_seq(ASSET_FACE_WAIT_BTP)
    , m_mistake_tex_seq(ASSET_FACE_MISTAKE_BTP)
    , m_win_tex_seq(ASSET_FACE_WIN_BTP)
    , m_lose_tex_seq(ASSET_FACE_LOSE_BTP)
    , m_lose_start_tex_seq(ASSET_FACE_LOSE_ST_BTP)
    , m_lose_end_tex_seq(ASSET_FACE_LOSE_ED_BTP)
    , m_smile_tex_seq(ASSET_FACE_SMILE_BTP)
    , m_surprised_tex_seq(ASSET_FACE_SURPRISED_BTP)
{
    m_touch_locked = 0;
    m_quiet = 0;
}

MinigamePresenter::~MinigamePresenter()
{
    m_face_model.release();
    m_back_model.release();
    m_wait_anim.release();
    m_mistake_anim.release();
    m_win_anim.release();
    m_lose_anim.release();
    m_lose_start_anim.release();
    m_lose_end_anim.release();
    m_smile_anim.release();
    m_surprised_anim.release();
    m_wait_tex_seq.release();
    m_mistake_tex_seq.release();
    m_win_tex_seq.release();
    m_lose_tex_seq.release();
    m_lose_start_tex_seq.release();
    m_lose_end_tex_seq.release();
    m_smile_tex_seq.release();
    m_surprised_tex_seq.release();
}

int MinigamePresenter::load()
{
    BMDFile* face_file;
    BMDFile* back_file;

    face_file = dExtSimpleModel_c::load_file(m_face_model);
    back_file = dExtSimpleModel_c::load_file(m_back_model);
    dExtFrameCtrl_c::load_file(m_wait_anim);
    dExtFrameCtrl_c::load_file(m_mistake_anim);
    dExtFrameCtrl_c::load_file(m_win_anim);
    dExtFrameCtrl_c::load_file(m_lose_anim);
    dExtFrameCtrl_c::load_file(m_lose_start_anim);
    dExtFrameCtrl_c::load_file(m_lose_end_anim);
    dExtFrameCtrl_c::load_file(m_smile_anim);
    dExtFrameCtrl_c::load_file(m_surprised_anim);
    dExtAnmTexPat_c::load_file(m_wait_tex_seq);
    dExtAnmTexPat_c::load_file(m_mistake_tex_seq);
    dExtAnmTexPat_c::load_file(m_win_tex_seq);
    dExtAnmTexPat_c::load_file(m_lose_tex_seq);
    dExtAnmTexPat_c::load_file(m_lose_start_tex_seq);
    dExtAnmTexPat_c::load_file(m_lose_end_tex_seq);
    dExtAnmTexPat_c::load_file(m_smile_tex_seq);
    dExtAnmTexPat_c::load_file(m_surprised_tex_seq);

    if (!m_face.set_file(face_file, 1, -1))
        return 0;

    m_face.set_material_flags(HOST_MAT_LIGHT1);

    dExtAnmTexPat_c::prepare(*face_file, *(BTPFile*)m_wait_tex_seq.file_ptr);
    dExtAnmTexPat_c::prepare(*face_file, *(BTPFile*)m_mistake_tex_seq.file_ptr);
    dExtAnmTexPat_c::prepare(*face_file, *(BTPFile*)m_win_tex_seq.file_ptr);
    dExtAnmTexPat_c::prepare(*face_file, *(BTPFile*)m_lose_tex_seq.file_ptr);
    dExtAnmTexPat_c::prepare(*face_file, *(BTPFile*)m_lose_start_tex_seq.file_ptr);
    dExtAnmTexPat_c::prepare(*face_file, *(BTPFile*)m_lose_end_tex_seq.file_ptr);
    dExtAnmTexPat_c::prepare(*face_file, *(BTPFile*)m_smile_tex_seq.file_ptr);
    dExtAnmTexPat_c::prepare(*face_file, *(BTPFile*)m_surprised_tex_seq.file_ptr);

    dExtAnmTexSRT_c::prepare(*face_file, s_presenter_idle_tex_anim);
    dExtAnmTexSRT_c::prepare(*face_file, s_presenter_miss_tex_anim);
    dExtAnmTexSRT_c::prepare(*face_file, s_presenter_match_tex_anim);
    dExtAnmTexSRT_c::prepare(*face_file, s_presenter_lose_loop_tex_anim);
    dExtAnmTexSRT_c::prepare(*face_file, s_presenter_lose_tex_anim);
    dExtAnmTexSRT_c::prepare(*face_file, s_presenter_texture_anim);
    dExtAnmTexSRT_c::prepare(*face_file, s_presenter_cheer_tex_anim);
    dExtAnmTexSRT_c::prepare(*face_file, s_presenter_smile_tex_anim);

    play_idle();
    m_pos.x = 0;
    m_pos.y = 0;
    m_pos.z = 0;
    update_matrix();

    if (!m_back.set_file(back_file, 1, -1))
        return 0;

    matrix4_x3_from_translation(&g_scratch_mtx, 0, 0, 0);
    m_back.mat4x3 = g_scratch_mtx;
    return 1;
}

#define PRESENTER_TRACK(c, x, y) \
    { \
        int frac_x = ((x) << 12) / 255; \
        int frac_y = ((y) << 12) / 192; \
        int below = 0x1000 - frac_y; \
        int tilt_x; \
        int tilt_y; \
        if (frac_x > 0x800) { \
            int dist = (frac_x - 0x800) << 1; \
            tilt_x = FX_MUL(dist, -0x100); \
            tilt_y = FX_MUL(dist, -0x260); \
        } else { \
            int dist = (0x800 - frac_x) << 1; \
            tilt_x = FX_MUL(dist, 0x260); \
            tilt_y = FX_MUL(dist, 0x100); \
        } \
        { \
            int lift = FX_MUL(frac_y, 0x20) + FX_MUL(below, 0x500); \
            int sway0 = c->m_sway[0]; \
            int sway2 = c->m_sway[2]; \
            tilt_y -= sway2; \
            int sway1 = c->m_sway[1]; \
            int sway3 = c->m_sway[3]; \
            c->m_sway[0] += (tilt_x - sway0) >> 2; \
            c->m_sway[2] += tilt_y >> 2; \
            sway1 = lift - sway1; \
            c->m_sway[1] += sway1 >> 2; \
            sway3 = lift - sway3; \
            c->m_sway[3] += sway3 >> 2; \
        } \
    }

void MinigamePresenter::track_stylus()
{
    if (m_touch_locked != 0) {
        int x = m_touch_x;
        int y = m_touch_y;
        PRESENTER_TRACK(this, x, y);
        return;
    }
    if (is_idle() != 0) {
        int i = g_active_player_slot;
        if (g_touch_info[i].held != 0) {
            int x = g_touch_info[i].x;
            int y = g_touch_info[i].y;
            PRESENTER_TRACK(this, x, y);
            return;
        }
    }
    m_sway[0] = FX_MUL(m_sway[0], HOST_SWAY_DAMPING);
    m_sway[1] = FX_MUL(m_sway[1], HOST_SWAY_DAMPING);
    m_sway[2] = FX_MUL(m_sway[2], HOST_SWAY_DAMPING);
    m_sway[3] = FX_MUL(m_sway[3], HOST_SWAY_DAMPING);
}

void MinigamePresenter::refresh_frame()
{
    track_stylus();
    if (m_state)
        (this->*m_state)();
    m_tex_seq.advance();
    m_tex_anim.advance();
    m_face.advance();
    update_matrix();
}

void MinigamePresenter::draw_self()
{
    FxVec3 key_light;
    FxVec3 fill_light;
    int* materials;
    ModelParts* components;

    key_light.x = 0;
    key_light.y = 0;
    key_light.z = -FX32_CONST(0.998);
    fill_light.x = 0;
    fill_light.y = 0;
    fill_light.z = -FX32_CONST(0.998);
    m_face.set_ambient_color(GX_RGB(13, 11, 15));
    vec3_rotate_x(&key_light, -DEG(45));
    vec3_rotate_y(&key_light, DEG(45));
    vec3_rotate_x(&fill_light, DEG(92.8125));
    vec3_rotate_y(&fill_light, DEG(157.5));

    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    G3_LightVector(GX_LIGHTID_0, key_light.x, key_light.y, key_light.z);
    components = &m_face.data;
    G3_LightColor(GX_LIGHTID_1, GX_RGB(11, 10, 10));
    G3_LightVector(GX_LIGHTID_1, fill_light.x, fill_light.y, fill_light.z);

    materials = (int*)components->materials;
    m_tex_seq.refresh_frame(*components);
    m_tex_anim.refresh_frame(*components);
    materials[0x41] -= m_sway[2];
    materials[0x42] += m_sway[3];
    materials[0x4d] += m_sway[0];
    materials[0x4e] += m_sway[1];
    m_face.render(0);
    m_back.render(&s_presenter_scale);
}

int MinigamePresenter::is_idle()
{
    return m_state == &MinigamePresenter::run_idle;
}

int MinigamePresenter::is_anim_done()
{
    return m_face.finished();
}

void MinigamePresenter::reset_pose()
{
    play_idle();
    if (g_scene_fader->is_at_end() == 0)
        return;
    m_sway[1] = 0;
    m_sway[0] = m_sway[1];
    m_sway[3] = 0;
    m_sway[2] = m_sway[3];
    m_face.curr_frame = 0;
    m_tex_seq.curr_frame = 0;
    m_tex_anim.curr_frame = 0;
}

void MinigamePresenter::play_idle()
{
    if (m_face.file != m_wait_anim.file_ptr) {
        int blend_frames = 0;
        if (g_scene_fader->is_at_end() == 0) {
            if (m_face.finished() == 0 || m_face.file == m_surprised_anim.file_ptr) {
                blend_frames = HOST_BLEND_FRAMES;
            }
        }
        m_face.set_anim(*(BCAFile*)m_wait_anim.file_ptr, blend_frames, ANIM_LOOP, FX32_CONST(0.5), 0);
        m_tex_seq.set_file(*(BTPFile*)m_wait_tex_seq.file_ptr, ANIM_LOOP, FX32_CONST(0.5), 0);
        m_tex_anim.set_file(s_presenter_idle_tex_anim, ANIM_LOOP, FX32_CONST(0.5), 0);
    }
    m_state = &MinigamePresenter::run_idle;
}

void MinigamePresenter::run_idle()
{
    if (!m_face.finished())
        return;
    m_face.set_anim(*(BCAFile*)m_wait_anim.file_ptr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_tex_seq.set_file(*(BTPFile*)m_wait_tex_seq.file_ptr, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_tex_anim.set_file(s_presenter_idle_tex_anim, ANIM_LOOP, FX32_CONST(0.5), 0);
}

void MinigamePresenter::play_match()
{
    if (m_quiet == 0) {
        play_char_voice2_d(0, 0x1c);
    }
    m_face.set_anim(
            *(BCAFile*)m_win_anim.file_ptr, HOST_BLEND_FRAMES_QUICK, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0
    );
    m_tex_seq.set_file(*(BTPFile*)m_win_tex_seq.file_ptr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_tex_anim.set_file(s_presenter_match_tex_anim, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_state = &MinigamePresenter::state_win;
}

void MinigamePresenter::state_win()
{
    int r = is_anim_done();
    if (r == 0)
        return;
    play_idle();
}

void MinigamePresenter::play_miss()
{
    m_face.set_anim(
            *(BCAFile*)m_mistake_anim.file_ptr, HOST_BLEND_FRAMES_QUICK, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0
    );
    m_tex_seq.set_file(*(BTPFile*)m_mistake_tex_seq.file_ptr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_tex_anim.set_file(s_presenter_miss_tex_anim, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_state = &MinigamePresenter::state_mistake;
}

void MinigamePresenter::state_mistake()
{
    int r = is_anim_done();
    if (r == 0)
        return;
    play_idle();
}

void MinigamePresenter::play_cheer()
{
    if ((m_quiet) == 0) {
        play_char_voice2_d(0, HOST_CHEER_VOICE);
    }
    m_face.set_anim(
            *(BCAFile*)m_surprised_anim.file_ptr, HOST_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0
    );
    m_tex_seq.set_file(*(BTPFile*)m_surprised_tex_seq.file_ptr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_tex_anim.set_file(s_presenter_cheer_tex_anim, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_state = &MinigamePresenter::state_surprised_then_smile;
}

void MinigamePresenter::state_surprised_then_smile()
{
    if (!is_anim_done())
        return;
    if (m_face.file != m_surprised_anim.file_ptr)
        return;
    if (m_quiet == 0)
        Audio::play_bank2_2_d(NCS_SE_MGS_MVKANKI);
    m_face.set_anim(*(BCAFile*)m_smile_anim.file_ptr, HOST_BLEND_FRAMES, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_tex_seq.set_file(*(BTPFile*)m_smile_tex_seq.file_ptr, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_tex_anim.set_file(s_presenter_smile_tex_anim, ANIM_LOOP, FX32_CONST(0.5), 0);
}

void MinigamePresenter::play_lose()
{
    if (m_quiet == 0)
        Audio::play_bank2_2_d(NCS_SE_MGS_MVFALL1);
    m_face.set_anim(*(BCAFile*)m_lose_start_anim.file_ptr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_tex_seq.set_file(*(BTPFile*)m_lose_start_tex_seq.file_ptr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_tex_anim.set_file(s_presenter_lose_tex_anim, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_state = &MinigamePresenter::state_lose_start;
}

void MinigamePresenter::state_lose_start()
{
    if (!is_anim_done())
        return;
    if (m_face.file != m_lose_start_anim.file_ptr)
        return;
    m_face.set_anim(*(BCAFile*)m_lose_anim.file_ptr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_tex_seq.set_file(*(BTPFile*)m_lose_tex_seq.file_ptr, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_tex_anim.set_file(s_presenter_lose_loop_tex_anim, ANIM_LOOP, FX32_CONST(0.5), 0);
}

void MinigamePresenter::play_cheer_loop()
{
    if (m_quiet == 0) {
        play_char_voice2_d(0, HOST_CHEER_VOICE);
    }
    m_face.set_anim(
            *(BCAFile*)m_surprised_anim.file_ptr, HOST_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0
    );
    m_tex_seq.set_file(*(BTPFile*)m_surprised_tex_seq.file_ptr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_tex_anim.set_file(s_presenter_cheer_tex_anim, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_state = &MinigamePresenter::state_surprised_then_idle;
}

void MinigamePresenter::state_surprised_then_idle()
{
    int r = is_anim_done();
    if (r == 0)
        return;
    play_idle();
}

void MinigamePresenter::update_matrix()
{
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
    m_face.mat4x3 = g_scratch_mtx;
}

void camera_init_presenter_view(MinigameCamera* camera)
{
    camera->m_look_at.x = 0;
    camera->m_look_at.y = 0;
    camera->m_look_at.z = 0;
    camera->m_pos.x = 0;
    camera->m_pos.y = 0;
    camera->m_pos.z = FX32_CONST(45);
    camera->m_fov_angle = DEG(11.25);
    camera_update_matrices(camera);
}

MinigameMascot::MinigameMascot()
    : m_model_file(ASSET_KINO_D_BMD)
    , m_wait_anim_file(ASSET_KINO_WAIT_BCA)
{
    m_looking = 0;
}

MinigameMascot::~MinigameMascot()
{
    m_model_file.release();
    m_wait_anim_file.release();
}

void MinigameMascot::load()
{
    BMDFile* f;
    f = dExtSimpleModel_c::load_file(m_model_file);
    m_model.set_file(f, 1, -1);
    dExtFrameCtrl_c::load_file(m_wait_anim_file);
    m_model.set_anim(*(BCAFile*)m_wait_anim_file.file_ptr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_model.hide_material(7, 0);
    m_pos.x = FX32_CONST(13);
    m_pos.y = 0;
    m_pos.z = 0;
    m_rot[0] = 0;
    m_rot[1] = -DEG(28.125);
    m_rot[2] = 0;
}

void MinigameMascot::refresh_frame()
{
    m_model.advance();
}

void MinigameMascot::draw_self()
{
    if (m_looking != 0) {
        s16 horz_angle = vec3_horz_angle(&m_pos, &m_look_target);
        s16 vert_angle = vec3_vert_angle(&m_pos, &m_look_target);
        s16 delta_yaw = (horz_angle - m_rot[1]);
        if (delta_yaw < -DEG(56.25))
            delta_yaw = -DEG(56.25);
        else if (delta_yaw > DEG(56.25))
            delta_yaw = DEG(56.25);
        if (vert_angle < -DEG(22.5))
            vert_angle = -DEG(22.5);
        else if (vert_angle > DEG(22.5))
            vert_angle = DEG(22.5);
        update_angle(m_head_yaw, delta_yaw, HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);
        update_angle(m_head_pitch, vert_angle, HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);
        delta_yaw = (horz_angle - delta_yaw);
        update_angle(m_rot[1], delta_yaw, HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);
    } else {
        update_angle(m_head_pitch, 0, HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);
        update_angle(m_head_yaw, DEG(11.25), HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);
        update_angle(m_rot[1], -DEG(28.125), HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);
    }
    update_matrix();
    m_model.dExtSimpleModel_c::render(0);
}

void MinigameMascot::update_matrix()
{
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_rot[1]);
    m_model.mat4x3 = g_scratch_mtx;
    m_model.update_verts();
    g_scratch_mtx = m_model.data.transforms[HOST_HEAD_BONE];
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_head_yaw);
    matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, m_head_pitch);
    m_model.data.transforms[HOST_HEAD_BONE] = g_scratch_mtx;
}

void MinigameMascot::turn_to_face(int* src)
{
    if (src != 0) {
        m_look_target.x = src[0];
        m_look_target.y = src[1];
        m_look_target.z = src[2];
    } else {
        m_look_target.x = 0;
        m_look_target.y = FX32_CONST(2);
        m_look_target.z = -FX32_CONST(2);
    }
    m_looking = 1;
}

void MinigameMascot::stop_looking()
{
    m_looking = 0;
}

void camera_init_slots_view(MinigameCamera* camera)
{
    camera->m_look_at.x = 0;
    camera->m_look_at.y = FX32_CONST(14);
    camera->m_look_at.z = -FX32_CONST(34.9375);
    camera->m_pos.x = 0;
    camera->m_pos.y = FX32_CONST(15);
    camera->m_pos.z = FX32_CONST(50);
    camera->m_fov_angle = DEG(15.46875);
    camera_update_matrices(camera);
}

CardDealer::CardDealer()
    : m_hand(0)
    , m_shuffle_round(0)
    , m_reserved(0)
    , m_model_file(ASSET_LUIGI_D_BMD)
    , m_table_file(0)
    , m_wait_anim(ASSET_LUIGI_D_WAIT_BCA)
    , m_shuffle_start_anim(ASSET_LUIGI_D_SHUFFLE_START_BCA)
    , m_shuffle_anim(ASSET_LUIGI_D_SHUFFLE_BCA)
    , m_deal_start_anim(ASSET_LUIGI_D_DEAL_START_BCA)
    , m_deal_anim(ASSET_LUIGI_D_DEAL_BCA)
    , m_deal_end_anim(ASSET_LUIGI_D_DEAL_END_BCA)
    , m_deal_end2_anim(ASSET_LUIGI_D_DEAL_END2_BCA)
    , m_deal_wait_anim(ASSET_LUIGI_D_DEAL_WAIT_BCA)
    , m_throw_anim(ASSET_LUIGI_D_THROW_BCA)
    , m_win_start_anim(ASSET_LUIGI_D_WIN_START_BCA)
    , m_win_anim(ASSET_LUIGI_D_WIN_BCA)
    , m_win_end_anim(ASSET_LUIGI_D_WIN_END_BCA)
    , m_lose_anim(ASSET_LUIGI_D_LOSE_BCA)
{
    m_model_data = 0;
    m_table_data = 0;
    m_shuffle_sound_played = 0;
    m_deal_sound_played = 0;
}

CardDealer::~CardDealer()
{
    m_model_file.release();
    m_table_file.release();
    m_wait_anim.release();
    m_shuffle_start_anim.release();
    m_shuffle_anim.release();
    m_deal_start_anim.release();
    m_deal_anim.release();
    m_deal_end_anim.release();
    m_deal_end2_anim.release();
    m_deal_wait_anim.release();
    m_throw_anim.release();
    m_win_start_anim.release();
    m_win_anim.release();
    m_win_end_anim.release();
    m_lose_anim.release();
}

int CardDealer::load()
{
    void* file;
    BMDMaterial* materials;

    dExtShadowModel_c::clean_all();
    m_model_data = dExtSimpleModel_c::load_file(m_model_file);
    m_table_data = dExtSimpleModel_c::load_file(m_table_file);
    file = m_model_data;
    if (file == 0 || m_model.set_file((BMDFile*)file, 1, -1) == 0) {
        return 0;
    }
    dExtFrameCtrl_c::load_file(m_wait_anim);
    dExtFrameCtrl_c::load_file(m_shuffle_start_anim);
    dExtFrameCtrl_c::load_file(m_shuffle_anim);
    dExtFrameCtrl_c::load_file(m_deal_start_anim);
    dExtFrameCtrl_c::load_file(m_deal_anim);
    dExtFrameCtrl_c::load_file(m_deal_end_anim);
    dExtFrameCtrl_c::load_file(m_deal_end2_anim);
    dExtFrameCtrl_c::load_file(m_deal_wait_anim);
    dExtFrameCtrl_c::load_file(m_throw_anim);
    dExtFrameCtrl_c::load_file(m_win_start_anim);
    dExtFrameCtrl_c::load_file(m_win_anim);
    dExtFrameCtrl_c::load_file(m_win_end_anim);
    dExtFrameCtrl_c::load_file(m_lose_anim);
    m_model.set_anim(*(BCAFile*)m_wait_anim.file_ptr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
    reset_matrices();
    m_pos.x = g_zero_vector3.x;
    m_pos.y = g_zero_vector3.y;
    m_pos.z = g_zero_vector3.z;
    m_rot[0] = gZeroRotation.x;
    m_rot[1] = gZeroRotation.y;
    m_rot[2] = gZeroRotation.z;
    m_deal_counter = 0;
    m_model.hide_material(HOST_DEALER_MAT_DURING_THROW, 0);
    play_idle();
    file = m_table_data;
    if (file == 0 || m_table.set_file((BMDFile*)file, 1, -1) == 0) {
        return 0;
    }
    materials = m_table.data.materials;
    materials[0].flags &= ~HOST_MAT_LIGHT0;
    materials[5].flags &= ~HOST_MAT_LIGHT0;
    materials[4].flags |= HOST_MAT_LIGHT1;
    m_walker.load();
    m_lamp_timer = 0;
    m_lamp_pattern = 1;
    m_light_angle = 0;
    return 1;
}

void CardDealer::refresh_frame()
{
    if (m_state)
        (this->*m_state)();
    m_model.advance();
    if (approach_linear2(m_lamp_timer, 0, 1) != 0) {
        m_lamp_pattern++;
        if (m_lamp_pattern > HOST_NUM_LAMP_PATTERNS)
            m_lamp_pattern = 1;
        m_lamp_timer = s_dealer_lamp_times[m_lamp_pattern];
    }
    m_light_angle += DEG(5.625);
    m_walker.refresh_frame();
}

void CardDealer::draw_self()
{
    FxVec3 key_light, spin_light;
    short angle;
    unsigned char lamp[3];
    int i;

    key_light.x = 0;
    key_light.y = 0;
    key_light.z = -FX32_CONST(0.998);
    spin_light.x = 0;
    spin_light.y = 0;
    spin_light.z = -FX32_CONST(0.998);
    vec3_rotate_x(&key_light, -DEG(22.5));
    vec3_rotate_y(&key_light, DEG(22.5));

    angle = m_light_angle;
    vec3_rotate_y(&spin_light, angle);

    G3_LightVector(GX_LIGHTID_0, key_light.x, key_light.y, key_light.z);
    G3_LightVector(GX_LIGHTID_1, spin_light.x, spin_light.y, spin_light.z);

    m_model.set_diffuse_color(GX_RGB(31, 31, 31));
    m_model.set_ambient_color(GX_RGB(16, 16, 16));

    {
        short pattern = m_lamp_pattern;

        unsigned char* p = lamp;
        for (i = 0; i < HOST_NUM_LAMPS; i++) {
            if ((pattern >> i) & 1)
                *p = HOST_LAMP_ON;
            else
                *p = HOST_LAMP_DIM;
            p++;
        }
    }

    m_table.set_material_emission_color(0, (unsigned short)(lamp[0] | (lamp[1] << 5) | (lamp[2] << 10)));
    m_table.set_material_emission_color(4, GX_RGB(24, 24, 24));
    m_table.set_material_emission_color(5, (unsigned short)(lamp[1] | (lamp[2] << 5) | (lamp[0] << 10)));

    m_model.render(0);
    m_walker.draw_self();
    m_table.render(0);

    dExtShadowModel_c::render_all();
}

void CardDealer::play_idle()
{
    if (m_hand == DEALER_HAND_LOSE_FIRST) {
        m_model.set_anim(*(BCAFile*)m_deal_wait_anim.file_ptr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
        if (m_deal_sound_played == 0) {
            Audio::play_bank2_2_d(NCS_SE_MGM_L_PROMPT);
            m_deal_sound_played = 1;
        }
    } else {
        m_model.set_anim(*(BCAFile*)m_wait_anim.file_ptr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
    }
    m_state = &CardDealer::run_idle;
}

void CardDealer::run_idle()
{ }

int CardDealer::is_idle()
{
    return m_state == &CardDealer::run_idle;
}

int CardDealer::is_idle_at_rest()
{
    return m_state == &CardDealer::run_idle && m_model.file == m_wait_anim.file_ptr;
}

void CardDealer::start_shuffle(int, short count, s16* counter)
{
    if (m_shuffle_round == 0) {
        m_shuffle_left = HOST_SHUFFLE_FIRST_LEFT;
        m_deal_done_at = HOST_SHUFFLE_FIRST_DEAL_AT;
    } else {
        m_shuffle_left = 1;
        m_deal_done_at = 1;
    }
    if (approach_linear2(m_shuffle_round, HOST_SHUFFLE_ROUNDS, 1) != 0) {
        m_shuffle_round = 0;
    }
    m_deal_sound_played = 0;
    m_deal_left = count;
    m_deal_counter = counter;
    m_model.set_anim(*(BCAFile*)m_shuffle_start_anim.file_ptr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_state = &CardDealer::state_shuffle;
}

void CardDealer::state_shuffle()
{
    if (m_shuffle_sound_played == 0) {
        Audio::play_bank2_2_d(NCS_SE_MGM_L_START);
        m_shuffle_sound_played = 1;
    }

    if (m_model.file == m_shuffle_start_anim.file_ptr) {
        if (m_model.finished())
            m_model.set_anim(*(BCAFile*)m_shuffle_anim.file_ptr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
        return;
    }

    if (m_model.will_hit_frame(0)) {
        if (m_shuffle_left-- <= 0) {
            start_deal(m_deal_left, m_deal_counter);
            return;
        }
    }

    if (!m_model.will_hit_frame(HOST_SHUFFLE_SOUND_FRAME))
        return;

    Audio::play_bank2_2_d(NCS_SE_MGM_C_SHUFFLE);
    if (m_shuffle_left == m_deal_done_at) {
        dScMgBase_c* scene = g_mg_scene;
        if (scene)
            scene->on_deal_done();
    }
}

void CardDealer::start_deal(short count, s16* counter)
{
    m_deal_left = count;
    m_deal_counter = counter;
    if (is_idle() && m_model.file != m_deal_wait_anim.file_ptr) {
        m_model.set_anim(*(BCAFile*)m_shuffle_start_anim.file_ptr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    } else {
        m_model.set_anim(*(BCAFile*)m_deal_start_anim.file_ptr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    }
    m_state = &CardDealer::state_deal;
}

void CardDealer::state_deal()
{
    BCAFile* anim = m_model.file;

    if (anim == m_deal_start_anim.file_ptr) {
        if (m_model.finished()) {
            m_model.set_anim(*(BCAFile*)m_deal_anim.file_ptr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
        }
    }

    anim = m_model.file;
    if (anim == m_deal_end_anim.file_ptr || anim == m_deal_end2_anim.file_ptr) {
        if (m_model.finished()) {
            m_deal_counter = 0;
            play_idle();
        }
        return;
    }

    if (anim == m_deal_anim.file_ptr) {
        if (m_model.will_hit_frame(0)) {
            if (m_deal_left-- <= 0) {
                short state = m_hand;
                if (state == 0) {
                    m_model.set_anim(
                            *(BCAFile*)m_deal_end_anim.file_ptr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0
                    );
                    if (m_deal_sound_played != 0)
                        return;
                    Audio::play_bank2_2_d(NCS_SE_MGM_L_PROMPT);
                    m_deal_sound_played = 1;
                    return;
                } else if (state == DEALER_HAND_DEAL_END2) {
                    m_model.set_anim(
                            *(BCAFile*)m_deal_end2_anim.file_ptr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0
                    );
                    if (m_deal_sound_played != 0)
                        return;
                    Audio::play_bank2_2_d(NCS_SE_MGM_L_PROMPT);
                    m_deal_sound_played = 1;
                    return;
                } else {
                    play_idle();
                    return;
                }
            }
        }

        if (m_deal_counter == 0)
            return;
        if (!m_model.will_hit_frame(HOST_DEAL_SOUND_FRAME))
            return;
        Audio::play_bank2_2_d(NCS_SE_MGM_C_KUBARU);
        *m_deal_counter += 1;
        return;
    }

    if (anim == m_shuffle_start_anim.file_ptr) {
        if (m_model.finished()) {
            m_model.set_anim(*(BCAFile*)m_deal_start_anim.file_ptr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
        }
    }
}

void CardDealer::start_reveal(int count, s16* counter)
{
    m_deal_left = count;
    m_deal_counter = counter;
    m_model.set_anim(*(BCAFile*)m_deal_anim.file_ptr, HOST_BLEND_FRAMES, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_state = &CardDealer::state_reveal;
}

void CardDealer::state_reveal()
{
    if (m_model.file == m_deal_anim.file_ptr) {
        if (m_model.will_hit_frame(0)) {
            if (m_deal_left-- <= 0) {
                int hand;
                m_deal_counter = 0;
                hand = m_hand;
                if (hand == 0) {
                    m_model.set_anim(
                            *(BCAFile*)m_deal_end_anim.file_ptr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0
                    );
                    if (m_deal_sound_played != 0)
                        return;
                    Audio::play_bank2_2_d(NCS_SE_MGM_L_PROMPT);
                    m_deal_sound_played = 1;
                    return;
                } else if (hand == DEALER_HAND_DEAL_END2) {
                    m_model.set_anim(
                            *(BCAFile*)m_deal_end2_anim.file_ptr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0
                    );
                    if (m_deal_sound_played != 0)
                        return;
                    Audio::play_bank2_2_d(NCS_SE_MGM_L_PROMPT);
                    m_deal_sound_played = 1;
                    return;
                } else {
                    play_idle();
                    return;
                }
            }
        }

        if (m_deal_counter != 0 && m_model.will_hit_frame(HOST_DEAL_SOUND_FRAME)) {
            Audio::play_bank2_2_d(NCS_SE_MGM_C_KUBARU);
            *m_deal_counter += 1;
        }
        return;
    }

    if (m_model.file == (BCAFile*)m_deal_end_anim.file_ptr || m_model.file == m_deal_end2_anim.file_ptr) {
        if (m_model.finished())
            play_idle();
    }
}

int CardDealer::m_is_busy()
{
    return m_state == &CardDealer::state_deal || m_state == &CardDealer::state_reveal;
}

int CardDealer::is_anim_done()
{
    return m_model.finished();
}

void CardDealer::start_swap()
{
    m_model.set_anim(*(BCAFile*)m_throw_anim.file_ptr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_model.hide_material(HOST_DEALER_MAT_OUTSIDE_THROW, 0);
    m_model.show_material(HOST_DEALER_MAT_DURING_THROW, 0);
    m_state = &CardDealer::state_swap;
}

void CardDealer::state_swap()
{
    if (m_shuffle_sound_played == 0) {
        Audio::play_bank2_2_d(NCS_SE_MGM_L_START);
        m_shuffle_sound_played = 1;
    }
    if (m_model.file == (BCAFile*)m_throw_anim.file_ptr && m_model.finished()) {
        m_model.hide_material(HOST_DEALER_MAT_DURING_THROW, 0);
        m_model.show_material(HOST_DEALER_MAT_OUTSIDE_THROW, 0);
        return;
    }
    if (m_model.will_hit_frame(HOST_THROW_SOUND_FRAME))
        Audio::play_bank2_2_d(NCS_SE_MGM_RL_THROW);
}

void CardDealer::play_lose()
{
    if (m_hand == DEALER_HAND_LOSE_FIRST) {
        m_model.set_anim(*(BCAFile*)m_deal_end_anim.file_ptr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    } else {
        Audio::play_bank2_2_d(NCS_SE_MGM_L_LOSE);
        m_model.set_anim(*(BCAFile*)m_lose_anim.file_ptr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    }
    m_state = &CardDealer::state_lose;
}

void CardDealer::state_lose()
{
    if (!m_model.finished())
        return;
    if (m_model.file == m_lose_anim.file_ptr) {
        play_idle();
        return;
    }
    Audio::play_bank2_2_d(NCS_SE_MGM_L_LOSE);
    m_hand = 0;
    m_model.set_anim(*(BCAFile*)m_lose_anim.file_ptr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
}

void CardDealer::play_win()
{
    Audio::play_bank2_2_d(NCS_SE_MGM_L_CLAP);
    m_model.set_anim(*(BCAFile*)m_win_start_anim.file_ptr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_shuffle_left = HOST_WIN_CLAPS;
    m_state = &CardDealer::state_win;
}

void CardDealer::state_win()
{
    if (m_model.file == (BCAFile*)m_win_start_anim.file_ptr && m_model.finished()) {
        m_model.set_anim(*(BCAFile*)m_win_anim.file_ptr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
        return;
    }
    if (m_model.file == (BCAFile*)m_win_anim.file_ptr && m_model.will_hit_frame(0)) {
        m_shuffle_left -= 1;
        if (m_shuffle_left == 0) {
            m_model.set_anim(*(BCAFile*)m_win_end_anim.file_ptr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
            return;
        }
    }
    if (m_model.file == (BCAFile*)m_win_end_anim.file_ptr && m_model.finished()) {
        play_idle();
    }
}

void CardDealer::reset_matrices()
{
    Mat4x3 identity = s_dealer_identity_mtx;
    m_model.mat4x3 = s_dealer_identity_mtx;
    m_table.mat4x3 = identity;
}

void camera_init_dealer_view(MinigameCamera* camera)
{
    camera->m_look_at.x = FX32_CONST(0.125);
    camera->m_look_at.y = FX32_CONST(9.375);
    camera->m_look_at.z = -FX32_CONST(34.9375);
    camera->m_pos.x = -FX32_CONST(0.0625);
    camera->m_pos.y = FX32_CONST(16.3125);
    camera->m_pos.z = FX32_CONST(30.875);
    camera->m_fov_angle = DEG(16.436);
    camera_update_matrices(camera);
}

MinigameMascotWalker::MinigameMascotWalker()
    : m_model_file(ASSET_KINO_D_BMD)
    , m_pause_anim_file(ASSET_KINO_WAIT_BCA)
    , m_walk_anim_file(ASSET_KINO_WALK_BCA)
{
    m_path_index = 0;
    m_head_angle = 0;
    m_paused = 0;
}

MinigameMascotWalker::~MinigameMascotWalker()
{
    m_model_file.release();
    m_walk_anim_file.release();
    m_pause_anim_file.release();
}

void MinigameMascotWalker::load()
{
    {
        BMDFile* bmd = dExtSimpleModel_c::load_file(m_model_file);
        m_model.set_file(bmd, 1, -1);
    }
    dExtFrameCtrl_c::load_file(m_walk_anim_file);
    dExtFrameCtrl_c::load_file(m_pause_anim_file);
    m_model.set_anim(*(BCAFile*)m_pause_anim_file.file_ptr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_model.set_polygon_id(1);
    m_shadow.init_cylinder();
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_pos.x = g_zero_vector3.x;
    m_pos.y = g_zero_vector3.y;
    m_pos.z = g_zero_vector3.z;
    m_angle_x = gZeroRotation.x;
    m_angle_y = gZeroRotation.y;
    m_angle_z = gZeroRotation.z;
    start_next_path();
}

void MinigameMascotWalker::refresh_frame()
{
    (this->*m_state)();

    m_model.advance();

    if (m_paused != 0) {
        FxVec3 target;
        target.x = s_mascot_walker_offset.x;
        target.y = s_mascot_walker_offset.y;
        target.z = s_mascot_walker_offset.z;
        short turn;
        int angle;
        angle = vec3_horz_angle(&m_pos, &target);
        turn = (angle - m_angle_y);
        if (turn < -DEG(67.5))
            turn = -DEG(67.5);
        else if (turn > DEG(67.5))
            turn = DEG(67.5);
        update_angle(m_head_angle, turn, HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);

        if (m_state == &MinigameMascotWalker::state_walk)
            return;
        turn = (angle - turn);
        update_angle(m_angle_y, turn, HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);
    } else {
        update_angle(m_head_angle, 0, HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);
    }
}

void MinigameMascotWalker::draw_self()
{
    update_matrix();
    m_shadow.init_model(&m_model.mat4x3, FX32_CONST(60), FX32_CONST(20), FX32_CONST(60), 0xc);
    m_model.dExtSimpleModel_c::render(0);
}

void MinigameMascotWalker::update_matrix()
{
    m_model.update_verts();
    g_scratch_mtx = m_model.data.transforms[HOST_HEAD_BONE];
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_head_angle);
    m_model.data.transforms[HOST_HEAD_BONE] = g_scratch_mtx;
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle_y);
    m_model.mat4x3 = g_scratch_mtx;
}

void MinigameMascotWalker::start_next_path()
{
    FxVec3 to_next;
    FxVec3 target;
    m_model.set_anim(*(BCAFile*)m_walk_anim_file.file_ptr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
    if (m_path_index < HOST_PATH_LAST) {
        m_path_index += 1;
    } else {
        m_path_index = 0;
    }
    m_path = &s_mascot_walker_paths[m_path_index];
    m_path_point = 0;
    {
        FxVec3* point = &m_path->points[m_path_point];
        m_pos.x = point->x;
        m_pos.y = point->y;
        m_pos.z = point->z;
    }
    m_path_point += 1;
    vec3_sub(&to_next, &m_pos, &m_path->points[m_path_point]);
    m_dir.x = to_next.x;
    m_dir.y = to_next.y;
    m_dir.z = to_next.z;
    if (normalize_vec3_if_non_zero(&m_dir) == 0) {
        m_dir.x = FX32_CONST(0.707);
        m_dir.y = FX32_CONST(0.707);
        m_dir.z = 0;
    }
    {
        FxVec3* point = &m_path->points[m_path_point];
        target.x = point->x;
        target.y = point->y;
        target.z = point->z;
    }
    m_target_angle = vec3_horz_angle(&m_pos, &target);
    m_state = &MinigameMascotWalker::state_walk;
}

void MinigameMascotWalker::state_walk()
{
    int dx, dz;
    int step_x, step_z;
    int done_x, done_z;

    update_angle(m_angle_y, m_target_angle, HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP_SLOW);

    dx = m_dir.x;
    if (dx < 0)
        dx = -dx;
    step_x = FX_MUL(dx, HOST_WALK_SPEED);

    dz = m_dir.z;
    if (dz < 0)
        dz = -dz;

    done_x = approach_linear(m_pos.x, m_path->points[m_path_point].x, step_x);

    step_z = FX_MUL(dz, HOST_WALK_SPEED);

    done_z = approach_linear(m_pos.z, m_path->points[m_path_point].z, step_z);

    if (done_x != 0 && done_z != 0) {
        if (m_path_point < m_path->count - 1) {
            FxVec3 dir;
            FxVec3 next;

            m_path_point++;

            vec3_sub(&dir, &m_pos, &m_path->points[m_path_point]);

            m_dir.x = dir.x;
            m_dir.y = dir.y;
            m_dir.z = dir.z;

            if (normalize_vec3_if_non_zero(&m_dir) == 0) {
                m_dir.x = FX32_CONST(0.707);
                m_dir.y = FX32_CONST(0.707);
                m_dir.z = 0;
            }

            {
                FxVec3* point = &m_path->points[m_path_point];
                next.x = point->x;
                next.y = point->y;
                next.z = point->z;
            }

            m_target_angle = vec3_horz_angle(&m_pos, &next);
            return;
        }

        start_next_path();
        return;
    }

    if (approach_linear2(m_state_timer, 0, 1) == 0)
        return;

    if (m_model.will_hit_frame(0) == 0)
        return;

    start_pause();
}

void MinigameMascotWalker::start_pause()
{
    m_model.set_anim(*(BCAFile*)m_pause_anim_file.file_ptr, HOST_BLEND_FRAMES, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_state_timer = HOST_PAUSE_FRAMES;
    m_paused = 1;
    m_state = &MinigameMascotWalker::state_pause;
}

void MinigameMascotWalker::state_pause()
{
    if (approach_linear2(m_state_timer, 0, 1) == 0)
        return;
    m_model.set_anim(*(BCAFile*)m_walk_anim_file.file_ptr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_state_timer = RAND_FX_SCALE(HOST_WALK_FRAMES_MIN) + HOST_WALK_FRAMES_MIN;
    m_paused = 0;
    m_state = &MinigameMascotWalker::state_walk;
}

void camera_update_matrices(MinigameCamera* camera)
{
    VecFx32 up;
    FxVec3 forward;
    FxVec3 right;
    FxVec3 scratch0;
    FxVec3 scratch1;

    up.x = 0;
    up.y = FX32_ONE;
    up.z = 0;

    VEC_Subtract(&camera->m_look_at, &camera->m_pos, &forward);
    if (normalize_vec3_if_non_zero(&forward)) {
        vec3_cross_into(&scratch0, &right, &forward, &up);
        if (normalize_vec3_if_non_zero(&right)) {
            vec3_cross_into(&scratch1, &up, &right, &forward);
        } else {
            up.x = 0;
            up.y = 0;
            up.z = FX32_ONE;
        }
    }

    G3i_PerspectiveW_(
            FX_SinIdx(camera->m_fov_angle >> 4),
            FX_CosIdx(camera->m_fov_angle >> 4),
            HOST_ASPECT,
            FX32_ONE,
            FX32_CONST(5000),
            FX32_ONE,
            1,
            (Mat4x3*)camera->m_proj_mtx
    );

    G3i_LookAt_(&camera->m_pos, &up, &camera->m_look_at, true, &camera->m_view_mtx);

    copy_to_view_mat((Mat4x3*)&camera->m_view_mtx);

    g_clipper.set_projection(HOST_ASPECT, camera->m_fov_angle, FX32_ONE, FX32_CONST(5000));
}

void camera_project_to_screen(MinigameCamera* camera, void* pos, int* screen_x, int* screen_y)
{
    VecFx32 view;
    MTX_MultVec43((const VecFx32*)pos, &camera->m_view_mtx, &view);
    int fov_idx = camera->m_fov_angle >> 4;
    int tanFov = FX_Div(FX_SinIdx(fov_idx), FX_CosIdx(fov_idx));
    int height = FX_MUL(tanFov, -view.z);
    int frac_y = FX_Div(view.y, height);
    int pixel_y = FX_MUL(frac_y, HOST_SCREEN_HALF_H);
    screen_y[0] = -((pixel_y - HOST_SCREEN_HALF_H) >> 12);
    int width = FX_MUL(height, HOST_ASPECT);
    int frac_x = FX_Div(view.x, width);
    int pixel_x = FX_MUL(frac_x, HOST_SCREEN_HALF_W);
    screen_x[0] = (pixel_x + HOST_SCREEN_HALF_W) >> 12;
}

void camera_project_to_screen16(MinigameCamera* camera, void* pos, short* screen)
{
    VecFx32 view;
    MTX_MultVec43((const VecFx32*)pos, &camera->m_view_mtx, &view);
    int fov_idx = camera->m_fov_angle >> 4;
    int tanFov = FX_Div(FX_SinIdx(fov_idx), FX_CosIdx(fov_idx));
    int height = FX_MUL(tanFov, -view.z);
    int frac_y = FX_Div(view.y, height);
    int pixel_y = FX_MUL(frac_y, HOST_SCREEN_HALF_H);
    screen[1] = -((pixel_y - HOST_SCREEN_HALF_H) >> 12);
    int width = FX_MUL(height, HOST_ASPECT);
    int frac_x = FX_Div(view.x, width);
    int pixel_x = FX_MUL(frac_x, HOST_SCREEN_HALF_W);
    screen[0] = (pixel_x + HOST_SCREEN_HALF_W) >> 12;
}
