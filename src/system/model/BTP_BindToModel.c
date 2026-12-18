#include "types.h"
#include "BMD_File.h"
#include "private/BTP_File.h"

int BMD_FindTexture(const struct BMD_File *model, const char *name);
int BMD_FindPalette(const struct BMD_File *model, const char *name);
int BMD_FindMaterial(const void *model, const char *name);

/* dExtAnmTexPat_c::Prepare's body (see dExtAnmTexPat_c.h): resolve the
   texture-pattern file's three name tables against the BMD, the first
   to texture indices (BMD_FindTexture), the second to palette indices
   (BMD_FindPalette) and the third to material indices (BMD_FindMaterial). */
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
