#ifndef DSMT_FILE_SELECT_H
#define DSMT_FILE_SELECT_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int s_copy_target_item_ids[];

void file_select_count_stars(void);
void file_select_enter(void);
void file_select_on_leave_faded(void);
void file_select_reset_slot_choice(void);
void file_select_show_action_buttons(void);
void file_select_show_file_slots(void);
void file_select_update(void);
void file_select_update_copy(void);
void file_select_update_erase(void);
void file_select_update_leave(void);
void file_select_update_record_board(void);

#ifdef __cplusplus
}
#endif

void file_select_on_slot_tapped(int slot);

#endif
