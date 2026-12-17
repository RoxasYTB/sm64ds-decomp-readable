#include "Ov007BinFile.h"

/* Indexes a Nitro binary file: records its header and each block's header
 * and data pointer in f. */
void BinFile_Index(Ov007BinFile *f, int file) {
    Ov007BinFileHeader *base;
    int i;

    f->header = (Ov007BinFileHeader *)file;
    base = f->header;
    file += sizeof(*base);
    for (i = 0; i < base->dataBlocks; i++) {
        Ov007BinBlockHeader *q;
        f->blocks[i] = (Ov007BinBlockHeader *)file;
        q = f->blocks[i];
        f->blockData[i] = (void *)(file + sizeof(*q));
        file += q->size;
    }
}
