#include "game/actors/trigger/star_spawner.h"

enum {
    PLAYER_RANGE = 0x64000,
    kStarActorId = 0xb2,
    STAR_INDEX_MASK = 15,
    STAR_SPAWN_STYLE = 0x40
};

daSCre_c *da_s_cre_c_class_init(void) {
    return new daSCre_c;
}

s32 daSCre_c::Behavior()
{
    if (dist_to_c_player() < PLAYER_RANGE) {
        spawn(kStarActorId, (param1 & STAR_INDEX_MASK) | STAR_SPAWN_STYLE, m_pos, 0, m_area_id,
              -1);
    }
    mark_for_destruction();
    return 1;
}
