#include "Ov007Model.h"
#include "dExtModel_c.h"
#include "BMD_File.h"

#define MATERIAL_LIGHT_MASK 15 /* the four light-enable bits of a material's flags */

/* Sets the light-enable bits (low four of each material's flags) on every
 * material. */
void Model_SetLightMask(Ov007Model *self, unsigned int lights) {
    int i;
    struct ModelComponents *m = self->model;
    int n = m->modelFile->numMaterials;
    for (i = 0; i < n; i++) {
        u32 *flags = &m->materials[i].flags;
        *flags = (*flags & ~MATERIAL_LIGHT_MASK) | lights;
    }
}
