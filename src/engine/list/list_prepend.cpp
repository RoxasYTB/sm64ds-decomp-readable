#include "engine/list/linked_list.h"

int linked_list_push_front(LinkedList* l, LinkedListNode* count)
{
    LinkedListNode* old;
    if (count != 0) {
        old = l->head;
        if (old != 0) {
            old->prev = count;
            count->next = l->head;
        } else {
            l->tail = count;
        }
        l->head = count;
    } else {
        return 0;
    }
    return 1;
}
