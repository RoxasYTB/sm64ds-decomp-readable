//cpp
#include "Ov007MenuState.h"
#include "Ov007MenuMem.h"

extern void MenuState_Init(Ov007MenuState *state, int initialState);

/* Allocates a state record that enters initialState on its first update. */
extern "C" void *MenuState_Create(int initialState) {
    Ov007MenuState *state = (Ov007MenuState *)MenuMem_Alloc(0, sizeof(Ov007MenuState));
    MenuState_Init(state, initialState);
    return state;
}
