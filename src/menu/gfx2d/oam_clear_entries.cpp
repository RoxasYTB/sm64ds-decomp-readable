#include "menu/gfx2d/gfx2d.h"
void Oam_ClearEntries(int (*words)[2], unsigned count) {
    for (unsigned i = 0; i < count; i++) {
        words[i][1] = 0;
        words[i][0] = words[i][1];
    }
}
