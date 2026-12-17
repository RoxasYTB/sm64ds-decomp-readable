#include "Ov007SpriteBank.h"
#include "Ov007MenuMem.h"

extern void Cell_Free(Ov007Cell *cell);
extern void CellAnim_Free(Ov007CellAnim *anim);

/* Frees a sprite bank: each cell's OAM list (Cell_Free), each
 * animation's tables (CellAnim_Free), both tables and the bank. */
void SpriteBank_Destroy(Ov007SpriteBank *bank) {
    int i;
    int j;
    for (i = 0; i < bank->cellCount; i++) {
        Cell_Free(&bank->cells[i]);
    }
    MenuMem_Free(bank->cells);
    for (j = 0; j < bank->animCount; j++) {
        CellAnim_Free(&bank->anims[j]);
    }
    MenuMem_Free(bank->anims);
    MenuMem_Free(bank);
}
