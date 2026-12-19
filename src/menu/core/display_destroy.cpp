#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"
#include "menu/core/menu_transitions.h"

void Ov007Display::Destroy() {
    Ov007Transition **transitions;
    Ov007CharRecord **characters;
    Ov007Palette **palettes;
    Ov007SpriteBank **spriteBanks;
    Ov007OamNode **oamNodes;
    Ov007BgLayer **bgLayers;
    int i;

    MenuMem_Free(oamMain);
    MenuMem_Free(oamSub);
    OamList_Free(oamListMain);
    OamList_Free(oamListSub);
    BgList_Free(bgListMain);
    BgList_Free(bgListSub);

    if (transitionCount > 0) {
        transitions = this->transitions;
        for (i = 0; i < transitionCount; i++)
            if (transitions[i])
                Transition_Destroy(transitions[i]);
        MenuMem_Free(transitions);
    }

    if (characterCount > 0) {
        characters = this->characters;
        for (i = 0; i < characterCount; i++)
            if (characters[i])
                CharRecord_Free(characters[i]);
        MenuMem_Free(characters);
    }

    if (paletteCount > 0) {
        palettes = this->palettes;
        for (i = 0; i < paletteCount; i++)
            if (palettes[i])
                Palette_Free(palettes[i]);
        MenuMem_Free(palettes);
    }

    if (spriteBankCount > 0) {
        spriteBanks = this->spriteBanks;
        for (i = 0; i < spriteBankCount; i++)
            if (spriteBanks[i])
                spriteBanks[i]->Destroy();
        MenuMem_Free(spriteBanks);
    }

    if (oamNodeCount > 0) {
        oamNodes = this->oamNodes;
        for (i = 0; i < oamNodeCount; i++)
            if (oamNodes[i])
                oamNodes[i]->Destroy();
        MenuMem_Free(oamNodes);
    }

    if (bgLayerCount > 0) {
        bgLayers = this->bgLayers;
        for (i = 0; i < bgLayerCount; i++)
            if (bgLayers[i])
                BgLayer_Free(bgLayers[i]);
        MenuMem_Free(bgLayers);
    }

    MenuMem_Free(this);
}
