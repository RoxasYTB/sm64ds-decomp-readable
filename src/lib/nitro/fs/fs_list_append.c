#include "nitro/fs/fs_internal_views.h"

void FSi_AppendToList(FSFile *elem, FSFile *list) {
    FSFile *prev = elem->link.prev;
    FSFile *next = elem->link.next;

    if (prev != 0)
        prev->link.next = next;
    if (next != 0)
        next->link.prev = prev;
    while (list->link.next != 0)
        list = list->link.next;
    list->link.next = elem;
    elem->link.prev = list;
    elem->link.next = 0;
}
