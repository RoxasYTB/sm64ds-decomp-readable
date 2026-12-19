#include "system/file.h"

unsigned GetLZDecompressedSize(const void *p) {
    return *(const unsigned *)p >> 8;
}
