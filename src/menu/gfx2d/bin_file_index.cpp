#include "menu/gfx2d/packed_file.h"

void BinFile_Index(Ov007BinFile *binFile, int file) {
    Ov007BinFileHeader *base;
    int i;

    binFile->header = (Ov007BinFileHeader *)file;
    base = binFile->header;
    file += sizeof(*base);
    for (i = 0; i < base->dataBlocks; i++) {
        Ov007BinBlockHeader *binBlockHeader;
        binFile->blocks[i] = (Ov007BinBlockHeader *)file;
        binBlockHeader = binFile->blocks[i];
        binFile->blockData[i] = (void *)(file + sizeof(*binBlockHeader));
        file += binBlockHeader->size;
    }
}
