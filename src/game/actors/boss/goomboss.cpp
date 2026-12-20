enum DaKuriKingCAssetId {
    ASSET_KURIKING_ANGER_BCA = 0x038f,
    ASSET_KURIKING_ANGER_BTP = 0x0390,
    ASSET_KURIKING_DAMAGE_B_BCA = 0x0391,
    ASSET_KURIKING_DAMAGE_F_BCA = 0x0392,
    ASSET_KURIKING_DOWN_BCA = 0x0393,
    ASSET_KURIKING_DOWN_START_BCA = 0x0394,
    ASSET_KURIKING_MODEL_BMD = 0x0395,
    ASSET_KURIKING_SERCH_WAIT_BCA = 0x0396,
    ASSET_KURIKING_SPAWN_BCA = 0x0397,
    ASSET_KURIKING_TURN_BCA = 0x0398,
    ASSET_KURIKING_WAIT_BCA = 0x0399,
    ASSET_KURIKING_WALK_BCA = 0x039a,
    ASSET_KURIKING_WALK_END_BCA = 0x039b,
    ASSET_KURIKING_WALK_START_BCA = 0x039c
};

#include "game/game_common.h"
#include "game/actors/boss/goomboss.h"
#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"
#include "engine/model/model_material_anim.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/player/player_actor.h"
#include "game/actors/enemy/goomba.h"
#include "game/camera/camera.h"
#include "menu/message/message_screen.h"
#include "nitro/fx/fx_types.h"
#include "msl/msl_core.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define KURI_KING_NO_FLOOR_Y 0x80000000

#define KURI_KING_MSG_UPDATE_DEFEAT_BASE 0xd7
#define KURI_KING_MSG_UPDATE_INTRO_TALK_BASE 0xd3

#define KURI_KING_SPAWN_VANISH_COPY_TIMER_FRAMES 2
#define KURI_KING_UPDATE_SUMMON_GOOMBAS_TIMER_FRAMES 2
#define KURI_KING_BEHAVIOR_VANISH_TIMER_FRAMES_LIMIT 96

#define KURI_KING_NUM_MINION_ANIMS 7
#define KURI_KING_NUM_ANIMS 12
#define KURI_KING_NUM_FEET 3
#define KURI_KING_NUM_COLLIDERS 4
#define KURI_KING_INITIAL_SIZE_INDEX 3
#define KURI_KING_COPY_LIFETIME_FRAMES 48
#define KURI_KING_COPY_SPEED_RAND_MASK 0xf
#define KURI_KING_COPY_LAUNCH_RAND_MASK 0x1f
#define KURI_KING_COPY_SPIN_RAND_MASK 0x1000
#define KURI_KING_TALK_CAMERA_HOLD_SCRIPT 2
#define KURI_KING_TALK_AFTER_HELD 1
#define KURI_KING_COPY_POOF_TIMER_FRAMES 2
#define KURI_KING_DEFEAT_WAIT_FRAMES 15
#define KURI_KING_KEY_SPAWN_PARAM 2
#define KURI_KING_NUM_SCALE_STEPS 3
#define KURI_KING_MAX_SCALE_TEXTURE_FRAME 2
#define KURI_KING_MAX_SIZE_INDEX 5
#define KURI_KING_WALK_DIV 0xa
#define KURI_KING_WALK_STOP_DIV 0x1e
#define KURI_KING_WALK_STEP 0x20
#define KURI_KING_SCALE_DIV 0x78
#define KURI_KING_SCALE_STEP 0x20
#define KURI_KING_SLOTS_SMALL 3
#define KURI_KING_SLOTS_MEDIUM 5
#define KURI_KING_MEDIUM_SIZE_INDEX 1
#define KURI_KING_RING_SLOTS 3
#define KURI_KING_SIZE_LARGEST 3
#define KURI_KING_SIZE_BIG 2
#define KURI_KING_CRUSH_ARG 2
#define KURI_KING_HURT_FRAMES 16
#define KURI_KING_WALK_TO_ARC 0x646
#define KURI_KING_FACE_TURN_DIV 0xa
#define KURI_KING_FACE_TURN_MIN_STEP 0x10
#define KURI_KING_SPAWN_SOUND_FRAME 8
#define KURI_KING_COPY_DONE_SUBSTATE 3

#define KURI_KING_MUSIC_VOLUME_MAX 0x7f

#define KURI_KING_POS_SHIFT 3

#define KURI_KING_VULN_FLAGS (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | 0x20800)
#define KURI_KING_HIT_MASK (DCC_EGG | 0x20000)

#define KURI_KING_SHADOW_ALPHA 15

#define KURI_KING_COPY_MIN_SPEED FX32_CONST(22)
#define KURI_KING_COPY_MIN_LAUNCH FX32_CONST(96)
#define KURI_KING_OUTER_RING_LAST 6
#define KURI_KING_MIDDLE_RING_FIRST 7
#define KURI_KING_MIDDLE_RING_LAST 0xb
#define KURI_KING_INNER_RING_FIRST 0xc
#define KURI_KING_INNER_RING_LAST 0xe
#define KURI_KING_OUTER_RING_STEP 0x2492
#define KURI_KING_MIDDLE_RING_STEP 0x3333
#define KURI_KING_INNER_RING_STEP 0x5555
#define KURI_KING_MUSIC_FADE FX32_CONST(21.4)
#define KURI_KING_FACE_ANGLE_OFFSET 0x4500
#define KURI_KING_SCALE_OVERSHOOT 0x11e
#define KURI_KING_SCALE_PHASE_STEP 0x1230
#define KURI_KING_GOOMBA_ARC_PER_SCALE 0x350
#define KURI_KING_GOOMBA_ARC_BASE_LARGE 0x500
#define KURI_KING_GOOMBA_ARC_BASE_SMALL 0x250
#define KURI_KING_GOOMBA_ARC_STEP 0x600
#define KURI_KING_ARENA_RADIUS FX32_CONST(1350)
#define KURI_KING_GOOMBA_RING_SPACING 100
#define KURI_KING_GOOMBA_RING_BASE FX32_CONST(1250)
#define KURI_KING_MEGA_KNOCKBACK_SPEED 0xc8
#define KURI_KING_KNOCKBACK_SPEED 0x190
#define KURI_KING_HURT_COOLDOWN_FRAMES 30
#define KURI_KING_NUM_KEY_MODELS 2
#define KURI_KING_CLSN_UNITS_PER_SCALE 10

#define DEFEAT_STEP_MESSAGE 0
#define DEFEAT_STEP_CLEAR_GOOMBAS 1
#define DEFEAT_STEP_SPAWN_COPIES 2
#define DEFEAT_STEP_WAIT_TALK_END 3
#define DEFEAT_STEP_SPAWN_KEY 4

#define GROW_STEP_TURN 0
#define GROW_STEP_GROW 1

#define KURI_KING_VANISH_PARAM 0x1111

#define STATE_INTRO_TALK 0
#define STATE_INTRO_TALK_END 1
#define STATE_SUMMON_GOOMBAS 2
#define STATE_WALK 3
#define STATE_PLAYER_BEHIND 4
#define STATE_KNOCKBACK 5
#define STATE_SCALE_CHANGE 6
#define STATE_DEFEAT 7
#define STATE_MEGA_KNOCKBACK 8

#define ANIM_ANGER 0
#define ANIM_DAMAGE_B 1
#define ANIM_DAMAGE_F 2
#define ANIM_DOWN_START 3
#define ANIM_DOWN 4
#define ANIM_SEARCH_WAIT 5
#define ANIM_TURN 6
#define ANIM_WAIT 7
#define ANIM_WALK 8
#define ANIM_WALK_END 9
#define ANIM_WALK_START 10
#define ANIM_SPAWN 11
#define ANIM_WAIT_ONCE 12

#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191
#define ACTOR_KURIKING_VANISH 199
#define ACTOR_KURIBO 200
#define ACTOR_SCALEUP_KINOKO 277
#define ACTOR_OBJ_KEY 282

typedef void (daKuriKing_c::*kuri_king_state_fn)();

union KuriKingFreeState {
    void (*fn)();
    kuri_king_state_fn pmf;
};

extern dCamera_c* g_camera;
void play_bank3_sound_at_position(u32 a, const FxVec3* b);

namespace Audio {
void stop_loaded_music_layer3();
void load_and_set_music_layer3(unsigned int music_id);
}
extern "C" void sound_set_range0();
namespace Audio {
void change_music_volume(u32 a, int f);
}
extern unsigned short s_material_frames[];
extern "C" int __aeabi_idiv(int a, int b);
extern "C" int angle_delta(int a, int b);
extern "C" int approach_asymptotic_min_step(int* ptr, int target, int rate, int limit, int step);
extern unsigned short s_max_walk_speed_by_size[];
extern const int s_quake_by_size[4] = { 0, 0x320000, 0x258000, 0x190000 };
extern const int s_walk_anim_divisor_by_size[4] = { 0, 0, 0x70000, 0 };
extern float s_scale_by_size[];
extern union Mat4x3 g_scratch_mtx;
struct KuriKingBoneIdx {
    int v[3];
};
KuriKingBoneIdx s_cylinder_bones = { { 1, 8, 10 } };

float s_scale_by_size[4] = { 12288.0f, 9557.0f, 6826.0f, 4096.0f };

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}
void unload_key_models(int kind);
void load_key_models(int idx);

