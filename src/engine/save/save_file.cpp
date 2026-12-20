#include "engine/save/save_file.h"
#include "nitro/mi/mi_memory_ops.h"

#define SAVE_FILE_CAP_LOST_FIRST   0x1000000u
#define SAVE_FILE_CAP_TOAD_FIRST   0x8000000u
#define SAVE_FILE_ALL_RABBITS      0x80u
#define SAVE_NUM_RABBITS_FOR_FLAG  7
#define SAVE_RABBIT_ALL_BITS       0xf
#define SAVE_CHARACTER_BITS        4
#define SAVE_STARS_PER_COURSE      8
#define SAVE_MINIGAMES_IN_LO_WORD  28
#define SAVE_READ_RESULT_FRESH     2

extern "C" {
extern int g_minigame_records[][5];
extern u8 g_game_mode;
extern u8 g_course_coin_records[];
extern unsigned char g_course_star_bits[];
extern unsigned char g_last_collected_star_id;
extern int sublevel_to_level(int level_id);
}
extern void clear_cap_held_by_toad(void);
extern void unlock_minigame(int minigame);

void clear_save_block(void)
{
    MI_CpuClear8(&g_save_block, sizeof(g_save_block));
}

u32 SaveImage::erase_all_save_data()
{
    u32 rc;
    rc = SaveImage::erase_save_file(0, (char*)&g_save_block.file);
    rc |= SaveImage::erase_save_file(1, (char*)&g_save_block.file);
    rc |= SaveImage::erase_save_file(2, (char*)&g_save_block.file);
    SaveImage::set_default_values_mg(&g_save_block.mg);
    return rc | SaveImage::save_minigames(&g_save_block.mg);
}

void SaveImage::set_default_values(SaveFileData* fsd_)
{
    MI_CpuClear8(fsd_, FILE_SAVE_DATA_SIZE);
    fsd_->file_magic = SAVE_MAGIC_FILE;
    fsd_->m_character = SAVE_CHAR_YOSHI;
    fsd_->event_flags |= FILE_EVENT_YOSHI;
    fsd_->controller_mode = 0;
}

int SaveImage::read_file_data(u32 fileID, SaveFileData* dest)
{
    s32 result = SaveImage::read_data_from_cart((char*)dest, FILE_SAVE_DATA_SIZE, fileID);
    if (result) {
        SaveImage::set_default_values(dest);
        if (result == SAVE_READ_RESULT_FRESH)
            return 1;
        return 0;
    }
    dest->minigame_rabbits &= g_save_block.mg.unlocked;
    return 1;
}

int SaveImage::save_file(u32 fileID, SaveFileData* data)
{
    data->file_flags |= FILE_FLAG_SAVED;
    if (SaveImage::save_data_to_cart((char*)data, FILE_SAVE_DATA_SIZE, fileID) == 0)
        return 1;
    return 0;
}

int SaveImage::erase_save_file(u32 fileID, char* save_area)
{
    SaveImage::set_default_values((SaveFileData*)save_area);
    if (SaveImage::save_data_to_cart(save_area, FILE_SAVE_DATA_SIZE, fileID) == 0)
        return 1;
    return 0;
}

extern "C" int copy_file_save_data(int fileID, SaveFileData* src, s32 file_index, SaveFileData* dest)
{
    MI_CpuCopy8(src, dest, FILE_SAVE_DATA_SIZE);
    if (file_index < 0) {
        g_save_block.active_file = fileID;
        return 1;
    }
    return SaveImage::save_file(file_index, dest);
}

void SaveImage::set_default_values_mg(MinigameSaveRecord* mg_)
{
    MI_CpuClear8(mg_, MINIGAME_SAVE_DATA_SIZE);
    mg_->minigame_magic = SAVE_MAGIC_MINIGAMES;
}

