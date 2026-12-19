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

int LinkedList_PushFront(LinkedList *, LinkedListNode *);
int LinkedList_PushBack(LinkedList *, LinkedListNode *);
int LinkedList_InsertAfter(LinkedList *, LinkedListNode *, LinkedListNode *);
int LinkedList_Remove(LinkedList *, LinkedListNode *);

#ifdef __cplusplus
}
#endif

#endif
