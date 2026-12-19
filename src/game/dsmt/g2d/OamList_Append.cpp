#include "Ov007OamNode.h"
#include "dsmt/g2d.h"

void Ov007OamList::Append(Ov007OamNode *node) {
    if (head == 0) {
        tail = node;
        head = tail;
    } else {
        node->prev = tail;
        tail->next = node;
        tail = node;
    }
}
