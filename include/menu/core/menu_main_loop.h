#ifndef DSMT_MENU_MAIN_H
#define DSMT_MENU_MAIN_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

int menu_draw(void);

#ifdef __cplusplus
}
#endif

int menu_shutdown(void);
int menu_update(u16 x, u16 y, u16 touch, u16 validity, int keys);
int menu_update_display(void);

#endif
