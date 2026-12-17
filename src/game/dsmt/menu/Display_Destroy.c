#include "Ov007Display.h"
#include "Ov007MenuMem.h"

/* The per-record frees; the long-branch veneers (OamList_Free,
 * 020c05f8, 020c8b04, 020c3544, 020c338c, 020c0a9c) all tail-call the
 * menu's free hook, MenuMem_Free. */
extern void OamList_Free(void *p);
extern void BgList_Free(void *p);
extern void Transition_Destroy(void *p);
extern void CharRecord_Free(void *p);
extern void Palette_Free(void *p);
extern void SpriteBank_Destroy(void *p);
extern void OamNode_Destroy(Ov007OamNode *node);
extern void BgLayer_Free(void *p);

/* Frees the display record and everything its tables hold. One untyped
 * `arr` walks all six tables: a typed local per table compiles to different
 * register choices in six words. */
void Display_Destroy(Ov007Display *d) {
    void **arr;
    int i;

    MenuMem_Free(d->oamMain);
    MenuMem_Free(d->oamSub);
    OamList_Free(d->oamListMain);
    OamList_Free(d->oamListSub);
    BgList_Free(d->bgListMain);
    BgList_Free(d->bgListSub);

    if (d->transitionCount > 0) {
        arr = (void **)d->transitions;
        for (i = 0; i < d->transitionCount; i++)
            if (arr[i])
                Transition_Destroy(arr[i]);
        MenuMem_Free(arr);
    }

    if (d->characterCount > 0) {
        arr = (void **)d->characters;
        for (i = 0; i < d->characterCount; i++)
            if (arr[i])
                CharRecord_Free(arr[i]);
        MenuMem_Free(arr);
    }

    if (d->paletteCount > 0) {
        arr = (void **)d->palettes;
        for (i = 0; i < d->paletteCount; i++)
            if (arr[i])
                Palette_Free(arr[i]);
        MenuMem_Free(arr);
    }

    if (d->spriteBankCount > 0) {
        arr = (void **)d->spriteBanks;
        for (i = 0; i < d->spriteBankCount; i++)
            if (arr[i])
                SpriteBank_Destroy(arr[i]);
        MenuMem_Free(arr);
    }

    if (d->oamNodeCount > 0) {
        arr = (void **)d->oamNodes;
        for (i = 0; i < d->oamNodeCount; i++)
            if (arr[i])
                OamNode_Destroy(arr[i]);
        MenuMem_Free(arr);
    }

    if (d->bgLayerCount > 0) {
        arr = (void **)d->bgLayers;
        for (i = 0; i < d->bgLayerCount; i++)
            if (arr[i])
                BgLayer_Free(arr[i]);
        MenuMem_Free(arr);
    }

    MenuMem_Free(d);
}
