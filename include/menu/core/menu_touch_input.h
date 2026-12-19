#ifndef DSMT_TOUCH_H
#define DSMT_TOUCH_H

#include "base_types.h"
#include "menu/core/touch_state.h"
#include "nitro/spi/spi_touch_panel.h"

#ifdef __cplusplus
extern "C" {
#endif

extern char gTouchHeapName[];

Ov007Touch *Touch_Create(void);
void Touch_Destroy(void *p);
void Touch_Reset(Ov007Touch *t);
void Touch_Update(Ov007Touch *a, TPData *b);

#ifdef __cplusplus
}
#endif

#endif
