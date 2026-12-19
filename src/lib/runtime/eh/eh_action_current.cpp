#include "game/player/player_walk_action.h"

unsigned char EhActionWalk::CurrentAction()
{
    unsigned char* p = iterator.m_action;
    int r;
    if (p)
        r = p[0] & EH_ACTION_OP_MASK;
    else
        r = 0;
    return (unsigned char)r;
}
