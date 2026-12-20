#include "menu/menu_scene.h"
#include "game/actor/profile_ids.h"
#include "game/stage/area_ids.h"
#include "game/actor/spawn_params.h"
#include "base_types.h"
#include "audio/sound_player.h"
#include "engine/save/save_file.h"
#include "engine/heap/heap_core.h"
#include "game/game_decls.h"
#include "engine/file/file_load.h"
#include "engine/link/wireless_session.h"
#include "engine/link/wireless_settings.h"
#include "nitro/spi/spi_touch_panel.h"
#include "engine/heap/memory_api.h"
#include "nitro/gx/gx_display.h"
#include "engine/render/graphics_state.h"
#include "nitro/hw/io_registers.h"
#include "engine/math/calc.h"
#include "menu/core/settings_screen.h"
#include "menu/item/item_state.h"
#include "audio/sound_ids.h"
#include "engine/file/archive_ids.h"

#define DSMT_FILE_2                 2
#define DSMT_SOUND_GROUP            2
#define DSMT_STATUS_SOFT_RESET      1
#define DSMT_STATUS_EXITED          2
#define DSMT_NUM_CHARACTERS         3
#define DSMT_CMD_SOUND_ITEM_0       1
#define DSMT_CMD_SOUND_ITEM_1       2
#define DSMT_CMD_SOUND_ITEM_2       3
#define DSMT_CMD_BACKLIGHT_ON       4
#define DSMT_CMD_BACKLIGHT_OFF      5
#define DSMT_CMD_ERASE_FILE_0       8
#define DSMT_CMD_ERASE_FILE_1       9
#define DSMT_CMD_ERASE_FILE_2       10
#define DSMT_CMD_COPY_FILE_0_TO_1   11
#define DSMT_CMD_COPY_FILE_0_TO_2   12
#define DSMT_CMD_COPY_FILE_1_TO_0   13
#define DSMT_CMD_COPY_FILE_1_TO_2   14
#define DSMT_CMD_COPY_FILE_2_TO_0   15
#define DSMT_CMD_COPY_FILE_2_TO_1   16
#define DSMT_CMD_TITLE_MUSIC        17
#define DSMT_CMD_SELECT_MUSIC       18
#define DSMT_CMD_STOP_MUSIC         19
#define DSMT_CMD_READ_FILES         20
#define DSMT_CMD_READ_MINIGAMES     21
#define DSMT_CMD_ERASE_UNUSED_FILES 22
#define DSMT_CMD_SAVE_MINIGAMES     23

#define DSMT_RESULT_RESTART      2
#define DSMT_RESULT_START_FILE_0 3
#define DSMT_RESULT_START_FILE_1 4
#define DSMT_RESULT_START_FILE_2 5
#define DSMT_RESULT_VS           6
#define DSMT_RESULT_MINIGAMES    7

#define DSMT_MUSIC_DELAY_FRAMES 8

extern "C" {
extern SaveFileData* g_dsmt_save_files;
extern u8 g_dsmt_boot_args_file_used[];
extern u8 g_dsmt_boot_args_highest_unlocked_plus_one[];
extern u8 g_dsmt_boot_args_level1_d_stars[];
extern u8 g_backlight_enabled;
extern MinigameSaveRecord g_minigame_save;
extern u8 g_soft_reset_pending;

extern dGraph_c::callback_c* g_graph_callback;
extern int g_frame_step;
extern int OVERLAY_100_ID;
extern int OVERLAY_102_ID;

void enable3_d_engines();
int get_sound_mode(void);
void set_sound_mode(int mode);
void turn_backlight_on(void);
void turn_backlight_off(void);
}
SaveFileData* dsmt_get_file_buffer(int slot);
void dsmt_set_file_buffers(SaveFileData* files);
int dsmt_set_pending_music(int music_id, unsigned int delay_frames);
void dsmt_update_boot_args(u32 save_slot);
int menu_update(u16 x, u16 y, u16 touch, u16 validity, int keys);
int menu_update_display(void);
int is_star_collected(int course, int star);
void start_minigame_menu(u8 return_to_rec_room);

