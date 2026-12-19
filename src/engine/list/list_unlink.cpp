#include "engine/list/linked_list.h"

int linked_list_remove(LinkedList* l, LinkedListNode* n)
{
    if (n != 0) {
        if (n->prev != 0) {
            n->prev->next = n->next;
        } else {
            if (n == l->head)
                l->head = n->next;
        }
        if (n->next != 0) {
            n->next->prev = n->prev;
        } else {
            if (n == l->tail)
                l->tail = n->prev;
        }
        n->prev = 0;
        n->next = 0;
    } else {
        return 0;
    }
    return 1;
}
