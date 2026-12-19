#include "engine/render/sprite_attributes.h"
#include "engine/render/sprite_oam.h"

OamEntry g_oam::g_mm_wario_icon = { 0x00f0, 0x81f0, 0xc188, 0xffff };
OamEntry g_oam::g_mm_wario_no_cap_icon[]
        = { { 0x4000, 0x81f0, 0xc1c8, 0x0000 }, { 0x40f0, 0x81f0, 0xc198, 0xffff } };
OamEntry g_oam::g_mm_wario_l_cap_icon[] = { { 0x00f0, 0x41f4, 0xb14f, 0x0000 },
                                           { 0x80f0, 0x0004, 0xb151, 0x0000 },
                                           { 0x00f0, 0x81f0, 0xc188, 0xffff } };
OamEntry g_oam::g_mm_wario_m_cap_icon[] = { { 0x00f0, 0x41f4, 0xa10f, 0x0000 },
                                           { 0x80f0, 0x0004, 0xa111, 0x0000 },
                                           { 0x00f0, 0x81f0, 0xc188, 0xffff } };
