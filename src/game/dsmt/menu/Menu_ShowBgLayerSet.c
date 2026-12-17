#include "Ov007Work.h"
#include "Ov007Display.h"

/* Shows (1) or hides (0) a set of the eight BG layers, marking each for
 * upload: 0 sets the full layout, 1 hides layer 1, 2 shows layer 0, 3 hides
 * layers 1-3 and shows 4-7. */
void Menu_ShowBgLayerSet(int sel) {
    Ov007BgLayer **layers = gMenuWork->display->bgLayers;
    Ov007BgLayer *bgLayer;
    switch (sel) {
    case 0:
        bgLayer = layers[0];
        bgLayer->visible = bgLayer->dirty = 0;
        bgLayer = layers[1];
        bgLayer->visible = bgLayer->dirty = 1;
        bgLayer = layers[2];
        bgLayer->visible = bgLayer->dirty = 1;
        bgLayer = layers[3];
        bgLayer->visible = bgLayer->dirty = 1;
        bgLayer = layers[4];
        bgLayer->visible = bgLayer->dirty = 0;
        bgLayer = layers[5];
        bgLayer->visible = bgLayer->dirty = 0;
        bgLayer = layers[6];
        bgLayer->visible = bgLayer->dirty = 1;
        bgLayer = layers[7];
        bgLayer->visible = bgLayer->dirty = 1;
        break;
    case 1:
        bgLayer = layers[1];
        bgLayer->visible = bgLayer->dirty = 0;
        break;
    case 2:
        bgLayer = layers[0];
        bgLayer->visible = bgLayer->dirty = 1;
        break;
    case 3:
        bgLayer = layers[2];
        bgLayer->visible = bgLayer->dirty = 0;
        bgLayer = layers[3];
        bgLayer->visible = bgLayer->dirty = 0;
        bgLayer = layers[4];
        bgLayer->visible = bgLayer->dirty = 1;
        bgLayer = layers[5];
        bgLayer->visible = bgLayer->dirty = 1;
        bgLayer = layers[6];
        bgLayer->visible = bgLayer->dirty = 1;
        bgLayer = layers[7];
        bgLayer->visible = bgLayer->dirty = 1;
        bgLayer = layers[1];
        bgLayer->visible = bgLayer->dirty = 0;
        break;
    }
}
