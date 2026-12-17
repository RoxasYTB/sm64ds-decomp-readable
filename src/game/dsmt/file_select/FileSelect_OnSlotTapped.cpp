//cpp
#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern "C" void Menu_Choose(int);

/* File slot `arg` was tapped. By the file select's states[1] state: in 0
 * it hands arg + 3 to Menu_Choose; in 3 it becomes the selected
 * slot, in 2 the target; in 7 the first tap selects, tapping the selection
 * again clears it and any other slot becomes the target; in 9 it selects
 * only when nothing is. */
void FileSelect_OnSlotTapped(int arg){
    Ov007Work *w = gMenuWork;
    switch (w->states[1]->currentState) {
    case 0:
        Menu_Choose(arg + 3);
        break;
    case 3:
        w->selectedSlot = arg;
        break;
    case 2:
        w->targetSlot = arg;
        break;
    case 7: {
        int v = w->selectedSlot;
        if (v == -1) {
            w->selectedSlot = arg;
            return;
        }
        if (arg == v)
            w->selectedSlot = -1;
        else
            w->targetSlot = arg;
    }
    break;
  case 9:
      if (w->selectedSlot == -1)
          w->selectedSlot = arg;
      break;
  }
}
