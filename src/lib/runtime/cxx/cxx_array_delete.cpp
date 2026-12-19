#include "runtime/cxx_runtime.h"

extern "C" void DestroyArrayElements(void *block, unsigned int n, unsigned int size, dtor_t dtor);

extern "C" void __cxa_vec_delete(void *a, int b, int c, void (*d)(void *)) {
    if (a == 0)
        return;
    if (d != 0)
        DestroyArrayElements(a, ((int *)a)[-1], b, d);
    ::operator delete[]((char *)a - c);
}