int SaveImage::read_minigame_data(MinigameSaveRecord* dest)
{
    s32 result = SaveImage::read_data_from_cart((char*)dest, MINIGAME_SAVE_DATA_SIZE, SAVE_SLOT_MINIGAMES);
    if (result) {
        SaveImage::set_default_values_mg(dest);
        if (result == SAVE_READ_RESULT_FRESH)
            return 1;
        return 0;
    }
    return 1;
}

int SaveImage::save_minigames(MinigameSaveRecord* data)
{
    if (SaveImage::save_data_to_cart((char*)data, MINIGAME_SAVE_DATA_SIZE, SAVE_SLOT_MINIGAMES) == 0)
        return 1;
    return 0;
}

int SaveImage::save_current_file()
{
    if (!SaveImage::save_file(g_save_block.active_file, &g_save_block.file))
        return 0;
    return SaveImage::save_minigames(&g_save_block.mg);
}

static inline int IsVsMode(void)
{
    return g_game_mode == 1;
}

int SaveImage::can_player_have_cap()
{
    if (g_save_block.file.m_character != SAVE_CHAR_YOSHI) {
        if (!IsVsMode())
            return 1;
    }
    return 0;
}

int SaveImage::has_player_lost_cap()
{
    if (!SaveImage::can_player_have_cap())
        return 0;
    return g_save_block.file.file_flags & (SAVE_FILE_CAP_LOST_FIRST << g_save_block.file.m_character);
}

void SaveImage::player_lose_cap()
{
    if (!SaveImage::can_player_have_cap())
        return;
    g_save_block.file.file_flags |= (SAVE_FILE_CAP_LOST_FIRST << g_save_block.file.m_character);
}

void player_regain_cap(void)
{
    if (!SaveImage::can_player_have_cap())
        return;
    g_save_block.file.file_flags &= ~(SAVE_FILE_CAP_LOST_FIRST << g_save_block.file.m_character);
    clear_cap_held_by_toad();
}

extern "C" int is_cap_held_by_toad(void)
{
    if (!SaveImage::can_player_have_cap())
        return 0;
    return g_save_block.file.file_flags & (0x8000000u << g_save_block.file.m_character);
}

void set_cap_held_by_toad(void)
{
    if (!SaveImage::can_player_have_cap())
        return;
    g_save_block.file.file_flags |= (SAVE_FILE_CAP_TOAD_FIRST << g_save_block.file.m_character);
}

void clear_cap_held_by_toad(void)
{
    if (!SaveImage::can_player_have_cap())
        return;
    g_save_block.file.file_flags &= ~(SAVE_FILE_CAP_TOAD_FIRST << g_save_block.file.m_character);
}

int SaveImage::num_glowing_rabbits_found()
{
    int count = 0;
    int f = g_save_block.file.event_flags;
    unsigned int mask = FILE_EVENT_GLOWING_RABBIT_0;
    int i = 0;
    do {
        i++;
        if (f & mask)
            count++;
        mask <<= 1;
    } while (i < NUM_GLOWING_RABBITS);
    return count;
}

void mark_glowing_rabbit_found(void)
{
    int count = SaveImage::num_glowing_rabbits_found();
    g_save_block.file.event_flags |= (FILE_EVENT_GLOWING_RABBIT_0 << count);
    if (count >= SAVE_NUM_RABBITS_FOR_FLAG)
        g_save_block.file.file_flags |= SAVE_FILE_ALL_RABBITS;
}

s32 SaveImage::is_character_unlocked(u32 character)
{
    return g_save_block.file.event_flags & (1 << character);
}

void SaveImage::set_character_intro(s32 character)
{
    g_save_block.file.event_flags |= 1 << character;
}

int num_rabbits_caught(void)
{
    int count = 0;
    int i;
    int f = g_save_block.file.minigame_rabbits;
    for (i = 0; i < NUM_MINIGAME_RABBITS; i++) {
        if (f & (1 << i))
            count++;
    }
    return count;
}

