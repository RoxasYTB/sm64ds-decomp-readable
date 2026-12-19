#include "engine/list/linked_list.h"

int linked_list_push_back(LinkedList* l, LinkedListNode* count)
{
    LinkedListNode* old;
    if (count != 0) {
        old = l->tail;
        if (old != 0) {
            old->next = count;
            count->prev = l->tail;
        } else {
            l->head = count;
        }
        l->tail = count;
    } else {
        return 0;
    }
    return 1;
}
