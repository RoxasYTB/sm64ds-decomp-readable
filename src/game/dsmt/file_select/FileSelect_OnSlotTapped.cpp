#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "dsmt/file_select.h"
#include "dsmt/menu.h"

void FileSelect_OnSlotTapped(int slot){
    Ov007Work *work = gMenuWork;
    switch (work->states[STATES_STEP]->currentState) {
    case FILE_ACTION_BUTTONS:
        Menu_Choose(slot + MENU_CHOICE_FILE_A);
        break;
    case FILE_RECORDS_PICK:
        work->selectedSlot = slot;
        break;
    case FILE_RECORDS_WAIT:
        work->targetSlot = slot;
        break;
    case FILE_COPY_PICK: {
        int source = work->selectedSlot;
        if (source == -1) {
            work->selectedSlot = slot;
            return;
        }
        if (slot == source)
            work->selectedSlot = -1;
        else
            work->targetSlot = slot;
    }
    break;
  case FILE_ERASE_PICK:
      if (work->selectedSlot == -1)
          work->selectedSlot = slot;
      break;
  }
}
