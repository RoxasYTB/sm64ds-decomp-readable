#include "Ov007Work.h"

extern void *FileCache_Get(int n);
extern void *func_ov007_020b2308(void *a, int b);

/* Builds the 11 textures of the BMD that FileCache_Get loads as file
 * 0x16. */
void func_ov007_020b697c(void) {
    int i;
    void *n = FileCache_Get(0x16);
    for (i = 0; i < 11; i++) {
        gMenuWork->textures[i] = func_ov007_020b2308(n, i);
    }
}
