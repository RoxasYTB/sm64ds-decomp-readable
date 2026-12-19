#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "Ov007MenuMem.h"
#include "dsmt/g3d.h"
#include "dsmt/math.h"
#include "dsmt/menu.h"
#include "dsmt/touch.h"
#include "nitro/os/ownerInfo.h"

#define OWNER_INFO_BYTES 0x54

void Work_CreateSystems(void) {
    unsigned char ownerInfo[OWNER_INFO_BYTES];
    int language;

    gMenuWork->states[STATES_SCREEN] = Ov007MenuState::Create(0);
    gMenuWork->states[STATES_STEP] = Ov007MenuState::Create(-1);
    gMenuWork->states[STATES_BUTTONS] = Ov007MenuState::Create(1);
    gMenuWork->cameras[0] = Camera_Create();
    gMenuWork->cameras[1] = Camera_Create();
    gMenuWork->lights[0] = Light_Create(GX_LIGHTID_0);
    gMenuWork->lights[1] = Light_Create(GX_LIGHTID_1);
    gMenuWork->touch = Touch_Create();

    gMenuWork->pad = Ov007Pad::Create();
    gMenuWork->tweens[0] = Tween_Create(&gMenuWork->tweenOut[0]);
    gMenuWork->tweens[1] = Tween_Create(&gMenuWork->tweenOut[1]);

    gMenuWork->settings = (Ov007Settings *)MenuMem_Alloc(0, sizeof(Ov007Settings));

    OS_GetOwnerInfo(ownerInfo);
    language = ownerInfo[0];
    switch (language) {
    case OS_LANGUAGE_JAPANESE:
    case OS_LANGUAGE_ENGLISH:
        gMenuWork->settings->language = MENU_LANGUAGE_ENGLISH;
        break;
    case OS_LANGUAGE_FRENCH:
        gMenuWork->settings->language = MENU_LANGUAGE_FRENCH;
        break;
    case OS_LANGUAGE_GERMAN:
        gMenuWork->settings->language = MENU_LANGUAGE_GERMAN;
        break;
    case OS_LANGUAGE_ITALIAN:
        gMenuWork->settings->language = MENU_LANGUAGE_ITALIAN;
        break;
    case OS_LANGUAGE_SPANISH:
        gMenuWork->settings->language = MENU_LANGUAGE_SPANISH;
        break;
    default:
        gMenuWork->settings->language = MENU_LANGUAGE_DEFAULT;
        break;
    }
    gMenuWork->modelReady = 0;
}