extern MenuBootArgs g_dsmt_boot_args;
extern MenuMenuHooks s_dsmt_menu_hooks;

dScDSMT_c* d_sc_dsmt_c_class_init(void)
{
    return new dScDSMT_c;
}

void* dsmt_menu_alloc(u32 size)
{
    return Memory::default_heap_ptr->allocate(size);
}

void dsmt_menu_free(void* ptr)
{
    Memory::default_heap_ptr->do_deallocate(ptr);
}

void dsmt_menu_max_alloc_size(void)
{
    Memory::default_heap_ptr->max_allocation_unit_size();
}

#pragma long_calls on
extern "C" void* load_file(int);
void* dsmt_menu_load_file(int sound_file_id)
{
    return load_file(sound_file_id);
}
void dsmt_menu_release_file(void* file)
{
    deallocate(file);
}
#pragma long_calls off

u8 dsmt_menu_callback(s32 command)
{
    u8 failed = 0;

    if (command == DSMT_CMD_SOUND_ITEM_0) {
        set_sound_mode(2);
    } else if (command == DSMT_CMD_SOUND_ITEM_1) {
        set_sound_mode(0);
    } else if (command == DSMT_CMD_SOUND_ITEM_2) {
        set_sound_mode(1);
    } else if (command == DSMT_CMD_BACKLIGHT_ON) {
        turn_backlight_on();
    } else if (command == DSMT_CMD_BACKLIGHT_OFF) {
        turn_backlight_off();
    } else if (command == DSMT_CMD_ERASE_FILE_0) {
        SaveImage::erase_save_file(0, (char*)dsmt_get_file_buffer(0));
        copy_file_save_data(0, dsmt_get_file_buffer(0), -1, &g_save_block.file);
    } else if (command == DSMT_CMD_ERASE_FILE_1) {
        SaveImage::erase_save_file(1, (char*)dsmt_get_file_buffer(1));
        copy_file_save_data(1, dsmt_get_file_buffer(1), -1, &g_save_block.file);
    } else if (command == DSMT_CMD_ERASE_FILE_2) {
        SaveImage::erase_save_file(DSMT_FILE_2, (char*)dsmt_get_file_buffer(DSMT_FILE_2));
        copy_file_save_data(DSMT_FILE_2, dsmt_get_file_buffer(DSMT_FILE_2), -1, &g_save_block.file);
    } else if (command == DSMT_CMD_COPY_FILE_0_TO_1) {
        SaveFileData* file_buffer = dsmt_get_file_buffer(0);
        if (copy_file_save_data(0, file_buffer, 1, dsmt_get_file_buffer(1)) == 0)
            failed = 1;
        copy_file_save_data(1, dsmt_get_file_buffer(1), -1, &g_save_block.file);
    } else if (command == DSMT_CMD_COPY_FILE_0_TO_2) {
        SaveFileData* file_buffer = dsmt_get_file_buffer(0);
        if (copy_file_save_data(0, file_buffer, DSMT_FILE_2, dsmt_get_file_buffer(DSMT_FILE_2)) == 0)
            failed = 1;
        copy_file_save_data(DSMT_FILE_2, dsmt_get_file_buffer(DSMT_FILE_2), -1, &g_save_block.file);
    } else if (command == DSMT_CMD_COPY_FILE_1_TO_0) {
        SaveFileData* file_buffer = dsmt_get_file_buffer(1);
        if (copy_file_save_data(1, file_buffer, 0, dsmt_get_file_buffer(0)) == 0)
            failed = 1;
        copy_file_save_data(0, dsmt_get_file_buffer(0), -1, &g_save_block.file);
    } else if (command == DSMT_CMD_COPY_FILE_1_TO_2) {
        SaveFileData* file_buffer = dsmt_get_file_buffer(1);
        if (copy_file_save_data(1, file_buffer, DSMT_FILE_2, dsmt_get_file_buffer(DSMT_FILE_2)) == 0)
            failed = 1;
        copy_file_save_data(DSMT_FILE_2, dsmt_get_file_buffer(DSMT_FILE_2), -1, &g_save_block.file);
    } else if (command == DSMT_CMD_COPY_FILE_2_TO_0) {
        SaveFileData* file_buffer = dsmt_get_file_buffer(DSMT_FILE_2);
        if (copy_file_save_data(DSMT_FILE_2, file_buffer, 0, dsmt_get_file_buffer(0)) == 0)
            failed = 1;
        copy_file_save_data(0, dsmt_get_file_buffer(0), -1, &g_save_block.file);
    } else if (command == DSMT_CMD_COPY_FILE_2_TO_1) {
        SaveFileData* file_buffer = dsmt_get_file_buffer(DSMT_FILE_2);
        if (copy_file_save_data(DSMT_FILE_2, file_buffer, 1, dsmt_get_file_buffer(1)) == 0)
            failed = 1;
        copy_file_save_data(1, dsmt_get_file_buffer(1), -1, &g_save_block.file);
    } else if (command == DSMT_CMD_TITLE_MUSIC) {
        dsmt_set_pending_music(NCS_BGM_TITLE, DSMT_MUSIC_DELAY_FRAMES);
    } else if (command == DSMT_CMD_SELECT_MUSIC) {
        dsmt_set_pending_music(NCS_BGM_SELECT, DSMT_MUSIC_DELAY_FRAMES);
    } else if (command == DSMT_CMD_READ_FILES) {
        SaveFileData* files = new SaveFileData[NUM_SAVE_FILES];
        u32 save_slot;
        dsmt_set_file_buffers(files);
        for (save_slot = 0; (s32)save_slot < NUM_SAVE_FILES; save_slot++, files++) {
            if (SaveImage::read_file_data(save_slot, files) == 0)
                failed = 1;
            copy_file_save_data(save_slot, files, -1, &g_save_block.file);
            dsmt_update_boot_args(save_slot);
        }
    } else if (command == DSMT_CMD_READ_MINIGAMES) {
        if (SaveImage::read_minigame_data(&g_minigame_save) == 0)
            failed = 1;
    } else if (command == DSMT_CMD_ERASE_UNUSED_FILES) {
        s32 save_slot;
        for (save_slot = 0; save_slot < NUM_SAVE_FILES; save_slot++) {
            SaveFileData* file_buffer = dsmt_get_file_buffer(save_slot);
            if ((file_buffer->file_flags & FILE_FLAG_SAVED) == 0)
                SaveImage::erase_save_file(save_slot, (char*)file_buffer);
        }
    } else if (command == DSMT_CMD_SAVE_MINIGAMES) {
        SaveImage::save_minigames(&g_minigame_save);
    } else if (command == DSMT_CMD_STOP_MUSIC) {
        Audio::stop_loaded_music_layer1(MUSIC_FADE_FRAMES);
    }
    dsmt_update_boot_args(g_save_block.active_file);
    return failed;
}

