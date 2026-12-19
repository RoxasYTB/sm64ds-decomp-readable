//cpp

#define DATA_MAGIC_STAMPED 0x12345678 /* the data section's magic word is 0x98765432 until this runs */

extern int gDataMagicWord[];
/* Overwrites the data section's magic word (initially 0x98765432) with
 * 0x12345678. Called once at scene init, right after the MenuMem hooks are
 * set; nothing reads the word. */
void Menu_StampDataMagic(void) {
    gDataMagicWord[0] = DATA_MAGIC_STAMPED;
}
