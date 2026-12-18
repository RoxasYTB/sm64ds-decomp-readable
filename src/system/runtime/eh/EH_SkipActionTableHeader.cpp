unsigned char *ReadUnsignedVarInt(unsigned char *p, int *out);

/* EH runtime: skip the header of an exception action table and return the
   first range record. The header is a flag byte, one more byte, then an
   unsigned varint (ReadUnsignedVarInt), and a second varint when flag 0x40 is
   set. EH_FindActionTable calls it before walking the range records. */
unsigned char *EH_SkipActionTableHeader(unsigned char *p) {
    int skipped;
    unsigned char flags = *p;
    p += 2;
    p = ReadUnsignedVarInt(p, &skipped);
    if (flags & 0x40) {
        p = ReadUnsignedVarInt(p, &skipped);
    }
    return p;
}
