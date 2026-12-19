#include "Ov007BgLayer.h"
#include "dsmt/g2d.h"

void Ov007BgList::Append(Ov007BgLayer *layer) {
    if (head == 0) {
        tail = layer;
        head = tail;
    } else {
        layer->prev = tail;
        tail->next = layer;
        tail = layer;
    }
}