s32 dScDSMT_c::init_resources()
{
    if (g_soft_reset_pending != 0)
        g_dsmt_boot_args.status = DSMT_STATUS_SOFT_RESET;

    clear_soft_reset();
    unload_archives();
    unload_overlay_if_loaded((int)&OVERLAY_100_ID);
    unload_overlay_if_loaded((int)&OVERLAY_102_ID);

    if (g_overlay_gap_heap != 0)
        destroy_overlay_gap_heap();

    g_dsmt_boot_args.messages = (void*)g_message_bank_base;
    GX_SetPower(GX_POWER_ALL);
    GX_DispOn();
    GXS_DispOn();
    enable3_d_engines();
    ::initialise3_d_graphics(0);
    g_graph_callback = &m_graph_callback;
    dScene_c::set_faders(&fader);
    g_frame_step = 1;
    Gfx::disable_all_banks();
    s_pending_music_id = -1;
    s_dsmt_menu_hooks.start_menu(&g_dsmt_boot_args);
    menu_update(0, 0, 0, 0, 0);
    Audio::load_initial_group(DSMT_SOUND_GROUP);
    return 1;
}

s32 dScDSMT_c::cleanup_resources()
{
    g_graph_callback = 0;
    dScene_c::set_and_stop_color_fader();
    g_dsmt_boot_args.boot_flags = menu_shutdown();
    g_dsmt_boot_args.status = DSMT_STATUS_EXITED;
    Audio::unset_player_voice_group();
    ::operator delete[](g_dsmt_save_files);
    g_dsmt_save_files = 0;
    return 1;
}

