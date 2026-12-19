#include "types.h"
#include "BMD_File.h"
#include "private/BTP_File.h"

void BTP_BindToModel(struct BMD_File *model, BTP_File *file) {
    int i;
    BTPNameRecord *rec;

    rec = file->texRecords;
    for (i = 0; i < file->numTexRecords; i++, rec++) {
        rec->resourceId = BMD_FindTexture(model, rec->name);
    }
    rec = file->palRecords;
    for (i = 0; i < file->numPalRecords; i++, rec++) {
        rec->resourceId = BMD_FindPalette(model, rec->name);
    }
    for (i = 0; i < file->numSeqRecords; i++) {
        file->seqRecords[i].materialId = BMD_FindMaterial(model, file->seqRecords[i].name);
    }
}
