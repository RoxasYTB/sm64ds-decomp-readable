#include "engine/list/linked_list.h"

int linked_list_push_back(LinkedList* l, LinkedListNode* n)
{
    LinkedListNode* old;
    if (n != 0) {
        old = l->tail;
        if (old != 0) {
            old->next = n;
            n->prev = l->tail;
        } else {
            l->head = n;
        }
        l->tail = n;
    } else {
        return 0;
    }
    return 1;
}
