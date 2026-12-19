#ifndef PARTICLE__ELEMENT_H
#define PARTICLE__ELEMENT_H

#include "base_types.h"

namespace Particle {
struct Element {
    Element *next;
    Element *prev;
    Vector3 basePosition;
    Vector3 offset;
    Vector3 velocity;
    u16 lifetime;
    u16 age;
};

typedef char Element_size_must_be_0x30[
    sizeof(Element) == 0x30 ? 1 : -1];
}

#endif
