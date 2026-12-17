//cpp
#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern "C" void Menu_Choose(int);

/* File button `slot` was tapped. On the main file select it starts that
 * file; on the record board it picks the board to show (or the next one);
 * while copying the first tap picks the source, a second tap on it drops it
 * and any other picks the target; while erasing it picks the file. */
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
