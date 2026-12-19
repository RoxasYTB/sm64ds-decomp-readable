#include "menu/gfx2d/bg_layer.h"
#include "nitro/gx/gx_background_control.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007BgList::apply()
{
    Ov007BgLayer* layers[OV007_NUM_BGS];
    int shown[OV007_NUM_BGS];
    Ov007BgLayer** pa;
    int* pb;
    Ov007BgLayer* node;
    int mask;
    int bg, pri;
    int to_main, to_sub;
    int engines;

    pa = (Ov007BgLayer**)(layers);
    pa[0] = 0;
    pa[1] = 0;
    pa[2] = 0;
    pa[3] = 0;
    pb = (int*)(shown);
    pb[0] = 0;
    pb[1] = 0;
    pb[2] = 0;
    pb[3] = 0;

    engines = this->engines;
    node = head;
    mask = this->mask;
    to_main = engines & BG_ENGINE_MAIN;
    to_sub = engines & BG_ENGINE_SUB;
    if (node == 0)
        return;

    do {
        bg = node->bg;
        pri = node->priority;
        if (bg >= 0 && bg <= OV007_BG3 && pri >= 0 && pri <= BG_PRIORITY_MAX && shown[bg] == 0) {
            layers[bg] = node;
            if (node->visible == 1 && (mask & g_bg_mask_bits[bg]) != 0) {
                node->upload(this->engines);
                if (to_main) {
                    switch (bg) {
                        case 0:
                            G2_SetBG0Priority(pri);
                            break;
                        case 1:
                            G2_SetBG1Priority(pri);
                            break;
                        case OV007_BG2:
                            G2_SetBG2Priority(pri);
                            break;
                        case OV007_BG3:
                            G2_SetBG3Priority(pri);
                            break;
                    }
                }
                if (to_sub) {
                    switch (bg) {
                        case 0:
                            G2S_SetBG0Priority(pri);
                            break;
                        case 1:
                            G2S_SetBG1Priority(pri);
                            break;
                        case OV007_BG2:
                            G2S_SetBG2Priority(pri);
                            break;
                        case OV007_BG3:
                            G2S_SetBG3Priority(pri);
                            break;
                    }
                }
                shown[bg] = 1;
            }
        }
        node = node->next;
    } while (node != 0);
}
