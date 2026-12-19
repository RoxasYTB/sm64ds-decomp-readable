#include "menu/item/item_state.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/item/menu_item.h"

int Ov007Item::get_state_progress(int flag, int lo, int hi) {
    int r = range_ratio(state->state_ticks, lo, hi);
    if (flag)
        r = FX32_CONST(1.0) - r;
    return r;
}
