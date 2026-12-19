#include "nitro/fs/fs_internal_views.h"

void FSi_CutFromList(FSFile *elem) {
    FSFile *prev = elem->link.prev;
    FSFile *next = elem->link.next;
    if (prev)
        prev->link.next = next;
    if (next)
        next->link.prev = prev;
    elem->link.next = elem->link.prev = 0;
}
