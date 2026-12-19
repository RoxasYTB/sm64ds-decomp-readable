#ifndef SYSTEM_LIST_H
#define SYSTEM_LIST_H

#include "base_types.h"

typedef struct LinkedListNode {
    struct LinkedListNode *prev;
    struct LinkedListNode *next;
} LinkedListNode;

typedef struct LinkedList {
    LinkedListNode *head;
    LinkedListNode *tail;
} LinkedList;

#ifdef __cplusplus
extern "C" {
#endif

int linked_list_push_front(LinkedList *, LinkedListNode *);
int linked_list_push_back(LinkedList *, LinkedListNode *);
int linked_list_insert_after(LinkedList *, LinkedListNode *, LinkedListNode *);
int linked_list_remove(LinkedList *, LinkedListNode *);

#ifdef __cplusplus
}
#endif

#endif
