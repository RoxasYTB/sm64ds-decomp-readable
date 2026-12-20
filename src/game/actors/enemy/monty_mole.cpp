enum DaChoropuCAssetId {
    ASSET_CHOROPU_BMD = 0x02d1,
    ASSET_CHOROPU_END_BCA = 0x02d2,
    ASSET_CHOROPU_SEARCH_BCA = 0x02d3,
    ASSET_CHOROPU_START_BCA = 0x02d4,
    ASSET_CHOROPU_THROW_BCA = 0x02d5,
    ASSET_ROCK_BMD = 0x02d6
};

#include "game/game_decls.h"
#include "game/actors/enemy/monty_mole.h"
#include "game/actors/enemy/monty_mole_rock.h"
#include "game/player/player_decls.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/hitbox.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

typedef void (daChoropu_c::*choropu_state_fn)();
struct ChoropuStateRow {
    choropu_state_fn fn[1];
};

extern ModelFileRef g_choropu_model_file;
extern ModelFileRef g_rock_model_file;
extern AnimationFileRef g_choropu_end_animation_file;
extern AnimationFileRef g_choropu_search_animation_file;
extern AnimationFileRef g_choropu_start_animation_file;
extern AnimationFileRef g_choropu_throw_animation_file;
extern ChoropuStateRow s_choropu_states[6];

#define LAUND(p) ((void*)(p))

#define CHOROPU_LEAP_LAST_FRAME 15
#define CHOROPU_THROW_FRAME 10
#define CHOROPU_ROCK_OFFSET 80
#define CHOROPU_ROCK_RANGE_DIV 100
#define CHOROPU_ROCK_LIFT 0x4000
#define CHOROPU_EMERGE_FIRST_FRAME 6
#define CHOROPU_EMERGE_END_FRAME 26
#define CHOROPU_ROCK_ODDS 3
#define CHOROPU_MAX_PARTNERS 4
#define CHOROPU_HITS_TO_SPAWN_1UP 7
#define CHOROPU_HITS_AFTER_1UP 8
#define CHOROPU_HIT_FLAGS 0x66fe0
#define CHOROPU_NUM_ANIMS 4
#define CHOROPU_NIBBLE_MASK 15

void play_bank3_sound_at_position(unsigned int a, const FxVec3* p);

extern const int s_choropu_leap_cylinder_heights[18] = {
    90, 78, 62, 116, 176, 228, 252, 264, 288, 288, 288, 248, 208, 128, 32, 0, 0, 0,
};
extern const int s_choropu_emerge_cylinder_heights[20] = {
    24, 32, 40, 48, 56, 68, 76, 80, 88, 94, 100, 100, 100, 100, 100, 100, 100, 100, 90, 80,
};
extern ModelFileRef g_one_up_mushroom_model_file;
extern SharedFileRef* const s_choropu_anim_files[4] = {
    &g_choropu_end_animation_file,
    &g_choropu_search_animation_file,
    &g_choropu_start_animation_file,
    &g_choropu_throw_animation_file,
};

#pragma defer_codegen off

daChoropu_c::~daChoropu_c()
{ }

daChoro_Rock_c::~daChoro_Rock_c()
{ }

s32 daChoropu_c::on_aimed_at_with_egg()
{
    return FX32_CONST(40);
}

void daChoropu_c::update_leap()
{
    unsigned int idx;

    m_anm_model.advance();
    idx = (unsigned int)(m_anm_model.curr_frame << 4) >> 16;
    if (idx >= CHOROPU_LEAP_LAST_FRAME) {
        md_cc_ac_c.flags |= da_choropu_cc_disabled;
        m_flags &= ~da_choropu_flag_emerged;
        if (idx == CHOROPU_LEAP_LAST_FRAME) {
            ParticleFx::EffectSystem::new_simple(PTCL_MONTY_MOLE_LEAP_A, m_pos.x, m_pos.y, m_pos.z);
            ParticleFx::EffectSystem::new_simple(PTCL_MONTY_MOLE_LEAP_B, m_pos.x, m_pos.y + FX32_CONST(30), m_pos.z);
        }
    }
    {
        int raw = m_anm_model.curr_frame;
        int* tbl = (int*)(int)(s_choropu_leap_cylinder_heights);
        idx = (unsigned int)(raw << 4) >> 16;
        md_cc_ac_c.height = tbl[idx] << 12;
    }
    if (m_anm_model.finished() == 0)
        return;
    m_state = da_choropu_st_hidden;
    pass_turn();
}

