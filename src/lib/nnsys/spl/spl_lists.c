#include "nnsys/spl/spl_private.h"

void spl_list_push_front(SplList* list, SplNode* item)
{
    SplNode* old = list->head;
    if (old == 0) {
        list->head = item;
        item->prev = item->next = 0;
    } else {
        item->next = old;
        item->prev = 0;
        list->head->prev = item;
        list->head = item;
    }
    list->count++;
}

SplNode* spl_list_pop_front(SplList* list)
{
    SplNode* popped_node = 0;
    SplNode* head = list->head;
    if (head != 0) {
        popped_node = head;
        list->head = head->next;
        if (list->head != 0) {
            head->next->prev = 0;
        }
        list->count--;
    }
    return popped_node;
}

SplNode* spl_list_erase(SplList* l, SplNode* num_items)
{
    if (num_items->next == 0) {
        if (l->head == num_items)
            l->head = 0;
        else
            num_items->prev->next = 0;
    } else {
        if (l->head == num_items) {
            l->head = num_items->next;
            l->head->prev = 0;
        } else {
            num_items->next->prev = num_items->prev;
            num_items->prev->next = num_items->next;
        }
    }
    l->count--;
    return num_items;
}
