#include "Ov007OamNode.h"
#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"

Ov007OamList *Ov007OamList::Create(void) {
    Ov007OamList *list = (Ov007OamList *)MenuMem_Alloc(0, sizeof(Ov007OamList));
    list->Clear();
    return list;
}

#pragma long_calls on
void OamList_Free(void *block) {
    MenuMem_Free(block);
}
#pragma long_calls off

void Ov007OamList::Clear() {
    tail = 0;
    head = tail;
}
