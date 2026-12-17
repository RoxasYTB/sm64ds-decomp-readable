//cpp
// Zeroes `count` eight-byte OAM entries: the display record's main and sub
// OAM shadow buffers (128 entries each, Display_Create).
extern "C" void Oam_ClearEntries(int (*words)[2], unsigned count) {
    for (unsigned i = 0; i < count; i++) {
        words[i][1] = 0;
        words[i][0] = words[i][1];
    }
}
