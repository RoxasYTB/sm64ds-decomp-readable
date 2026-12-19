#ifndef SYSTEM_INPUT_H
#define SYSTEM_INPUT_H

#include "base_types.h"
#include "game/player/player_controls.h"
#include "engine/input/controller_state.h"
#include "nitro/spi/spi_touch_panel.h"

#define PAD_PLAYERS 4
#define TOUCH_PLAYERS 4
#define TOUCH_RING_SIZE 9

typedef struct TouchSampleRing {
    TPData samples[TOUCH_RING_SIZE];
} TouchSampleRing;

typedef struct TouchPointSlots {
    TPData latest;
    TPData spare;
} TouchPointSlots;

#ifdef __cplusplus
extern "C" {
#endif

extern PadSample g_pad_data[PAD_PLAYERS];
extern u16 g_previous_keys[PAD_PLAYERS];
extern u16 g_released_keys[PAD_PLAYERS];
extern u8 g_soft_reset_combo_pressed;

extern TPCalibrateParam g_touch_calibration;
extern volatile TouchSampleRing g_touch_sample_ring;
extern TouchPointSlots g_touch_point;

void clear_pad_data(void);
void update_pad_data(void);

void init_touch_panel(void);
void read_touch_panel(TPData*);
void clear_touch_info(void);
void update_touch_info(void);

#ifdef __cplusplus
}
#endif

#endif
