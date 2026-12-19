#ifndef PARTICLE__ELEMENT_H
#define PARTICLE__ELEMENT_H

#include "base_types.h"

namespace ParticleFx {
struct ElementData {
    ElementData* next;
    ElementData* prev;
    FxVec3 base_position;
    FxVec3 offset;
    FxVec3 velocity;
    u16 lifetime;
    u16 age;
};

typedef char ElementSizeMustBe0x30[sizeof(ElementData) == 0x30 ? 1 : -1];
}

#endif
