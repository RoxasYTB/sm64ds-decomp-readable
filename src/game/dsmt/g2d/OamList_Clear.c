#include "Ov007OamNode.h"
#include "Ov007MenuMem.h"

extern void OamList_Clear(Ov007OamList *list);

Ov007OamList *OamList_Create(void) {
    Ov007OamList *list = MenuMem_Alloc(0, sizeof(Ov007OamList));
    OamList_Clear(list);
    return list;
}

#pragma long_calls on
void OamList_Free(void *block) {
    MenuMem_Free(block);
}
#pragma long_calls off

void OamList_Clear(Ov007OamList *list) {
    list->tail = 0;
    list->head = list->tail;
}
