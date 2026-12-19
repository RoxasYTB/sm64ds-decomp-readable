#pragma exceptions on

#include "runtime/cxx_runtime.h"

extern "C" void DestroyPartialArray(void *base, void *current, unsigned int size, dtor_t dtor);

extern "C" void __cxa_vec_ctor(void *base, unsigned int n, unsigned int elem_size,
                               void (*ctor)(void *), void (*dtor)(void *)) {
    if (ctor) {
        if (dtor) {
            char *p = (char *)base;
            try {
                if (n) {
                    do {
                        ctor(p);
                        p += elem_size;
                    } while (--n);
                }
            } catch (...) {
                DestroyPartialArray(base, p, elem_size, dtor);
                throw;
            }
        } else {
            char *p = (char *)base;
            if (n) {
                do {
                    ctor(p);
                    p += elem_size;
                } while (--n);
            }
        }
    }
}
