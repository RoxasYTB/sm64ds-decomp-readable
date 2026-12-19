#pragma exceptions on

#include "runtime/cxx_runtime.h"

namespace std {
void terminate();
}

extern "C" void DestroyArrayElements(void* block, unsigned int count, unsigned int byte_size, dtor_t dtor)
{
    if (dtor) {
        char* cursor = (char*)block + count * byte_size;
        try {
            if (count) {
                do {
                    cursor -= byte_size;
                    dtor(cursor);
                } while (--count);
            }
        } catch (...) {
            try {
                if (--count) {
                    do {
                        cursor -= byte_size;
                        dtor(cursor);
                    } while (--count);
                }
            } catch (...) {
                std::terminate();
            }
            throw;
        }
    }
}
