#include "engine/render/sprite_attributes.h"
#include "engine/render/sprite_oam.h"

extern "C" {
OamEntry g_number_sprite0 = { 0x8000, 0x0000, 0x10c0, 0xffff };
OamEntry g_number_sprite1 = { 0x8000, 0x0000, 0x10c1, 0xffff };
OamEntry g_number_sprite2 = { 0x8000, 0x0000, 0x10c2, 0xffff };
OamEntry g_number_sprite3 = { 0x8000, 0x0000, 0x10c3, 0xffff };
OamEntry g_number_sprite4 = { 0x8000, 0x0000, 0x10c4, 0xffff };
OamEntry g_number_sprite5 = { 0x8000, 0x0000, 0x10c5, 0xffff };
OamEntry g_number_sprite6 = { 0x8000, 0x0000, 0x10c6, 0xffff };
OamEntry g_number_sprite7 = { 0x8000, 0x0000, 0x10c7, 0xffff };
OamEntry g_number_sprite8 = { 0x8000, 0x0000, 0x10c8, 0xffff };
OamEntry g_number_sprite9 = { 0x8000, 0x0000, 0x14c9, 0xffff };
OamEntry g_number_sprite0_pal8 = { 0x8000, 0x0000, 0x80c0, 0xffff };
OamEntry g_number_sprite1_pal8 = { 0x8000, 0x0000, 0x80c1, 0xffff };
OamEntry g_number_sprite2_pal8 = { 0x8000, 0x0000, 0x80c2, 0xffff };
OamEntry g_number_sprite3_pal8 = { 0x8000, 0x0000, 0x80c3, 0xffff };
OamEntry g_number_sprite4_pal8 = { 0x8000, 0x0000, 0x80c4, 0xffff };
OamEntry g_number_sprite5_pal8 = { 0x8000, 0x0000, 0x80c5, 0xffff };
OamEntry g_number_sprite6_pal8 = { 0x8000, 0x0000, 0x80c6, 0xffff };
OamEntry g_number_sprite7_pal8 = { 0x8000, 0x0000, 0x80c7, 0xffff };
OamEntry g_number_sprite8_pal8 = { 0x8000, 0x0000, 0x80c8, 0xffff };
OamEntry g_number_sprite9_pal8 = { 0x8000, 0x0000, 0x84c9, 0xffff };
}
OamEntry g_oam::g_times = { 0x00f8, 0x41f8, 0x10de, 0xffff };
OamEntry* g_oam::g_numbers[]
        = { &g_number_sprite0,      &g_number_sprite1,      &g_number_sprite2,      &g_number_sprite3,
            &g_number_sprite4,      &g_number_sprite5,      &g_number_sprite6,      &g_number_sprite7,
            &g_number_sprite8,      &g_number_sprite9,      &g_number_sprite0_pal8, &g_number_sprite1_pal8,
            &g_number_sprite2_pal8, &g_number_sprite3_pal8, &g_number_sprite4_pal8, &g_number_sprite5_pal8,
            &g_number_sprite6_pal8, &g_number_sprite7_pal8, &g_number_sprite8_pal8, &g_number_sprite9_pal8 };
