#pragma once

#include "base_types.h"

namespace Event {
s32 ClearBit(u32 bit);
void SetBit(u32 bit);
s32 GetBit(u32 bit);
}

enum EventBit {
    EVENT_COLLECTING_STAR = 0x1d
};