extern "C" int is_rabbit_caught(int rabbit, int character)
{
    if (character < 0) {
        int f = g_save_block.file.minigame_rabbits;
        int m = SAVE_RABBIT_ALL_BITS << (rabbit * SAVE_CHARACTER_BITS);
        return (f & m) == m;
    } else {
        int f = g_save_block.file.minigame_rabbits;
        return f & (1 << (character | (rabbit << 2)));
    }
}

void collect_minigame_key(int rabbit, int character)
{
    int minigame = (rabbit << 2) | character;
    g_save_block.file.minigame_rabbits |= 1 << minigame;
    unlock_minigame(minigame);
}

int is_cannon_open(int n)
{
    return g_save_block.file.cannon_flags & (1 << n);
}

void open_cannon(int n)
{
    g_save_block.file.cannon_flags |= 1 << n;
}

int is_cannon_open_in_level(s8 level_id)
{
    return is_cannon_open(sublevel_to_level(level_id));
}

void open_cannon_in_level(s8 level_id)
{
    open_cannon(sublevel_to_level(level_id));
}

int is_star_collected(s32 course_id, s32 star_id)
{
    return ((1 << star_id) & g_course_star_bits[course_id]) & 0xff;
}

void collect_star(int course_id, int star_id)
{
    g_course_star_bits[course_id] |= 1 << star_id;
    g_last_collected_star_id = star_id;
}

u8 SaveImage::count_stars_collected_in_level(u32 course_id)
{
    u8 count = 0;
    s32 star;
    for (star = 0; star < SAVE_STARS_PER_COURSE; star++) {
        if (is_star_collected(course_id, star))
            count++;
    }
    return count;
}

extern "C" u8 count_stars_collected_in_level_to_display(s32 course_id)
{
    u8 total;
    s32 course;
    if (course_id <= 0xe)
        return SaveImage::count_stars_collected_in_level(course_id);
    total = 0;
    course = 0xf;
    do {
        total = (total + SaveImage::count_stars_collected_in_level(course)) & 0xff;
        course++;
    } while (course <= 0x1d);
    return total;
}

int is_star_collected_in_level(s8 level_id, s32 star_id)
{
    return is_star_collected(sublevel_to_level(level_id), star_id);
}

void collect_star_in_level(s8 level_id, s32 star_id)
{
    collect_star(sublevel_to_level(level_id), star_id);
}

u8 count_stars(void)
{
    u8 count = 0;
    s8 level = 0;
    s32 star;
    for (level = 0; level < SAVE_NUM_COURSES; level++) {
        for (star = 0; star < SAVE_STAR_BITS; star++) {
            if (is_star_collected(level, star))
                count++;
        }
    }
    return count;
}

u8 SaveImage::get_coin_record(u32 course_id)
{
    return g_course_coin_records[course_id];
}

void SaveImage::set_coin_record_if_higher(int course_id, u8 coins)
{
    if (coins > g_course_coin_records[course_id])
        g_course_coin_records[course_id] = coins;
}

int is_minigame_unlocked(int minigame)
{
    return g_save_block.mg.unlocked & (1 << minigame);
}

void unlock_minigame(int minigame)
{
    g_save_block.mg.unlocked |= 1 << minigame;
}

int is_minigame_unseen(int minigame)
{
    int res;
    if (minigame < SAVE_MINIGAMES_IN_LO_WORD) {
        res = !(g_save_block.mg.seen_lo & (1 << minigame));
    } else {
        res = !(g_save_block.mg.seen_hi & (1 << (minigame - SAVE_MINIGAMES_IN_LO_WORD)));
    }
    return res;
}

void mark_minigame_seen(int minigame)
{
    if (minigame < SAVE_MINIGAMES_IN_LO_WORD)
        g_save_block.mg.seen_lo |= 1 << minigame;
    g_save_block.mg.seen_hi |= 1 << (minigame - SAVE_MINIGAMES_IN_LO_WORD);
}

int get_minigame_record(int table, int index)
{
    return g_minigame_records[table][index];
}

void set_minigame_record(int table, int index, int value)
{
    g_minigame_records[table][index] = value;
}
