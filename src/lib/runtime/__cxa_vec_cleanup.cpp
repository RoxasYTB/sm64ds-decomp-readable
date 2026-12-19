#pragma exceptions on

#include "MWCPlusLib.h"

namespace std {
void terminate();
}

extern "C" void __cxa_vec_cleanup(void *block, unsigned int n, unsigned int size,
                                  void (*dtor)(void *)) {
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
            std::terminate();
        }
    }
}
