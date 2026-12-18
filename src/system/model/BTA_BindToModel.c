#include "types.h"
#include "BMD_File.h"
#include "private/BTA_File.h"

int BMD_FindMaterial(const void *model, const char *name);

/* dExtAnmTexSRT_c::Prepare's body (see dExtAnmTexSRT_c.h): give each of
   the texture-SRT file's material records the index of the BMD material
   its name names (BMD_FindMaterial). */
void BTA_BindToModel(struct BMD_File *model, BTA_File *file) {
    int i;
    for (i = 0; i < file->numMaterialRecords; i++) {
        BTAMaterialRecord *rec = &file->materialRecords[i];
        rec->materialId = BMD_FindMaterial(model, rec->name);
    }
}