extern BMAFile g_kuriking_material_animation_file;
extern BTAFile g_kuriking_walk_tex_srt_animation;
extern BTAFile g_kuriking_anger_tex_srt_animation;
extern BTAFile g_kuriking_damage_tex_srt_animation;
extern BTAFile g_kuriking_unplayed_tex_srt_animation;
extern BTAFile g_kuriking_down_tex_srt_animation;
extern BTAFile g_kuriking_down_start_tex_srt_animation;
extern BTAFile g_kuriking_serch_wait_tex_srt_animation;
BTAFile* s_kuriking_tex_srt_animations[7] = {
    &g_kuriking_anger_tex_srt_animation,      &g_kuriking_damage_tex_srt_animation,
    &g_kuriking_unplayed_tex_srt_animation,   &g_kuriking_down_tex_srt_animation,
    &g_kuriking_down_start_tex_srt_animation, &g_kuriking_serch_wait_tex_srt_animation,
    &g_kuriking_walk_tex_srt_animation,
};
extern "C" int clps_is_toxic(int* p);
extern "C" unsigned int sound_play_bank3_2_d(unsigned int a);
u8 s_goombas_to_summon_by_size[4] = { 16, 9, 6, 3 };
extern ModelFileRef g_scale_up_kinoko_model_file;
extern ModelFileRef g_kuribo_model_model_file;
extern BMAFile s_kuribo_tumble_material_animation;
extern AnimationFileRef g_kuribo_wait_animation_file;
extern ModelFileRef g_kuriking_model_model_file;
extern TexPatternFileRef g_kuriking_anger_texture_sequence_file;
extern AnimationFileRef g_kuriking_wait_animation_file;
extern AnimationFileRef g_kuriking_anger_animation_file;
extern AnimationFileRef g_kuriking_damage_b_animation_file;
extern AnimationFileRef g_kuriking_damage_f_animation_file;
extern AnimationFileRef g_kuriking_down_start_animation_file;
extern AnimationFileRef g_kuriking_down_animation_file;
extern AnimationFileRef g_kuriking_serch_wait_animation_file;
extern AnimationFileRef g_kuriking_turn_animation_file;
extern AnimationFileRef g_kuriking_walk_animation_file;
extern AnimationFileRef g_kuriking_walk_end_animation_file;
extern AnimationFileRef g_kuriking_walk_start_animation_file;
extern AnimationFileRef g_kuriking_spawn_animation_file;
extern SharedFileRef* const s_kuriking_minion_animation_files[7];
extern SharedFileRef* const s_kuriking_animation_files[12];

void kuri_king_get_bone_world_pos(FxVec3*, daKuriKing_c*, int);
void kuri_king_enter_intro_talk(void);
void kuri_king_enter_intro_talk_end(void);
void kuri_king_enter_player_behind(void);

struct KuriKingPmf;
typedef void (KuriKingPmf::*kuri_king_pmf)();
struct KuriKingPmfEntry {
    kuri_king_pmf pmf[2];
};

extern KuriKingFreeState s_player_behind_enter;
extern KuriKingFreeState s_intro_talk_enter;
extern KuriKingFreeState s_intro_talk_end_enter;

struct KuriKingStateTable {
    KuriKingPmfEntry entries[9];
    u8 tail_fill[0x18];

    KuriKingStateTable()
    {
        entries[STATE_INTRO_TALK].pmf[0] = reinterpret_cast<kuri_king_pmf>(s_intro_talk_enter.pmf);
        entries[STATE_INTRO_TALK].pmf[1] = reinterpret_cast<kuri_king_pmf>(&daKuriKing_c::update_intro_talk);
        entries[STATE_INTRO_TALK_END].pmf[0] = reinterpret_cast<kuri_king_pmf>(s_intro_talk_end_enter.pmf);
        entries[STATE_INTRO_TALK_END].pmf[1]
                = reinterpret_cast<kuri_king_pmf>(&daKuriKing_c::update_intro_talk_end);
        entries[STATE_SUMMON_GOOMBAS].pmf[0]
                = reinterpret_cast<kuri_king_pmf>(&daKuriKing_c::enter_summon_goombas);
        entries[STATE_SUMMON_GOOMBAS].pmf[1]
                = reinterpret_cast<kuri_king_pmf>(&daKuriKing_c::update_summon_goombas);
        entries[STATE_WALK].pmf[0] = reinterpret_cast<kuri_king_pmf>(&daKuriKing_c::enter_walk);
        entries[STATE_WALK].pmf[1] = reinterpret_cast<kuri_king_pmf>(&daKuriKing_c::update_walk);
        entries[STATE_PLAYER_BEHIND].pmf[0] = reinterpret_cast<kuri_king_pmf>(s_player_behind_enter.pmf);
        entries[STATE_PLAYER_BEHIND].pmf[1]
                = reinterpret_cast<kuri_king_pmf>(&daKuriKing_c::update_player_behind);
        entries[STATE_KNOCKBACK].pmf[0] = reinterpret_cast<kuri_king_pmf>(&daKuriKing_c::enter_knockback);
        entries[STATE_KNOCKBACK].pmf[1] = reinterpret_cast<kuri_king_pmf>(&daKuriKing_c::update_knockback);
        entries[STATE_SCALE_CHANGE].pmf[0]
                = reinterpret_cast<kuri_king_pmf>(&daKuriKing_c::enter_scale_change);
        entries[STATE_SCALE_CHANGE].pmf[1]
                = reinterpret_cast<kuri_king_pmf>(&daKuriKing_c::update_scale_change);
        entries[STATE_DEFEAT].pmf[0] = reinterpret_cast<kuri_king_pmf>(&daKuriKing_c::enter_defeat);
        entries[STATE_DEFEAT].pmf[1] = reinterpret_cast<kuri_king_pmf>(&daKuriKing_c::update_defeat);
        entries[STATE_MEGA_KNOCKBACK].pmf[0]
                = reinterpret_cast<kuri_king_pmf>(&daKuriKing_c::enter_mega_knockback);
        entries[STATE_MEGA_KNOCKBACK].pmf[1]
                = reinterpret_cast<kuri_king_pmf>(&daKuriKing_c::update_mega_knockback);
    }
};

extern KuriKingStateTable s_kuri_king_state_table;
struct KuriKingPmf {
    char pad[0x5cc];
    s32 m_state;
};

#pragma defer_codegen off

daKuriKing_c::~daKuriKing_c()
{ }

void daKuriKing_c::set_defeat_talk_camera()
{
    struct FxVec3 look, pos, input, output;
    dCamera_c* cam;
    cam = g_camera;
    cam->hold_for_script();
    input.x = 0;
    input.y = 0;
    input.z = 0;
    output.x = 0;
    output.y = 0;
    output.z = 0;
    look.x = this->m_pos.x;
    look.y = this->m_pos.y;
    look.z = this->m_pos.z;
    pos.x = this->m_pos.x;
    pos.y = this->m_pos.y;
    pos.z = this->m_pos.z;
    look.y += FX32_CONST(416);
    input.z = FX32_CONST(1436);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, this->m_angle.y);
    MTX_MultVec43(&input, &g_scratch_mtx, &output);
    pos.x = pos.x + output.x;
    pos.y = pos.y + FX32_CONST(768);
    pos.z = pos.z + output.z;
    cam->set_look_at(look);
    cam->set_pos(pos);
}

void daKuriKing_c::launch_vanish_copies()
{
    daKuriKing_c* a = (daKuriKing_c*)dActor_c::find_with_actor_id(ACTOR_KURIKING_VANISH, 0);
    if (a == 0)
        return;
    do {
        if (a != this) {
            daKuriKing_c* t = a;
            t->m_vert_accel = -FX32_CONST(10);
            int rv = (unsigned int)random_int_internal(&g_actor_rng.value) >> 8;
            t->m_timer = KURI_KING_COPY_LIFETIME_FRAMES;
            t->m_horz_speed = ((rv & KURI_KING_COPY_SPEED_RAND_MASK) << 0xc) + KURI_KING_COPY_MIN_SPEED;
            t->m_speed.x = 0;
            t->m_speed.y = ((rv & KURI_KING_COPY_LAUNCH_RAND_MASK) << 0xc) + KURI_KING_COPY_MIN_LAUNCH;
            t->m_speed.z = 0;
            Vector316 pos = t->m_prev_angle;
            rv &= KURI_KING_COPY_SPIN_RAND_MASK;
            pos.y = (short)(pos.y + rv);
            short x = pos.x + 0;
            t->m_prev_angle.x = x;
            short y = pos.y + 0;
            t->m_prev_angle.y = y;
            short z = pos.z + 0;
            t->m_prev_angle.z = z;
            t->m_angle.x = x;
            t->m_angle.y = y;
            t->m_angle.z = z;
            t->m_launched = 1;
        }
        a = (daKuriKing_c*)dActor_c::find_with_actor_id(ACTOR_KURIKING_VANISH, a);
    } while (a != 0);
}

void daKuriKing_c::set_other_copies_should_render(u8 value)
{
    daKuriKing_c* other = (daKuriKing_c*)dActor_c::find_with_actor_id(ACTOR_KURIKING_VANISH, 0);
    while (other) {
        if (other != this)
            other->m_should_render = value;
        other = (daKuriKing_c*)dActor_c::find_with_actor_id(ACTOR_KURIKING_VANISH, other);
    }
}

int daKuriKing_c::spawn_vanish_copy()
{
    struct FxVec3 spawn_pos, base_pos;
    struct Vector316 spawn_angle;
    int radius;
    int spawn_target;
    daPly_c* player;
    spawn_pos.x = 0;
    spawn_pos.y = 0;
    spawn_pos.z = 0;
    spawn_angle.x = 0;
    spawn_angle.y = 0;
    spawn_angle.z = 0;
    spawn_pos.x = this->m_pos.x;
    spawn_pos.y = this->m_pos.y;
    spawn_pos.z = this->m_pos.z;
    spawn_pos.y += FX32_CONST(228);
    base_pos.x = spawn_pos.x;
    base_pos.y = spawn_pos.y;
    base_pos.z = spawn_pos.z;
    spawn_angle.y = this->m_angle.y;
    if (dec_if_above0_short(&this->m_timer) == 0) {
        u8 spawned = this->m_spawned_count;
        if (spawned <= KURI_KING_OUTER_RING_LAST) {
            spawn_angle.y = (short)(spawned * KURI_KING_OUTER_RING_STEP + spawn_angle.y);
            radius = FX32_CONST(396);
        } else if (spawned <= KURI_KING_MIDDLE_RING_LAST) {
            spawn_pos.y += FX32_CONST(196);
            spawn_angle.y = (short)((this->m_spawned_count - KURI_KING_MIDDLE_RING_FIRST)
                                            * KURI_KING_MIDDLE_RING_STEP
                                    + spawn_angle.y);
            radius = FX32_CONST(264);
        } else if (spawned > KURI_KING_INNER_RING_LAST) {
            spawn_pos.y += FX32_CONST(588);
            radius = 0;
        } else {
            spawn_pos.y += FX32_CONST(392);
            spawn_angle.y
                    = (short)((this->m_spawned_count - KURI_KING_INNER_RING_FIRST) * KURI_KING_INNER_RING_STEP
                              + spawn_angle.y);
            radius = FX32_CONST(132);
        }
        spawn_pos.x += FX_MUL(radius, FX_SinIdx((u16)spawn_angle.y >> 4));
        spawn_pos.z += FX_MUL(radius, FX_CosIdx((u16)spawn_angle.y >> 4));
        spawn_angle.x = vec3_vert_angle(&base_pos, &spawn_pos);
        dActor_c::spawn(
                ACTOR_KURIKING_VANISH, KURI_KING_VANISH_PARAM, spawn_pos, &spawn_angle, this->m_area_id, -1
        );
        this->m_spawned_count += 1;
        this->m_timer = KURI_KING_SPAWN_VANISH_COPY_TIMER_FRAMES;
    }
    spawn_target = s_goombas_to_summon_by_size[this->m_size_index];
    player = this->closest_player();
    if (this->m_size_index == 1) {
        if (player->create_param != PLAYER_CHAR_YOSHI)
            spawn_target += 1;
    }
    return this->m_spawned_count >= spawn_target;
}

