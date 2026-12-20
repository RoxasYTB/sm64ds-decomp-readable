#include "game/actors/trigger/warp_point.h"
#include "game/player/player_actor.h"
#include "game/game_decls.h"
#include "engine/link/wireless_settings.h"
#define WARPKUN_SIZE_NIBBLE_MASK 15
#define WARPKUN_WARP_ID_MASK 0xff

static const u16 kPlayerActorID = 0xbf;

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == kPlayerActorID;
}

daWarpkun_c* da_warpkun_c_class_init()
{
    return new daWarpkun_c();
}

s32 daWarpkun_c::init_resources()
{
    u32 spawn_param = create_param;
    fx32 radius = ((create_param & WARPKUN_SIZE_NIBBLE_MASK) + 1) << 18;
    set_ranges(0, radius, radius + FX32_CONST(2000), 0);
    fx32 height = (((spawn_param >> 4) & WARPKUN_SIZE_NIBBLE_MASK) + 1) << 18;
    md_cc_ac_c.init(this, radius, height, DCC_CHAR_MOVEMENT, DCC_PLAYER);
    return 1;
}

s32 daWarpkun_c::behavior()
{
    u32 hit_id = md_cc_ac_c.other_owner;
    if (hit_id != 0) {
        if (m_angle.y == 0) {
            dActor_c* hit = dActor_c::find_with_id(hit_id);
            if (hit != 0 && is_player_actor(hit)) {
                daPly_c* player = static_cast<daPly_c*>(hit);
                if (is_player_warping(player->m_player_no) != 0) {
                    m_angle.y = 1;
                } else if (player->can_warp()) {
                    u32 warp_param = (create_param >> 12) + 1;
                    warp_player(player->m_player_no, warp_param & WARPKUN_WARP_ID_MASK);
                }
            }
        }
    } else {
        m_angle.y = 0;
    }

    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

s32 daWarpkun_c::render()
{
    return 1;
}

void daWarpkun_c::on_pending_destroy()
{ }

s32 daWarpkun_c::cleanup_resources()
{
    return 1;
}
