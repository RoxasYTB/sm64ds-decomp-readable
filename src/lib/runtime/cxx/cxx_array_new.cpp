#pragma exceptions on

#include "runtime/cxx_runtime.h"

#define CXA_COOKIE_WITH_ELEM_SIZE 8

extern "C" void DestroyPartialArray(void *base, void *current, unsigned int size, dtor_t dtor);

extern "C" void *__cxa_vec_new(unsigned int n, unsigned int elem_size, unsigned int cookie_size,
                               ctor_t ctor, dtor_t dtor) {
    char *block = (char *)::operator new[](n * elem_size + cookie_size);
    if (!block) {
        return 0;
    }
    if (cookie_size) {
        char *base = block + cookie_size;
        ((unsigned int *)base)[-1] = n;
        if (cookie_size >= CXA_COOKIE_WITH_ELEM_SIZE) {
            ((unsigned int *)base)[-2] = elem_size;
        }
    }
    if (ctor) {
        char *base = block + cookie_size;
        char *p = base;
        try {
            if (n) {
                do {
                    ctor(p);
                    p += elem_size;
                } while (--n);
            }
        } catch (...) {
            if (dtor) {
                DestroyPartialArray(base, p, elem_size, dtor);
            }
            ::operator delete[](block);
            throw;
        }
    }
    return block + cookie_size;
}
