#ifndef PRIVATE_ROM_HEADER_VIEW_H
#define PRIVATE_ROM_HEADER_VIEW_H

typedef struct RomStaticArea {
    unsigned int ram_address;
    unsigned int size;
} RomStaticArea;

typedef struct RomHeaderImage {
    unsigned char pad_00[0x20];
    unsigned int main_rom_offset;
    unsigned int main_entry_address;
    RomStaticArea main;
    unsigned int sub_rom_offset;
    unsigned int sub_entry_address;
    RomStaticArea sub;
    unsigned char pad_40[0x80 - 0x40];
    unsigned int own_size;
    unsigned char pad_84[0x160 - 0x84];
} RomHeaderImage;

typedef char RomHeaderImageSizeMustBe0x160[sizeof(RomHeaderImage) == 0x160 ? 1 : -1];

#endif