void daChoropu_c::update_wait()
{
    m_anm_model.advance();
    if (m_anm_model.finished()) {
        m_state = da_choropu_st_leap;
        m_anm_model.set_anim((BCAFile*)g_choropu_end_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        return;
    }
    {
        daPly_c* p = closest_player();
        FxVec3 v;
        fx32* q;
        if (p == 0)
            return;
        q = (fx32*)((int)&p->m_pos.x);
        v.x = q[0];
        v.y = q[1];
        v.z = q[2];
        if ((short)angle_delta(m_angle.y, vec3_horz_angle(&m_pos, &v)) >= DEG(90))
            return;
        if (vec3_horz_dist(&m_pos, &v) >= FX32_CONST(500))
            return;
        m_state = da_choropu_st_leap;
        m_anm_model.set_anim((BCAFile*)g_choropu_end_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    }
}

void daChoropu_c::update_throw_rock()
{
    m_anm_model.advance();
    if (m_anm_model.will_hit_frame(CHOROPU_THROW_FRAME)) {
        Vector316 throw_angle;
        FxVec3 pos;
        unsigned short ax, ay;
        dActor_c* a;
        int d;
        short s;
        int px, py, pz;
        Vector316* p_ang = &throw_angle;

        ax = *(unsigned short*)&m_angle.x;
        ay = *(unsigned short*)&m_angle.y;
        throw_angle.y = ay;
        throw_angle.x = ax;
        {
            unsigned short z = *(unsigned short*)&m_angle.z;
            p_ang->z = z;
            short yv = throw_angle.y;
            px = m_pos.x;
            pos.x = px;
            yv = (short)(yv + DEG(5.625));
            py = m_pos.y;
            pos.y = py;
            pz = m_pos.z;
            p_ang->y = yv;
            pos.z = pz;
            pos.y = py + FX32_CONST(10);
        }

        s = FX_SinIdx((u16)(s16)(m_angle.y - DEG(90)) >> 4);
        pos.x = s * CHOROPU_ROCK_OFFSET + px;

        s = FX_CosIdx((u16)(s16)(m_angle.y - DEG(90)) >> 4);
        pos.z = s * CHOROPU_ROCK_OFFSET + pz;

        a = dActor_c::spawn(
                py ? da_choro_rock_actor_id : da_choro_rock_actor_id, 0, pos, p_ang, m_area_id, -1
        );
        d = dist_to_c_player();
        if (d >= FX32_CONST(600))
            d = FX32_CONST(600);
        a->m_horz_speed = FX32_CONST(30);
        a->m_speed.x = 0;
        a->m_speed.y = (d << 2) / CHOROPU_ROCK_RANGE_DIV + CHOROPU_ROCK_LIFT;
        a->m_speed.z = 0;
        play_bank3_sound_at(NCS_SE_SCT_THROW_S, &m_cam_space_pos);
    }

    if (m_anm_model.finished() == 0)
        return;

    if (dist_to_c_player() < FX32_CONST(1000)) {
        m_state = da_choropu_st_leap;
        m_anm_model.set_anim((BCAFile*)g_choropu_end_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    } else {
        m_state = da_choropu_st_wait;
        m_anm_model.set_anim((BCAFile*)g_choropu_search_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    }
}

void daChoropu_c::update_emerge()
{
    int amt;
    unsigned int state;
    u32 raw;

    m_anm_model.advance();
    raw = m_anm_model.curr_frame;
    amt = 0;
    state = (raw << 4) >> 16;

    if (state == CHOROPU_EMERGE_FIRST_FRAME) {
        u32* clsn_flags = (u32*)((int)&md_cc_ac_c.flags);
        u32* pb0 = (u32*)((int)&m_flags);
        *clsn_flags = *clsn_flags & ~da_choropu_cc_disabled;
        *pb0 = *pb0 | da_choropu_flag_emerged;
    }

    if (state >= CHOROPU_EMERGE_FIRST_FRAME) {
        if (state >= CHOROPU_EMERGE_END_FRAME) {
            amt = FX32_CONST(80);
        } else {
            amt = s_choropu_emerge_cylinder_heights[state - CHOROPU_EMERGE_FIRST_FRAME] << 12;
            m_emerge_system_id = ParticleFx::EffectSystem::New(
                    m_emerge_system_id, PTCL_MONTY_MOLE_EMERGE, m_pos.x, m_pos.y, m_pos.z, 0, 0
            );
        }
    }

    md_cc_ac_c.height = amt;

    if (m_anm_model.finished() == 0)
        return;

    m_emerge_system_id = 0;

    if (m_group_mode == da_choropu_group_random) {
        unsigned int rv = (unsigned int)random_int_internal(&g_actor_rng.value) >> 8;
        unsigned int rem = (rv % CHOROPU_ROCK_ODDS) & 0xff;
        if (rem == 0) {
            m_state = da_choropu_st_throw_rock;
            m_anm_model.set_anim(
                    (BCAFile*)g_choropu_throw_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
            return;
        }
        if (rem == 1) {
            m_state = da_choropu_st_wait;
            m_anm_model.set_anim(
                    (BCAFile*)g_choropu_search_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
            return;
        }
        m_state = da_choropu_st_leap;
        m_anm_model.set_anim((BCAFile*)g_choropu_end_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        return;
    }

    {
        daPly_c* player = closest_player();
        if (player == 0) {
            m_state = da_choropu_st_throw_rock;
            m_anm_model.set_anim(
                    (BCAFile*)g_choropu_throw_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
            return;
        }
        {
            FxVec3 pos;
            short horz;
            int diff;
            FxVec3* pb = &player->m_pos;
            pos.x = pb->x;
            pos.y = pb->y;
            pos.z = pb->z;
            horz = vec3_horz_angle(&m_pos, &pos);
            diff = (short)angle_delta(m_angle.y, horz);
            if (diff < DEG(90)) {
                m_state = da_choropu_st_throw_rock;
                m_anm_model.set_anim(
                        (BCAFile*)g_choropu_throw_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
            } else {
                m_state = da_choropu_st_wait;
                m_anm_model.set_anim(
                        (BCAFile*)g_choropu_search_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
            }
        }
    }
}

void daChoropu_c::update_hidden()
{
    daPly_c* p = closest_player();
    int dist;
    if (p == 0)
        dist = FX32_CONST(1500);
    else
        dist = vec3_horz_dist(&m_pos, &p->m_pos);
    if (dist >= FX32_CONST(1500))
        return;
    if (*(signed char*)&m_has_turn != 1)
        return;
    if (dist >= FX32_CONST(250)) {
        m_state = da_choropu_st_emerge;
        m_anm_model.set_anim((BCAFile*)g_choropu_start_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        daPly_c* player = closest_player();
        m_angle.y = vec3_horz_angle(&m_pos, &player->m_pos);
        {
            u32* a = (u32*)((int)&md_cc_ac_c.flags);
            u32* b = (u32*)((int)&m_flags);
            m_prev_angle.y = m_angle.y;
            *a = *a & ~da_choropu_cc_disabled;
            *b = *b | da_choropu_flag_emerged;
            play_bank3_sound_at(NCS_SE_SCT_CHO_APPEAR, &m_cam_space_pos);
        }
        return;
    }
    pass_turn();
}

void daChoropu_c::update_setup()
{
    {
        u32* clsn_flags = (u32*)((int)&md_cc_ac_c.flags);
        u32* pb0 = (u32*)((int)&m_flags);
        *clsn_flags = *clsn_flags | da_choropu_cc_disabled;
        *pb0 = *pb0 & ~da_choropu_flag_emerged;
    }
    if (m_group_mode != 0) {
        dActor_c* a = 0;
        while (1) {
            a = dActor_c::find_with_actor_id(da_choropu_actor_id, a);
            if (a == 0)
                break;
            if (a != this) {
                if (m_group_id == ((daChoropu_c*)a)->m_group_id) {
                    m_partner_i_ds[m_num_partners] = ((daChoropu_c*)a)->unique_id;
                    (m_num_partners)++;
                    if (m_num_partners == CHOROPU_MAX_PARTNERS)
                        break;
                }
            }
        }
        m_state = da_choropu_st_hidden;
        return;
    }
    m_state = da_choropu_st_hidden;
}

void daChoropu_c::knock_underground()
{
    FxVec3 v1;
    FxVec3 v3;
    FxVec3 v2;
    u8 acc;
    int i;
    daChoropu_c* a;

    m_state = da_choropu_st_hidden;
    m_anm_model.set_anim((BCAFile*)g_choropu_start_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);

    m_anm_model.curr_frame = 0;
    {
        u32* clsn_flags = (u32*)LAUND(&md_cc_ac_c.flags);
        *clsn_flags |= da_choropu_cc_disabled;
    }
    {
        u32* pb0 = (u32*)LAUND(&m_flags);
        *pb0 &= ~da_choropu_flag_emerged;
    }

    play_bank3_sound_at(NCS_SE_SCT_CHO_DOWN, &m_cam_space_pos);

    v1.x = m_pos.x;
    {
        int y1 = m_pos.y;
        v1.y = y1;
        v1.z = m_pos.z;
        v1.y = y1 + (md_cc_ac_c.height - FX32_CONST(80));
    }
    v2.x = v1.x;
    v2.y = v1.y;
    v2.z = v1.z;
    poof_dust_at(v2);

    pass_turn();

    acc = m_times_hit;
    i = 0;
    while (i < m_num_partners) {
        a = (daChoropu_c*)dActor_c::find_with_id(m_partner_i_ds[i]);
        i = i + 1;
        if (a != 0) {
            acc = (u8)(acc + a->m_times_hit);
        }
    }

    if (acc >= CHOROPU_HITS_TO_SPAWN_1UP) {
        if (acc != CHOROPU_HITS_TO_SPAWN_1UP)
            return;

        v3.x = m_pos.x;
        {
            int y3 = m_pos.y;
            v3.y = y3;
            v3.z = m_pos.z;
            v3.y = y3 + FX32_CONST(100);
        }
        dActor_c::spawn(da_choropu_actor_oneupkinoko, 0, v3, 0, m_area_id, -1);

        m_times_hit = CHOROPU_HITS_AFTER_1UP;
        return;
    }

    {
        u8* times_hit = (u8*)LAUND(&m_times_hit);
        (*times_hit)++;
    }
}

void daChoropu_c::handle_collision()
{
    daPly_c* p;
    unsigned int id = md_cc_ac_c.other_owner;

    if (id == 0)
        return;

    p = (daPly_c*)dActor_c::find_with_id(id);
    if (p == 0)
        return;

    if ((md_cc_ac_c.hit_flags & CHOROPU_HIT_FLAGS) != 0) {
        knock_underground();
        return;
    }

    if ((md_cc_ac_c.hit_flags & da_choropu_hit_player) == 0)
        return;

    if (jumped_on_by_player(md_cc_ac_c, *p)) {
        knock_underground();
        p->bounce_off(FX32_CONST(40));
        return;
    }

    if (p->m_is_vanish != 0)
        return;

    if (p->m_is_metal != 0) {
        knock_underground();
        return;
    }

    if ((md_cc_ac_c.hit_flags & da_choropu_hit_mega) != 0) {
        play_bank3_sound_at_position(NCS_SE_SCT_HIT_SMALL, &m_cam_space_pos);
        p->inc_mega_kill_count();
        knock_underground();
        return;
    }

    {
        FxVec3 pos;
        pos.x = m_pos.x;
        pos.y = m_pos.y;
        pos.z = m_pos.z;
        p->hurt(pos, 2, FX32_CONST(12), 1, 0, 1);
    }
}

void* daChoropu_c::pass_turn()
{
    unsigned char n = m_group_mode;
    daChoropu_c* obj;
    if (n == 0)
        return (void*)(unsigned int)n;
    m_has_turn = 0;
    for (;;) {
        unsigned int r = ((unsigned int)random_int_internal(&g_actor_rng.value)) >> 8;
        unsigned int cnt = m_num_partners;
        unsigned int idx = r % cnt;
        unsigned int id = m_partner_i_ds[idx];
        obj = (daChoropu_c*)dActor_c::find_with_id(id);
        if (obj == 0)
            continue;
        if (obj->m_has_turn != 0)
            continue;
        obj->m_has_turn = 1;
        return obj;
    }
}

void daChoropu_c::update_model_matrix()
{
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
}

void daChoro_Rock_c::update_model_matrix()
{
    matrix4_x3_from_rotation_y(&this->m_model.mat4x3, this->m_angle.y);
    this->m_model.mat4x3.t.x = this->m_pos.x >> 3;
    this->m_model.mat4x3.t.y = this->m_pos.y >> 3;
    this->m_model.mat4x3.t.z = this->m_pos.z >> 3;
}

s32 daChoropu_c::cleanup_resources()
{
    g_one_up_mushroom_model_file.release();
    g_choropu_model_file.release();
    g_rock_model_file.release();
    int i = 0;
    do {
        s_choropu_anim_files[i]->release();
        i++;
    } while (i < CHOROPU_NUM_ANIMS);
    return 1;
}

s32 daChoro_Rock_c::cleanup_resources()
{
    g_rock_model_file.release();
    return 1;
}

s32 daChoropu_c::render()
{
    m_anm_model.render(0);
    return 1;
}

s32 daChoro_Rock_c::render()
{
    m_model.render(&m_scale);
    return 1;
}

s32 daChoropu_c::behavior()
{
    make_vanish_luigi_work(md_cc_ac_c);
    (this->*s_choropu_states[m_state].fn[0])();
    handle_collision();
    update_model_matrix();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

s32 daChoro_Rock_c::behavior()
{
    make_vanish_luigi_work(md_cc_ac_c);

    u32 id = md_cc_ac_c.other_owner;
    if (id != 0) {
        daPly_c* player = (daPly_c*)find_with_id(id);
        if (player != 0 && (md_cc_ac_c.hit_flags & da_choropu_hit_player)) {
            if (player->m_is_metal) {
                FxVec3 pos;
                pos.x = m_pos.x;
                pos.y = m_pos.y;
                pos.z = m_pos.z;
                player->hurt(pos, 1, FX32_CONST(12), 1, 0, 1);
            } else if (!player->m_is_vanish) {
                FxVec3 pos;
                pos.x = m_pos.x;
                pos.y = m_pos.y;
                pos.z = m_pos.z;
                player->hurt(pos, 1, FX32_CONST(12), 1, 0, 1);
            }
        }
    }

    if (m_with_mesh_clsn.is_on_ground()) {
        if (!m_is_small) {
            dActor_c* s;
            u32 r;

            s = dActor_c::spawn(da_choro_rock_actor_id, 1, m_pos, 0, m_area_id, -1);
            r = random_int_internal(&g_actor_rng.value);
            s->m_prev_angle.x = 0;
            s->m_prev_angle.y = (short)(r >> 8);
            s->m_prev_angle.z = 0;
            s->m_horz_speed = m_horz_speed >> 1;
            s->m_speed.x = 0;
            s->m_speed.y = FX32_CONST(5);
            s->m_speed.z = 0;

            s = dActor_c::spawn(da_choro_rock_actor_id, 1, m_pos, 0, m_area_id, -1);
            r = random_int_internal(&g_actor_rng.value);
            s->m_prev_angle.x = 0;
            s->m_prev_angle.y = (short)(r >> 8);
            s->m_prev_angle.z = 0;
            s->m_horz_speed = m_horz_speed >> 1;
            s->m_speed.x = 0;
            s->m_speed.y = FX32_CONST(5);
            s->m_speed.z = 0;
        }
        mark_for_destruction();
    }

    update_pos(0);
    update_wm_clsn(m_with_mesh_clsn, 0);
    this->update_model_matrix();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

s32 daChoropu_c::init_resources()
{
    int i;
    for (i = 0; i < CHOROPU_NUM_ANIMS; i++)
        dExtFrameCtrl_c::load_file(*s_choropu_anim_files[i]);
    dExtSimpleModel_c::load_file(g_one_up_mushroom_model_file);
    dExtSimpleModel_c::load_file(g_rock_model_file);
    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_choropu_model_file), 1, -1);
    m_anm_model.set_anim((BCAFile*)g_choropu_start_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    md_cc_ac_c.init(this, FX32_CONST(80), FX32_CONST(100), DCC_ENEMY, CHOROPU_HIT_FLAGS);
    m_group_mode = create_param & CHOROPU_NIBBLE_MASK;
    m_state = da_choropu_st_setup;
    if (m_group_mode == da_choropu_group_solo)
        m_has_turn = 1;
    else
        m_has_turn = (create_param >> 8) & 1;
    m_group_id = (create_param >> 4) & CHOROPU_NIBBLE_MASK;
    m_times_hit = 0;
    m_num_partners = 0;
    for (i = 0; i < CHOROPU_MAX_PARTNERS; i++)
        m_partner_i_ds[i] = 0;
    m_emerge_system_id = 0;
    return 1;
}

s32 daChoro_Rock_c::init_resources()
{
    if (!m_model.set_file(dExtSimpleModel_c::load_file(g_rock_model_file), 1, -1))
        return 0;
    md_cc_ac_c.init(this, FX32_CONST(30), FX32_CONST(30), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    m_is_small = create_param & 1;
    m_with_mesh_clsn.init(this, FX32_CONST(30), FX32_CONST(30), 0, 0);
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    if (m_is_small == 0) {
        m_scale.x = FX32_ONE;
        m_scale.y = FX32_ONE;
        m_scale.z = FX32_ONE;
    } else {
        m_scale.x = FX32_CONST(0.5);
        m_scale.y = FX32_CONST(0.5);
        m_scale.z = FX32_CONST(0.5);
    }
    return 1;
}

daChoro_Rock_c* da_choro_rock_c_class_init()
{
    return new daChoro_Rock_c();
}

daChoropu_c* da_choropu_c_class_init()
{
    return new daChoropu_c();
}

ModelFileRef g_choropu_model_file(ASSET_CHOROPU_BMD);
ModelFileRef g_rock_model_file(ASSET_ROCK_BMD);
AnimationFileRef g_choropu_end_animation_file(ASSET_CHOROPU_END_BCA);
AnimationFileRef g_choropu_search_animation_file(ASSET_CHOROPU_SEARCH_BCA);
AnimationFileRef g_choropu_start_animation_file(ASSET_CHOROPU_START_BCA);
AnimationFileRef g_choropu_throw_animation_file(ASSET_CHOROPU_THROW_BCA);

ChoropuStateRow s_choropu_states[6] = {
    { { &daChoropu_c::update_setup } },  { { &daChoropu_c::update_hidden } },
    { { &daChoropu_c::update_emerge } }, { { &daChoropu_c::update_throw_rock } },
    { { &daChoropu_c::update_wait } },   { { &daChoropu_c::update_leap } },
};
