#include "runtime/cxx_runtime.h"

extern int EH_GetIndexTableBounds(EhActionIterator* info, int pc);
extern struct EhIndexEntry* EH_SearchIndexTable(struct EhIndexEntry* base, int count, unsigned int key);
extern unsigned char* EH_SkipActionTableHeader(unsigned char* p);
extern unsigned char* ReadUnsignedVarInt(unsigned char* p, int* out);

void EH_FindActionTable(int pc, EhActionIterator* info)
{
    struct EhIndexEntry* e;
    unsigned char* p;
    int gap, length, action_offset;
    unsigned int end;
    unsigned int acc;
    unsigned int range_start;

    info->mActionTable = 0;
    info->m_action = 0;
    if (!EH_GetIndexTableBounds(info, pc))
        return;
    e = EH_SearchIndexTable(info->indexBegin, info->indexEnd - info->indexBegin, pc);
    if (!e)
        return;
    if (e->size_flags & 1)
        info->mActionTable = (unsigned char*)&e->table;
    else
        info->mActionTable = (unsigned char*)e->table;
    info->mFuncStart = e->start;
    end = pc - e->start;
    p = EH_SkipActionTableHeader(info->mActionTable);
    acc = 0;
    do {
        p = ReadUnsignedVarInt(p, &gap);
        if (gap == 0)
            return;
        p = ReadUnsignedVarInt(p, &length);
        p = ReadUnsignedVarInt(p, &action_offset);
        range_start = acc + (unsigned int)gap;
        if (end < range_start)
            return;
        acc = range_start + (unsigned int)length;
    } while (end > acc);
    info->m_action = info->mActionTable + action_offset;
}
