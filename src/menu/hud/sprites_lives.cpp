#include "engine/render/sprite_attributes.h"
#include "engine/render/sprite_oam.h"

extern "C" {
extern OamAttr g_life_icon_mario[];
extern OamAttr g_life_icon_luigi[];
extern OamAttr g_life_icon_wario[];
}
extern "C" {
OamAttr g_star_sel_plate_mark_selected = {0x00f8, 0x41f8, 0x6000, 0xffff};
OamAttr g_star_sel_plate_mark_unselected = {0x00f8, 0x41f8, 0x6002, 0xffff};
OamAttr g_life_icon_yoshi[] = {{0x00f8, 0x41f0, 0xd072, 0x0000},
                                 {0x80f8, 0x0000, 0xd074, 0xffff}};
}
OamAttr *OAM::LIFE_ICONS[] = {g_life_icon_mario, g_life_icon_luigi, g_life_icon_wario,
                              g_life_icon_yoshi};
extern "C" {
OamAttr g_life_icon_wario[] = {{0x00f4, 0x41f0, 0xc06f, 0x0000},
                                 {0x80f4, 0x0000, 0xc071, 0x0000},
                                 {0x4004, 0x01f0, 0xc0af, 0x0000},
                                 {0x0004, 0x0000, 0xc0b1, 0xffff}};
OamAttr g_life_icon_mario[] = {{0x00f4, 0x41f0, 0xa069, 0x0000},
                                 {0x80f4, 0x0000, 0xa06b, 0x0000},
                                 {0x4004, 0x01f0, 0xa0a9, 0x0000},
                                 {0x0004, 0x0000, 0xa0ab, 0xffff}};
OamAttr g_life_icon_luigi[] = {{0x00f4, 0x41f0, 0xb06c, 0x0000},
                                 {0x80f4, 0x0000, 0xb06e, 0x0000},
                                 {0x4004, 0x01f0, 0xb0ac, 0x0000},
                                 {0x0004, 0x0000, 0xb0ae, 0xffff}};
}
