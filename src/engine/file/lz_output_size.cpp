#include "engine/file/file_system.h"

unsigned get_lz_decompressed_size(const void *p) {
    return *(const unsigned *)p >> 8;
}
