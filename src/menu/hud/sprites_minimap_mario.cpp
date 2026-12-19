#include "engine/render/sprite_attributes.h"
#include "engine/render/sprite_oam.h"

OamEntry g_oam::g_mm_mario_icon = { 0x00f0, 0x81f0, 0xa180, 0xffff };
OamEntry g_oam::g_mm_mario_w_cap_icon[] = { { 0x00f0, 0x41f4, 0xc149, 0x0000 },
                                           { 0x80f0, 0x0004, 0xc14b, 0x0000 },
                                           { 0x00f0, 0x81f0, 0xa180, 0xffff } };
OamEntry g_oam::g_mm_mario_l_cap_icon[] = { { 0x00f0, 0x41f4, 0xb109, 0x0000 },
                                           { 0x80f0, 0x0004, 0xb10b, 0x0000 },
                                           { 0x00f0, 0x81f0, 0xa180, 0xffff } };
OamEntry g_oam::g_mm_mario_no_cap_icon[] = { { 0x00f0, 0x41f4, 0xa192, 0x0000 },
                                            { 0x80f0, 0x0004, 0xa194, 0x0000 },
                                            { 0x4000, 0x81f0, 0xa1c0, 0xffff } };
