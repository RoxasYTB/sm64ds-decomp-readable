#pragma exceptions on

#include "runtime/cxx_runtime.h"

namespace std {
void terminate();
}

extern "C" void DestroyArrayElements(void *block, unsigned int n, unsigned int size, dtor_t dtor) {
    if (dtor) {
        char *p = (char *)block + n * size;
        try {
            if (n) {
                do {
                    p -= size;
                    dtor(p);
                } while (--n);
            }
        } catch (...) {
            try {
                if (--n) {
                    do {
                        p -= size;
                        dtor(p);
                    } while (--n);
                }
            } catch (...) {
                std::terminate();
            }
            throw;
        }
    }
}
