#include "types.h"
#include "BMD_File.h"
#include "private/BTA_File.h"

int BMD_FindMaterial(const void *model, const char *name);

void BTA_BindToModel(struct BMD_File *model, BTA_File *file) {
    int i;
    for (i = 0; i < file->numMaterialRecords; i++) {
        BTAMaterialRecord *rec = &file->materialRecords[i];
        rec->materialId = BMD_FindMaterial(model, rec->name);
    }
}
