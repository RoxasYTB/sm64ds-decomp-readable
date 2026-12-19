#include "Ov007OamNode.h"

void OamList_Append(Ov007OamList *list, Ov007OamNode *node) {
    if (list->head == 0) {
        list->tail = node;
        list->head = list->tail;
    } else {
        node->prev = list->tail;
        list->tail->next = node;
        list->tail = node;
    }
}
