#include "engine/render/sprite_attributes.h"
#include "engine/render/sprite_oam.h"

OamEntry g_oam::g_mm_luigi_icon = { 0x00f0, 0x81f0, 0xb184, 0xffff };
OamEntry g_oam::g_mm_luigi_w_cap_icon[] = { { 0x00f0, 0x41f4, 0xc14c, 0x0000 },
                                           { 0x80f0, 0x0004, 0xc14e, 0x0000 },
                                           { 0x00f0, 0x81f0, 0xb184, 0xffff } };
OamEntry g_oam::g_mm_luigi_m_cap_icon[] = { { 0x00f0, 0x41f4, 0xa10c, 0x0000 },
                                           { 0x80f0, 0x0004, 0xa10e, 0x0000 },
                                           { 0x00f0, 0x81f0, 0xb184, 0xffff } };
OamEntry g_oam::g_mm_luigi_no_cap_icon[] = { { 0x4000, 0x81f0, 0xb1c4, 0x0000 },
                                            { 0x00f0, 0x41f4, 0xb195, 0x0000 },
                                            { 0x80f0, 0x0004, 0xb197, 0xffff } };
