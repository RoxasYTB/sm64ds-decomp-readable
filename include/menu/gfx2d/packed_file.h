#ifndef OV007_BIN_FILE_H
#define OV007_BIN_FILE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MenuBinFileHeader {
    char pad_00[0xe];
    unsigned short data_blocks;
} MenuBinFileHeader;

typedef struct MenuBinBlockHeader {
    unsigned int kind;
    unsigned int size;
} MenuBinBlockHeader;

typedef struct MenuBinFile {
    MenuBinFileHeader* header;
    MenuBinBlockHeader* blocks[16];
    void* block_data[16];
} MenuBinFile;

typedef char Ov007BinFileSizeMustBe0x84[sizeof(MenuBinFile) == 0x84 ? 1 : -1];

void bin_file_index(MenuBinFile* bin_file, int file);

#ifdef __cplusplus
}
#endif

#endif
