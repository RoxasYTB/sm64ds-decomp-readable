#ifndef BGCHEVT_H
#define BGCHEVT_H

#include "game/actor/game_actor.h"

class daPly_c;

struct TerrainContactEvent {
    int notify_floor_ground_pounded(dActor_c* other);
    int notify_wall_attacked1(dActor_c* other);
    int notify_front_attacked2(dActor_c* mover);
    int notify_front_kicked(dActor_c* mover);
    int notify_wall_pushed(dActor_c* other);
    int notify_wall_hit_by_cannon_blasted_char(dActor_c* other);
    int notify_hit_by_mega_char(daPly_c* player);
    int notify_ceiling_hit_from_underneath(dActor_c* other);
    int check_hazard_surfaces(dActor_c* player);
};

#endif
