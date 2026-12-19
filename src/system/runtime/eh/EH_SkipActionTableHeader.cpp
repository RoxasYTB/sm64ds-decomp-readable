#define EH_TABLE_HEADER_SKIP   2
#define EH_TABLE_FLAG_VARINT_2 0x40
unsigned char *ReadUnsignedVarInt(unsigned char *p, int *out);

unsigned char *EH_SkipActionTableHeader(unsigned char *p) {
    int skipped;
    unsigned char flags = *p;
    p += EH_TABLE_HEADER_SKIP;
    p = ReadUnsignedVarInt(p, &skipped);
    if (flags & EH_TABLE_FLAG_VARINT_2) {
        p = ReadUnsignedVarInt(p, &skipped);
    }
    return p;
}
