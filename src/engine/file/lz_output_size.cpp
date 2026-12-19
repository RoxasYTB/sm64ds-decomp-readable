#include "engine/file/file_system.h"

unsigned GetLZDecompressedSize(const void *p) {
    return *(const unsigned *)p >> 8;
}
