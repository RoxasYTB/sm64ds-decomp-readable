#ifndef PLAYER_TALK_IDS_H
#define PLAYER_TALK_IDS_H

/* What daPly_c::GetTalkState returns, read off its body: -1 when the player
 * is not in St_Talk, then one value per group of PlayerTalkStep steps. */
#define PLAYER_TALK_NONE     (-1) /* not talking */
#define PLAYER_TALK_STARTING 0    /* PLAYER_TALK_STEP_TURN: turning to the speaker */
#define PLAYER_TALK_ACTIVE   1    /* opening or reading the message */
#define PLAYER_TALK_HELD     2    /* PLAYER_TALK_STEP_HELD_BY_ACTOR */
#define PLAYER_TALK_ENDING   3    /* PLAYER_TALK_STEP_END_DELAYED or _RELEASE_DELAYED */

#endif
