#include "types.h"
#include "BMD_File.h"
#include "private/BMA_File.h"

int BMD_FindMaterial(const void *model, const char *name);

/* dExtAnmMaterial_c::Prepare's body (see dExtAnmMaterial_c.h): give each
   of the material-animation file's material records the index of the
   BMD material its name names (BMD_FindMaterial). */
void BMA_BindToModel(struct BMD_File *model, BMA_File *file) {
    int i = 0;
    BMAMaterialRecord *rec = file->materialRecords;
    while (i < file->numMaterialRecords) {
        rec->materialId = BMD_FindMaterial(model, rec->name);
        i++;
        rec++;
    }
}
