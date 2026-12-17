//cpp
/* HUD digit sprites and OAM::NUMBERS. ov001 .data 0x020ab9c8..0x020abac0.
 * Each list is one object. attr3 0xffff ends an OamAttr list. */
#include "OamAttr.h"
#include "OAM.h"

extern "C" {
OamAttr gNumberSprite0 = {0x8000, 0x0000, 0x10c0, 0xffff};
OamAttr gNumberSprite1 = {0x8000, 0x0000, 0x10c1, 0xffff};
OamAttr gNumberSprite2 = {0x8000, 0x0000, 0x10c2, 0xffff};
OamAttr gNumberSprite3 = {0x8000, 0x0000, 0x10c3, 0xffff};
OamAttr gNumberSprite4 = {0x8000, 0x0000, 0x10c4, 0xffff};
OamAttr gNumberSprite5 = {0x8000, 0x0000, 0x10c5, 0xffff};
OamAttr gNumberSprite6 = {0x8000, 0x0000, 0x10c6, 0xffff};
OamAttr gNumberSprite7 = {0x8000, 0x0000, 0x10c7, 0xffff};
OamAttr gNumberSprite8 = {0x8000, 0x0000, 0x10c8, 0xffff};
OamAttr gNumberSprite9 = {0x8000, 0x0000, 0x14c9, 0xffff};
OamAttr gNumberSprite0Pal8 = {0x8000, 0x0000, 0x80c0, 0xffff};
OamAttr gNumberSprite1Pal8 = {0x8000, 0x0000, 0x80c1, 0xffff};
OamAttr gNumberSprite2Pal8 = {0x8000, 0x0000, 0x80c2, 0xffff};
OamAttr gNumberSprite3Pal8 = {0x8000, 0x0000, 0x80c3, 0xffff};
OamAttr gNumberSprite4Pal8 = {0x8000, 0x0000, 0x80c4, 0xffff};
OamAttr gNumberSprite5Pal8 = {0x8000, 0x0000, 0x80c5, 0xffff};
OamAttr gNumberSprite6Pal8 = {0x8000, 0x0000, 0x80c6, 0xffff};
OamAttr gNumberSprite7Pal8 = {0x8000, 0x0000, 0x80c7, 0xffff};
OamAttr gNumberSprite8Pal8 = {0x8000, 0x0000, 0x80c8, 0xffff};
OamAttr gNumberSprite9Pal8 = {0x8000, 0x0000, 0x84c9, 0xffff};
}
OamAttr OAM::TIMES = {0x00f8, 0x41f8, 0x10de, 0xffff};
OamAttr *OAM::NUMBERS[] = {
    &gNumberSprite0, &gNumberSprite1, &gNumberSprite2, &gNumberSprite3,
    &gNumberSprite4, &gNumberSprite5, &gNumberSprite6, &gNumberSprite7,
    &gNumberSprite8, &gNumberSprite9, &gNumberSprite0Pal8, &gNumberSprite1Pal8,
    &gNumberSprite2Pal8, &gNumberSprite3Pal8, &gNumberSprite4Pal8, &gNumberSprite5Pal8,
    &gNumberSprite6Pal8, &gNumberSprite7Pal8, &gNumberSprite8Pal8, &gNumberSprite9Pal8};
