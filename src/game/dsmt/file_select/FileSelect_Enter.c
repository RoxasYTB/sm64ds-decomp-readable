#include "Ov007Work.h"
#include "Ov007Display.h"

extern void FigureScene_Destroy(void);
extern void MenuEffect_RemoveAll(void);
extern void Menu_LoadScreenSet(int i);
extern void Menu_ShowBgLayerSet(int i);
extern void Menu_SetupScene3D(int i);
extern void RequestScreenFade(int kind, int flags, void (*onEnd)(void));
extern void FileSelect_CountStars(void);
extern void InputLock_Clear(int i);

/* Enter handler of screen 5 (file select): starts music 0x38 (command 0x12),
 * frees the figure scene, loads screen set 3 and its layers, lights and fade,
 * totals the stars and zeroes the scroll of BG layers 6 and 7. */
void FileSelect_Enter(void) {
    Ov007BgLayer **layers;
    Ov007BgLayer *a;
    gMenuWork->callback(0x12);
    FigureScene_Destroy();
    MenuEffect_RemoveAll();
    Menu_LoadScreenSet(3);
    Menu_ShowBgLayerSet(3);
    Menu_SetupScene3D(2);
    RequestScreenFade(1, 2, 0);
    FileSelect_CountStars();
    layers = gMenuWork->display->bgLayers;
    a = layers[6];
    a->scrollX = 0;
    a->scrollY = 0;
    a->fineScrollY = 0;
    a->fineScrollX = a->fineScrollY;
    a = layers[7];
    a->scrollX = 0;
    a->scrollY = 0;
    a->fineScrollY = 0;
    a->fineScrollX = a->fineScrollY;
    InputLock_Clear(0);
}