void daKuriKing_c::update_defeat()
{
    FxVec3 vzero;
    FxVec3 vmsg;
    daPly_c* player;
    s32 state;
    dCamera_c* cam;

    vzero.x = 0;
    vzero.y = 0;
    vzero.z = 0;
    vmsg = m_pos;
    vmsg.y += FX32_CONST(120);
    cam = g_camera;
    player = this->m_talk_player;

    if (this->m_anm_model.finished() != 0) {
        play_anim(ANIM_DOWN);
    }

    switch (this->m_sub_state) {
        case DEFEAT_STEP_MESSAGE:
            set_defeat_talk_camera();
            {
                u16 msg_id = (u16)((s32)player->create_param + KURI_KING_MSG_UPDATE_DEFEAT_BASE);
                state = player->get_talk_state();
                if (state != PLAYER_TALK_STARTING) {
                    if (state == PLAYER_TALK_ACTIVE)
                        return;
                    if (state != PLAYER_TALK_HELD)
                        return;
                } else {
                    if (player->show_message(
                                *this,
                                (s16)msg_id,
                                &vmsg,
                                KURI_KING_TALK_AFTER_HELD,
                                KURI_KING_TALK_CAMERA_HOLD_SCRIPT
                        )
                        == 0)
                        return;
                    sound_play_bank3_2_d(NCS_SE_SCT_KRK_MESSAGE);
                    return;
                }
            }
            this->m_sub_state += 1;
            return;
        case DEFEAT_STEP_CLEAR_GOOMBAS:
            if (dec_if_above0_short(&this->m_timer) == 0) {
                dActor_c* actor = dActor_c::find_with_actor_id(ACTOR_KURIBO, 0);
                if (actor != 0) {
                    while (1) {
                        if (!is_in_yoshi_mouth(actor)) {
                            FxVec3 v2;
                            s32* source = &actor->m_pos.x;
                            v2.x = source[0];
                            v2.y = source[1];
                            v2.z = source[2];
                            this->poof_dust_at(v2);
                            actor->fBase_c::mark_for_destruction();
                            this->m_timer = KURI_KING_COPY_POOF_TIMER_FRAMES;
                            return;
                        }
                        actor = dActor_c::find_with_actor_id(ACTOR_KURIBO, actor);
                        if (actor == 0)
                            break;
                    }
                }
            }
            if (this->m_spawned_count == 1) {
                dActor_c* a2 = dActor_c::find_with_actor_id(ACTOR_KURIBO, 0);
                if (a2 != 0) {
                    s32 in_yoshi_mouth;
                    if (a2->m_flags & MFLAG_YOSHI_MOUTH_B)
                        in_yoshi_mouth = 1;
                    else
                        in_yoshi_mouth = 0;
                    if (in_yoshi_mouth != 0) {
                        this->m_spawned_count -= 1;
                    }
                }
            }
            if (this->m_spawned_count != 0)
                return;
            play_bank3_sound_at_position(NCS_SE_SCT_KRK_BIG, &this->m_cam_space_pos);
            this->m_sub_state += 1;
            this->m_spawned_count = 0;
            return;
        case DEFEAT_STEP_SPAWN_COPIES:
            if (this->m_wave_finished == 0 && spawn_vanish_copy() != 0) {
                this->m_wave_finished = 1;
            }
            {
                s32 material_done = advance_material_changer();
                if (step_scale_transition() == 0)
                    return;
                if (material_done == 0)
                    return;
            }
            this->m_spawned_count = 0;
            this->m_sub_state += 1;
            return;
        case DEFEAT_STEP_WAIT_TALK_END:
            if (player->has_finished_talking() == 0)
                return;
            this->m_should_render = 0;
            vzero = m_pos;
            vzero.y += FX32_CONST(400);
            ParticleFx::EffectSystem::new_simple(PTCL_GOOMBOSS_VANISH_A, vzero.x, vzero.y, vzero.z);
            ParticleFx::EffectSystem::new_simple(PTCL_GOOMBOSS_VANISH_B, vzero.x, vzero.y, vzero.z);
            play_bank3_sound_at_position(NCS_SE_SCT_KRK_DOWN, &this->m_cam_space_pos);
            set_other_copies_should_render(1);
            launch_vanish_copies();
            cam->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
            DialogMessage::end_talk();
            Audio::stop_loaded_music_layer3();
            sound_set_range0();
            Audio::change_music_volume(KURI_KING_MUSIC_VOLUME_MAX, KURI_KING_MUSIC_FADE);
            this->m_no_shadow = 1;
            this->m_timer = KURI_KING_DEFEAT_WAIT_FRAMES;
            this->m_sub_state += 1;
            return;
        case DEFEAT_STEP_SPAWN_KEY:
            vzero.x = this->m_pos.x;
            vzero.y = this->m_pos.y;
            vzero.z = this->m_pos.z;
            vzero.y = vzero.y + FX32_CONST(300);
            dActor_c::spawn(ACTOR_OBJ_KEY, KURI_KING_KEY_SPAWN_PARAM, vzero, 0, this->m_area_id, -1);
            play_bank3_sound_at_position(NCS_SE_SCT_KUPPA_KEYFALL, &this->m_cam_space_pos);
            this->fBase_c::mark_for_destruction();
            return;
        default:
            return;
    }
}

void daKuriKing_c::enter_defeat()
{
    this->m_size_index = 0;
    int v = s_scale_by_size[1];
    this->m_scale.x = v;
    this->m_scale.y = v;
    this->m_scale.z = v;
    this->m_texture_sequence.curr_frame = FX32_CONST(2);
    this->m_material_changer.curr_frame = s_material_frames[1] << 0xc;
    this->m_sub_state = DEFEAT_STEP_MESSAGE;
    play_anim(ANIM_DOWN_START);
    this->m_scale_steps = KURI_KING_NUM_SCALE_STEPS;
}

void daKuriKing_c::update_scale_change()
{
    int b;
    switch (this->m_sub_state) {
        case GROW_STEP_TURN:
            if (is_anim_playing(ANIM_TURN) != 0) {
                unsigned char* p;
                b = finish_turn_around();
                if (b == 0)
                    return;
                p = (unsigned char*)(((int)&this->m_sub_state));
                *p = *p + 1;
                play_anim(ANIM_ANGER);
                play_bank3_sound_at_position(NCS_SE_SCT_KRK_BIG, &this->m_cam_space_pos);
                return;
            }
            {
                unsigned char* p = (unsigned char*)(((int)&this->m_sub_state));
                *p = *p + 1;
            }
            play_anim(ANIM_ANGER);
            play_bank3_sound_at_position(NCS_SE_SCT_KRK_BIG, &this->m_cam_space_pos);
            return;
        case GROW_STEP_GROW: {
            b = advance_material_changer();
            if (step_scale_transition() == 0)
                return;
            if (b == 0)
                return;
            change_state(STATE_SUMMON_GOOMBAS);
        }
            return;
    }
}

void daKuriKing_c::enter_scale_change()
{
    turn_if_player_behind();
    this->m_scale_phase = 0;
    this->m_sub_state = GROW_STEP_TURN;
    unsigned short t = KURI_KING_INITIAL_SIZE_INDEX - this->m_size_index;
    if (t > KURI_KING_MAX_SCALE_TEXTURE_FRAME)
        t = KURI_KING_MAX_SCALE_TEXTURE_FRAME;
    this->m_texture_sequence.curr_frame = t << 12;
    this->m_scale_steps = KURI_KING_NUM_SCALE_STEPS;
}

void daKuriKing_c::update_mega_knockback()
{
    if (approach_angle(&this->m_walk_speed, 0, KURI_KING_WALK_DIV, DEG(1.40625), 1) == 0)
        change_state(STATE_WALK);
    else
        walk_along_ring();
}

void daKuriKing_c::enter_mega_knockback()
{ }

void daKuriKing_c::update_knockback()
{
    if (approach_angle(&this->m_walk_speed, 0, KURI_KING_WALK_DIV, DEG(1.40625), 1) == 0) {
        if (this->m_anm_model.finished() == 0)
            return;
        if (this->m_size_index == 0) {
            daPly_c* player = this->closest_player();
            if (player->start_talk(*this, 1) == 0)
                return;
            DialogMessage::prepare_talk();
            if (is_anim_playing(ANIM_DAMAGE_B) != 0 || is_anim_playing(ANIM_DAMAGE_F) != 0) {
                play_anim(ANIM_WAIT_ONCE);
                return;
            }
            change_state(STATE_DEFEAT);
            this->m_talk_player = player;
            return;
        }
        change_state(STATE_SCALE_CHANGE);
        return;
    }
    walk_along_ring();
}

void daKuriKing_c::enter_knockback()
{
    unsigned char value;

    this->m_size_index--;
    value = this->m_size_index;
    if (value > KURI_KING_MAX_SIZE_INDEX)
        value = KURI_KING_MAX_SIZE_INDEX;
    this->m_size_index = value;
}

