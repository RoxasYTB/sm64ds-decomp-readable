#ifndef DSMT_TOUCH_H
#define DSMT_TOUCH_H

#include "base_types.h"
#include "menu/core/touch_state.h"
#include "nitro/spi/spi_touch_panel.h"

#ifdef __cplusplus
extern "C" {
#endif

extern char g_touch_heap_name[];

Ov007Touch *touch_create(void);
void touch_destroy(void *p);
void touch_reset(Ov007Touch *t);
void touch_update(Ov007Touch *a, TPData *b);

#ifdef __cplusplus
}
#endif

#endif
