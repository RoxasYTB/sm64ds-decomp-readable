#include "Ov007Display.h"
#include "Ov007MenuMem.h"

/* The per-record frees (OamList_Free, BgList_Free, Transition_Destroy,
 * CharRecord_Free, Palette_Free, BgLayer_Free) all end in the menu's free
 * hook, MenuMem_Free. */
extern void OamList_Free(void *block);
extern void BgList_Free(void *block);
extern void Transition_Destroy(void *block);
extern void CharRecord_Free(void *block);
extern void Palette_Free(void *block);
extern void SpriteBank_Destroy(void *bank);
extern void OamNode_Destroy(Ov007OamNode *node);
extern void BgLayer_Free(void *block);

/* Frees the display record and everything its tables hold. One untyped
 * `arr` walks all six tables: a typed local per table compiles to different
 * register choices in six words. */
void Display_Destroy(Ov007Display *display) {
    void **arr;
    int i;

    MenuMem_Free(display->oamMain);
    MenuMem_Free(display->oamSub);
    OamList_Free(display->oamListMain);
    OamList_Free(display->oamListSub);
    BgList_Free(display->bgListMain);
    BgList_Free(display->bgListSub);

    if (display->transitionCount > 0) {
        arr = (void **)display->transitions;
        for (i = 0; i < display->transitionCount; i++)
            if (arr[i])
                Transition_Destroy(arr[i]);
        MenuMem_Free(arr);
    }

    if (display->characterCount > 0) {
        arr = (void **)display->characters;
        for (i = 0; i < display->characterCount; i++)
            if (arr[i])
                CharRecord_Free(arr[i]);
        MenuMem_Free(arr);
    }

    if (display->paletteCount > 0) {
        arr = (void **)display->palettes;
        for (i = 0; i < display->paletteCount; i++)
            if (arr[i])
                Palette_Free(arr[i]);
        MenuMem_Free(arr);
    }

    if (display->spriteBankCount > 0) {
        arr = (void **)display->spriteBanks;
        for (i = 0; i < display->spriteBankCount; i++)
            if (arr[i])
                SpriteBank_Destroy(arr[i]);
        MenuMem_Free(arr);
    }

    if (display->oamNodeCount > 0) {
        arr = (void **)display->oamNodes;
        for (i = 0; i < display->oamNodeCount; i++)
            if (arr[i])
                OamNode_Destroy(arr[i]);
        MenuMem_Free(arr);
    }

    if (display->bgLayerCount > 0) {
        arr = (void **)display->bgLayers;
        for (i = 0; i < display->bgLayerCount; i++)
            if (arr[i])
                BgLayer_Free(arr[i]);
        MenuMem_Free(arr);
    }

    MenuMem_Free(display);
}
