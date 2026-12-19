#include "nnsys/spl/spl_private.h"

void SPLList_PushFront(SPLList *list, SPLNode *node) {
    SPLNode *old = list->head;
    if (old == 0) {
        list->head = node;
        node->prev = node->next = 0;
    } else {
        node->next = old;
        node->prev = 0;
        list->head->prev = node;
        list->head = node;
    }
    list->count++;
}

SPLNode *SPLList_PopFront(SPLList *list) {
    SPLNode *popped = 0;
    SPLNode *head = list->head;
    if (head != 0) {
        popped = head;
        list->head = head->next;
        if (list->head != 0) {
            head->next->prev = 0;
        }
        list->count--;
    }
    return popped;
}

SPLNode *SPLList_Erase(SPLList *l, SPLNode *n) {
    if (n->next == 0) {
        if (l->head == n)
            l->head = 0;
        else
            n->prev->next = 0;
    } else {
        if (l->head == n) {
            l->head = n->next;
            l->head->prev = 0;
        } else {
            n->next->prev = n->prev;
            n->prev->next = n->next;
        }
    }
    l->count--;
    return n;
}
