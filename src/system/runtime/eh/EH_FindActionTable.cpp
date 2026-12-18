#include "MWCPlusLib.h"

extern int EH_GetIndexTableBounds(ActionIterator *info, int pc);
extern struct EHIndexEntry *EH_SearchIndexTable(struct EHIndexEntry *base, int count, unsigned int key);
extern unsigned char *EH_SkipActionTableHeader(unsigned char *p);
extern unsigned char *ReadUnsignedVarInt(unsigned char *p, int *out);

/* EH runtime: find the action table that covers the code address pc. The
   index entries {start, size with an inline flag in bit 0, table} are
   searched with EH_SearchIndexTable. The table is stored inline in the entry
   when bit 0 is set, otherwise it is a pointer. After the header
   (EH_SkipActionTableHeader) come {gap, length, action offset} varint records. The
   record covering pc sets info->mAction to the table plus its action
   offset; the table and action pointers stay 0 when nothing covers it. */
void EH_FindActionTable(int pc, ActionIterator *info) {
    struct EHIndexEntry *e;
    unsigned char *p;
    int gap, length, actionOffset;
    unsigned int end;
    unsigned int acc;
    unsigned int tmp;

    info->mActionTable = 0;
    info->mAction = 0;
    if (!EH_GetIndexTableBounds(info, pc))
        return;
    e = EH_SearchIndexTable(info->indexBegin, info->indexEnd - info->indexBegin, pc);
    if (!e)
        return;
    if (e->sizeFlags & 1)
        info->mActionTable = (unsigned char *)&e->table;
    else
        info->mActionTable = (unsigned char *)e->table;
    info->mFuncStart = e->start;
    end = pc - e->start;
    p = EH_SkipActionTableHeader(info->mActionTable);
    acc = 0;
    do {
        p = ReadUnsignedVarInt(p, &gap);
        if (gap == 0)
            return;
        p = ReadUnsignedVarInt(p, &length);
        p = ReadUnsignedVarInt(p, &actionOffset);
        tmp = acc + (unsigned int)gap;
        if (end < tmp)
            return;
        acc = tmp + (unsigned int)length;
    } while (end > acc);
    info->mAction = info->mActionTable + actionOffset;
}
