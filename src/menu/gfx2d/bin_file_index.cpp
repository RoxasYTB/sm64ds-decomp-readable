#include "menu/gfx2d/packed_file.h"

void bin_file_index(MenuBinFile* bin_file, int file)
{
    MenuBinFileHeader* base;
    int i;

    bin_file->header = (MenuBinFileHeader*)file;
    base = bin_file->header;
    file += sizeof(*base);
    for (i = 0; i < base->data_blocks; i++) {
        MenuBinBlockHeader* bin_block_header;
        bin_file->blocks[i] = (MenuBinBlockHeader*)file;
        bin_block_header = bin_file->blocks[i];
        bin_file->block_data[i] = (void*)(file + sizeof(*bin_block_header));
        file += bin_block_header->size;
    }
}
