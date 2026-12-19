#ifndef DSMT_MENU_MAIN_H
#define DSMT_MENU_MAIN_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

int Menu_Draw(void);

#ifdef __cplusplus
}
#endif

int Menu_Shutdown(void);
int Menu_Update(u16 x, u16 y, u16 touch, u16 validity, int keys);
int Menu_UpdateDisplay(void);

#endif