void daKuriKing_c::update_summon_goombas()
{
    if (is_anim_playing(ANIM_TURN) != 0) {
        if (finish_turn_around() == 0)
            return;
        play_anim(ANIM_SPAWN);
        return;
    }
    if (is_anim_playing(ANIM_SPAWN) == 0) {
        if (stop_walking() == 0)
            return;
        play_anim(ANIM_SPAWN);
        return;
    }

    int spawn_target = s_goombas_to_summon_by_size[this->m_size_index];
    daPly_c* pl = this->closest_player();
    if (this->m_size_index == 1 && pl->create_param != PLAYER_CHAR_YOSHI)
        spawn_target = spawn_target + 1;

    if (this->m_anm_model.finished() == 0)
        return;
    if (dec_if_above0_short(&this->m_timer) != 0)
        return;

    FxVec3 pos = this->goomba_spawn_pos(this->m_spawned_count);
    FxVec3 pp;
    pp.x = pos.x;
    pp.y = pos.y;
    pp.z = pos.z;
    this->disappear_poof_dust_at(pp);

    u32 sid = KURIBO_PARAM_KING_MINION_NO_COIN;
    if (pl->create_param != PLAYER_CHAR_YOSHI) {
        if (this->m_spawned_count % 2 == 0)
            sid = KURIBO_PARAM_KING_MINION;
    }

    daKrb_c* minion = (daKrb_c*)dActor_c::spawn(ACTOR_KURIBO, sid, pos, &this->m_angle, this->m_area_id, -1);
    minion->m_target_unique_id = this->unique_id;
    FxVec3 v2;
    v2.x = this->m_spawn_pos_x;
    v2.y = this->m_spawn_pos_y;
    v2.z = this->m_spawn_pos_z;
    minion->set_home_pos(&v2);

    minion->m_minion_index = this->m_spawned_count;
    u8* spawned_count = (u8*)(((int)&this->m_spawned_count));
    *spawned_count = (u8)(*spawned_count + 1);
    this->m_timer = KURI_KING_UPDATE_SUMMON_GOOMBAS_TIMER_FRAMES;

    daPly_c* pl2 = this->closest_player();
    int dv = KURI_KING_SLOTS_SMALL;
    if (pl2->create_param != PLAYER_CHAR_YOSHI) {
        if (this->m_size_index == KURI_KING_MEDIUM_SIZE_INDEX)
            dv = KURI_KING_SLOTS_MEDIUM;
    }
    if (this->m_spawned_count % dv == 0)
        this->m_anm_model.curr_frame = 0;

    if (this->m_spawned_count < spawn_target)
        return;
    change_state(STATE_WALK);
}

void daKuriKing_c::enter_summon_goombas()
{
    turn_if_player_behind();
    this->m_timer = 0;
}

void daKuriKing_c::update_player_behind()
{
    if (is_anim_playing(ANIM_SEARCH_WAIT) == 0) {
        if (stop_walking() == 0)
            return;
        play_anim(ANIM_SEARCH_WAIT);
        return;
    }
    if (this->dist_to_c_player() >= FX32_CONST(1200)) {
        change_state(STATE_WALK);
    } else {
        if (angle_delta(this->horz_angle_to_c_player(), this->m_angle.y) < DEG(67.5)) {
            change_state(STATE_WALK);
            return;
        }
    }
    if (this->m_spawned_count != 0)
        return;
    change_state(STATE_SUMMON_GOOMBAS);
}

void kuri_king_enter_player_behind(void)
{ }

void daKuriKing_c::update_walk()
{
    if (this->m_spawned_count == 0) {
        change_state(STATE_SUMMON_GOOMBAS);
        return;
    }
    if (is_anim_playing(ANIM_WALK_START) != 0) {
        if (this->m_anm_model.finished() == 0)
            return;
        play_anim(ANIM_WALK);
        return;
    }
    approach_angle(&this->m_walk_speed, this->m_max_walk_speed, KURI_KING_WALK_DIV, KURI_KING_WALK_STEP, 1);
    walk_along_ring();
    if (this->dist_to_c_player() >= FX32_CONST(1200))
        return;
    if (angle_delta(this->horz_angle_to_c_player(), this->m_angle.y) <= DEG(90))
        return;
    change_state(STATE_PLAYER_BEHIND);
}

void daKuriKing_c::enter_walk()
{
    play_anim(ANIM_WALK_START);
    update_max_walk_speed();
}

void sound_set_range5(void);
void daKuriKing_c::update_intro_talk_end()
{
    if (this->m_talk_player->get_talk_state() != PLAYER_TALK_NONE)
        return;
    g_camera->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
    Audio::load_and_set_music_layer3(NCS_BGM_BOSS);
    sound_set_range5();
    DialogMessage::end_talk();
    change_state(STATE_SUMMON_GOOMBAS);
}

void kuri_king_enter_intro_talk_end(void)
{ }

void daKuriKing_c::update_intro_talk()
{
    struct FxVec3 look, pos;
    struct FxVec3 msgpos[2];
    daPly_c* player;
    dCamera_c* cam;
    short msg;

    player = this->closest_player();
    cam = g_camera;
    cam->hold_for_script();

    look.x = this->m_pos.x;
    look.y = this->m_pos.y;
    look.z = this->m_pos.z;
    pos.x = this->m_pos.x;
    pos.y = this->m_pos.y;
    pos.z = this->m_pos.z;
    look.x += FX32_CONST(304);
    look.y = FX32_CONST(461);
    look.z -= FX32_CONST(672);
    pos.x -= FX32_CONST(752);
    pos.y += FX32_CONST(32);
    pos.z += FX32_CONST(596);
    cam->set_look_at(look);
    cam->set_pos(pos);

    Vector316 ang = this->m_angle;
    ang.y += DEG(180) - 1;
    player->m_angle = ang;

    {
        const FxVec3* pv = &player->m_pos;
        msgpos[0].x = pv->x;
        msgpos[0].y = pv->y;
        msgpos[0].z = pv->z;
    }
    msgpos[1].x = this->m_pos.x;
    msgpos[1].y = this->m_pos.y;
    msgpos[1].z = this->m_pos.z;
    msgpos[1].y += FX32_CONST(120);

    this->m_angle.y = this->m_direction * KURI_KING_FACE_ANGLE_OFFSET + this->m_walk_angle;
    this->m_talk_player = player;
    if (player->start_talk(*this, 1) == 0)
        return;
    DialogMessage::prepare_talk();
    if (this->m_music_started == 0) {
        Audio::load_and_set_music_layer3(NCS_BGM_BOSSINTRO);
        this->m_music_started = 1;
    }
    msg = (unsigned short)((int)player->create_param + KURI_KING_MSG_UPDATE_INTRO_TALK_BASE);
    if (player->show_message(*this, msg, &msgpos[1], 0, KURI_KING_TALK_CAMERA_HOLD_SCRIPT) == 0)
        return;
    play_bank3_sound_at_position(NCS_SE_SCT_KRK_MESSAGE, &this->m_cam_space_pos);
    change_state(STATE_INTRO_TALK_END);
}

void kuri_king_enter_intro_talk(void)
{ }

void daKuriKing_c::change_state(int i)
{
    m_state = i;
    int j = m_state;
    KuriKingPmf* c = (KuriKingPmf*)this;
    (c->*s_kuri_king_state_table.entries[j].pmf[0])();
}

void daKuriKing_c::update_state()
{
    KuriKingPmf* c = (KuriKingPmf*)this;
    int j = m_state;
    (c->*s_kuri_king_state_table.entries[j].pmf[1])();
}

int daKuriKing_c::advance_material_changer()
{
    this->m_material_changer.advance();
    unsigned char idx = this->m_size_index;
    unsigned int val = this->m_material_changer.curr_frame;
    unsigned short tbl = s_material_frames[idx];
    unsigned int v = (val << 4) >> 0x10;
    if (v >= tbl) {
        this->m_material_changer.curr_frame = tbl << 0xc;
        return 1;
    }
    return 0;
}

int daKuriKing_c::step_scale_transition()
{
    struct FxVec3 v;
    int d, k;

    m_target_scale = s_scale_by_size[m_size_index + 1]
            + FX_Div(s_scale_by_size[m_size_index] - s_scale_by_size[m_size_index + 1], m_scale_steps << 12);

    if (approach_asymptotic_min_step(
                &this->m_current_scale,
                this->m_target_scale,
                KURI_KING_SCALE_DIV,
                FX32_CONST(0.0625),
                KURI_KING_SCALE_STEP
        )
        == 0) {
        if (this->m_scale_phase == 0) {
            this->m_scale.x = this->m_current_scale;
            this->m_scale.y = this->m_current_scale;
            this->m_scale.z = this->m_current_scale;
        }
        if (this->m_scale_steps <= 1)
            return 1;
        this->m_scale_steps--;
        if (this->m_state == STATE_SCALE_CHANGE) {
            v.x = this->m_pos.x;
            v.y = this->m_pos.y;
            v.z = this->m_pos.z;
            v.y += FX_MUL(this->m_current_scale, FX32_CONST(400));
            ParticleFx::EffectSystem::new_simple(PTCL_HUGE_LANDING_DUST, v.x, v.y, v.z);
        }
    }
    k = ((u16)m_scale_phase >> 4) * 2;
    d = m_target_scale - m_current_scale + KURI_KING_SCALE_OVERSHOOT;
    m_scale.y = m_current_scale + FX_MUL(d, FX_SinCosTable_[k]);
    m_scale.x = m_current_scale;
    m_scale.x = m_current_scale + FX_MUL(d, FX_SinCosTable_[k + 1]);
    this->m_scale.z = this->m_scale.x;
    this->m_scale_phase += KURI_KING_SCALE_PHASE_STEP;
    return 0;
}

int daKuriKing_c::stop_walking()
{
    if (is_anim_playing(ANIM_WALK) != 0) {
        if (approach_angle(&this->m_walk_speed, 0, KURI_KING_WALK_STOP_DIV, KURI_KING_WALK_STEP, 1) == 0) {
            if ((unsigned short)(this->m_anm_model.curr_frame >> 12) == 0) {
                play_anim(ANIM_WALK_END);
            }
        } else {
            walk_along_ring();
        }
    } else if (is_anim_playing(ANIM_WALK_START) != 0) {
        play_anim(ANIM_WALK_END);
    } else if (is_anim_playing(ANIM_WALK_END) != 0) {
        if (this->m_anm_model.finished() != 0)
            return 1;
    } else {
        return 1;
    }
    return 0;
}

