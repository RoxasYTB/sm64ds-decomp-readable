#ifndef DMGTRMPLNSHARED_H
#define DMGTRMPLNSHARED_H

#ifdef __cplusplus
extern "C" {
#endif

int trmp2_mario_hide(void);
void trmp2_mario_enter_all(void);
void trmp2_mario_move_to_start(void);
void trmp2_mario_place_at_start(void);
void trmp2_mario_update_all(void);

int trmp3_d_mario_is_offstage(struct dMgTrmpln3DMario_c *);
int trmp3_d_mario_count_finished(void);
void trmp3_d_mario_start_all(void);
void trmp3_d_mario_update_all(void);
void trmp3_d_mario_set_tuning(int);
void trmp3_d_mario_set_spawn_height(int);

#ifdef __cplusplus
}
#endif

#endif
