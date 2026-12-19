#include "menu/gfx2d/packed_file.h"

void bin_file_index(Ov007BinFile *bin_file, int file) {
    Ov007BinFileHeader *base;
    int i;

    bin_file->header = (Ov007BinFileHeader *)file;
    base = bin_file->header;
    file += sizeof(*base);
    for (i = 0; i < base->data_blocks; i++) {
        Ov007BinBlockHeader *bin_block_header;
        bin_file->blocks[i] = (Ov007BinBlockHeader *)file;
        bin_block_header = bin_file->blocks[i];
        bin_file->block_data[i] = (void *)(file + sizeof(*bin_block_header));
        file += bin_block_header->size;
    }
}