int daKuriKing_c::finish_turn_around()
{
    if (is_anim_playing(ANIM_TURN)) {
        if (this->m_anm_model.finished()) {
            this->m_angle.y += DEG(180);
            return 1;
        }
    }
    return 0;
}

void daKuriKing_c::turn_if_player_behind()
{
    int ang = (short)(this->m_walk_angle + this->m_direction * KURI_KING_FACE_ANGLE_OFFSET);
    if (angle_delta(ang, this->horz_angle_to_c_player()) <= DEG(90))
        return;
    play_anim(ANIM_TURN);
    this->m_direction *= -1;
}

FxVec3 daKuriKing_c::goomba_spawn_pos(int n_)
{
    FxVec3 result;
    FxVec3* output = &result;
    int n;

    n = n_;

    output->x = m_pos.x;
    output->y = m_pos.y;
    output->z = m_pos.z;

    if (closest_player()->create_param == PLAYER_CHAR_YOSHI) {
        int rem;
        int quo;
        int scale;
        int q;
        int sum;
        int prod;
        int difference;
        u8 mode;

        rem = n % KURI_KING_RING_SLOTS;
        quo = n / KURI_KING_RING_SLOTS;
        mode = m_size_index;
        if (mode == KURI_KING_SIZE_LARGEST) {
            scale = FX32_CONST(1350.0);
        } else if (mode == KURI_KING_SIZE_BIG) {
            scale = quo * FX32_CONST(180) + FX32_CONST(1260);
        } else {
            scale = quo * FX32_CONST(180) + FX32_CONST(1080);
        }

        q = m_scale.x / 0x1000;
        sum = (s16)(q * KURI_KING_GOOMBA_ARC_PER_SCALE + KURI_KING_GOOMBA_ARC_BASE_LARGE)
                + (s16)(rem * KURI_KING_GOOMBA_ARC_STEP);
        prod = m_direction * sum;
        difference = (m_walk_angle + m_max_walk_speed) - prod;
        output->x = FX_MUL(scale, FX_SinIdx((u16)(s16)difference >> 4));
        output->y += FX32_CONST(50);
        output->z = FX_MUL(scale, FX_CosIdx((u16)(s16)difference >> 4));
    } else {
        s32 lim;
        s32 one;
        s32 sign;
        s32 rem2;
        s32 scale2;
        int q2;
        s32 sum2;
        s32 prod2;
        s32 prod3;
        s32 diff2;

        lim = KURI_KING_SLOTS_SMALL;
        if (m_size_index == KURI_KING_MEDIUM_SIZE_INDEX)
            lim = KURI_KING_SLOTS_MEDIUM;

        if (n < lim) {
            one = 1;
            sign = -1;
            rem2 = n % lim;
            scale2 = KURI_KING_GOOMBA_RING_BASE + (rem2 * KURI_KING_GOOMBA_RING_SPACING << 12);
        } else {
            one = 1;
            sign = one;
            rem2 = n % lim;
            scale2 = KURI_KING_GOOMBA_RING_BASE + (rem2 * KURI_KING_GOOMBA_RING_SPACING << 12);
        }

        q2 = m_scale.x / 0x1000;
        sum2 = (s16)(q2 * KURI_KING_GOOMBA_ARC_PER_SCALE + KURI_KING_GOOMBA_ARC_BASE_SMALL)
                + (s16)(one * KURI_KING_GOOMBA_ARC_STEP);
        prod2 = m_direction * sum2;
        prod3 = sign * prod2;
        diff2 = (m_walk_angle + m_walk_speed) - prod3;
        output->x = FX_MUL(scale2, FX_SinIdx((u16)(s16)diff2 >> 4));
        output->y += FX32_CONST(50);
        output->z = FX_MUL(scale2, FX_CosIdx((u16)(s16)diff2 >> 4));
    }
    return result;
}

int daKuriKing_c::calc_walk_anim_speed()
{
    int num = this->m_walk_speed << 12;
    int den;
    int r;
    if (num < 0)
        num = -num;
    den = s_walk_anim_divisor_by_size[this->m_size_index] + (s_max_walk_speed_by_size[3] << 12) + 1;
    r = FX_Div(num, den);
    if (r < FX32_CONST(1.0))
        return FX32_CONST(1.0);
    if (r > FX32_CONST(3))
        return FX32_CONST(3);
    return r;
}

void daKuriKing_c::update_max_walk_speed()
{
    int idx = this->m_size_index;
    int base = this->m_direction;
    unsigned short scale = s_max_walk_speed_by_size[idx];
    this->m_max_walk_speed = base * scale;
}

void daKuriKing_c::spawn_hit_particles(dActor_c* other, dCcAcPos_c* clsn, int mode)
{
    FxVec3 v, dest, source, delta;
    s32 a_x, a_y;
    s32 i_x, i_y;
    s32 s, w;

    dest.x = this->m_pos.x;
    dest.y = this->m_pos.y;
    dest.z = this->m_pos.z;
    {
        FxVec3* pv = &other->m_pos;
        source.x = pv->x;
        source.y = pv->y;
        source.z = pv->z;
    }
    {
        s32 delta_y = clsn->height;
        w = clsn->radius;
        dest.y += delta_y;
    }
    source.y += FX32_CONST(70);
    vec3_sub(&delta, &source, &dest);

    v.x = delta.x;
    v.y = delta.y;
    v.z = delta.z;
    a_x = CoreLib::atan2(v.x, v.z);
    a_y = CoreLib::atan2(v.y, vec3_horz_len(&v));

    s = FX_MUL(w, FX_CosIdx((u16)a_y >> 4));
    dest.x += FX_MUL(s, FX_SinIdx((u16)a_x >> 4));
    dest.y += FX_MUL(w, FX_SinIdx((u16)a_y >> 4));
    dest.z += FX_MUL(s, FX_CosIdx((u16)a_x >> 4));

    switch (mode) {
        case 0:
            ParticleFx::EffectSystem::new_simple(PTCL_ENEMY_HIT, dest.x, dest.y, dest.z);
            break;
        case 1:
            ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_A, dest.x, dest.y, dest.z);
            ParticleFx::EffectSystem::new_simple(PTCL_KNOCK_AWAY_B, dest.x, dest.y, dest.z);
            break;
    }
}

void daKuriKing_c::handle_cylinder_hits()
{
    struct FxVec3 v0;
    struct FxVec3 v1;
    struct FxVec3 v2;
    struct FxVec3 v3;
    int i;
    dActor_c* player;
    dCcAcPos_c* cur;
    dCcAcPos_c* p;
    int hit;
    int dir;
    int dir2;
    u32 s;
    u32 flags;

    dec_if_above0_byte(&this->m_hurt_timer);
    s = this->m_state;
    if (s == 1)
        return;
    if (s == STATE_SUMMON_GOOMBAS)
        return;
    if (s - STATE_KNOCKBACK <= STATE_MEGA_KNOCKBACK - STATE_KNOCKBACK)
        return;

    player = 0;
    i = 0;
    p = this->md_cc_cs;
    do {
        cur = p;
        if (cur->other_owner != 0)
            player = dActor_c::find_with_id(cur->other_owner);
        if (player != 0)
            break;
        i++;
        p += 1;
    } while (i < KURI_KING_NUM_COLLIDERS);
    if (player == 0)
        return;

    flags = cur->hit_flags;
    hit = 0;
    if (flags & DCC_EGG) {
        hit = 1;
    } else {
        if (is_player_actor(player)) {
            daPly_c* pl = (daPly_c*)player;
            if (this->m_hurt_timer == 0) {
                if (!(flags & KURI_KING_VULN_FLAGS) && pl->m_is_taking_damage == 0) {
                    if (cur == &this->md_cc_cs[2]) {
                        if (this->m_walk_speed != 0) {
                            pl->crush_from_above(KURI_KING_CRUSH_ARG);
                            this->m_hurt_timer = KURI_KING_HURT_COOLDOWN_FRAMES;
                        } else {
                            v1.x = this->m_pos.x;
                            v1.y = this->m_pos.y;
                            v1.z = this->m_pos.z;
                            pl->hurt(v1, 1, FX32_CONST(5), 1, 0, 1);
                        }
                    } else if (cur == &this->md_cc_cs[3]) {
                        if (this->m_walk_speed != 0) {
                            pl->crush_from_above(KURI_KING_CRUSH_ARG);
                            this->m_hurt_timer = KURI_KING_HURT_COOLDOWN_FRAMES;
                        } else {
                            v2.x = this->m_pos.x;
                            v2.y = this->m_pos.y;
                            v2.z = this->m_pos.z;
                            pl->hurt(v2, 1, FX32_CONST(5), 1, 0, 1);
                        }
                    } else {
                        v3.x = this->m_pos.x;
                        v3.y = this->m_pos.y;
                        v3.z = this->m_pos.z;
                        pl->hurt(v3, 1, FX32_CONST(5), 1, 0, 1);
                        this->m_hurt_timer = KURI_KING_HURT_FRAMES;
                    }
                }
                if (pl->m_is_mega != 0) {
                    if (cur->hit_flags & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK)) {
                        hit = 1;
                    } else {
                        int ang = vec3_horz_angle(&this->m_pos, &pl->m_pos);
                        dir = 1;
                        if (angle_delta(ang, this->m_angle.y) > DEG(90))
                            dir = -1;
                        play_anim(ANIM_WAIT);
                        change_state(STATE_MEGA_KNOCKBACK);
                        spawn_hit_particles(pl, cur, 0);
                        play_bank3_sound_at_position(NCS_SE_SCT_KRK_MESSAGE, &this->m_cam_space_pos);
                        this->m_walk_speed = dir * (this->m_direction * -KURI_KING_MEGA_KNOCKBACK_SPEED);
                    }
                } else {
                    if (cur == &this->md_cc_cs[1]) {
                        if (cur->hit_flags & DCC_KICK) {
                            if (this->m_state == STATE_PLAYER_BEHIND)
                                change_state(STATE_SUMMON_GOOMBAS);
                            else
                                change_state(STATE_PLAYER_BEHIND);
                            if (pl->create_param == PLAYER_CHAR_MARIO) {
                                v0.x = this->m_pos.x;
                                v0.y = this->m_pos.y;
                                v0.z = this->m_pos.z;
                                if (this->m_mega_mushroom_id == 0
                                    && dActor_c::find_with_id(this->m_mega_mushroom_id) == 0) {
                                    int k = ((u16)(s16)(this->m_direction
                                                                * ((s16)((this->m_scale.x / FX32_CONST(1)
                                                                         ) * KURI_KING_GOOMBA_ARC_PER_SCALE
                                                                         + KURI_KING_GOOMBA_ARC_BASE_LARGE)
                                                                   + KURI_KING_GOOMBA_ARC_STEP)
                                                        + (this->m_walk_angle + this->m_max_walk_speed)))
                                            >> 4;
                                    v0.x = FX_MUL(FX_SinIdx(k), FX32_CONST(1350));
                                    v0.y += FX32_CONST(50);
                                    v0.z = FX_MUL(FX_CosIdx(k), FX32_CONST(1350));
                                    this->m_mega_mushroom_id
                                            = dActor_c::spawn(
                                                      ACTOR_SCALEUP_KINOKO, 0, v0, 0, this->m_area_id, -1
                                            )
                                                      ->unique_id;
                                }
                            }
                        }
                    }
                }
            }
        } else {
            if (is_actor_id(player, ACTOR_KURIBO)) {
                if (flags & KURI_KING_HIT_MASK)
                    hit = 1;
            }
        }
    }
    if (hit == 0)
        return;
    play_bank3_sound_at_position(NCS_SE_SCT_KRK_DAMAGE, &this->m_cam_space_pos);
    {
        int ang2 = vec3_horz_angle(&this->m_pos, &player->m_pos);
        dir2 = 1;
        if (angle_delta(ang2, this->m_angle.y) > DEG(90)) {
            play_anim(dir2);
            dir2 = -1;
        } else {
            play_anim(ANIM_DAMAGE_F);
        }
    }
    this->m_walk_speed = dir2 * (this->m_direction * -KURI_KING_KNOCKBACK_SPEED);
    change_state(STATE_KNOCKBACK);
    spawn_hit_particles(player, cur, 1);
}

