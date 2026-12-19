#ifndef SAVEDATA_H
#define SAVEDATA_H
#include "base_types.h"
#include "engine/save/save_section.h"

#ifdef __cplusplus
struct SaveImage {
    static void set_default_values(SaveFileData* fsd_);
    static void set_default_values_mg(MinigameSaveRecord* mg_);

    static int can_player_have_cap();
    static void player_lose_cap();
    static int has_player_lost_cap();
    static u8 get_coin_record(u32 course_id);
    static s32 is_character_unlocked(u32 character);
    static void set_character_intro(s32 character);
    static void set_coin_record_if_higher(int course_id, u8 coins);
    static u8 count_stars_collected_in_level(u32 course_id);
    static int num_glowing_rabbits_found();

    static int read_data_from_cart(char* buf, u32 len, u32 slot);
    static int save_data_to_cart(char* data, u32 size, u32 fileID);
    static int read_file_data(u32 fileID, SaveFileData* dest);
    static int save_file(u32 fileID, SaveFileData* data);
    static int erase_save_file(u32 fileID, char* save_area);
    static int save_current_file();
    static u32 erase_all_save_data();
    static int save_minigames(MinigameSaveRecord* data);
    static int read_minigame_data(MinigameSaveRecord* dest);
};
#endif

#endif
