//cpp

extern int gDataMagicWord[];
/* Overwrites the data section's magic word (initially 0x98765432) with
 * 0x12345678. Called once at scene init, right after the MenuMem hooks are
 * set; nothing reads the word. */
void Menu_StampDataMagic(void) {
    gDataMagicWord[0] = 0x12345678;
}
