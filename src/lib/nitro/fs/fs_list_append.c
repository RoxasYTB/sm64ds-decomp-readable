#include "nitro/fs/fs_internal_views.h"

void FSi_AppendToList(FSFile* appended, FSFile* list)
{
    FSFile* prev = appended->link.prev;
    FSFile* next = appended->link.next;

    if (prev != 0)
        prev->link.next = next;
    if (next != 0)
        next->link.prev = prev;
    while (list->link.next != 0)
        list = list->link.next;
    list->link.next = appended;
    appended->link.prev = list;
    appended->link.next = 0;
}
