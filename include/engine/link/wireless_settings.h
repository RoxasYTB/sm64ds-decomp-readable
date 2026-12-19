#ifndef LINK_SETTINGS_H
#define LINK_SETTINGS_H

#include "base_types.h"

#define LINK_BYTE_PLAYER        0x00
#define LINK_BYTE_COURSE        0x01
#define LINK_BYTE_SESSION       0x02
#define LINK_BYTE_COURSE_ACTION 0x03
#define LINK_BYTE_CONTROLLER    0x04

#define LINK_PLAYER_READY      0x08
#define LINK_PLAYER_WARP_MASK  0x70
#define LINK_PLAYER_WARP_SHIFT 4

#define LINK_COURSE_INDEX_MASK 0x07

#define LINK_SESSION_PLAYER_MASK   0x0f
#define LINK_SESSION_REMATCH_READY 0x10
#define LINK_SESSION_GO            0x20

#define LINK_COURSE_ACTION_MASK 0x03

#define LINK_CONTROLLER_MODE_MASK 0x03

#define LINK_BYTE_SYNC_POSITION 0x10
#define LINK_BYTE_SYNC_WINGS    0x10

#ifdef __cplusplus
extern "C" {
#endif

u8 get_link_byte(int, int);
void set_link_byte(int, int);
int get_local_player_id(void);

u8 is_player_warping(int);
void warp_player(int, int);
void clear_player_warp(int);
u8 is_player_ready(int);
void set_local_player_ready(void);
void clear_local_player_ready(void);

u8 get_parent_course_index(void);
void set_parent_course_index(u32);

u8 is_player_in_session(int);
u8 get_session_player_mask(void);
void set_session_player_mask(u32);
u8 is_player_ready_for_rematch(int);
void set_local_player_ready_for_rematch(void);
void clear_local_player_ready_for_rematch(void);
u8 is_go_signal_raised(void);
void raise_go_signal(void);
void clear_go_signal(void);

u8 get_course_select_action(void);
void set_course_select_action(u32);

u8 get_controller_mode(int);
void post_controller_mode(int, u8);

void link_run_frame(void);
#ifdef __cplusplus
}
#endif

#endif