void kuri_king_get_bone_world_pos(FxVec3* output, daKuriKing_c* self, int bone)
{
    FxVec3* v = output;
    Mat4x3* bone_mat;
    v->x = 0;
    v->y = 0;
    v->z = 0;
    g_scratch_mtx = self->m_body_matrix;
    bone_mat = self->m_anm_model.data.transforms + bone;
    MTX_Concat43(bone_mat, &g_scratch_mtx, &g_scratch_mtx);
    v->x = g_scratch_mtx.t.x;
    v->y = g_scratch_mtx.t.y;
    v->z = g_scratch_mtx.t.z;
    vec3_lsl_in_place(v, KURI_KING_POS_SHIFT);
}

extern "C" union Mat4x3 g_scratch_mtx;
void daKuriKing_c::update_body_matrix()
{
    struct FxVec3 v;
    vec3_asr(&v, &this->m_pos, KURI_KING_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, this->m_angle.y);
    matrix4_x3_apply_in_place_to_scale(&g_scratch_mtx, this->m_scale.x, this->m_scale.y, this->m_scale.z);
    this->m_body_matrix = g_scratch_mtx;
}

void daKuriKing_c::update_cylinders_and_footsteps()
{
    KuriKingBoneIdx bone = s_cylinder_bones;
    int yoff[3], rad[3], hgt[3];
    FxVec3 v[3];
    int i;
    int body_height, body_radius, body_offset_y;
    int d, a, b;
    int tx, ty, tz;

    body_offset_y = FX_MUL(this->m_scale.y, FX32_CONST(64));
    rad[1] = FX_MUL(this->m_scale.x, FX32_CONST(80));
    hgt[1] = FX_MUL(this->m_scale.y, FX32_CONST(64));
    yoff[1] = FX_MUL(this->m_scale.y, -FX32_CONST(16));
    rad[2] = FX_MUL(this->m_scale.x, FX32_CONST(80));
    hgt[2] = FX_MUL(this->m_scale.y, FX32_CONST(64));
    yoff[2] = FX_MUL(this->m_scale.y, -FX32_CONST(16));
    body_height = FX_MUL(this->m_scale.y, FX32_CONST(150));
    body_radius = FX_MUL(this->m_scale.x, FX32_CONST(90));
    yoff[0] = FX_MUL(this->m_scale.y, FX32_CONST(20));
    rad[0] = FX_MUL(this->m_scale.x, FX32_CONST(180));
    hgt[0] = FX_MUL(this->m_scale.y, FX32_CONST(260));
    for (i = 0; i < KURI_KING_NUM_FEET; i++) {
        int ax, ay, az;
        kuri_king_get_bone_world_pos(&v[2], this, bone.v[i]);
        this->m_cyl_clsn_pos[i].x = v[2].x;
        this->m_cyl_clsn_pos[i].y = v[2].y;
        this->m_cyl_clsn_pos[i].z = v[2].z;
        ax = this->m_cyl_clsn_pos[i].x;
        az = this->m_cyl_clsn_pos[i].z;
        ay = this->m_cyl_clsn_pos[i].y + yoff[i];
        this->md_cc_cs[i + 1].radius = rad[i];
        this->md_cc_cs[i + 1].height = hgt[i];
        this->md_cc_cs[i + 1].pos.x = ax;
        this->md_cc_cs[i + 1].pos.y = ay;
        this->md_cc_cs[i + 1].pos.z = az;
    }

    tx = this->m_pos.x;
    ty = this->m_pos.y + body_offset_y;
    tz = this->m_pos.z;
    this->md_cc_cs[0].radius = body_radius;
    this->md_cc_cs[0].height = body_height;
    this->md_cc_cs[0].pos.x = tx;
    this->md_cc_cs[0].pos.y = ty;
    this->md_cc_cs[0].pos.z = tz;

    d = FX_MUL(this->m_scale.y, -FX32_CONST(74));
    a = this->m_cyl_clsn_pos[2].y + d;
    b = this->m_cyl_clsn_pos[1].y + d;
    if (a < this->m_pos.y) {
        if (this->m_foot2_latch == 0) {
            this->m_left_foot_stepped_on_ground = 1;
        } else {
            this->m_left_foot_stepped_on_ground = 0;
        }
        this->m_foot2_latch = 1;
    } else {
        this->m_foot2_latch = 0;
        this->m_left_foot_stepped_on_ground = 0;
    }
    if (b < this->m_pos.y) {
        if (this->m_foot1_latch == 0) {
            this->m_right_foot_stepped_on_ground = 1;
        } else {
            this->m_right_foot_stepped_on_ground = 0;
        }
        this->m_foot1_latch = 1;
    } else {
        this->m_foot1_latch = 0;
        this->m_right_foot_stepped_on_ground = 0;
    }
    if (this->m_foot1_latch == 0) {
        this->md_cc_cs[2].flags |= DCC_GROUND_POUND;
    } else {
        this->md_cc_cs[2].flags &= ~DCC_GROUND_POUND;
    }
    if (this->m_foot2_latch == 0) {
        this->md_cc_cs[3].flags |= DCC_GROUND_POUND;
    } else {
        this->md_cc_cs[3].flags &= ~DCC_GROUND_POUND;
    }
}

void daKuriKing_c::walk_along_ring()
{
    if (this->m_with_mesh_clsn.is_on_ground()) {
        this->m_walk_angle += this->m_walk_speed;
        this->m_pos.x = FX_MUL(FX_SinIdx(((u16)this->m_walk_angle) >> 4), KURI_KING_ARENA_RADIUS);
        this->m_pos.z = FX_MUL(FX_CosIdx(((u16)this->m_walk_angle) >> 4), KURI_KING_ARENA_RADIUS);
    }
    approach_angle(
            &this->m_angle.y,
            (this->m_direction * KURI_KING_FACE_ANGLE_OFFSET) + this->m_walk_angle,
            KURI_KING_FACE_TURN_DIV,
            DEG(11.25),
            KURI_KING_FACE_TURN_MIN_STEP
    );
}

void daKuriKing_c::update_shadows()
{
    Mat4x3 mtx;
    int i, height, rad;

    if (m_no_shadow != 0)
        return;

    mtx = g_identity_matrix4x3;
    for (i = 0; i < KURI_KING_NUM_FEET; i++) {
        height = m_pos.y - m_spawn_pos_y;
        if (height <= FX32_CONST(1.0))
            height = FX32_CONST(1.0);
        rad = (md_cc_cs[i + 1].radius << 1) - FX_MUL(height, FX32_CONST(0.09375));
        if (rad < FX32_CONST(10))
            rad = FX32_CONST(10);
        m_shadow_matrices[i] = mtx;
        m_shadow_matrices[i].t.x = m_cyl_clsn_pos[i].x >> 3;
        m_shadow_matrices[i].t.y = m_pos.y >> 3;
        height += FX32_CONST(40);
        m_shadow_matrices[i].t.z = m_cyl_clsn_pos[i].z >> 3;
        drop_shadow_rad_height(m_shadow_models[i], m_shadow_matrices[i], rad, height, KURI_KING_SHADOW_ALPHA);
    }
}

void daKuriKing_c::update_model_matrix()
{
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
}

void daKuriKing_c::update_animation()
{
    if (is_anim_playing(ANIM_WALK)) {
        m_anm_model.speed = calc_walk_anim_speed();
    } else if (is_anim_playing(ANIM_SPAWN)) {
        if ((((unsigned int)m_anm_model.curr_frame << 4) >> 0x10) == KURI_KING_SPAWN_SOUND_FRAME) {
            play_bank3_sound_at_position(NCS_SE_SCT_KRK_GENERATE, &m_cam_space_pos);
        }
    } else {
        m_anm_model.speed = FX32_ONE;
    }
    m_anm_model.advance();
    m_texture_transformer.advance();
}

struct KuriKingAnimEntry {
    SharedFileRef* anim;
    BTAFile* bta_file;
    int anim_arg;
};

