#ifndef OV007_BIN_FILE_H
#define OV007_BIN_FILE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Ov007BinFileHeader {
    char pad_00[0xe];
    unsigned short data_blocks;
} Ov007BinFileHeader;

typedef struct Ov007BinBlockHeader {
    unsigned int kind;
    unsigned int size;
} Ov007BinBlockHeader;

typedef struct Ov007BinFile {
    Ov007BinFileHeader *header;
    Ov007BinBlockHeader *blocks[16];
    void *block_data[16];
} Ov007BinFile;

typedef char Ov007BinFileSizeMustBe0x84[sizeof(Ov007BinFile) == 0x84 ? 1 : -1];

void bin_file_index(Ov007BinFile *bin_file, int file);

#ifdef __cplusplus
}
#endif

#endif
