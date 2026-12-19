#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/core/touch_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu_sound_ids.h"
#include "menu/core/settings_screen.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/core/menu_pad.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu_input_lock.h"
#include "menu/core/menu.h"
#include "menu/core/menu_sounds.h"
#include "menu/core/menu_message_window.h"
#include "menu/title/title_screen.h"

void Title_UpdateDialog(void) {
    if (gMenuWork->states[STATES_STEP]->stateTicks == 0) {
        gMenuWork->layerSlots[LAYER_SLOT_MAIN_TEXT]->layer->Scroll(0, 0, 0);
        MessageWindow_Open(gMenuWork->settings->dialogKind);
        Title_StartModelAnim(MENU_MODEL_ANIM_DIALOG, 0, MENU_MODEL_ANIM_FADE_FRAMES);
        InputLock_Set(0);
    }

    switch (gMenuWork->states[STATES_STEP]->stateWork) {
    case 0:
        if (MessageWindow_IsShown() == 0)
            return;
        {
            Ov007Pad *pad = gMenuWork->pad;
            if ((pad->keys & ~pad->prevKeys) == 0) {
                Ov007Touch *touch = gMenuWork->touch;
                if (touch->cur.touch == 0)
                    return;
                if (touch->prev.touch != 0)
                    return;
                if (touch->releasedFrames < 1)
                    return;
            }
        }
        {
            Ov007Settings *settings = gMenuWork->settings;
            int filesFailed = (settings->filesFailed == 1);
            int minigamesFailed = (settings->minigamesFailed == 1);
            MenuSound_Play(MENU_SOUND_COPY_CANCEL);
            if (filesFailed) {
                if (gMenuWork->pendingChoice == MENU_CHOICE_FILE_SELECT) {
                    int failed = gMenuWork->callback(MENU_CMD_ERASE_UNUSED_FILES);
                    gMenuWork->settings->filesFailed = failed;
                }
            }
            if (minigamesFailed) {
                int failed = gMenuWork->callback(MENU_CMD_SAVE_MINIGAME_DATA);
                gMenuWork->settings->minigamesFailed = failed;
            }
            MessageWindow_Close();
            gMenuWork->states[STATES_STEP]->stateWork = 1;
        }
        return;
    case 1:
        if (MessageWindow_IsOpen() != 0)
            return;
        Menu_Choose(gMenuWork->pendingChoice);
        return;
    }
}