KuriKingAnimEntry s_kuri_king_anims[14] = {
    { &g_kuriking_anger_animation_file, &g_kuriking_anger_tex_srt_animation, 0x40000000 },
    { &g_kuriking_damage_b_animation_file, &g_kuriking_damage_tex_srt_animation, 0x40000000 },
    { &g_kuriking_damage_f_animation_file, &g_kuriking_damage_tex_srt_animation, 0x40000000 },
    { &g_kuriking_down_start_animation_file, &g_kuriking_down_start_tex_srt_animation, 0x40000000 },
    { &g_kuriking_down_animation_file, &g_kuriking_down_tex_srt_animation, 0 },
    { &g_kuriking_serch_wait_animation_file, &g_kuriking_serch_wait_tex_srt_animation, 0 },
    { &g_kuriking_turn_animation_file, &g_kuriking_walk_tex_srt_animation, 0x40000000 },
    { &g_kuriking_wait_animation_file, &g_kuriking_walk_tex_srt_animation, 0 },
    { &g_kuriking_walk_animation_file, &g_kuriking_walk_tex_srt_animation, 0 },
    { &g_kuriking_walk_end_animation_file, &g_kuriking_walk_tex_srt_animation, 0x40000000 },
    { &g_kuriking_walk_start_animation_file, &g_kuriking_walk_tex_srt_animation, 0x40000000 },
    { &g_kuriking_spawn_animation_file, &g_kuriking_anger_tex_srt_animation, 0x40000000 },
    { &g_kuriking_wait_animation_file, &g_kuriking_walk_tex_srt_animation, 0x40000000 },
    { 0, 0, 0 },
};

int daKuriKing_c::is_anim_playing(int idx)
{
    SharedFileRef* anim = s_kuri_king_anims[idx].anim;
    return this->m_anm_model.file == anim->file_ptr;
}

void daKuriKing_c::play_anim(int idx)
{
    void* file1 = s_kuri_king_anims[idx].anim->file_ptr;
    int flags = s_kuri_king_anims[idx].anim_arg;
    this->m_anm_model.set_anim((BCAFile*)file1, flags, FX32_ONE, 0);
    this->m_texture_transformer.set_file(*s_kuri_king_anims[idx].bta_file, ANIM_LOOP, FX32_ONE, 0);
}

int daKuriKing_c::cleanup_resources()
{
    int i;

    if (create_param == KURI_KING_VANISH_PARAM) {
        return cleanup_vanish_resources();
    }
    g_scale_up_kinoko_model_file.release();
    unload_key_models(KURI_KING_NUM_KEY_MODELS);
    g_kuribo_model_model_file.release();
    for (i = 0; i < KURI_KING_NUM_MINION_ANIMS; i++)
        s_kuriking_minion_animation_files[i]->release();
    g_kuriking_model_model_file.release();
    for (i = 0; i < KURI_KING_NUM_ANIMS; i++)
        s_kuriking_animation_files[i]->release();
    g_kuriking_anger_texture_sequence_file.release();
    return 1;
}

int daKuriKing_c::render()
{
    if (create_param == KURI_KING_VANISH_PARAM)
        return render_vanish();
    if (m_should_render == 0)
        return 1;
    m_anm_model.render(&m_scale);
    m_texture_sequence.refresh_frame(m_anm_model.data);
    m_material_changer.refresh_frame(m_anm_model.data);
    m_texture_transformer.refresh_frame(m_anm_model.data);
    return 1;
}

int daKuriKing_c::behavior()
{
    int t;
    int u;
    int quake;

    if (create_param == KURI_KING_VANISH_PARAM) {
        return behavior_vanish();
    }

    t = FX_MUL(m_walk_speed, KURI_KING_WALK_TO_ARC);
    u = FX_MUL(t, FX32_CONST(1350));
    m_goomba_target_speed = u < 0 ? -u : u;

    if (m_state != STATE_DEFEAT) {
        g_camera->m_framed_actor = this;
    }

    update_animation();
    update_state();
    update_pos(0);
    update_wm_clsn(m_with_mesh_clsn, 0);
    handle_cylinder_hits();
    update_cylinders_and_footsteps();

    {
        int i;
        dCcAcPos_c* p = md_cc_cs;
        for (i = 0; i < KURI_KING_NUM_COLLIDERS; i++) {
            p->clear();
            p->refresh_frame();
            p += 1;
        }
    }

    if (m_state != STATE_INTRO_TALK_END && m_state != STATE_INTRO_TALK) {
        quake = s_quake_by_size[m_size_index];

        if (m_left_foot_stepped_on_ground != 0) {
            if (m_size_index >= KURI_KING_SIZE_BIG) {
                FxVec3 v;
                v.x = m_cyl_clsn_pos[2].x;
                v.y = m_cyl_clsn_pos[2].y;
                v.z = m_cyl_clsn_pos[2].z;
                huge_landing_dust_at(v, 1);
            } else {
                FxVec3 v;
                v.x = m_cyl_clsn_pos[2].x;
                v.y = m_cyl_clsn_pos[2].y;
                v.z = m_cyl_clsn_pos[2].z;
                landing_dust_at(v, 1);
            }
            play_bank3_sound_at_position(NCS_SE_SCT_KRK_WALK, &m_cam_space_pos);
            {
                FxVec3 v;
                v.x = m_cyl_clsn_pos[2].x;
                v.y = m_cyl_clsn_pos[2].y;
                v.z = m_cyl_clsn_pos[2].z;
                earthquake(v, quake);
            }
        }

        if (m_right_foot_stepped_on_ground != 0) {
            if (m_size_index >= KURI_KING_SIZE_BIG) {
                FxVec3 v;
                v.x = m_cyl_clsn_pos[1].x;
                v.y = m_cyl_clsn_pos[1].y;
                v.z = m_cyl_clsn_pos[1].z;
                huge_landing_dust_at(v, 1);
            } else {
                FxVec3 v;
                v.x = m_cyl_clsn_pos[1].x;
                v.y = m_cyl_clsn_pos[1].y;
                v.z = m_cyl_clsn_pos[1].z;
                landing_dust_at(v, 1);
            }
            play_bank3_sound_at_position(NCS_SE_SCT_KRK_WALK, &m_cam_space_pos);
            {
                FxVec3 v;
                v.x = m_cyl_clsn_pos[1].x;
                v.y = m_cyl_clsn_pos[1].y;
                v.z = m_cyl_clsn_pos[1].z;
                earthquake(v, quake);
            }
        }
    }

    update_body_matrix();
    update_model_matrix();
    update_shadows();
    return 1;
}

