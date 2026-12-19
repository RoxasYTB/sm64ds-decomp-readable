#include "base_types.h"
#include "msl/msl_string.h"
#include "engine/model/model_file.h"
#include "nitro/os/os_cpu_mode.h"

extern "C" {
int BMD_FindTexture(const BMD_File *tbl, const char *name) {
    u32 count = tbl->numTextures;
    u32 i = 0;
    if (i < count) {
        BMD_Texture *entry = tbl->textures;
        do {
            if (strcmp(entry->name, name) == 0)
                return i;
            i++;
            entry++;
        } while (i < tbl->numTextures);
    }
    OS_Terminate();
    return -1;
}
}
