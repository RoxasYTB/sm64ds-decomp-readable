#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007Touch.h"
#include "Ov007Work.h"
#include "menu_sound_ids.h"
#include "Ov007Settings.h"
#include "Ov007LayerSlot.h"
#include "Ov007Pad.h"

extern void BgLayer_Scroll(struct Ov007BgLayer *layer, int x, int y, u16 tile);
extern void MessageWindow_Open(int kind);
extern void Title_StartModelAnim(int anim, int startFrame, int fadeFrames);
extern void InputLock_Set(int i);
extern int MessageWindow_IsShown(void);
extern int MenuSound_Play(int a);
extern void MessageWindow_Close(void);
extern int MessageWindow_IsOpen(void);
extern void Menu_Choose(int choice);

/* TITLE_DIALOG, the save-error dialog: opens the message window picked by
 * dialogKind. Once it is shown, any new key press or a fresh tap answers it:
 * a failed file read (only on the way to the file select) erases the files
 * not in use, a failed minigame read writes the minigame data afresh. When
 * the window has closed, the pending choice is replayed. */
void Title_UpdateDialog(void) {
    if (gMenuWork->states[STATES_STEP]->stateTicks == 0) {
        BgLayer_Scroll(gMenuWork->layerSlots[LAYER_SLOT_MAIN_TEXT]->layer, 0, 0, 0);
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
            if ((pad->keys & ~pad->prevKeys) == 0) { /* no key newly pressed */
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
