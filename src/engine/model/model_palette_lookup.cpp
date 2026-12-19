#include "base_types.h"
#include "msl/msl_string.h"
#include "engine/model/model_file.h"
#include "nitro/os/os_cpu_mode.h"

extern "C" {
int bmd_find_palette(const BMDFile *tbl, const char *name) {
    u32 count = tbl->num_palettes;
    u32 i = 0;
    if (i < count) {
        BMDPalette *entries = tbl->palettes;
        do {
            if (strcmp(entries[i].name, name) == 0)
                return i;
            i++;
        } while (i < tbl->num_palettes);
    }
    OS_Terminate();
    return -1;
}
}