s32 dScDSMT_c::behavior()
{
    int result;

    if (s_pending_music_id >= 0 && dec_if_above0_short(&g_pending_music_delay) == 0) {
        Audio::load_and_set_music_layer1(s_pending_music_id);
        s_pending_music_id = -1;
    }

    {
        TPData* tp = link_get_player_touch(get_local_player_id());
        result = menu_update(
                tp->x, tp->y, tp->touch, tp->validity, link_get_player_keys(get_local_player_id())
        );
    }

    if ((unsigned int)(result - DSMT_RESULT_START_FILE_0) <= DSMT_FILE_2) {
        int save_slot = 0;
        if (result == DSMT_RESULT_START_FILE_1) {
            save_slot = 1;
        } else if (result == DSMT_RESULT_START_FILE_2) {
            save_slot = DSMT_FILE_2;
        }
        copy_file_save_data(save_slot, g_dsmt_save_files + save_slot, -1, &g_save_block.file);
        start_file(SUBLEVEL_MAIN_CASTLE, 0);
    } else if (result == DSMT_RESULT_VS) {
        if (g_overlay_gap_heap == 0) {
            HeapBase* archive_heap = (HeapBase*)create_overlay_gap_heap();
            HeapBase* previous_heap = archive_heap->set_default();
            load_archive(ARCHIVE_EN1);
            load_text_narcs();
            archive_heap->rescue();
            previous_heap->set_default();
            load_overlay((int)&OVERLAY_100_ID);
            load_overlay((int)&OVERLAY_102_ID);
        }
        dScene_c::start_scene_fade(PROFILE_ENTRY, ENTRY_START_NEW, FADE_COLOR_WHITE);
    } else if (result == DSMT_RESULT_MINIGAMES) {
        start_minigame_menu(0);
    } else if (result == DSMT_RESULT_RESTART) {
        dScene_c::start_scene_fade(PROFILE_DSMT, 0, FADE_COLOR_WHITE);
    }

    dScene_c::set_faders(&fader);
    return 1;
}

s32 dScDSMT_c::render()
{
    menu_draw();
    return 1;
}

void dScDSMT_c::on_pending_destroy()
{ }

