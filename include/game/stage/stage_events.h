#pragma once

#include "base_types.h"

namespace Event {
s32 clear_bit(u32 bit);
void set_bit(u32 bit);
s32 get_bit(u32 bit);
}

enum StageEventBit {
    EVENT_COLLECTING_STAR = 0x1d
};
