#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/util/menu_math.h"
#include "menu/core/menu.h"
#include "menu/core/menu_touch_input.h"
#include "nitro/os/os_user_info.h"

#define OWNER_INFO_BYTES 0x54

void work_create_systems(void)
{
    unsigned char owner_info[OWNER_INFO_BYTES];
    int language;

    g_menu_work->states[STATES_SCREEN] = Ov007MenuState::create(0);
    g_menu_work->states[STATES_STEP] = Ov007MenuState::create(-1);
    g_menu_work->states[STATES_BUTTONS] = Ov007MenuState::create(1);
    g_menu_work->cameras[0] = camera_create();
    g_menu_work->cameras[1] = camera_create();
    g_menu_work->lights[0] = light_create(GX_LIGHTID_0);
    g_menu_work->lights[1] = light_create(GX_LIGHTID_1);
    g_menu_work->touch = touch_create();

    g_menu_work->pad = Ov007Pad::create();
    g_menu_work->tweens[0] = tween_create(&g_menu_work->tween_out[0]);
    g_menu_work->tweens[1] = tween_create(&g_menu_work->tween_out[1]);

    g_menu_work->settings = (Ov007Settings*)menu_mem_alloc(0, sizeof(Ov007Settings));

    OS_GetOwnerInfo(owner_info);
    language = owner_info[0];
    switch (language) {
        case OS_LANGUAGE_JAPANESE:
        case OS_LANGUAGE_ENGLISH:
            g_menu_work->settings->language = MENU_LANGUAGE_ENGLISH;
            break;
        case OS_LANGUAGE_FRENCH:
            g_menu_work->settings->language = MENU_LANGUAGE_FRENCH;
            break;
        case OS_LANGUAGE_GERMAN:
            g_menu_work->settings->language = MENU_LANGUAGE_GERMAN;
            break;
        case OS_LANGUAGE_ITALIAN:
            g_menu_work->settings->language = MENU_LANGUAGE_ITALIAN;
            break;
        case OS_LANGUAGE_SPANISH:
            g_menu_work->settings->language = MENU_LANGUAGE_SPANISH;
            break;
        default:
            g_menu_work->settings->language = MENU_LANGUAGE_DEFAULT;
            break;
    }
    g_menu_work->model_ready = 0;
}
