#include "engine/render/sprite_attributes.h"
#include "engine/render/sprite_oam.h"

OamEntry g_oam::g_mm_yoshi_icon = { 0x00f0, 0x81f0, 0xd18c, 0xffff };
OamEntry g_oam::g_mm_yoshi_l_cap_icon[] = { { 0x00eb, 0x41f4, 0xb103, 0x0000 },
                                           { 0x80eb, 0x0004, 0xb105, 0x0000 },
                                           { 0x00f0, 0x81f0, 0xd18c, 0xffff } };
OamEntry g_oam::g_mm_yoshi_m_cap_icon[] = { { 0x00ea, 0x41f4, 0xa100, 0x0000 },
                                           { 0x80ea, 0x0004, 0xa102, 0x0000 },
                                           { 0x00f0, 0x81f0, 0xd18c, 0xffff } };
OamEntry g_oam::g_mm_yoshi_w_cap_icon[] = { { 0x00ea, 0x41f4, 0xc106, 0x0000 },
                                           { 0x80ea, 0x0004, 0xc108, 0x0000 },
                                           { 0x00f0, 0x81f0, 0xd18c, 0xffff } };
