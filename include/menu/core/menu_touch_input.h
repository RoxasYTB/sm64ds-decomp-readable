#ifndef DSMT_TOUCH_H
#define DSMT_TOUCH_H

#include "base_types.h"
#include "menu/core/touch_state.h"
#include "nitro/spi/spi_touch_panel.h"

#ifdef __cplusplus
extern "C" {
#endif

extern char g_touch_heap_name[];

MenuTouch* touch_create(void);
void touch_destroy(void* p);
void touch_reset(MenuTouch* t);
void touch_update(MenuTouch* touch_ctx, TPData* touch_sample);

#ifdef __cplusplus
}
#endif

#endif
