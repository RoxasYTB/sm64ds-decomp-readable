#include "base_types.h"
#include "msl/msl_string.h"
#include "engine/model/model_file.h"
#include "nitro/os/os_cpu_mode.h"

extern "C" {
int bmd_find_texture(const BMDFile *tbl, const char *name) {
    u32 count = tbl->num_textures;
    u32 i = 0;
    if (i < count) {
        BMDTexture *entry = tbl->textures;
        do {
            if (strcmp(entry->name, name) == 0)
                return i;
            i++;
            entry++;
        } while (i < tbl->num_textures);
    }
    OS_Terminate();
    return -1;
}
}
