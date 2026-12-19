#include "menu/core/menu.h"
#define DATA_MAGIC_STAMPED 0x12345678

void Menu_StampDataMagic(void) {
    gDataMagicWord[0] = DATA_MAGIC_STAMPED;
}
