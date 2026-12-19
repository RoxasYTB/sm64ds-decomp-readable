#include "engine/model/model_texture_pattern.h"

#define REBASE(type, p) ((type *)((char *)(p) + base))

void dExtAnmTexPat_c::UpdateFileOffsets(BTP_File &file) {
    int base = (int)&file;
    int i = 0;
    if (file.texRecords)
        file.texRecords = REBASE(BTPNameRecord, file.texRecords);
    {
        BTPNameRecord *p = file.texRecords;
        while (i < file.numTexRecords) {
            if (p->name)
                p->name = REBASE(char, p->name);
            i++;
            p++;
        }
    }
    if (file.palRecords)
        file.palRecords = REBASE(BTPNameRecord, file.palRecords);
    {
        BTPNameRecord *q = file.palRecords;
        int j = 0;
        while (j < file.numPalRecords) {
            if (q->name)
                q->name = REBASE(char, q->name);
            j++;
            q++;
        }
    }
    if (file.keyFrames)
        file.keyFrames = REBASE(u16, file.keyFrames);
    if (file.keyTexIndices)
        file.keyTexIndices = REBASE(u16, file.keyTexIndices);
    if (file.keyPalIndices)
        file.keyPalIndices = REBASE(u16, file.keyPalIndices);
    if (file.seqRecords)
        file.seqRecords = REBASE(BTPSeqRecord, file.seqRecords);
    {
        BTPSeqRecord *r = file.seqRecords;
        int k = 0;
        while (k < file.numSeqRecords) {
            if (r->name)
                r->name = REBASE(char, r->name);
            k++;
            r++;
        }
    }
}
