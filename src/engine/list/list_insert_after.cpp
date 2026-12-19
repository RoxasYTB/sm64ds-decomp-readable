#include "engine/list/linked_list.h"

int linked_list_insert_after(LinkedList* l, LinkedListNode* cursor, LinkedListNode* count)
{
    LinkedListNode* t;
    if (count == 0)
        return linked_list_push_front(l, cursor);
    if (cursor != 0) {
        cursor->next = count->next;
        cursor->prev = count;
        count->next = cursor;
        t = cursor->next;
        if (t != 0)
            t->prev = cursor;
        else
            l->tail = cursor;
    } else {
        return 0;
    }
    return 1;
}
