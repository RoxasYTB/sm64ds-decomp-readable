#ifndef ENEMY_DEATH_IDS_H
#define ENEMY_DEATH_IDS_H

/* dEnemyBase_c::mDeathState: 0 while alive, else the death KillByAttack
 * starts, one past its index into sEnemyDeathStartFuncs (named after those
 * start handlers in src/runtime/actor/d_enemy_base.cpp). */
#define ENEMY_DEATH_NONE            0
#define ENEMY_DEATH_STOMP           1
#define ENEMY_DEATH_PUNCH           2
#define ENEMY_DEATH_KICK            3
#define ENEMY_DEATH_FIRE            4
#define ENEMY_DEATH_DIVE            5
#define ENEMY_DEATH_EXPLOSION       6
#define ENEMY_DEATH_SHORT_KNOCKBACK 7
#define ENEMY_DEATH_INVINCIBLE_CHAR 8

#endif
