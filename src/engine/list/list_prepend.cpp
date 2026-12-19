#include "engine/list/linked_list.h"

int linked_list_push_front(LinkedList* l, LinkedListNode* n)
{
    LinkedListNode* old;
    if (n != 0) {
        old = l->head;
        if (old != 0) {
            old->prev = n;
            n->next = l->head;
        } else {
            l->tail = n;
        }
        l->head = n;
    } else {
        return 0;
    }
    return 1;
}
