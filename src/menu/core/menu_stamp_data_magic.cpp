#include "menu/core/menu.h"
#define DATA_MAGIC_STAMPED 0x12345678

void menu_stamp_data_magic(void) {
    g_data_magic_word[0] = DATA_MAGIC_STAMPED;
}
