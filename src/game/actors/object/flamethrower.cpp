#include "game/actors/object/flamethrower.h"
#include "game/game_decls.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"

enum {
    BIG_BOOS_HAUNT = 0xc,
    SEGMENTS = 12,
    BBH_SEGMENTS = 9,
    PHASE_FRAMES = 60,
    ALT_PARAM = 0xff,
    KIND_MASK = 0xff,
    SOUND_BANK = 3,
    OFF_SCREEN = 8,
    kPlayerActorId = 0xbf,
    FLAME_SOUND = 0x180,
    CLSN_FLAGS = 0x200002,
    PARTICLE_LIFT = 0x32000,
    RADIUS_MUL = 20,
    HEIGHT_MUL = 40
};

extern signed char g_current_sublevel;

extern const s16 s_flamethrower_segment_scales[12] = {
    0x1000, 0x1745, 0x1e8a, 0x25cf, 0x2d14, 0x3459, 0x3b9e, 0x42e3, 0x4a28, 0x516d, 0x58b2, 0x5ff7,
};

extern const s16 s_flamethrower_segment_scales_b[12] = {
    0x0e61, 0x14ea, 0x1b73, 0x21fc, 0x2885, 0x2f0e, 0x3597, 0x3c20, 0x42a9, 0x4932, 0x4fbb, 0x5644,
};

extern const s32 s_flamethrower_segment_offsets_z[12] = {
    0x28000, 0x3a2c8, 0x4c590, 0x5e858, 0x70b20, 0x82de8,
    0x950b0, 0xa7378, 0xb9640, 0xcb908, 0xddbd0, 0xefe98,
};

daObjFlamethrower_c* da_obj_flamethrower_c_class_init()
{
    return new daObjFlamethrower_c;
}

int daObjFlamethrower_c::init_resources()
{
    int count;
    int i;
    int im1;
    FxVec3 offset;
    FxVec3 dst;
    FxVec3 first_pos;
    FxVec3 next_pos;

    count = SEGMENTS;
    if (g_current_sublevel == BIG_BOOS_HAUNT)
        count = BBH_SEGMENTS;
    matrix4_x3_from_rotation_xyz_ext(&m_transform, m_angle.x, m_angle.y, m_angle.z);
    for (i = 0; i < count; i++) {
        im1 = i - 1;
        offset.x = 0;
        offset.y = 0;
        offset.z = 0;
        dst.x = 0;
        dst.y = 0;
        dst.z = 0;
        offset.z = s_flamethrower_segment_offsets_z[i];
        MTX_MultVec43(&offset, &m_transform, &dst);
        if (im1 < 0) {
            vec3_add(&first_pos, &m_pos, &dst);
            m_flame_positions[i] = first_pos;
        } else {
            vec3_add(&next_pos, &m_flame_positions[im1], &dst);
            m_flame_positions[i] = next_pos;
        }
        {
            short segment_size = s_flamethrower_segment_scales[i];
            m_colliders[i].init(
                    m_flame_positions[i], segment_size * RADIUS_MUL, segment_size * HEIGHT_MUL, CLSN_FLAGS, 0
            );
        }
    }
    return 1;
}

int daObjFlamethrower_c::behavior()
{
    int count;
    int i;
    int im1;
    int j;
    FxVec3 in;
    FxVec3 dst;
    FxVec3 part;
    FxVec3 first_pos;
    FxVec3 next_pos;
    int hidden;
    u32 id;
    dActor_c* other;
    int isPlayer;
    s16 ang;
    u8* active;

    count = SEGMENTS;
    if (g_current_sublevel == BIG_BOOS_HAUNT)
        count = BBH_SEGMENTS;
    if (count <= 1)
        count = 1;
    if (count >= SEGMENTS)
        count = SEGMENTS;

    switch (m_state) {
        case 0:
            if (m_active_flames != 0) {
                active = &m_active_flames;
                *active = (*active - 1);
            }
            if (dec_if_above0_short(&m_timer) == 0) {
                m_state = 1;
                m_timer = PHASE_FRAMES;
            }
            break;
        case 1:
            if (m_active_flames < (count - 1)) {
                active = &m_active_flames;
                *active = (*active + 1);
            }
            if (dec_if_above0_short(&m_timer) == 0) {
                m_state = 0;
                m_timer = PHASE_FRAMES;
            }
            break;
    }

    if (m_active_flames != 0) {
        m_sound_handle = Audio::play_long(m_sound_handle, SOUND_BANK, FLAME_SOUND, m_cam_space_pos, 0);
    }

    if ((m_flags & OFF_SCREEN) != 0)
        hidden = 1;
    else
        hidden = 0;
    if (hidden != 0)
        return 1;

    if (((param1 & KIND_MASK) != ALT_PARAM) || (g_current_sublevel == BIG_BOOS_HAUNT))
        matrix4_x3_from_rotation_xyz_ext(&m_transform, m_angle.x, m_angle.y, m_angle.z);

    if (m_active_flames != 0) {
        for (i = 0; i < count; i++) {
            if (i == m_active_flames)
                break;
            if (((param1 & KIND_MASK) != ALT_PARAM) || (g_current_sublevel == BIG_BOOS_HAUNT)) {
                im1 = i - 1;
                in.x = 0;
                in.y = 0;
                in.z = 0;
                dst.x = 0;
                dst.y = 0;
                dst.z = 0;
                in.z = s_flamethrower_segment_offsets_z[i];
                MTX_MultVec43(&in, &m_transform, &dst);
                if (im1 < 0) {
                    vec3_add(&first_pos, &m_pos, &dst);
                    m_flame_positions[i] = first_pos;
                } else {
                    vec3_add(&next_pos, &m_flame_positions[im1], &dst);
                    m_flame_positions[i] = next_pos;
                }
                if (g_current_sublevel == BIG_BOOS_HAUNT) {
                    s16 wave = FX_SinIdx(((u16)(s16)(i * 0x1000)) >> 4);
                    m_flame_positions[i].y = m_pos.y + FX_MUL(wave, -FX32_CONST(170));
                }
                m_colliders[i].pos = m_flame_positions[i];
            }
            id = m_colliders[i].other_owner;
            if (id != 0) {
                other = dActor_c::find_with_id(id);
                if (other != 0) {
                    if (other->actor_id_value == kPlayerActorId)
                        isPlayer = 1;
                    else
                        isPlayer = 0;
                    if (isPlayer != 0)
                        ((daPly_c*)other)->burn();
                }
            }
            part = m_flame_positions[i];
            part.y += PARTICLE_LIFT;
            if ((param1 & KIND_MASK) != ALT_PARAM) {
                ang = s_flamethrower_segment_scales[i];
                ParticleFx::EffectSystem::new_flamethrower_blue_a(part.x, part.y, part.z, ang, 0);
                ParticleFx::EffectSystem::new_flamethrower_blue_b(
                        part.x, part.y, part.z, ang, s_flamethrower_segment_scales_b[i]
                );
            } else {
                ang = s_flamethrower_segment_scales[i];
                ParticleFx::EffectSystem::new_flamethrower_red_a(part.x, part.y, part.z, ang, 0);
                ParticleFx::EffectSystem::new_flamethrower_red_b(
                        part.x, part.y, part.z, ang, s_flamethrower_segment_scales_b[i]
                );
            }
        }
    }

    for (j = 0; j < count; j++) {
        m_colliders[j].clear();
        if (j < m_active_flames)
            m_colliders[j].dCc_c::refresh_frame();
    }
    return 1;
}
