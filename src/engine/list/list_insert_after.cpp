#include "engine/list/linked_list.h"

int LinkedList_InsertAfter(LinkedList *l, LinkedListNode *p, LinkedListNode *n) {
    LinkedListNode *t;
    if (n == 0)
        return LinkedList_PushFront(l, p);
    if (p != 0) {
        p->next = n->next;
        p->prev = n;
        n->next = p;
        t = p->next;
        if (t != 0)
            t->prev = p;
        else
            l->tail = p;
    } else {
        return 0;
    }
    return 1;
}
