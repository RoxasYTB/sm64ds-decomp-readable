#include "engine/task/background_job.h"
#include "engine/heap/memory_api.h"
#include "audio/sound_player.h"
#include "nitro/fs/fs_archives.h"
#include "nitro/mb/mb_api.h"

extern void start_link(void);
extern "C" {
extern void init_file_system(void);
}

extern void init_sound(void);
extern "C" {
extern int get_sound_mode(void);
extern void set_sound_mode(int mode);
}

extern "C" u32 FS_TryLoadTable(void* p_mem, u32 size);
extern "C" {
extern void load_overlay(int id);
extern void initialize_asset_handle_table(void);
extern void unload_overlay(int id);
}

extern "C" void load_font(unsigned char id);

extern int OVERLAY_0_ID;
extern int OVERLAY_1_ID;
extern char s_rom_archive_name[];

extern "C" void run_boot_job(int unused)
{
    int is_child = MB_IsMultiBootChild();
    void* ptr;
    if (is_child) {
        start_link();
        init_file_system();
        init_sound();
        set_sound_mode(get_sound_mode());
    }
    ptr = 0;
    if (!is_child) {
        int size = FS_TryLoadTable(0, 0);
        ptr = Memory::allocate(size);
        FS_TryLoadTable(ptr, size);
    }
    load_overlay((int)&OVERLAY_0_ID);
    initialize_asset_handle_table();
    unload_overlay((int)&OVERLAY_0_ID);
    if (ptr != 0) {
        FS_UnloadArchiveTables(FS_FindArchive(s_rom_archive_name, 3));
        Memory::deallocate(ptr);
    }
    load_overlay((int)&OVERLAY_1_ID);
    if (is_child) {
        Audio::load_group_and_set_bank(0x2f, 0x36);
    } else {
        Audio::load_initial_group(0);
    }
    if (!is_child) {
        load_font(0);
    }
}