int daKuriKing_c::init_resources()
{
    s32 i;
    s32 j;
    s32 k;
    void* p;
    FxVec3 pos;

    if (create_param == KURI_KING_VANISH_PARAM) {
        return init_vanish_resources();
    }

    dExtSimpleModel_c::load_file(g_scale_up_kinoko_model_file);
    load_key_models(KURI_KING_NUM_KEY_MODELS);
    dExtSimpleModel_c::load_file(g_kuribo_model_model_file);

    i = 0;
    do {
        dExtFrameCtrl_c::load_file(*s_kuriking_minion_animation_files[i]);
        i++;
    } while (i < KURI_KING_NUM_MINION_ANIMS);

    i = 0;
    do {
        dExtFrameCtrl_c::load_file(*s_kuriking_animation_files[i]);
        i++;
    } while (i < KURI_KING_NUM_ANIMS);

    dExtAnmTexPat_c::load_file(g_kuriking_anger_texture_sequence_file);
    p = dExtSimpleModel_c::load_file(g_kuriking_model_model_file);
    m_anm_model.set_file((BMDFile*)p, 1, -1);

    j = 0;
    do {
        m_shadow_models[j].init_cylinder();
        j++;
    } while (j < KURI_KING_NUM_FEET);

    m_size_index = KURI_KING_INITIAL_SIZE_INDEX;
    p = (void*)(s32)s_scale_by_size[m_size_index];
    m_scale.x = (s32)p;
    m_scale.y = (s32)p;
    m_scale.z = (s32)p;
    m_vert_accel = -FX32_CONST(10);
    m_terminal_velocity = -FX32_CONST(60);

    m_spawn_pos_x = m_pos.x;
    m_spawn_pos_y = m_pos.y;
    m_spawn_pos_z = m_pos.z;

    k = 0;
    do {
        md_cc_cs[k].init(
                this,
                m_pos,
                m_scale.x * KURI_KING_CLSN_UNITS_PER_SCALE,
                m_scale.y * KURI_KING_CLSN_UNITS_PER_SCALE,
                DCC_CHAR_PROJECTILE | DCC_ENEMY,
                KURI_KING_VULN_FLAGS
        );
        k++;
    } while (k < KURI_KING_NUM_COLLIDERS);

    m_anm_model.set_anim((BCAFile*)g_kuriking_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    dExtAnmTexPat_c::prepare(
            *(BMDFile*)g_kuriking_model_model_file.file_ptr,
            *(BTPFile*)g_kuriking_anger_texture_sequence_file.file_ptr
    );
    dExtAnmMaterial_c::prepare(
            *(BMDFile*)g_kuriking_model_model_file.file_ptr, g_kuriking_material_animation_file
    );

    i = 0;
    do {
        dExtAnmTexSRT_c::prepare(
                *(BMDFile*)g_kuriking_model_model_file.file_ptr, *s_kuriking_tex_srt_animations[i]
        );
        i++;
    } while (i < KURI_KING_NUM_MINION_ANIMS);

    m_texture_sequence.set_file(
            *(BTPFile*)g_kuriking_anger_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
    m_material_changer.set_file(g_kuriking_material_animation_file, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_texture_transformer.set_file(g_kuriking_walk_tex_srt_animation, ANIM_LOOP, FX32_ONE, 0);

    m_texture_sequence.speed = 0;
    m_material_changer.curr_frame = s_material_frames[m_size_index] << 0xc;

    m_with_mesh_clsn.init(this, FX32_CONST(20), FX32_CONST(20), 0, 0);

    m_direction = -1;
    m_max_walk_speed = (s16)(m_direction * s_max_walk_speed_by_size[m_size_index]);
    m_walk_speed = 0;
    m_walk_angle = DEG(22.5);
    m_walk_angle += m_walk_speed;

    m_pos.x = FX_MUL(FX_SinIdx((u16)m_walk_angle >> 4), KURI_KING_ARENA_RADIUS);
    m_pos.z = FX_MUL(FX_CosIdx((u16)m_walk_angle >> 4), KURI_KING_ARENA_RADIUS);

    {
        s32 pos_y;
        s32 pos_z;
        s32 pos_x;
        s32 raised_y;
        pos_y = m_pos.y;
        pos_z = m_pos.z;
        pos_x = m_pos.x;
        raised_y = pos_y + FX32_CONST(100);
        pos.x = pos_x;
        pos.y = raised_y;
        pos.z = pos_z;
    }

    dBgCh_Gnd ground;
    ground.set_obj_and_pos(pos, 0);
    if (ground.detect_clsn() != 0) {
        m_pos.y = ground.clsn_y;
    }

    update_body_matrix();
    update_model_matrix();

    m_mega_mushroom_id = 0;
    m_should_render = 1;
    m_current_scale = FX32_CONST(1.0);

    return 1;
}

int daKuriKing_c::cleanup_vanish_resources()
{
    g_kuribo_model_model_file.release();
    int i = 0;
    do {
        s_kuriking_minion_animation_files[i]->release();
        i++;
    } while (i < KURI_KING_NUM_MINION_ANIMS);
    return 1;
}

int daKuriKing_c::render_vanish()
{
    FxVec3 v;
    vec3_asr(&v, &this->m_pos, KURI_KING_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, FX32_CONST(6.25), 0);
    matrix4_x3_apply_in_place_to_rotation_zxy_ext(
            &g_scratch_mtx, this->m_angle.x, this->m_angle.y, this->m_angle.z
    );
    matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, -FX32_CONST(6.25), 0);
    this->m_anm_model.mat4x3 = g_scratch_mtx;

    if (this->m_should_render == 0)
        return 1;

    this->m_anm_model.render(0);
    this->m_material_changer.refresh_frame(this->m_anm_model.data);
    return 1;
}

int daKuriKing_c::behavior_vanish()
{
    FxVec3 pos;

    if (this->m_launched == 0) {
        return 1;
    }

    if (dec_if_above0_short(&this->m_timer) == 0 || this->m_sub_state >= KURI_KING_COPY_DONE_SUBSTATE) {
        if (!is_off_screen(this)) {
            this->poof_dust();
        }
        this->mark_for_destruction();
        return 1;
    }

    if (this->m_with_mesh_clsn.just_hit_ground()) {
        if (!is_off_screen(this)) {
            if (this->m_sub_state == 0) {
                play_bank3_sound_at_position(NCS_SE_SCT_KRB_BOUND, &this->m_cam_space_pos);
            } else {
                play_bank3_sound_at_position(NCS_SE_SCT_KRB_BOUND_S, &this->m_cam_space_pos);
            }
        }
        this->m_sub_state++;

        this->m_speed.y = this->m_horz_speed + FX32_CONST(10);
    }

    {
        int yy = this->m_pos.y;
        int zz = this->m_pos.z;
        int xx = this->m_pos.x;
        int py = yy + FX32_CONST(400);
        pos.x = xx;
        pos.y = py;
        pos.z = zz;
    }

    dBgCh_Gnd rg;
    rg.start_detecting_water();
    rg.start_detecting_toxic();
    rg.stop_detecting_ordinary();
    rg.set_obj_and_pos(pos, this);

    if (rg.detect_clsn() != 0 && clps_is_toxic((int*)&rg.surface) != 0 && rg.clsn_y != KURI_KING_NO_FLOOR_Y
        && this->m_pos.y < rg.clsn_y) {
        this->poof_dust();
        this->mark_for_destruction();
        return 1;
    }

    if (this->m_timer < KURI_KING_BEHAVIOR_VANISH_TIMER_FRAMES_LIMIT) {
        this->update_pos(0);
        this->update_wm_clsn(this->m_with_mesh_clsn, 0);

        this->m_angle.x += DEG(33.75);
    }

    m_shadow_matrices[0] = g_identity_matrix4x3;

    m_shadow_matrices[0].t.x = this->m_pos.x >> 3;
    m_shadow_matrices[0].t.y = this->m_pos.y >> 3;
    m_shadow_matrices[0].t.z = this->m_pos.z >> 3;

    drop_shadow_rad_height(
            this->m_shadow_models[0],
            m_shadow_matrices[0],
            FX32_CONST(140),
            FX32_CONST(1000),
            KURI_KING_SHADOW_ALPHA
    );

    return 1;
}

int daKuriKing_c::init_vanish_resources()
{
    int i;

    dExtSimpleModel_c::load_file(g_kuribo_model_model_file);
    for (i = 0; i < KURI_KING_NUM_MINION_ANIMS; i++)
        dExtFrameCtrl_c::load_file(*s_kuriking_minion_animation_files[i]);

    if (this->m_anm_model.set_file((BMDFile*)g_kuribo_model_model_file.file_ptr, 1, 1) == 0)
        return 0;

    if (this->m_shadow_models[0].init_cylinder() == 0)
        return 0;

    dExtAnmMaterial_c::prepare(
            *(BMDFile*)g_kuribo_model_model_file.file_ptr, s_kuribo_tumble_material_animation
    );

    this->m_material_changer.set_file(s_kuribo_tumble_material_animation, ANIM_PLAY_ONCE, FX32_ONE, 0);

    this->m_anm_model.set_anim((BCAFile*)g_kuribo_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);

    this->m_prev_angle.x = this->m_angle.x;
    this->m_prev_angle.y = this->m_angle.y;
    this->m_prev_angle.z = this->m_angle.z;
    this->m_terminal_velocity = -FX32_CONST(60);
    this->m_mega_mushroom_id = 0;

    this->m_with_mesh_clsn.init(this, FX32_CONST(20), FX32_CONST(20), (Vector316*)0, 0);

    return 1;
}

ModelFileRef g_kuriking_model_model_file(ASSET_KURIKING_MODEL_BMD);
TexPatternFileRef g_kuriking_anger_texture_sequence_file(ASSET_KURIKING_ANGER_BTP);
AnimationFileRef g_kuriking_anger_animation_file(ASSET_KURIKING_ANGER_BCA);
AnimationFileRef g_kuriking_damage_b_animation_file(ASSET_KURIKING_DAMAGE_B_BCA);
AnimationFileRef g_kuriking_damage_f_animation_file(ASSET_KURIKING_DAMAGE_F_BCA);
AnimationFileRef g_kuriking_down_start_animation_file(ASSET_KURIKING_DOWN_START_BCA);
AnimationFileRef g_kuriking_down_animation_file(ASSET_KURIKING_DOWN_BCA);
AnimationFileRef g_kuriking_serch_wait_animation_file(ASSET_KURIKING_SERCH_WAIT_BCA);
AnimationFileRef g_kuriking_turn_animation_file(ASSET_KURIKING_TURN_BCA);
AnimationFileRef g_kuriking_wait_animation_file(ASSET_KURIKING_WAIT_BCA);
AnimationFileRef g_kuriking_walk_animation_file(ASSET_KURIKING_WALK_BCA);
AnimationFileRef g_kuriking_walk_end_animation_file(ASSET_KURIKING_WALK_END_BCA);
AnimationFileRef g_kuriking_walk_start_animation_file(ASSET_KURIKING_WALK_START_BCA);
AnimationFileRef g_kuriking_spawn_animation_file(ASSET_KURIKING_SPAWN_BCA);

KuriKingFreeState s_player_behind_enter = { (void (*)())kuri_king_enter_player_behind };
KuriKingFreeState s_intro_talk_enter = { (void (*)())kuri_king_enter_intro_talk };

unsigned short s_max_walk_speed_by_size[4] = { 0x0000, 0x00d0, 0x0080, 0x0050 };
unsigned short s_material_frames[4] = { 0x0059, 0x003c, 0x001e, 0x0001 };

KuriKingFreeState s_intro_talk_end_enter = { (void (*)())kuri_king_enter_intro_talk_end };

KuriKingStateTable s_kuri_king_state_table;

daKuriKing_c* da_kuri_king_c_class_init_kuriking_vanish(void)
{
    return new daKuriKing_c;
}

daKuriKing_c* da_kuri_king_c_class_init_kuriking(void)
{
    return new daKuriKing_c;
}
extern AnimationFileRef g_kuribo_walk_animation_file;
extern AnimationFileRef g_kuribo_rolling_animation_file;
extern AnimationFileRef g_kuribo_stretch_animation_file;
extern AnimationFileRef g_kuribo_unbalance_animation_file;
extern AnimationFileRef g_kuribo_recover_animation_file;
extern AnimationFileRef g_kuribo_run_animation_file;

SharedFileRef* const s_kuriking_minion_animation_files[7] = {
    &g_kuribo_walk_animation_file,      &g_kuribo_rolling_animation_file, &g_kuribo_stretch_animation_file,
    &g_kuribo_unbalance_animation_file, &g_kuribo_recover_animation_file, &g_kuribo_wait_animation_file,
    &g_kuribo_run_animation_file,
};

SharedFileRef* const s_kuriking_animation_files[12] = {
    &g_kuriking_anger_animation_file,      &g_kuriking_damage_b_animation_file,
    &g_kuriking_damage_f_animation_file,   &g_kuriking_down_start_animation_file,
    &g_kuriking_down_animation_file,       &g_kuriking_serch_wait_animation_file,
    &g_kuriking_turn_animation_file,       &g_kuriking_wait_animation_file,
    &g_kuriking_walk_animation_file,       &g_kuriking_walk_end_animation_file,
    &g_kuriking_walk_start_animation_file, &g_kuriking_spawn_animation_file,
};

SpawnInfo<daKuriKing_c> g_profile_kuriking = {
    da_kuri_king_c_class_init_kuriking, 0x00c6, 0x0016, 0x34800000, 0, 0x00100000, 0x03000000, 0x03000000
};

SpawnInfo<daKuriKing_c> g_profile_kuriking_vanish = { da_kuri_king_c_class_init_kuriking_vanish,
                                                      0x00c7,
                                                      0x0017,
                                                      0x24800002,
                                                      0,
                                                      0x00100000,
                                                      0x03000000,
                                                      0x03000000 };
