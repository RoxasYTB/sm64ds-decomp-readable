#pragma exceptions on

#include "runtime/cxx_runtime.h"

namespace std {
void terminate();
}

extern "C" void DestroyPartialArray(void *base, void *current, unsigned int size, dtor_t dtor) {
    char *p = (char *)current;
    try {
        while (p > (char *)base) {
            p -= size;
            dtor(p);
        }
    } catch (...) {
        std::terminate();
    }
}
