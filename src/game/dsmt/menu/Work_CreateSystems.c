#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "Ov007MenuMem.h"

extern void *MenuState_Create(int initialState);
extern struct Ov007Camera *Camera_Create(void);
extern struct Ov007Light *Light_Create(int id);
extern struct Ov007Touch *Touch_Create(void);
extern struct Ov007Pad *Pad_Create(void);
extern struct Ov007Tween *Tween_Create(s32 *out);
extern void OS_GetOwnerInfo(unsigned char *dst);

/* Builds the work block's state machines, cameras, lights, touch and pad
 * records, tweens and settings, and the menu language from the owner info. */
/* NitroSDK's OSLanguage values (nitro/os/common/ownerInfo.h). */
#define OWNER_INFO_BYTES 0x54 /* NitroSDK's OSOwnerInfo */

enum {
    OS_LANGUAGE_JAPANESE = 0,
    OS_LANGUAGE_ENGLISH = 1,
    OS_LANGUAGE_FRENCH = 2,
    OS_LANGUAGE_GERMAN = 3,
    OS_LANGUAGE_ITALIAN = 4,
    OS_LANGUAGE_SPANISH = 5
};

void Work_CreateSystems(void) {
    unsigned char ownerInfo[OWNER_INFO_BYTES];
    int language;

    gMenuWork->states[STATES_SCREEN] = MenuState_Create(0);
    gMenuWork->states[STATES_STEP] = MenuState_Create(-1);
    gMenuWork->states[STATES_BUTTONS] = MenuState_Create(1);
    gMenuWork->cameras[0] = Camera_Create();
    gMenuWork->cameras[1] = Camera_Create();
    gMenuWork->lights[0] = Light_Create(0);
    gMenuWork->lights[1] = Light_Create(1);
    gMenuWork->touch = Touch_Create();

    gMenuWork->pad = Pad_Create();
    gMenuWork->tweens[0] = Tween_Create(&gMenuWork->tweenOut[0]);
    gMenuWork->tweens[1] = Tween_Create(&gMenuWork->tweenOut[1]);

    gMenuWork->settings = MenuMem_Alloc(0, sizeof(Ov007Settings));

    /* The console's language (the owner info's first byte, NitroSDK
     * OSLanguage order) to the menu's own numbering; Japanese reads as
     * English on this cartridge. */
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