void dsmt_update_boot_args(u32 save_slot)
{
    int highest_unlocked_plus_one;
    int character;
    int course;

    if (get_sound_mode() == 0) {
        g_dsmt_boot_args.sound_mode_item = 1;
    } else if (get_sound_mode() == 1) {
        g_dsmt_boot_args.sound_mode_item = 2;
    } else if (get_sound_mode() == 2) {
        g_dsmt_boot_args.sound_mode_item = 0;
    }

    g_dsmt_boot_args.backlight_on = g_backlight_enabled;
    g_dsmt_boot_args_file_used[save_slot] = (g_save_block.file.file_flags & FILE_FLAG_SAVED) != 0;

    highest_unlocked_plus_one = DSMT_NUM_CHARACTERS;
    character = DSMT_NUM_CHARACTERS - 1;
    do {
        if (SaveImage::is_character_unlocked(character))
            break;
        highest_unlocked_plus_one--;
        character--;
    } while (character >= 0);
    g_dsmt_boot_args_highest_unlocked_plus_one[save_slot] = highest_unlocked_plus_one;
    for (course = 0; course < SAVE_NUM_MAIN_COURSES; course++) {
        g_dsmt_boot_args.first_star[save_slot][course] = is_star_collected(course, 0) != 0;
        g_dsmt_boot_args.other_stars[save_slot][course] = count_stars_collected_in_level_to_display(course)
                - g_dsmt_boot_args.first_star[save_slot][course];
        g_dsmt_boot_args.coin_records[save_slot][course] = SaveImage::get_coin_record(course);
    }

    g_dsmt_boot_args_level1_d_stars[save_slot] = count_stars_collected_in_level_to_display(0x1d);
}

int dsmt_set_pending_music(int music_id, unsigned int delay_frames)
{
    if (s_pending_music_id >= 0) {
        return 0;
    }
    s_pending_music_id = music_id;
    g_pending_music_delay = delay_frames;
    Audio::stop_loaded_music_layer1(delay_frames);
    return 1;
}

int dScDSMT_c::graphCallback_c::graph_callback0()
{
    return 0;
}

int dScDSMT_c::graphCallback_c::graph_callback2()
{
    menu_update_display();
    return 0;
}

void dsmt_set_file_buffers(SaveFileData* files)
{
    g_dsmt_save_files = files;
}

SaveFileData* dsmt_get_file_buffer(int slot)
{
    return &g_dsmt_save_files[slot];
}

extern "C" {
int s_pending_music_id = -1;
BaseSpawnInfo<dScDSMT_c> g_profile_dsmt = { d_sc_dsmt_c_class_init, 1, 3 };

MenuMenuHooks s_dsmt_menu_hooks = {
    (int)dsmt_menu_alloc,     (int)dsmt_menu_free,         (int)dsmt_menu_max_alloc_size,
    (int)dsmt_menu_load_file, (int)dsmt_menu_release_file, (int (*)(int))dsmt_menu_callback,
};

extern unsigned short g_pending_music_delay;
}

extern "C" const u8 s_item_node_anim_indices[40] = {
    0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    4, 0, 0, 0, 2, 0, 0, 0, 0, 1, 2, 3, 0, 1, 2, 3, 4, 5, 0, 0,
};

extern "C" const MenuNodeSprites s_item_node_sprites[9] = {
    { 5, 1, { 0 }, s_item_node_anim_indices },      { 0, 10, { 0 }, &s_item_node_anim_indices[28] },
    { 0, 1, { 0 }, &s_item_node_anim_indices[20] }, { 3, 1, { 0 }, &s_item_node_anim_indices[16] },
    { 3, 1, { 0 }, &s_item_node_anim_indices[8] },  { 3, 1, { 0 }, &s_item_node_anim_indices[24] },
    { 3, 1, { 0 }, &s_item_node_anim_indices[16] }, { 4, 1, { 0 }, &s_item_node_anim_indices[4] },
    { 0, 1, { 0 }, &s_item_node_anim_indices[12] },
};

extern "C" const MenuItemLayout s_item_node_layouts[9] = {
    { 1, 12, 176, 0, 64 }, { 1, 128, 164, 0, 64 }, { 1, 232, 11, 0, -32 },
    { 5, 33, 93, 0, 0 },   { 5, 162, 61, 0, 0 },   { 5, 230, 78, 0, 0 },
    { 5, 213, 67, 0, 0 },  { 7, 14, 40, 0, -256 }, { 9, 128, 136, 0, 100 },
};

extern "C" const int s_copy_target_item_ids[9] = {
    0, 11, 12, 13, 0, 14, 15, 16, 0,
};

extern "C" const u8 s_settings_row_palettes[4] = { 3, 4, 0, 0 };
