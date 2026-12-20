#pragma defer_codegen off

#include "base_types.h"
#include "engine/render/sprite_attributes.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/vector_2d.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "nitro/gx/gx_shared.h"
#include "nitro/gx/gx_background_control.h"
#include "runtime/cxx_runtime.h"
#include "minigame/minigame_scene_base.h"
#include "engine/math/course_random.h"
#include "minigame/minigame_banner.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_2d.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_banner_ids.h"
#include "minigame/minigame_display_modes.h"
#include "minigame/minigame_number.h"

struct SlotCharNos {
    int v[3];
};

#define MG_BANNER_FILE_NUM 29
#define MG_BANNER_OAM_END       0xffff
#define MG_BANNER_OAM_X_SIGN    0x100
#define MG_BANNER_OAM_X_WRAP    0x200
#define MG_BANNER_SQUEEZE_RATE  0xcc
#define MG_BANNER_DIGIT_W       0x10
#define MG_BANNER_RADIX         10
#define MG_BANNER_DROP_DELAY    48
#define MG_BANNER_DROP_SPEED    16
#define MG_BANNER_DROP_START_DY 96
#define MG_BANNER_FALL_START_Y  96
#define MG_BANNER_BURST_PARTICLES 32
#define MG_BANNER_BURST_LIFE_RAND 60
#define MG_BANNER_BURST_LIFE_MIN  90
#define MG_BANNER_ZOOM_HOLD     0x1e
#define MG_BANNER_OFFSCREEN_RIGHT 320
#define MG_BANNER_OFFSCREEN_LEFT  (-0x40)
#define MG_BANNER_OFFSCREEN_BOTTOM 200
#define MG_BANNER_OFFSCREEN_TOP   (-8)
#define MG_BANNER_SLIDE_X_SPEED 0x10
#define MG_BANNER_SLIDE_Y_SPEED 4

struct Entry {
    int file;
    OamEntry** sprites;
};
struct EntryTable {
    Entry e[MG_BANNER_FILE_NUM];
};

extern "C" {
void deallocate(void* ptr);
int get_game_language(void);
void* load_file(int handle);
void decompress_lz16(void* src, void* dst);
int mg_copy_sprite_list(void* src, void* dst, int add);
void mg_spawn_fx(short state, short timer, FxVec2* pos, FxVec2* vel, FxVec2* accel);
void mg_render_sprite_on_mtx(void* attr, int x, int y, int screen, int priority, Mat2x2* matrix);
void mg_render_sprite_on(OamEntry* a, int b, int c, int d, int e);
int mg_get_level(void);
void mg_draw_big_number(int x, int y, int num, int screen, int priority, int align, int digit_base);
}

SlotCharNos s_mg_banner_gfx_slot_char_no = { { 0x380, 0x300, 0x340 } };
extern "C" {
OamEntry s_mg_msg_full_house_french_sprite0[4] = { { 0x00f8, 0x41e3, 0xc000, 0x0000 },
                                                  { 0x00f8, 0x41f1, 0xc002, 0x0000 },
                                                  { 0x00f8, 0x41ff, 0xc004, 0x0000 },
                                                  { 0x00f8, 0x400d, 0xc006, 0xffff } };
OamEntry s_mg_msg_no_pair_spanish_sprite0[4] = { { 0x00f8, 0x41e5, 0xc000, 0x0000 },
                                                { 0x00f8, 0x41f3, 0xc002, 0x0000 },
                                                { 0x00f8, 0x4001, 0xc004, 0x0000 },
                                                { 0x00f8, 0x400e, 0xc006, 0xffff } };
OamEntry s_mg_msg_full_house_italian_sprite0[4] = { { 0x00f8, 0x41e3, 0xc000, 0x0000 },
                                                   { 0x00f8, 0x41f1, 0xc002, 0x0000 },
                                                   { 0x00f8, 0x41ff, 0xc004, 0x0000 },
                                                   { 0x00f8, 0x400d, 0xc006, 0xffff } };
OamEntry s_mg_msg_full_house_spanish_sprite0[4] = { { 0x00f8, 0x41e3, 0xc000, 0x0000 },
                                                   { 0x00f8, 0x41f1, 0xc002, 0x0000 },
                                                   { 0x00f8, 0x41ff, 0xc004, 0x0000 },
                                                   { 0x00f8, 0x400d, 0xc006, 0xffff } };
OamEntry s_mg_msg_dislike_italian_sprite0[4] = { { 0x40f0, 0xc180, 0x9000, 0x0000 },
                                                { 0x40f0, 0xc1c0, 0x9008, 0x0000 },
                                                { 0x40f0, 0xc000, 0x9010, 0x0000 },
                                                { 0x40f0, 0xc040, 0x9018, 0xffff } };
OamEntry s_mg_msg_goal_german_sprite0[4] = { { 0x00f0, 0x81ca, 0x8000, 0x0000 },
                                            { 0x00f0, 0x81e2, 0x9004, 0x0000 },
                                            { 0x00f0, 0x81fb, 0xa008, 0x0000 },
                                            { 0x00f0, 0x8017, 0xb00c, 0xffff } };
OamEntry s_mg_msg_goal_spanish_sprite0[4] = { { 0x00f0, 0x81c7, 0x8000, 0x0000 },
                                             { 0x00f0, 0x81e4, 0x9004, 0x0000 },
                                             { 0x00f0, 0x8001, 0xa008, 0x0000 },
                                             { 0x00f0, 0x8019, 0xb00c, 0xffff } };
OamEntry s_mg_msg_hate_french_sprite0[4] = { { 0x40f0, 0xc180, 0x9000, 0x0000 },
                                            { 0x40f0, 0xc1c0, 0x9008, 0x0000 },
                                            { 0x40f0, 0xc000, 0x9010, 0x0000 },
                                            { 0x40f0, 0xc040, 0x9018, 0xffff } };
OamEntry s_mg_msg_goal_english_sprite0[4] = { { 0x00f0, 0x81c3, 0x8000, 0x0000 },
                                             { 0x00f0, 0x81e1, 0x9004, 0x0000 },
                                             { 0x00f0, 0x81ff, 0xa008, 0x0000 },
                                             { 0x00f0, 0x801d, 0xb00c, 0xffff } };
OamEntry s_mg_msg_hate_german_sprite0[4] = { { 0x40f0, 0xc180, 0x9000, 0x0000 },
                                            { 0x40f0, 0xc1c0, 0x9008, 0x0000 },
                                            { 0x40f0, 0xc000, 0x9010, 0x0000 },
                                            { 0x40f0, 0xc040, 0x9018, 0xffff } };
OamEntry s_mg_msg_hate_english_sprite0[4] = { { 0x40f0, 0xc180, 0x9000, 0x0000 },
                                             { 0x40f0, 0xc1c0, 0x9008, 0x0000 },
                                             { 0x40f0, 0xc000, 0x9010, 0x0000 },
                                             { 0x40f0, 0xc040, 0x9018, 0xffff } };
OamEntry s_mg_msg_hate_italian_sprite0[4] = { { 0x40f0, 0xc180, 0x9000, 0x0000 },
                                             { 0x40f0, 0xc1c0, 0x9008, 0x0000 },
                                             { 0x40f0, 0xc000, 0x9010, 0x0000 },
                                             { 0x40f0, 0xc040, 0x9018, 0xffff } };
OamEntry s_mg_msg_hate_spanish_sprite0[4] = { { 0x40f0, 0xc180, 0x9000, 0x0000 },
                                             { 0x40f0, 0xc1c0, 0x9008, 0x0000 },
                                             { 0x40f0, 0xc000, 0x9010, 0x0000 },
                                             { 0x40f0, 0xc040, 0x9018, 0xffff } };
OamEntry s_mg_msg_love_english_sprite0[4] = { { 0x40f0, 0xc180, 0xa000, 0x0000 },
                                             { 0x40f0, 0xc1c0, 0xa008, 0x0000 },
                                             { 0x40f0, 0xc000, 0xa010, 0x0000 },
                                             { 0x40f0, 0xc040, 0xa018, 0xffff } };
OamEntry s_mg_msg_no_pair_english_sprite0[4] = { { 0x00f8, 0x41e3, 0xc000, 0x0000 },
                                                { 0x00f8, 0x41f1, 0xc002, 0x0000 },
                                                { 0x00f8, 0x41ff, 0xc004, 0x0000 },
                                                { 0x00f8, 0x400d, 0xc006, 0xffff } };
OamEntry s_mg_msg_quit_english_sprite0[4] = { { 0x00f8, 0x41e3, 0xc000, 0x0000 },
                                             { 0x00f8, 0x41f2, 0xc002, 0x0000 },
                                             { 0x00f8, 0x41fe, 0xc004, 0x0000 },
                                             { 0x00f8, 0x4009, 0xc006, 0xffff } };
OamEntry s_mg_msg_quit_italian_sprite0[4] = { { 0x00f8, 0x41e7, 0xc000, 0x0000 },
                                             { 0x00f8, 0x41f4, 0xc002, 0x0000 },
                                             { 0x00f8, 0x4003, 0xc004, 0x0000 },
                                             { 0x00f8, 0x4011, 0xc006, 0xffff } };
OamEntry s_mg_msg_level_clear_spanish_sprite0[4] = { { 0x00f0, 0x81c8, 0x8000, 0x0000 },
                                                    { 0x00f0, 0x81e0, 0x9004, 0x0000 },
                                                    { 0x00f0, 0x81f7, 0xa008, 0x0000 },
                                                    { 0x00f0, 0x8016, 0xb00c, 0xffff } };
OamEntry s_mg_msg_like_french_sprite0[4] = { { 0x40f0, 0xc180, 0xa000, 0x0000 },
                                            { 0x40f0, 0xc1c0, 0xa008, 0x0000 },
                                            { 0x40f0, 0xc000, 0xa010, 0x0000 },
                                            { 0x40f0, 0xc040, 0xa018, 0xffff } };
OamEntry s_mg_msg_dislike_french_sprite0[4] = { { 0x40f0, 0xc180, 0x9000, 0x0000 },
                                               { 0x40f0, 0xc1c0, 0x9008, 0x0000 },
                                               { 0x40f0, 0xc000, 0x9010, 0x0000 },
                                               { 0x40f0, 0xc040, 0x9018, 0xffff } };
OamEntry s_mg_msg_like_german_sprite0[4] = { { 0x40f0, 0xc180, 0xa000, 0x0000 },
                                            { 0x40f0, 0xc1c0, 0xa008, 0x0000 },
                                            { 0x40f0, 0xc000, 0xa010, 0x0000 },
                                            { 0x40f0, 0xc040, 0xa018, 0xffff } };
OamEntry s_mg_msg_three_card_spanish_sprite0[4] = { { 0x00f8, 0x41e6, 0xc000, 0x0000 },
                                                   { 0x00f8, 0x41f4, 0xc002, 0x0000 },
                                                   { 0x00f8, 0x4002, 0xc004, 0x0000 },
                                                   { 0x00f8, 0x400b, 0xc006, 0xffff } };
OamEntry s_mg_msg_like_spanish_sprite0[4] = { { 0x40f0, 0xc180, 0xa000, 0x0000 },
                                             { 0x40f0, 0xc1c0, 0xa008, 0x0000 },
                                             { 0x40f0, 0xc000, 0xa010, 0x0000 },
                                             { 0x40f0, 0xc040, 0xa018, 0xffff } };
OamEntry s_mg_msg_love_french_sprite0[4] = { { 0x40f0, 0xc180, 0xa000, 0x0000 },
                                            { 0x40f0, 0xc1c0, 0xa008, 0x0000 },
                                            { 0x40f0, 0xc000, 0xa010, 0x0000 },
                                            { 0x40f0, 0xc040, 0xa018, 0xffff } };
OamEntry s_mg_msg_love_german_sprite0[4] = { { 0x40f0, 0xc180, 0xa000, 0x0000 },
                                            { 0x40f0, 0xc1c0, 0xa008, 0x0000 },
                                            { 0x40f0, 0xc000, 0xa010, 0x0000 },
                                            { 0x40f0, 0xc040, 0xa018, 0xffff } };
OamEntry s_mg_msg_draw_english_sprite0[4] = { { 0x00f0, 0x81c3, 0xc000, 0x0000 },
                                             { 0x00f0, 0x81e2, 0xc004, 0x0000 },
                                             { 0x00f0, 0x8001, 0xc008, 0x0000 },
                                             { 0x00f0, 0x801c, 0xc00c, 0xffff } };
OamEntry s_mg_msg_love_italian_sprite0[4] = { { 0x40f0, 0xc180, 0xa000, 0x0000 },
                                             { 0x40f0, 0xc1c0, 0xa008, 0x0000 },
                                             { 0x40f0, 0xc000, 0xa010, 0x0000 },
                                             { 0x40f0, 0xc040, 0xa018, 0xffff } };
OamEntry s_mg_msg_dislike_german_sprite0[4] = { { 0x40f0, 0xc180, 0x9000, 0x0000 },
                                               { 0x40f0, 0xc1c0, 0x9008, 0x0000 },
                                               { 0x40f0, 0xc000, 0x9010, 0x0000 },
                                               { 0x40f0, 0xc040, 0x9018, 0xffff } };
OamEntry s_mg_msg_love_spanish_sprite0[4] = { { 0x40f0, 0xc180, 0xa000, 0x0000 },
                                             { 0x40f0, 0xc1c0, 0xa008, 0x0000 },
                                             { 0x40f0, 0xc000, 0xa010, 0x0000 },
                                             { 0x40f0, 0xc040, 0xa018, 0xffff } };
OamEntry s_mg_msg_dislike_spanish_sprite0[4] = { { 0x40f0, 0xc180, 0x9000, 0x0000 },
                                                { 0x40f0, 0xc1c0, 0x9008, 0x0000 },
                                                { 0x40f0, 0xc000, 0x9010, 0x0000 },
                                                { 0x40f0, 0xc040, 0x9018, 0xffff } };
OamEntry s_mg_msg_no_pair_french_sprite0[4] = { { 0x00f8, 0x41e7, 0xc000, 0x0000 },
                                               { 0x00f8, 0x41f5, 0xc002, 0x0000 },
                                               { 0x00f8, 0x41fe, 0xc004, 0x0000 },
                                               { 0x00f8, 0x400b, 0xc006, 0xffff } };
OamEntry s_mg_msg_start_english_sprite0[5] = { { 0x00f0, 0x81ba, 0xa000, 0x0000 },
                                              { 0x00f0, 0x81d7, 0xa004, 0x0000 },
                                              { 0x00f0, 0x81ef, 0xa008, 0x0000 },
                                              { 0x00f0, 0x800b, 0xa00c, 0x0000 },
                                              { 0x00f0, 0x8027, 0xa004, 0xffff } };
OamEntry s_mg_msg_one_pair_english_sprite0[5] = { { 0x00f8, 0x41d8, 0xc000, 0x0000 },
                                                 { 0x00f8, 0x41f0, 0xc002, 0x0000 },
                                                 { 0x00f8, 0x41fd, 0xc004, 0x0000 },
                                                 { 0x00f8, 0x400a, 0xc006, 0x0000 },
                                                 { 0x00f8, 0x4017, 0xc008, 0xffff } };
OamEntry s_mg_msg_five_card_english_sprite0[5] = { { 0x00f8, 0x41dc, 0xc000, 0x0000 },
                                                  { 0x00f8, 0x41e9, 0xc002, 0x0000 },
                                                  { 0x00f8, 0x41f7, 0xc004, 0x0000 },
                                                  { 0x00f8, 0x4006, 0xc006, 0x0000 },
                                                  { 0x00f8, 0x4014, 0xc008, 0xffff } };
OamEntry s_mg_msg_esper_english_sprite0[5] = { { 0x00f0, 0x81b5, 0x9000, 0x0000 },
                                              { 0x00f0, 0x81d2, 0x9004, 0x0000 },
                                              { 0x00f0, 0x81ef, 0x9008, 0x0000 },
                                              { 0x00f0, 0x800b, 0x900c, 0x0000 },
                                              { 0x00f0, 0x8029, 0x9010, 0xffff } };
OamEntry s_mg_msg_level_clear_english_sprite0[5] = { { 0x00f0, 0x81b5, 0x8000, 0x0000 },
                                                    { 0x00f0, 0x81d3, 0x9004, 0x0000 },
                                                    { 0x00f0, 0x81ef, 0xa008, 0x0000 },
                                                    { 0x00f0, 0x800e, 0xb00c, 0x0000 },
                                                    { 0x00f0, 0x802b, 0xc010, 0xffff } };
OamEntry s_mg_msg_level_english_sprite0[5] = { { 0x00f8, 0x41db, 0x8000, 0x0000 },
                                              { 0x00f8, 0x41e9, 0x8002, 0x0000 },
                                              { 0x00f8, 0x41f7, 0x8004, 0x0000 },
                                              { 0x00f8, 0x4006, 0x8006, 0x0000 },
                                              { 0x00f8, 0x4013, 0x8008, 0xffff } };
OamEntry s_mg_msg_level_german_sprite0[5] = { { 0x00f8, 0x41db, 0x8000, 0x0000 },
                                             { 0x00f8, 0x41e9, 0x8002, 0x0000 },
                                             { 0x00f8, 0x41f7, 0x8004, 0x0000 },
                                             { 0x00f8, 0x4006, 0x8006, 0x0000 },
                                             { 0x00f8, 0x4013, 0x8008, 0xffff } };
OamEntry s_mg_msg_level_spanish_sprite0[5] = { { 0x00f8, 0x41df, 0x8000, 0x0000 },
                                              { 0x00f8, 0x41ed, 0x8002, 0x0000 },
                                              { 0x00f8, 0x41f5, 0x8004, 0x0000 },
                                              { 0x00f8, 0x4004, 0x8006, 0x0000 },
                                              { 0x00f8, 0x4013, 0x8008, 0xffff } };
OamEntry s_mg_msg_one_pair_german_sprite0[5] = { { 0x00f8, 0x41db, 0xc000, 0x0000 },
                                                { 0x00f8, 0x41ee, 0xc002, 0x0000 },
                                                { 0x00f8, 0x41fb, 0xc004, 0x0000 },
                                                { 0x00f8, 0x4009, 0xc006, 0x0000 },
                                                { 0x00f8, 0x4017, 0xc008, 0xffff } };
OamEntry s_mg_msg_quit_spanish_sprite0[5] = { { 0x00f8, 0x41df, 0xc000, 0x0000 },
                                             { 0x00f8, 0x41ee, 0xc002, 0x0000 },
                                             { 0x00f8, 0x41fc, 0xc004, 0x0000 },
                                             { 0x00f8, 0x400a, 0xc006, 0x0000 },
                                             { 0x00f8, 0x4013, 0xc008, 0xffff } };
OamEntry s_mg_msg_four_card_french_sprite0[5] = { { 0x00f8, 0x41de, 0xc000, 0x0000 },
                                                 { 0x00f8, 0x41ec, 0xc002, 0x0000 },
                                                 { 0x00f8, 0x41fa, 0xc004, 0x0000 },
                                                 { 0x00f8, 0x4008, 0xc006, 0x0000 },
                                                 { 0x00f8, 0x4016, 0xc008, 0xffff } };
OamEntry s_mg_msg_like_italian_sprite0[5] = { { 0x00f0, 0x81be, 0xa000, 0x0000 },
                                             { 0x00f0, 0x81d3, 0xa004, 0x0000 },
                                             { 0x00f0, 0x81e6, 0xa008, 0x0000 },
                                             { 0x00f0, 0x8004, 0xa00c, 0x0000 },
                                             { 0x00f0, 0x8023, 0xa010, 0xffff } };
OamEntry s_mg_msg_five_card_french_sprite0[5] = { { 0x00f8, 0x41dc, 0xc000, 0x0000 },
                                                 { 0x00f8, 0x41e9, 0xc002, 0x0000 },
                                                 { 0x00f8, 0x41f7, 0xc004, 0x0000 },
                                                 { 0x00f8, 0x4006, 0xc006, 0x0000 },
                                                 { 0x00f8, 0x4014, 0xc008, 0xffff } };
OamEntry s_mg_msg_five_card_german_sprite0[5] = { { 0x00f8, 0x41dc, 0xc000, 0x0000 },
                                                 { 0x00f8, 0x41e9, 0xc002, 0x0000 },
                                                 { 0x00f8, 0x41f7, 0xc004, 0x0000 },
                                                 { 0x00f8, 0x4006, 0xc006, 0x0000 },
                                                 { 0x00f8, 0x4014, 0xc008, 0xffff } };
OamEntry s_mg_msg_result_hi_score_italian_sprite0[6]
        = { { 0x00f8, 0x41d7, 0xa000, 0x0000 }, { 0x00f8, 0x41e5, 0xa002, 0x0000 },
            { 0x00f8, 0x41f2, 0xa004, 0x0000 }, { 0x00f8, 0x4000, 0xa006, 0x0000 },
            { 0x00f8, 0x400f, 0xa008, 0x0000 }, { 0x00f8, 0x401d, 0xa00a, 0xffff } };
OamEntry s_mg_msg_no_pair_german_sprite0[6]
        = { { 0x00f8, 0x41d8, 0xc000, 0x0000 }, { 0x00f8, 0x41e6, 0xc002, 0x0000 },
            { 0x00f8, 0x41ef, 0xc004, 0x0000 }, { 0x00f8, 0x41fd, 0xc006, 0x0000 },
            { 0x00f8, 0x400b, 0xc008, 0x0000 }, { 0x00f8, 0x4019, 0xc00a, 0xffff } };
OamEntry s_mg_msg_start_italian_sprite0[6]
        = { { 0x00f0, 0x81b2, 0xa000, 0x0000 }, { 0x00f0, 0x81ca, 0xa004, 0x0000 },
            { 0x00f0, 0x81e3, 0xa008, 0x0000 }, { 0x00f0, 0x81fc, 0xa00c, 0x0000 },
            { 0x00f0, 0x8014, 0xa010, 0x0000 }, { 0x00f0, 0x8028, 0xa014, 0xffff } };
OamEntry s_mg_msg_you_win_french_sprite0[6]
        = { { 0x00f0, 0x81a9, 0xa000, 0x0000 }, { 0x00f0, 0x81c7, 0xa004, 0x0000 },
            { 0x00f0, 0x81e4, 0xa008, 0x0000 }, { 0x00f0, 0x8002, 0xa00c, 0x0000 },
            { 0x00f0, 0x8021, 0xa010, 0x0000 }, { 0x00f0, 0x803d, 0xa014, 0xffff } };
OamEntry s_mg_msg_too_bad_german_sprite0[6]
        = { { 0x00f0, 0x81a7, 0x9000, 0x0000 }, { 0x00f0, 0x81c5, 0x9004, 0x0000 },
            { 0x00f0, 0x81e2, 0x9008, 0x0000 }, { 0x00f0, 0x8000, 0x900c, 0x0000 },
            { 0x00f0, 0x801c, 0x9010, 0x0000 }, { 0x00f0, 0x803b, 0x9014, 0xffff } };
OamEntry s_mg_msg_you_win_english_sprite0[6]
        = { { 0x00f0, 0x81a2, 0xa000, 0x0000 }, { 0x00f0, 0x81bc, 0xa004, 0x0000 },
            { 0x00f0, 0x81da, 0xa008, 0x0000 }, { 0x00f0, 0x8008, 0xa00c, 0x0000 },
            { 0x00f0, 0x8023, 0xa010, 0x0000 }, { 0x00f0, 0x803e, 0xa014, 0xffff } };
OamEntry s_mg_msg_two_pair_english_sprite0[6]
        = { { 0x00f8, 0x41d2, 0xc000, 0x0000 }, { 0x00f8, 0x41ea, 0xc002, 0x0000 },
            { 0x00f8, 0x41f6, 0xc004, 0x0000 }, { 0x00f8, 0x4002, 0xc006, 0x0000 },
            { 0x00f8, 0x400d, 0xc008, 0x0000 }, { 0x00f8, 0x401c, 0xc00a, 0xffff } };
OamEntry s_mg_msg_goal_italian_sprite0[6]
        = { { 0x00f0, 0x81ac, 0x8000, 0x0000 }, { 0x00f0, 0x81ca, 0x9004, 0x0000 },
            { 0x00f0, 0x81e8, 0xa008, 0x0000 }, { 0x00f0, 0x8000, 0xb00c, 0x0000 },
            { 0x00f0, 0x8019, 0xc010, 0x0000 }, { 0x00f0, 0x8033, 0x8014, 0xffff } };
OamEntry s_mg_msg_give_up_sprite0[6]
        = { { 0x00f8, 0x41d1, 0xa000, 0x0000 }, { 0x00f8, 0x41de, 0xa002, 0x0000 },
            { 0x00f8, 0x41ea, 0xa004, 0x0000 }, { 0x00f8, 0x41f9, 0xa006, 0x0000 },
            { 0x00f8, 0x400e, 0xa008, 0x0000 }, { 0x00f8, 0x401d, 0xa00a, 0xffff } };
OamEntry s_mg_msg_level_french_sprite0[6]
        = { { 0x00f8, 0x41d9, 0x8000, 0x0000 }, { 0x00f8, 0x41e7, 0x8002, 0x0000 },
            { 0x00f8, 0x41ef, 0x8004, 0x0000 }, { 0x00f8, 0x41fe, 0x8006, 0x0000 },
            { 0x00f8, 0x400d, 0x8008, 0x0000 }, { 0x00f8, 0x401b, 0x800a, 0xffff } };
OamEntry s_mg_msg_too_bad_english_sprite0[6]
        = { { 0x00f0, 0x81a1, 0x9000, 0x0000 }, { 0x00f0, 0x81ba, 0x9004, 0x0000 },
            { 0x00f0, 0x81d7, 0x9004, 0x0000 }, { 0x00f0, 0x8007, 0x9008, 0x0000 },
            { 0x00f0, 0x8022, 0x900c, 0x0000 }, { 0x00f0, 0x803d, 0x9010, 0xffff } };
OamEntry s_mg_msg_one_pair_french_sprite0[6]
        = { { 0x00f8, 0x41d6, 0xc000, 0x0000 }, { 0x00f8, 0x41ec, 0xc002, 0x0000 },
            { 0x00f8, 0x41f9, 0xc004, 0x0000 }, { 0x00f8, 0x4007, 0xc006, 0x0000 },
            { 0x00f8, 0x4010, 0xc008, 0x0000 }, { 0x00f8, 0x401e, 0xc00a, 0xffff } };
OamEntry s_mg_msg_one_pair_italian_sprite0[6]
        = { { 0x00f8, 0x41d8, 0xc000, 0x0000 }, { 0x00f8, 0x41e6, 0xc002, 0x0000 },
            { 0x00f8, 0x41f5, 0xc004, 0x0000 }, { 0x00f8, 0x4004, 0xc006, 0x0000 },
            { 0x00f8, 0x4013, 0xc008, 0x0000 }, { 0x00f8, 0x401b, 0xc00a, 0xffff } };
OamEntry s_mg_msg_one_pair_spanish_sprite0[6]
        = { { 0x00f8, 0x41d7, 0xc000, 0x0000 }, { 0x00f8, 0x41e4, 0xc002, 0x0000 },
            { 0x00f8, 0x41f2, 0xc004, 0x0000 }, { 0x00f8, 0x4000, 0xc006, 0x0000 },
            { 0x00f8, 0x400d, 0xc008, 0x0000 }, { 0x00f8, 0x401c, 0xc00a, 0xffff } };
OamEntry s_mg_msg_level_clear_italian_sprite0[6]
        = { { 0x00f0, 0x81a6, 0x8000, 0x0000 }, { 0x00f0, 0x81c6, 0x9004, 0x0000 },
            { 0x00f0, 0x81e2, 0xa008, 0x0000 }, { 0x00f0, 0x81ff, 0xb00c, 0x0000 },
            { 0x00f0, 0x801d, 0xc010, 0x0000 }, { 0x00f0, 0x8036, 0x8014, 0xffff } };
OamEntry s_mg_msg_two_pair_german_sprite0[6]
        = { { 0x00f8, 0x41d2, 0xc000, 0x0000 }, { 0x00f8, 0x41ea, 0xc002, 0x0000 },
            { 0x00f8, 0x41f7, 0xc004, 0x0000 }, { 0x00f8, 0x4005, 0xc006, 0x0000 },
            { 0x00f8, 0x4013, 0xc008, 0x0000 }, { 0x00f8, 0x4021, 0xc00a, 0xffff } };
OamEntry s_mg_msg_three_card_french_sprite0[6]
        = { { 0x00f8, 0x41d7, 0xc000, 0x0000 }, { 0x00f8, 0x41e5, 0xc002, 0x0000 },
            { 0x00f8, 0x41f3, 0xc004, 0x0000 }, { 0x00f8, 0x4000, 0xc006, 0x0000 },
            { 0x00f8, 0x400e, 0xc008, 0x0000 }, { 0x00f8, 0x401c, 0xc00a, 0xffff } };
OamEntry s_mg_msg_four_card_spanish_sprite0[6]
        = { { 0x00f8, 0x41d5, 0xc000, 0x0000 }, { 0x00f8, 0x41e4, 0xc002, 0x0000 },
            { 0x00f8, 0x41f3, 0xc004, 0x0000 }, { 0x00f8, 0x4003, 0xc006, 0x0000 },
            { 0x00f8, 0x4011, 0xc008, 0x0000 }, { 0x00f8, 0x401e, 0xc00a, 0xffff } };
OamEntry s_mg_msg_draw_italian_sprite0[6]
        = { { 0x00f0, 0x81b0, 0xc000, 0x0000 }, { 0x00f0, 0x81c9, 0xc004, 0x0000 },
            { 0x00f0, 0x81e7, 0xc008, 0x0000 }, { 0x00f0, 0x81ff, 0xc00c, 0x0000 },
            { 0x00f0, 0x8017, 0xc010, 0x0000 }, { 0x00f0, 0x802f, 0xc014, 0xffff } };
OamEntry s_mg_msg_hi_score_italian_sprite0[6]
        = { { 0x00f0, 0x81a5, 0x8000, 0x0000 }, { 0x00f0, 0x81c3, 0x9004, 0x0000 },
            { 0x00f0, 0x81e1, 0xa008, 0x0000 }, { 0x00f0, 0x81fe, 0xb00c, 0x0000 },
            { 0x00f0, 0x801d, 0xc010, 0x0000 }, { 0x00f0, 0x803a, 0x8014, 0xffff } };
OamEntry s_mg_msg_hi_score_spanish_sprite0[6]
        = { { 0x00f0, 0x81a6, 0x8000, 0x0000 }, { 0x00f0, 0x81c4, 0x9004, 0x0000 },
            { 0x00f0, 0x81e0, 0xa008, 0x0000 }, { 0x00f0, 0x81fd, 0xb00c, 0x0000 },
            { 0x00f0, 0x801c, 0xc010, 0x0000 }, { 0x00f0, 0x8039, 0x8014, 0xffff } };
OamEntry s_mg_msg_esper_french_sprite0[6]
        = { { 0x00f0, 0x81a6, 0x9000, 0x0000 }, { 0x00f0, 0x81c3, 0x9004, 0x0000 },
            { 0x00f0, 0x81e1, 0x9008, 0x0000 }, { 0x00f0, 0x81fe, 0x900c, 0x0000 },
            { 0x00f0, 0x801d, 0x9010, 0x0000 }, { 0x00f0, 0x803a, 0x9014, 0xffff } };
OamEntry s_mg_msg_result_hi_score_spanish_sprite0[7]
        = { { 0x00f8, 0x41cf, 0xa000, 0x0000 }, { 0x00f8, 0x41dd, 0xa002, 0x0000 },
            { 0x00f8, 0x41ea, 0xa004, 0x0000 }, { 0x00f8, 0x41f8, 0xa006, 0x0000 },
            { 0x00f8, 0x4007, 0xa008, 0x0000 }, { 0x00f8, 0x4015, 0xa00a, 0x0000 },
            { 0x00f8, 0x4022, 0xa00c, 0xffff } };
OamEntry s_mg_msg_you_win_spanish_sprite0[7]
        = { { 0x00f0, 0x8199, 0xa000, 0x0000 }, { 0x00f0, 0x81b5, 0xa004, 0x0000 },
            { 0x00f0, 0x81d2, 0xa008, 0x0000 }, { 0x00f0, 0x81ef, 0xa00c, 0x0000 },
            { 0x00f0, 0x800c, 0xa010, 0x0000 }, { 0x00f0, 0x802b, 0xa014, 0x0000 },
            { 0x00f0, 0x8048, 0xa018, 0xffff } };
OamEntry s_mg_msg_goal_french_sprite0[7]
        = { { 0x00f0, 0x819c, 0x8000, 0x0000 }, { 0x00f0, 0x81ba, 0x9004, 0x0000 },
            { 0x00f0, 0x81d8, 0xa008, 0x0000 }, { 0x00f0, 0x81f0, 0xb00c, 0x0000 },
            { 0x00f0, 0x8009, 0xc010, 0x0000 }, { 0x00f0, 0x8027, 0x8014, 0x0000 },
            { 0x00f0, 0x8045, 0x9018, 0xffff } };
OamEntry s_mg_msg_perfect_french_sprite0[7]
        = { { 0x00f0, 0x81a1, 0x8000, 0x0000 }, { 0x00f0, 0x81ba, 0x9004, 0x0000 },
            { 0x00f0, 0x81d8, 0xa008, 0x0000 }, { 0x00f0, 0x81f5, 0xb00c, 0x0000 },
            { 0x00f0, 0x800e, 0xc010, 0x0000 }, { 0x00f0, 0x8026, 0x8014, 0x0000 },
            { 0x00f0, 0x803e, 0x9018, 0xffff } };
OamEntry s_mg_msg_like_english_sprite0[7]
        = { { 0x00f0, 0x818a, 0xa000, 0x0000 }, { 0x00f0, 0x81a6, 0xa004, 0x0000 },
            { 0x00f0, 0x81c1, 0xa008, 0x0000 }, { 0x00f0, 0x81de, 0xa00c, 0x0000 },
            { 0x00f0, 0x81fb, 0xa010, 0x0000 }, { 0x00f0, 0x8031, 0xa014, 0x0000 },
            { 0x00f0, 0x804e, 0xa00c, 0xffff } };
OamEntry s_mg_msg_quit_french_sprite0[7]
        = { { 0x00f8, 0x41d1, 0xc000, 0x0000 }, { 0x00f8, 0x41e1, 0xc002, 0x0000 },
            { 0x00f8, 0x41ef, 0xc004, 0x0000 }, { 0x00f8, 0x41f8, 0xc006, 0x0000 },
            { 0x00f8, 0x4006, 0xc008, 0x0000 }, { 0x00f8, 0x4014, 0xc00a, 0x0000 },
            { 0x00f8, 0x4021, 0xc00c, 0xffff } };
OamEntry s_mg_msg_too_bad_italian_sprite0[7]
        = { { 0x00f0, 0x819a, 0x9000, 0x0000 }, { 0x00f0, 0x81b8, 0x9004, 0x0000 },
            { 0x00f0, 0x81d6, 0x9008, 0x0000 }, { 0x00f0, 0x81f4, 0x900c, 0x0000 },
            { 0x00f0, 0x8010, 0x9010, 0x0000 }, { 0x00f0, 0x802d, 0x9014, 0x0000 },
            { 0x00f0, 0x8046, 0x9018, 0xffff } };
OamEntry s_mg_msg_perfect_english_sprite0[7]
        = { { 0x00f0, 0x819a, 0x8000, 0x0000 }, { 0x00f0, 0x81b7, 0x9004, 0x0000 },
            { 0x00f0, 0x81d4, 0xa008, 0x0000 }, { 0x00f0, 0x81f0, 0xb00c, 0x0000 },
            { 0x00f0, 0x800d, 0xc010, 0x0000 }, { 0x00f0, 0x802a, 0x8014, 0x0000 },
            { 0x00f0, 0x8046, 0x9018, 0xffff } };
OamEntry s_mg_msg_quit_german_sprite0[7]
        = { { 0x00f8, 0x41d1, 0xc000, 0x0000 }, { 0x00f8, 0x41df, 0xc002, 0x0000 },
            { 0x00f8, 0x41ec, 0xc004, 0x0000 }, { 0x00f8, 0x41f9, 0xc006, 0x0000 },
            { 0x00f8, 0x4007, 0xc008, 0x0000 }, { 0x00f8, 0x4015, 0xc00a, 0x0000 },
            { 0x00f8, 0x4022, 0xc00c, 0xffff } };
OamEntry s_mg_msg_level_italian_sprite0[7]
        = { { 0x00f8, 0x41d1, 0x8000, 0x0000 }, { 0x00f8, 0x41df, 0x8002, 0x0000 },
            { 0x00f8, 0x41e7, 0x8004, 0x0000 }, { 0x00f8, 0x41f6, 0x8006, 0x0000 },
            { 0x00f8, 0x4005, 0x8008, 0x0000 }, { 0x00f8, 0x4013, 0x800a, 0x0000 },
            { 0x00f8, 0x4021, 0x800c, 0xffff } };
OamEntry s_mg_msg_level_clear_french_sprite0[7]
        = { { 0x00f0, 0x819a, 0x8000, 0x0000 }, { 0x00f0, 0x81b7, 0x9004, 0x0000 },
            { 0x00f0, 0x81d7, 0xa008, 0x0000 }, { 0x00f0, 0x81f5, 0xb00c, 0x0000 },
            { 0x00f0, 0x800e, 0xc010, 0x0000 }, { 0x00f0, 0x8026, 0x8014, 0x0000 },
            { 0x00f0, 0x8043, 0x9018, 0xffff } };
OamEntry s_mg_msg_two_pair_french_sprite0[7]
        = { { 0x00f8, 0x41cf, 0xc000, 0x0000 }, { 0x00f8, 0x41e5, 0xc002, 0x0000 },
            { 0x00f8, 0x41f2, 0xc004, 0x0000 }, { 0x00f8, 0x4000, 0xc006, 0x0000 },
            { 0x00f8, 0x4009, 0xc008, 0x0000 }, { 0x00f8, 0x4017, 0xc00a, 0x0000 },
            { 0x00f8, 0x4024, 0xc00c, 0xffff } };
OamEntry s_mg_msg_retry_french_sprite0[7]
        = { { 0x00f8, 0x41d0, 0xc000, 0x0000 }, { 0x00f8, 0x41de, 0xc002, 0x0000 },
            { 0x00f8, 0x41eb, 0xc004, 0x0000 }, { 0x00f8, 0x41fa, 0xc006, 0x0000 },
            { 0x00f8, 0x4009, 0xc008, 0x0000 }, { 0x00f8, 0x4017, 0xc00a, 0x0000 },
            { 0x00f8, 0x4024, 0xc00c, 0xffff } };
OamEntry s_mg_msg_three_card_italian_sprite0[7]
        = { { 0x00f8, 0x41cd, 0xc000, 0x0000 }, { 0x00f8, 0x41e4, 0xc002, 0x0000 },
            { 0x00f8, 0x41f2, 0xc004, 0x0000 }, { 0x00f8, 0x4001, 0xc006, 0x0000 },
            { 0x00f8, 0x400f, 0xc008, 0x0000 }, { 0x00f8, 0x401d, 0xc00a, 0x0000 },
            { 0x00f8, 0x402b, 0xc00c, 0xffff } };
OamEntry s_mg_msg_retry_german_sprite0[7]
        = { { 0x00f8, 0x41ce, 0xc000, 0x0000 }, { 0x00f8, 0x41dc, 0xc002, 0x0000 },
            { 0x00f8, 0x41eb, 0xc004, 0x0000 }, { 0x00f8, 0x41f9, 0xc006, 0x0000 },
            { 0x00f8, 0x4006, 0xc008, 0x0000 }, { 0x00f8, 0x4016, 0xc00a, 0x0000 },
            { 0x00f8, 0x4024, 0xc00c, 0xffff } };
OamEntry s_mg_msg_four_card_italian_sprite0[7]
        = { { 0x00f8, 0x41cd, 0xc000, 0x0000 }, { 0x00f8, 0x41e4, 0xc002, 0x0000 },
            { 0x00f8, 0x41f2, 0xc004, 0x0000 }, { 0x00f8, 0x4001, 0xc006, 0x0000 },
            { 0x00f8, 0x400f, 0xc008, 0x0000 }, { 0x00f8, 0x401d, 0xc00a, 0x0000 },
            { 0x00f8, 0x402b, 0xc00c, 0xffff } };
OamEntry s_mg_msg_retry_italian_sprite0[7]
        = { { 0x00f8, 0x41d3, 0xc000, 0x0000 }, { 0x00f8, 0x41e1, 0xc002, 0x0000 },
            { 0x00f8, 0x41ea, 0xc004, 0x0000 }, { 0x00f8, 0x41f9, 0xc006, 0x0000 },
            { 0x00f8, 0x4002, 0xc008, 0x0000 }, { 0x00f8, 0x4011, 0xc00a, 0x0000 },
            { 0x00f8, 0x401f, 0xc00c, 0xffff } };
OamEntry s_mg_msg_draw_french_sprite0[7]
        = { { 0x00f0, 0x819c, 0xc000, 0x0000 }, { 0x00f0, 0x81b9, 0xc004, 0x0000 },
            { 0x00f0, 0x81d7, 0xc008, 0x0000 }, { 0x00f0, 0x81f5, 0xc00c, 0x0000 },
            { 0x00f0, 0x800d, 0xc010, 0x0000 }, { 0x00f0, 0x8025, 0xc014, 0x0000 },
            { 0x00f0, 0x8044, 0xc018, 0xffff } };
OamEntry s_mg_msg_five_card_italian_sprite0[7]
        = { { 0x00f8, 0x41cd, 0xc000, 0x0000 }, { 0x00f8, 0x41e4, 0xc002, 0x0000 },
            { 0x00f8, 0x41f2, 0xc004, 0x0000 }, { 0x00f8, 0x4001, 0xc006, 0x0000 },
            { 0x00f8, 0x400f, 0xc008, 0x0000 }, { 0x00f8, 0x401d, 0xc00a, 0x0000 },
            { 0x00f8, 0x402b, 0xc00c, 0xffff } };
OamEntry s_mg_msg_draw_spanish_sprite0[7]
        = { { 0x00f0, 0x8196, 0xc000, 0x0000 }, { 0x00f0, 0x81ae, 0xc004, 0x0000 },
            { 0x00f0, 0x81cd, 0xc008, 0x0000 }, { 0x00f0, 0x81ea, 0xc00c, 0x0000 },
            { 0x00f0, 0x8008, 0xc010, 0x0000 }, { 0x00f0, 0x8026, 0xc014, 0x0000 },
            { 0x00f0, 0x8044, 0xc018, 0xffff } };
OamEntry s_mg_msg_five_card_spanish_sprite0[7]
        = { { 0x00f8, 0x41cf, 0xc000, 0x0000 }, { 0x00f8, 0x41dd, 0xc002, 0x0000 },
            { 0x00f8, 0x41ea, 0xc004, 0x0000 }, { 0x00f8, 0x41f9, 0xc006, 0x0000 },
            { 0x00f8, 0x4008, 0xc008, 0x0000 }, { 0x00f8, 0x4018, 0xc00c, 0x0000 },
            { 0x00f8, 0x4025, 0xc00e, 0xffff } };
OamEntry s_mg_msg_retry_spanish_sprite0[7]
        = { { 0x00f8, 0x41ca, 0xc000, 0x0000 }, { 0x00f8, 0x41d9, 0xc002, 0x0000 },
            { 0x00f8, 0x41e7, 0xc004, 0x0000 }, { 0x00f8, 0x41f5, 0xc006, 0x0000 },
            { 0x00f8, 0x400b, 0xc008, 0x0000 }, { 0x00f8, 0x401b, 0xc00a, 0x0000 },
            { 0x00f8, 0x4028, 0xc00c, 0xffff } };
OamEntry s_mg_msg_too_bad_french_sprite0[7]
        = { { 0x00f0, 0x8195, 0x9000, 0x0000 }, { 0x00f0, 0x81b3, 0x9004, 0x0000 },
            { 0x00f0, 0x81d1, 0x9008, 0x0000 }, { 0x00f0, 0x81f0, 0x900c, 0x0000 },
            { 0x00f0, 0x800f, 0x9010, 0x0000 }, { 0x00f0, 0x802c, 0x9014, 0x0000 },
            { 0x00f0, 0x804b, 0x9018, 0xffff } };
OamEntry s_mg_msg_start_german_sprite0[8]
        = { { 0x00f0, 0x818c, 0xa000, 0x0000 }, { 0x00f0, 0x81aa, 0xa004, 0x0000 },
            { 0x00f0, 0x81c7, 0xa008, 0x0000 }, { 0x00f0, 0x81e0, 0xa00c, 0x0000 },
            { 0x00f0, 0x81f8, 0xa010, 0x0000 }, { 0x00f0, 0x8016, 0xa014, 0x0000 },
            { 0x00f0, 0x8035, 0xa018, 0x0000 }, { 0x00f0, 0x8052, 0xa01c, 0xffff } };
OamEntry s_mg_msg_start_spanish_sprite0[8]
        = { { 0x00f0, 0x8187, 0xa000, 0x0000 }, { 0x00f0, 0x81a4, 0xa004, 0x0000 },
            { 0x00f0, 0x81c2, 0xa008, 0x0000 }, { 0x00f0, 0x81e0, 0xa00c, 0x0000 },
            { 0x00f0, 0x81fd, 0xa010, 0x0000 }, { 0x00f0, 0x801d, 0xa014, 0x0000 },
            { 0x00f0, 0x803b, 0xa018, 0x0000 }, { 0x00f0, 0x8059, 0xa01c, 0xffff } };
OamEntry s_mg_msg_you_win_italian_sprite0[8]
        = { { 0x00f0, 0x818c, 0xa000, 0x0000 }, { 0x00f0, 0x81aa, 0xa004, 0x0000 },
            { 0x00f0, 0x81c2, 0xa008, 0x0000 }, { 0x00f0, 0x81ea, 0xa00c, 0x0000 },
            { 0x00f0, 0x8002, 0xa010, 0x0000 }, { 0x00f0, 0x801a, 0xa014, 0x0000 },
            { 0x00f0, 0x8038, 0xa018, 0x0000 }, { 0x00f0, 0x8051, 0xa01c, 0xffff } };
OamEntry s_mg_msg_three_card_english_sprite0[8]
        = { { 0x00f8, 0x400c, 0xc008, 0x0000 }, { 0x00f8, 0x41b8, 0xc000, 0x0000 },
            { 0x00f8, 0x41d0, 0xc002, 0x0000 }, { 0x00f8, 0x41de, 0xc004, 0x0000 },
            { 0x00f8, 0x41f4, 0xc006, 0x0000 }, { 0x00f8, 0x4018, 0xc00a, 0x0000 },
            { 0x00f8, 0x4023, 0xc00c, 0x0000 }, { 0x00f8, 0x4031, 0xc00e, 0xffff } };
OamEntry s_mg_msg_four_card_english_sprite0[8]
        = { { 0x00f8, 0x41b8, 0xc000, 0x0000 }, { 0x00f8, 0x41d0, 0xc002, 0x0000 },
            { 0x00f8, 0x41de, 0xc004, 0x0000 }, { 0x00f8, 0x41f4, 0xc006, 0x0000 },
            { 0x00f8, 0x400c, 0xc008, 0x0000 }, { 0x00f8, 0x4018, 0xc00a, 0x0000 },
            { 0x00f8, 0x4023, 0xc00c, 0x0000 }, { 0x00f8, 0x4031, 0xc00e, 0xffff } };
OamEntry s_mg_msg_perfect_german_sprite0[8]
        = { { 0x00f0, 0x818f, 0x8000, 0x0000 }, { 0x00f0, 0x81ab, 0x9004, 0x0000 },
            { 0x00f0, 0x81cb, 0xa008, 0x0000 }, { 0x00f0, 0x81e8, 0xb00c, 0x0000 },
            { 0x00f0, 0x8004, 0xc010, 0x0000 }, { 0x00f0, 0x8023, 0x8014, 0x0000 },
            { 0x00f0, 0x8041, 0x9018, 0x0000 }, { 0x00f0, 0x8059, 0xa01c, 0xffff } };
OamEntry s_mg_msg_perfect_italian_sprite0[8]
        = { { 0x00f0, 0x818a, 0x8000, 0x0000 }, { 0x00f0, 0x81a6, 0x9004, 0x0000 },
            { 0x00f0, 0x81c6, 0xa008, 0x0000 }, { 0x00f0, 0x81e3, 0xb00c, 0x0000 },
            { 0x00f0, 0x81ff, 0xc010, 0x0000 }, { 0x00f0, 0x801e, 0x8014, 0x0000 },
            { 0x00f0, 0x803c, 0x9018, 0x0000 }, { 0x00f0, 0x8055, 0xa01c, 0xffff } };
OamEntry s_mg_msg_perfect_spanish_sprite0[8]
        = { { 0x00f0, 0x818b, 0x8000, 0x0000 }, { 0x00f0, 0x81a7, 0x9004, 0x0000 },
            { 0x00f0, 0x81c7, 0xa008, 0x0000 }, { 0x00f0, 0x81e4, 0xb00c, 0x0000 },
            { 0x00f0, 0x8000, 0xc010, 0x0000 }, { 0x00f0, 0x8020, 0x8014, 0x0000 },
            { 0x00f0, 0x803d, 0x9018, 0x0000 }, { 0x00f0, 0x8056, 0xa01c, 0xffff } };
OamEntry s_mg_msg_super_esper_english_sprite0[8]
        = { { 0x00f0, 0x8196, 0x9000, 0x0000 }, { 0x00f0, 0x81b3, 0x9004, 0x0000 },
            { 0x00f0, 0x81d1, 0x9008, 0x0000 }, { 0x00f0, 0x81ee, 0x900c, 0x0000 },
            { 0x00f0, 0x800a, 0x9010, 0x0000 }, { 0x00f0, 0x8022, 0x9014, 0x0000 },
            { 0x00f0, 0x803a, 0x900c, 0x0000 }, { 0x00ef, 0x8050, 0x9018, 0xffff } };
OamEntry s_mg_msg_time_over_english_sprite0[8]
        = { { 0x00f0, 0x8187, 0x9000, 0x0000 }, { 0x00f0, 0x819f, 0x9004, 0x0000 },
            { 0x00f0, 0x81b4, 0x9008, 0x0000 }, { 0x00f0, 0x81cf, 0x900c, 0x0000 },
            { 0x00f0, 0x81f7, 0x9004, 0x0000 }, { 0x00f0, 0x800f, 0x9010, 0x0000 },
            { 0x00f0, 0x8038, 0x9014, 0x0000 }, { 0x00f0, 0x8054, 0x9018, 0xffff } };
OamEntry s_mg_msg_three_card_german_sprite0[8]
        = { { 0x00f8, 0x41c5, 0xc000, 0x0000 }, { 0x00f8, 0x41de, 0xc002, 0x0000 },
            { 0x00f8, 0x41ed, 0xc004, 0x0000 }, { 0x00f8, 0x41fb, 0xc006, 0x0000 },
            { 0x00f8, 0x4004, 0xc008, 0x0000 }, { 0x00f8, 0x4011, 0xc00a, 0x0000 },
            { 0x00f8, 0x401f, 0xc00c, 0x0000 }, { 0x00f8, 0x402d, 0xc00e, 0xffff } };
OamEntry s_mg_msg_four_card_german_sprite0[8]
        = { { 0x00f8, 0x41c5, 0xc000, 0x0000 }, { 0x00f8, 0x41de, 0xc002, 0x0000 },
            { 0x00f8, 0x41ed, 0xc004, 0x0000 }, { 0x00f8, 0x41fb, 0xc006, 0x0000 },
            { 0x00f8, 0x4004, 0xc008, 0x0000 }, { 0x00f8, 0x4011, 0xc00a, 0x0000 },
            { 0x00f8, 0x401f, 0xc00c, 0x0000 }, { 0x00f8, 0x402d, 0xc00e, 0xffff } };
OamEntry s_mg_msg_time_over_spanish_sprite0[8]
        = { { 0x00f0, 0x8190, 0x9000, 0x0000 }, { 0x00f0, 0x81ab, 0x9004, 0x0000 },
            { 0x00f0, 0x81c4, 0x9008, 0x0000 }, { 0x00f0, 0x81dd, 0x900c, 0x0000 },
            { 0x00f0, 0x81f9, 0x9010, 0x0000 }, { 0x00f0, 0x8015, 0x9014, 0x0000 },
            { 0x00f0, 0x8032, 0x9018, 0x0000 }, { 0x00f0, 0x804f, 0x901c, 0xffff } };
OamEntry s_mg_msg_game_over_french_sprite0[8]
        = { { 0x00f0, 0x8187, 0x9000, 0x0000 }, { 0x00f0, 0x81a3, 0x9004, 0x0000 },
            { 0x00f0, 0x81bd, 0x9008, 0x0000 }, { 0x00f0, 0x81d6, 0x900c, 0x0000 },
            { 0x00f0, 0x8007, 0x9010, 0x0000 }, { 0x00f0, 0x8021, 0x9014, 0x0000 },
            { 0x00f0, 0x803a, 0x900c, 0x0000 }, { 0x00f0, 0x8058, 0x9018, 0xffff } };
OamEntry s_mg_msg_game_over_german_sprite0[8]
        = { { 0x00f0, 0x8187, 0x9000, 0x0000 }, { 0x00f0, 0x81a3, 0x9004, 0x0000 },
            { 0x00f0, 0x81bd, 0x9008, 0x0000 }, { 0x00f0, 0x81d6, 0x900c, 0x0000 },
            { 0x00f0, 0x8007, 0x9010, 0x0000 }, { 0x00f0, 0x8021, 0x9014, 0x0000 },
            { 0x00f0, 0x803a, 0x900c, 0x0000 }, { 0x00f0, 0x8058, 0x9018, 0xffff } };
OamEntry s_mg_msg_game_over_italian_sprite0[8]
        = { { 0x00f0, 0x8187, 0x9000, 0x0000 }, { 0x00f0, 0x81a3, 0x9004, 0x0000 },
            { 0x00f0, 0x81bd, 0x9008, 0x0000 }, { 0x00f0, 0x81d6, 0x900c, 0x0000 },
            { 0x00f0, 0x8007, 0x9010, 0x0000 }, { 0x00f0, 0x8021, 0x9014, 0x0000 },
            { 0x00f0, 0x803a, 0x900c, 0x0000 }, { 0x00f0, 0x8058, 0x9018, 0xffff } };
OamEntry s_mg_msg_game_over_spanish_sprite0[8]
        = { { 0x00f0, 0x8187, 0x9000, 0x0000 }, { 0x00f0, 0x81a3, 0x9004, 0x0000 },
            { 0x00f0, 0x81bd, 0x9008, 0x0000 }, { 0x00f0, 0x81d6, 0x900c, 0x0000 },
            { 0x00f0, 0x8007, 0x9010, 0x0000 }, { 0x00f0, 0x8021, 0x9014, 0x0000 },
            { 0x00f0, 0x803a, 0x900c, 0x0000 }, { 0x00f0, 0x8058, 0x9018, 0xffff } };
OamEntry s_mg_msg_game_over_english_sprite0[8]
        = { { 0x00f0, 0x8187, 0x9000, 0x0000 }, { 0x00f0, 0x81a3, 0x9004, 0x0000 },
            { 0x00f0, 0x81bd, 0x9008, 0x0000 }, { 0x00f0, 0x81d6, 0x900c, 0x0000 },
            { 0x00f0, 0x8007, 0x9010, 0x0000 }, { 0x00f0, 0x8021, 0x9014, 0x0000 },
            { 0x00f0, 0x803a, 0x900c, 0x0000 }, { 0x00f0, 0x8058, 0x9018, 0xffff } };
OamEntry s_mg_msg_result_hi_score_german_sprite0[9]
        = { { 0x00f8, 0x41c1, 0xa000, 0x0000 }, { 0x00f8, 0x41cd, 0xa002, 0x0000 },
            { 0x00f8, 0x41d9, 0xa004, 0x0000 }, { 0x00f8, 0x41e7, 0xa000, 0x0000 },
            { 0x00f8, 0x41f6, 0xa006, 0x0000 }, { 0x00f8, 0x4004, 0xa008, 0x0000 },
            { 0x00f8, 0x4013, 0xa00a, 0x0000 }, { 0x00f8, 0x4021, 0xa00c, 0x0000 },
            { 0x00f8, 0x402f, 0xa00e, 0xffff } };
OamEntry s_mg_msg_result_hi_score_english_sprite0[9]
        = { { 0x00f8, 0x41be, 0xa000, 0x0000 }, { 0x00f8, 0x41ca, 0xa002, 0x0000 },
            { 0x00f8, 0x41d6, 0xa004, 0x0000 }, { 0x00f8, 0x41e4, 0xa000, 0x0000 },
            { 0x00f8, 0x41fe, 0xa006, 0x0000 }, { 0x00f8, 0x400c, 0xa008, 0x0000 },
            { 0x00f8, 0x401b, 0xa00a, 0x0000 }, { 0x00f8, 0x4029, 0xa00c, 0x0000 },
            { 0x00f8, 0x4037, 0xa00e, 0xffff } };
OamEntry s_mg_msg_start_french_sprite0[9]
        = { { 0x00f0, 0x81a6, 0xa000, 0x0000 }, { 0x00f0, 0x81b8, 0xa004, 0x0000 },
            { 0x00f0, 0x81ca, 0xa008, 0x0000 }, { 0x00f0, 0x81df, 0xa008, 0x0000 },
            { 0x00f0, 0x81f3, 0xa014, 0x0000 }, { 0x00f0, 0x8005, 0xa00c, 0x0000 },
            { 0x00f0, 0x8016, 0xa010, 0x0000 }, { 0x00f0, 0x8027, 0xa014, 0x0000 },
            { 0x00f0, 0x8039, 0xa018, 0xffff } };
OamEntry s_mg_msg_full_house_german_sprite0[9]
        = { { 0x00f8, 0x41bb, 0xc000, 0x0000 }, { 0x00f8, 0x41c9, 0xc002, 0x0000 },
            { 0x00f8, 0x41d7, 0xc004, 0x0000 }, { 0x00f8, 0x41e5, 0xc006, 0x0000 },
            { 0x00f8, 0x41fe, 0xc008, 0x0000 }, { 0x00f8, 0x400d, 0xc00a, 0x0000 },
            { 0x00f8, 0x401b, 0xc00c, 0x0000 }, { 0x00f8, 0x402a, 0xc00e, 0x0000 },
            { 0x00f8, 0x4038, 0xc010, 0xffff } };
OamEntry s_mg_msg_super_esper_spanish_sprite0[9]
        = { { 0x00f0, 0x818d, 0x9000, 0x0000 }, { 0x00f0, 0x81ac, 0x9004, 0x0000 },
            { 0x00f0, 0x81c5, 0x9008, 0x0000 }, { 0x80f0, 0x81e4, 0x900c, 0x0000 },
            { 0x00f0, 0x81f0, 0x900e, 0x0000 }, { 0x80f0, 0x800d, 0x900c, 0x0000 },
            { 0x00f0, 0x801a, 0x9012, 0x0000 }, { 0x00f0, 0x8035, 0x9016, 0x0000 },
            { 0x00f0, 0x8055, 0x901a, 0xffff } };
OamEntry s_mg_msg_full_house_english_sprite0[9]
        = { { 0x00f8, 0x41bb, 0xc000, 0x0000 }, { 0x00f8, 0x41c9, 0xc002, 0x0000 },
            { 0x00f8, 0x41d7, 0xc004, 0x0000 }, { 0x00f8, 0x41e5, 0xc006, 0x0000 },
            { 0x00f8, 0x41fe, 0xc008, 0x0000 }, { 0x00f8, 0x400d, 0xc00a, 0x0000 },
            { 0x00f8, 0x401b, 0xc00c, 0x0000 }, { 0x00f8, 0x402a, 0xc00e, 0x0000 },
            { 0x00f8, 0x4038, 0xc010, 0xffff } };
OamEntry s_mg_msg_retry_english_sprite0[9]
        = { { 0x00f8, 0x41c8, 0xc000, 0x0000 }, { 0x00f8, 0x41d2, 0xc002, 0x0000 },
            { 0x00f8, 0x41dd, 0xc004, 0x0000 }, { 0x00f8, 0x41ea, 0xc006, 0x0000 },
            { 0x00f8, 0x41fc, 0xc008, 0x0000 }, { 0x00f8, 0x4009, 0xc00a, 0x0000 },
            { 0x00f8, 0x4015, 0xc008, 0x0000 }, { 0x00f8, 0x401f, 0xc00c, 0x0000 },
            { 0x00f8, 0x4029, 0xc00e, 0xffff } };
OamEntry s_mg_msg_level_clear_german_sprite0[9]
        = { { 0x00f0, 0x81a9, 0x8000, 0x0000 }, { 0x00f0, 0x81be, 0x9004, 0x0000 },
            { 0x00f0, 0x81cd, 0xa008, 0x0000 }, { 0x00f0, 0x81df, 0xb00c, 0x0000 },
            { 0x00f0, 0x81f2, 0xc010, 0x0000 }, { 0x00f0, 0x8003, 0x8014, 0x0000 },
            { 0x00f0, 0x801b, 0x9018, 0x0000 }, { 0x00f0, 0x802f, 0xa018, 0x0000 },
            { 0x00f0, 0x8040, 0xb01c, 0xffff } };
OamEntry s_mg_msg_hi_score_german_sprite0[9]
        = { { 0x00f0, 0x8188, 0x8000, 0x0000 }, { 0x00f0, 0x819f, 0x9004, 0x0000 },
            { 0x00f0, 0x81b4, 0xa008, 0x0000 }, { 0x00f0, 0x81ce, 0xb000, 0x0000 },
            { 0x00f0, 0x81ea, 0xc00c, 0x0000 }, { 0x00f0, 0x8005, 0x9010, 0x0000 },
            { 0x00f0, 0x801f, 0xa014, 0x0000 }, { 0x00f0, 0x803b, 0xb018, 0x0000 },
            { 0x00f0, 0x8055, 0xc01c, 0xffff } };
OamEntry s_mg_msg_hi_score_english_sprite0[9]
        = { { 0x00f0, 0x8181, 0x8000, 0x0000 }, { 0x00f0, 0x8198, 0x9004, 0x0000 },
            { 0x00f0, 0x81ad, 0xa008, 0x0000 }, { 0x00f0, 0x81c8, 0xb000, 0x0000 },
            { 0x00f0, 0x81f2, 0xc00c, 0x0000 }, { 0x00f0, 0x800d, 0x9010, 0x0000 },
            { 0x00f0, 0x8027, 0xa014, 0x0000 }, { 0x00f0, 0x8043, 0xb018, 0x0000 },
            { 0x00f0, 0x805d, 0xc01c, 0xffff } };
OamEntry s_mg_msg_esper_spanish_sprite0[10]
        = { { 0x00f0, 0x819e, 0x9000, 0x0000 }, { 0x00f0, 0x81b7, 0x9004, 0x0000 },
            { 0x00f0, 0x81c9, 0x9008, 0x0000 }, { 0x80f0, 0x81e2, 0x900c, 0x0000 },
            { 0x00f0, 0x81e9, 0x900e, 0x0000 }, { 0x00f0, 0x81fa, 0x9012, 0x0000 },
            { 0x00f0, 0x800c, 0x9008, 0x0000 }, { 0x00f0, 0x801d, 0x9016, 0x0000 },
            { 0x80f0, 0x8035, 0x901a, 0x0000 }, { 0x00f0, 0x8042, 0x901c, 0xffff } };
OamEntry s_mg_msg_dislike_english_sprite0[10]
        = { { 0x00f0, 0x8180, 0x9000, 0x0000 }, { 0x00f0, 0x8194, 0x9004, 0x0000 },
            { 0x00f0, 0x81a9, 0x9008, 0x0000 }, { 0x00f0, 0x81c1, 0x900c, 0x0000 },
            { 0x00f0, 0x81d7, 0x9010, 0x0000 }, { 0x00f0, 0x81fb, 0x9014, 0x0000 },
            { 0x00f0, 0x8011, 0x900c, 0x0000 }, { 0x00f0, 0x8034, 0x9018, 0x0000 },
            { 0x00f0, 0x8049, 0x9004, 0x0000 }, { 0x00f0, 0x8060, 0x901c, 0xffff } };
OamEntry s_mg_msg_too_bad_spanish_sprite0[10]
        = { { 0x00f0, 0x819a, 0x9000, 0x0000 }, { 0x00f0, 0x81ae, 0x9004, 0x0000 },
            { 0x00f0, 0x81c0, 0x9008, 0x0000 }, { 0x00f0, 0x81cf, 0x9004, 0x0000 },
            { 0x00f0, 0x81f2, 0x900c, 0x0000 }, { 0x00f0, 0x8005, 0x9010, 0x0000 },
            { 0x00f0, 0x8016, 0x9014, 0x0000 }, { 0x00f0, 0x8027, 0x9018, 0x0000 },
            { 0x00f0, 0x8037, 0x901c, 0x0000 }, { 0x00f0, 0x8049, 0x9014, 0xffff } };
OamEntry s_mg_msg_esper_german_sprite0[11]
        = { { 0x00f0, 0x819a, 0x9000, 0x0000 }, { 0x80f0, 0x81b2, 0x9004, 0x0000 },
            { 0x00f0, 0x81ba, 0x9006, 0x0000 }, { 0x80f0, 0x81d3, 0x900a, 0x0000 },
            { 0x80f0, 0x81e3, 0x900c, 0x0000 }, { 0x00f0, 0x81fb, 0x9000, 0x0000 },
            { 0x80f0, 0x8013, 0x900e, 0x0000 }, { 0x80f0, 0x8020, 0x9010, 0x0000 },
            { 0x00f0, 0x8028, 0x9012, 0x0000 }, { 0x00f0, 0x8038, 0x9016, 0x0000 },
            { 0x80f0, 0x8050, 0x901a, 0xffff } };
OamEntry s_mg_msg_esper_italian_sprite0[11]
        = { { 0x80f0, 0x81a5, 0x9000, 0x0000 }, { 0x80f0, 0x81b3, 0x9002, 0x0000 },
            { 0x80f0, 0x81c1, 0x9004, 0x0000 }, { 0x80f0, 0x81dc, 0x9006, 0x0000 },
            { 0x80f0, 0x81ea, 0x9008, 0x0000 }, { 0x00f0, 0x81f1, 0x900a, 0x0000 },
            { 0x00f0, 0x8001, 0x900e, 0x0000 }, { 0x00f0, 0x8012, 0x9012, 0x0000 },
            { 0x80f0, 0x802b, 0x9016, 0x0000 }, { 0x00f0, 0x8034, 0x9018, 0x0000 },
            { 0x80f0, 0x804e, 0x901c, 0xffff } };
OamEntry s_mg_msg_no_pair_italian_sprite0[11]
        = { { 0x00f8, 0x41ae, 0xc000, 0x0000 }, { 0x00f8, 0x41bc, 0xc002, 0x0000 },
            { 0x00f8, 0x41d4, 0xc004, 0x0000 }, { 0x00f8, 0x41e2, 0xc006, 0x0000 },
            { 0x00f8, 0x41ef, 0xc008, 0x0000 }, { 0x00f8, 0x4007, 0xc00a, 0x0000 },
            { 0x00f8, 0x4015, 0xc00c, 0x0000 }, { 0x00f8, 0x401e, 0xc00e, 0x0000 },
            { 0x00f8, 0x402b, 0xc010, 0x0000 }, { 0x00f8, 0x4039, 0xc012, 0x0000 },
            { 0x00f8, 0x4047, 0xc014, 0xffff } };
OamEntry s_mg_msg_super_esper_italian_sprite0[11]
        = { { 0x00f0, 0x8195, 0x9000, 0x0000 }, { 0x00f0, 0x81a7, 0x9004, 0x0000 },
            { 0x80f0, 0x81c0, 0x9008, 0x0000 }, { 0x80f0, 0x81d7, 0x9008, 0x0000 },
            { 0x00f0, 0x81e7, 0x900a, 0x0000 }, { 0x00f0, 0x81fc, 0x900e, 0x0000 },
            { 0x00f0, 0x800d, 0x9012, 0x0000 }, { 0x00f0, 0x801d, 0x9016, 0x0000 },
            { 0x00f0, 0x8030, 0x901a, 0x0000 }, { 0x80f0, 0x805b, 0x901e, 0x0000 },
            { 0x80f0, 0x8046, 0x9008, 0xffff } };
OamEntry s_mg_msg_time_over_french_sprite0[11]
        = { { 0x00f0, 0x8196, 0x9000, 0x0000 }, { 0x80f0, 0x81af, 0x9004, 0x0000 },
            { 0x00f0, 0x81b8, 0x9006, 0x0000 }, { 0x00f0, 0x81cb, 0x900a, 0x0000 },
            { 0x00f0, 0x81dc, 0x900e, 0x0000 }, { 0x80f0, 0x8002, 0x9004, 0x0000 },
            { 0x00f0, 0x800a, 0x9012, 0x0000 }, { 0x00f0, 0x801c, 0x9016, 0x0000 },
            { 0x00f0, 0x802e, 0x901a, 0x0000 }, { 0x80f0, 0x8046, 0x901e, 0x0000 },
            { 0x80f0, 0x8055, 0x9004, 0xffff } };
OamEntry s_mg_msg_where_german_sprite0[11]
        = { { 0x00f8, 0x41a8, 0xa000, 0x0000 }, { 0x00f8, 0x41b9, 0xa002, 0x0000 },
            { 0x00f8, 0x41cf, 0xa004, 0x0000 }, { 0x00f8, 0x41db, 0xa006, 0x0000 },
            { 0x00f8, 0x41eb, 0xa008, 0x0000 }, { 0x00f8, 0x4002, 0xa00a, 0x0000 },
            { 0x00f8, 0x4010, 0xa00c, 0x0000 }, { 0x00f8, 0x401f, 0xa00e, 0x0000 },
            { 0x00f8, 0x402d, 0xa010, 0x0000 }, { 0x00f8, 0x403d, 0xa012, 0x0000 },
            { 0x00f8, 0x4048, 0xa014, 0xffff } };
OamEntry s_mg_msg_two_pair_spanish_sprite0[11]
        = { { 0x00f8, 0x41ae, 0xc000, 0x0000 }, { 0x00f8, 0x41bc, 0xc002, 0x0000 },
            { 0x00f8, 0x41cb, 0xc004, 0x0000 }, { 0x00f8, 0x41d9, 0xc006, 0x0000 },
            { 0x00f8, 0x41e7, 0xc008, 0x0000 }, { 0x00f8, 0x41ff, 0xc00a, 0x0000 },
            { 0x00f8, 0x400c, 0xc00c, 0x0000 }, { 0x00f8, 0x401a, 0xc00e, 0x0000 },
            { 0x00f8, 0x4028, 0xc010, 0x0000 }, { 0x00f8, 0x4035, 0xc012, 0x0000 },
            { 0x00f8, 0x4044, 0xc014, 0xffff } };
OamEntry s_mg_msg_where_italian_sprite0[11]
        = { { 0x00f8, 0x41b0, 0xa000, 0x0000 }, { 0x00f8, 0x41bd, 0xa002, 0x0000 },
            { 0x00f8, 0x41cd, 0xa004, 0x0000 }, { 0x00f8, 0x41dd, 0xa006, 0x0000 },
            { 0x00f8, 0x41e3, 0xa008, 0x0000 }, { 0x00f8, 0x41fc, 0xa00a, 0x0000 },
            { 0x00f8, 0x400a, 0xa00c, 0x0000 }, { 0x00f8, 0x4019, 0xa00e, 0x0000 },
            { 0x00f8, 0x4027, 0xa010, 0x0000 }, { 0x00f8, 0x4037, 0xa012, 0x0000 },
            { 0x00f8, 0x4042, 0xa014, 0xffff } };
OamEntry s_mg_msg_super_esper_french_sprite0[11]
        = { { 0x00f0, 0x819f, 0x9000, 0x0000 }, { 0x00f0, 0x81b2, 0x9004, 0x0000 },
            { 0x00f0, 0x81c4, 0x9008, 0x0000 }, { 0x80f0, 0x81dc, 0x900c, 0x0000 },
            { 0x00f0, 0x81e5, 0x900e, 0x0000 }, { 0x00f0, 0x81f6, 0x9012, 0x0000 },
            { 0x00f0, 0x8007, 0x9004, 0x0000 }, { 0x00f0, 0x8019, 0x9008, 0x0000 },
            { 0x00f0, 0x8028, 0x9016, 0x0000 }, { 0x80f0, 0x803e, 0x901a, 0x0000 },
            { 0x80f0, 0x804e, 0x901c, 0xffff } };
OamEntry s_mg_msg_where_french_sprite0[11]
        = { { 0x00f8, 0x41a8, 0xa000, 0x0000 }, { 0x00f8, 0x41b7, 0xa002, 0x0000 },
            { 0x00f8, 0x41cf, 0xa004, 0x0000 }, { 0x00f8, 0x41db, 0xa006, 0x0000 },
            { 0x00f8, 0x41eb, 0xa008, 0x0000 }, { 0x00f8, 0x4002, 0xa00a, 0x0000 },
            { 0x00f8, 0x4010, 0xa00c, 0x0000 }, { 0x00f8, 0x401f, 0xa00e, 0x0000 },
            { 0x00f8, 0x402d, 0xa010, 0x0000 }, { 0x00f8, 0x403d, 0xa012, 0x0000 },
            { 0x00f8, 0x4048, 0xa014, 0xffff } };
OamEntry s_mg_msg_two_pair_italian_sprite0[12]
        = { { 0x00f8, 0x41aa, 0xc000, 0x0000 }, { 0x00f8, 0x41b8, 0xc002, 0x0000 },
            { 0x00f8, 0x41c7, 0xc004, 0x0000 }, { 0x00f8, 0x41d6, 0xc006, 0x0000 },
            { 0x00f8, 0x41e5, 0xc008, 0x0000 }, { 0x00f8, 0x41ed, 0xc00a, 0x0000 },
            { 0x00f8, 0x4006, 0xc00c, 0x0000 }, { 0x00f8, 0x4014, 0xc00e, 0x0000 },
            { 0x00f8, 0x4023, 0xc010, 0x0000 }, { 0x00f8, 0x4032, 0xc012, 0x0000 },
            { 0x00f8, 0x4041, 0xc014, 0x0000 }, { 0x00f8, 0x4049, 0xc016, 0xffff } };
OamEntry s_mg_msg_time_over_italian_sprite0[12]
        = { { 0x00f0, 0x8192, 0x9000, 0x0000 }, { 0x80f0, 0x81ab, 0x9004, 0x0000 },
            { 0x00f0, 0x81b3, 0x9006, 0x0000 }, { 0x80f0, 0x81cd, 0x900a, 0x0000 },
            { 0x80f0, 0x81db, 0x9014, 0x0000 }, { 0x00f0, 0x81f0, 0x900c, 0x0000 },
            { 0x00f0, 0x8001, 0x9010, 0x0000 }, { 0x00f0, 0x8016, 0x901a, 0x0000 },
            { 0x80f0, 0x802c, 0x901e, 0x0000 }, { 0x00f0, 0x8035, 0x9016, 0x0000 },
            { 0x00f0, 0x8045, 0x9000, 0x0000 }, { 0x80f0, 0x805c, 0x9014, 0xffff } };
OamEntry s_mg_msg_result_hi_score_french_sprite0[13]
        = { { 0x00f8, 0x41a4, 0xa000, 0x0000 }, { 0x00f8, 0x41b3, 0xa002, 0x0000 },
            { 0x00f8, 0x41c0, 0xa004, 0x0000 }, { 0x00f8, 0x41c8, 0xa006, 0x0000 },
            { 0x00f8, 0x41d6, 0xa008, 0x0000 }, { 0x00f8, 0x41e4, 0xa00a, 0x0000 },
            { 0x00f8, 0x41f1, 0xa00c, 0x0000 }, { 0x00f8, 0x41ff, 0xa00e, 0x0000 },
            { 0x00f8, 0x4016, 0xa010, 0x0000 }, { 0x00f8, 0x4025, 0xa012, 0x0000 },
            { 0x00f8, 0x4033, 0xa014, 0x0000 }, { 0x00f8, 0x4042, 0xa016, 0x0000 },
            { 0x00f8, 0x4050, 0xa018, 0xffff } };
OamEntry s_mg_msg_where_english_sprite0[13]
        = { { 0x00f8, 0x41a4, 0xa000, 0x0000 }, { 0x00f8, 0x41b3, 0xa002, 0x0000 },
            { 0x00f8, 0x41c1, 0xa004, 0x0000 }, { 0x00f8, 0x41ce, 0xa006, 0x0000 },
            { 0x00f8, 0x41dc, 0xa008, 0x0000 }, { 0x00f8, 0x41e6, 0xa00a, 0x0000 },
            { 0x00f8, 0x41f1, 0xa00c, 0x0000 }, { 0x00f8, 0x400b, 0xa00e, 0x0000 },
            { 0x00f8, 0x4019, 0xa010, 0x0000 }, { 0x00f8, 0x4028, 0xa012, 0x0000 },
            { 0x00f8, 0x4036, 0xa014, 0x0000 }, { 0x00f8, 0x4042, 0xa016, 0x0000 },
            { 0x00f8, 0x404e, 0xa018, 0xffff } };
OamEntry s_mg_msg_draw_german_sprite0[13]
        = { { 0x00f0, 0x8197, 0xc000, 0x0000 }, { 0x80f0, 0x81b1, 0xc004, 0x0000 },
            { 0x80f0, 0x81c1, 0xc014, 0x0000 }, { 0x80f0, 0x81ce, 0xc004, 0x0000 },
            { 0x00f0, 0x81d6, 0xc006, 0x0000 }, { 0x00f0, 0x81e7, 0xc00a, 0x0000 },
            { 0x80f0, 0x81ff, 0xc00e, 0x0000 }, { 0x80f0, 0x800d, 0xc010, 0x0000 },
            { 0x80f0, 0x8019, 0xc012, 0x0000 }, { 0x80f0, 0x8026, 0xc014, 0x0000 },
            { 0x80f0, 0x8034, 0xc016, 0x0000 }, { 0x80f0, 0x8044, 0xc014, 0x0000 },
            { 0x80f0, 0x8052, 0xc004, 0xffff } };
OamEntry s_mg_msg_hi_score_french_sprite0[13]
        = { { 0x00f0, 0x8192, 0x8000, 0x0000 }, { 0x80f0, 0x81ab, 0x9004, 0x0000 },
            { 0x80f0, 0x81b6, 0xa006, 0x0000 }, { 0x80f0, 0x81c3, 0xb008, 0x0000 },
            { 0x80f0, 0x81d2, 0xc008, 0x0000 }, { 0x80f0, 0x81e1, 0x8004, 0x0000 },
            { 0x00f0, 0x81e9, 0x900a, 0x0000 }, { 0x00f0, 0x81f9, 0xa00e, 0x0000 },
            { 0x00f0, 0x8017, 0xb012, 0x0000 }, { 0x80f0, 0x802e, 0xc016, 0x0000 },
            { 0x80f0, 0x803d, 0x8018, 0x0000 }, { 0x00f0, 0x8044, 0x900e, 0x0000 },
            { 0x80f0, 0x805b, 0xa004, 0xffff } };
OamEntry s_mg_msg_super_esper_german_sprite0[14]
        = { { 0x00f0, 0x818e, 0x9000, 0x0000 }, { 0x80f0, 0x81a7, 0x9004, 0x0000 },
            { 0x80f0, 0x81b6, 0x9006, 0x0000 }, { 0x00f0, 0x81bd, 0x9008, 0x0000 },
            { 0x80f0, 0x81d5, 0x900c, 0x0000 }, { 0x00f0, 0x81dd, 0x900e, 0x0000 },
            { 0x00f0, 0x81ee, 0x9012, 0x0000 }, { 0x00f0, 0x81ff, 0x9000, 0x0000 },
            { 0x00f0, 0x8011, 0x9008, 0x0000 }, { 0x80f0, 0x8028, 0x9016, 0x0000 },
            { 0x80f0, 0x8035, 0x9018, 0x0000 }, { 0x80f0, 0x8042, 0x901a, 0x0000 },
            { 0x80f0, 0x8050, 0x901c, 0x0000 }, { 0x80f0, 0x805f, 0x901e, 0xffff } };
OamEntry s_mg_msg_you_win_german_sprite0[14]
        = { { 0x80f0, 0x8187, 0xa000, 0x0000 }, { 0x00f0, 0x8190, 0xa002, 0x0000 },
            { 0x80f0, 0x81b3, 0xa006, 0x0000 }, { 0x00f0, 0x81ba, 0xa008, 0x0000 },
            { 0x00f0, 0x81cc, 0xa00c, 0x0000 }, { 0x80f0, 0x81e5, 0xa010, 0x0000 },
            { 0x00f0, 0x81f8, 0xa012, 0x0000 }, { 0x80f0, 0x8010, 0xa016, 0x0000 },
            { 0x00f0, 0x8015, 0xa018, 0x0000 }, { 0x80f0, 0x802e, 0xa01c, 0x0000 },
            { 0x80f0, 0x803d, 0xa01e, 0x0000 }, { 0x80f0, 0x804c, 0xa01e, 0x0000 },
            { 0x80f0, 0x805b, 0xa016, 0x0000 }, { 0x80f0, 0x8068, 0xa01e, 0xffff } };
OamEntry s_mg_msg_time_over_german_sprite0[14]
        = { { 0x00f0, 0x8182, 0x9000, 0x0000 }, { 0x80f0, 0x819c, 0x900e, 0x0000 },
            { 0x80f0, 0x81a8, 0x9004, 0x0000 }, { 0x00f0, 0x81ae, 0x9006, 0x0000 },
            { 0x00f0, 0x81cd, 0x9012, 0x0000 }, { 0x80f0, 0x81e6, 0x900a, 0x0000 },
            { 0x80f0, 0x81f6, 0x900c, 0x0000 }, { 0x80f0, 0x8006, 0x900e, 0x0000 },
            { 0x80f0, 0x8015, 0x9010, 0x0000 }, { 0x00f0, 0x801d, 0x9012, 0x0000 },
            { 0x00f0, 0x802f, 0x9016, 0x0000 }, { 0x80f0, 0x8048, 0x901a, 0x0000 },
            { 0x80f0, 0x8057, 0x900e, 0x0000 }, { 0x00f0, 0x805f, 0x901c, 0xffff } };
OamEntry s_mg_msg_where_spanish_sprite0[16]
        = { { 0x00f8, 0x4025, 0xa014, 0x0000 }, { 0x00f8, 0x4033, 0xa016, 0x0000 },
            { 0x00f8, 0x4042, 0xa018, 0x0000 }, { 0x00f8, 0x4050, 0xa01a, 0x0000 },
            { 0x00f8, 0x4060, 0xa01c, 0x0000 }, { 0x00f8, 0x406a, 0xa01e, 0x0000 },
            { 0x00f8, 0x4186, 0xa000, 0x0000 }, { 0x00f8, 0x4197, 0xa002, 0x0000 },
            { 0x00f8, 0x41a5, 0xa004, 0x0000 }, { 0x00f8, 0x41b4, 0xa006, 0x0000 },
            { 0x00f8, 0x41c2, 0xa008, 0x0000 }, { 0x00f8, 0x41d0, 0xa00a, 0x0000 },
            { 0x00f8, 0x41e9, 0xa00c, 0x0000 }, { 0x00f8, 0x41f5, 0xa00e, 0x0000 },
            { 0x00f8, 0x4005, 0xa010, 0x0000 }, { 0x00f8, 0x400f, 0xa012, 0xffff } };

OamEntry* s_mg_msg_three_card_sprites_french = s_mg_msg_three_card_french_sprite0;
OamEntry* s_mg_msg_full_house_sprites_italian = s_mg_msg_full_house_italian_sprite0;
OamEntry* s_mg_msg_two_pair_sprites_german = s_mg_msg_two_pair_german_sprite0;
OamEntry* s_mg_msg_draw_sprites_spanish = s_mg_msg_draw_spanish_sprite0;
OamEntry* s_mg_msg_like_sprites_italian = s_mg_msg_like_italian_sprite0;
OamEntry* s_mg_msg_four_card_sprites_spanish = s_mg_msg_four_card_spanish_sprite0;
OamEntry* s_mg_msg_level_clear_sprites_german = s_mg_msg_level_clear_german_sprite0;
OamEntry* s_mg_msg_level_clear_sprites_italian = s_mg_msg_level_clear_italian_sprite0;
OamEntry* s_mg_msg_two_pair_sprites_italian = s_mg_msg_two_pair_italian_sprite0;
OamEntry* s_mg_msg_two_pair_sprites_spanish = s_mg_msg_two_pair_spanish_sprite0;
OamEntry* s_mg_msg_like_sprites_german = s_mg_msg_like_german_sprite0;
OamEntry* s_mg_msg_four_card_sprites_french = s_mg_msg_four_card_french_sprite0;
OamEntry* s_mg_msg_four_card_sprites_italian = s_mg_msg_four_card_italian_sprite0;
OamEntry* s_mg_msg_like_sprites_spanish = s_mg_msg_like_spanish_sprite0;
OamEntry* s_mg_msg_level_clear_sprites_french = s_mg_msg_level_clear_french_sprite0;
OamEntry* s_mg_msg_one_pair_sprites_italian = s_mg_msg_one_pair_italian_sprite0;
OamEntry* s_mg_msg_one_pair_sprites_spanish = s_mg_msg_one_pair_spanish_sprite0;
OamEntry* s_mg_msg_two_pair_sprites_french = s_mg_msg_two_pair_french_sprite0;
OamEntry* s_mg_msg_quit_sprites_spanish = s_mg_msg_quit_spanish_sprite0;
OamEntry* s_mg_msg_super_esper_sprites_spanish = s_mg_msg_super_esper_spanish_sprite0;
OamEntry* s_mg_msg_super_esper_sprites_english = s_mg_msg_super_esper_english_sprite0;
OamEntry* s_mg_msg_level_clear_sprites_spanish = s_mg_msg_level_clear_spanish_sprite0;
OamEntry* s_mg_msg_one_pair_sprites_french = s_mg_msg_one_pair_french_sprite0;
OamEntry* s_mg_msg_three_card_sprites_italian = s_mg_msg_three_card_italian_sprite0;
OamEntry* s_mg_msg_three_card_sprites_spanish = s_mg_msg_three_card_spanish_sprite0;
OamEntry* s_mg_msg_where_sprites_italian = s_mg_msg_where_italian_sprite0;
OamEntry* s_mg_msg_too_bad_sprites_italian = s_mg_msg_too_bad_italian_sprite0;
OamEntry* s_mg_msg_too_bad_sprites_spanish = s_mg_msg_too_bad_spanish_sprite0;
OamEntry* s_mg_msg_no_pair_sprites_english = s_mg_msg_no_pair_english_sprite0;
OamEntry* s_mg_msg_dislike_sprites_spanish = s_mg_msg_dislike_spanish_sprite0;
OamEntry* s_mg_msg_full_house_sprites_english = s_mg_msg_full_house_english_sprite0;
OamEntry* s_mg_msg_time_over_sprites_english = s_mg_msg_time_over_english_sprite0;
OamEntry* s_mg_msg_one_pair_sprites_german = s_mg_msg_one_pair_german_sprite0;
OamEntry* s_mg_msg_quit_sprites_italian = s_mg_msg_quit_italian_sprite0;
OamEntry* s_mg_msg_too_bad_sprites_german = s_mg_msg_too_bad_german_sprite0;
OamEntry* s_mg_msg_quit_sprites_english = s_mg_msg_quit_english_sprite0;
OamEntry* s_mg_msg_you_win_sprites_english = s_mg_msg_you_win_english_sprite0;
OamEntry* s_mg_msg_game_over_sprites_french = s_mg_msg_game_over_french_sprite0;
OamEntry* s_mg_msg_retry_sprites_english = s_mg_msg_retry_english_sprite0;
OamEntry* s_mg_msg_level_sprites_italian = s_mg_msg_level_italian_sprite0;
OamEntry* s_mg_msg_five_card_sprites_italian = s_mg_msg_five_card_italian_sprite0;
OamEntry* s_mg_msg_goal_sprites_english = s_mg_msg_goal_english_sprite0;
OamEntry* s_mg_msg_hate_sprites_english = s_mg_msg_hate_english_sprite0;
OamEntry* s_mg_msg_hate_sprites_german = s_mg_msg_hate_german_sprite0;
OamEntry* s_mg_msg_no_pair_sprites_italian = s_mg_msg_no_pair_italian_sprite0;
OamEntry* s_mg_msg_time_over_sprites_french = s_mg_msg_time_over_french_sprite0;
OamEntry* s_mg_msg_perfect_sprites_english = s_mg_msg_perfect_english_sprite0;
OamEntry* s_mg_msg_where_sprites_english = s_mg_msg_where_english_sprite0;
OamEntry* s_mg_msg_like_sprites_french = s_mg_msg_like_french_sprite0;
OamEntry* s_mg_msg_time_over_sprites_italian = s_mg_msg_time_over_italian_sprite0;
OamEntry* s_mg_msg_where_sprites_german = s_mg_msg_where_german_sprite0;
OamEntry* s_mg_msg_level_sprites_spanish = s_mg_msg_level_spanish_sprite0;
OamEntry* s_mg_msg_start_sprites_german = s_mg_msg_start_german_sprite0;
OamEntry* s_mg_msg_too_bad_sprites_english = s_mg_msg_too_bad_english_sprite0;
OamEntry* s_mg_msg_perfect_sprites_german = s_mg_msg_perfect_german_sprite0;
OamEntry* s_mg_msg_level_sprites_french = s_mg_msg_level_french_sprite0;
OamEntry* s_mg_msg_four_card_sprites_german = s_mg_msg_four_card_german_sprite0;
OamEntry* s_mg_msg_like_sprites_english = s_mg_msg_like_english_sprite0;
OamEntry* s_mg_msg_five_card_sprites_english = s_mg_msg_five_card_english_sprite0;
OamEntry* s_mg_msg_game_over_sprites_spanish = s_mg_msg_game_over_spanish_sprite0;
OamEntry* s_mg_msg_love_sprites_english = s_mg_msg_love_english_sprite0;
OamEntry* s_mg_msg_game_over_sprites_italian = s_mg_msg_game_over_italian_sprite0;
OamEntry* s_mg_msg_full_house_sprites_spanish = s_mg_msg_full_house_spanish_sprite0;
OamEntry* s_mg_msg_two_pair_sprites_english = s_mg_msg_two_pair_english_sprite0;
OamEntry* s_mg_msg_hi_score_sprites_italian = s_mg_msg_hi_score_italian_sprite0;
OamEntry* s_mg_msg_level_sprites_german = s_mg_msg_level_german_sprite0;
OamEntry* s_mg_msg_start_sprites_french = s_mg_msg_start_french_sprite0;
OamEntry* s_mg_msg_esper_sprites_english = s_mg_msg_esper_english_sprite0;
OamEntry* s_mg_msg_goal_sprites_spanish = s_mg_msg_goal_spanish_sprite0;
OamEntry* s_mg_msg_esper_sprites_french = s_mg_msg_esper_french_sprite0;
OamEntry* s_mg_msg_you_win_sprites_italian = s_mg_msg_you_win_italian_sprite0;
OamEntry* s_mg_msg_result_hi_score_sprites_italian = s_mg_msg_result_hi_score_italian_sprite0;
OamEntry* s_mg_msg_result_hi_score_sprites_spanish = s_mg_msg_result_hi_score_spanish_sprite0;
OamEntry* s_mg_msg_retry_sprites_german = s_mg_msg_retry_german_sprite0;
OamEntry* s_mg_msg_where_sprites_french = s_mg_msg_where_french_sprite0;
OamEntry* s_mg_msg_level_clear_sprites_english = s_mg_msg_level_clear_english_sprite0;
OamEntry* s_mg_msg_you_win_sprites_german = s_mg_msg_you_win_german_sprite0;
OamEntry* s_mg_msg_retry_sprites_french = s_mg_msg_retry_french_sprite0;
OamEntry* s_mg_msg_perfect_sprites_french = s_mg_msg_perfect_french_sprite0;
OamEntry* s_mg_msg_retry_sprites_italian = s_mg_msg_retry_italian_sprite0;
OamEntry* s_mg_msg_you_win_sprites_spanish = s_mg_msg_you_win_spanish_sprite0;
OamEntry* s_mg_msg_draw_sprites_italian = s_mg_msg_draw_italian_sprite0;
OamEntry* s_mg_msg_hate_sprites_french = s_mg_msg_hate_french_sprite0;
OamEntry* s_mg_msg_no_pair_sprites_german = s_mg_msg_no_pair_german_sprite0;
OamEntry* s_mg_msg_time_over_sprites_german = s_mg_msg_time_over_german_sprite0;
OamEntry* s_mg_msg_give_up_sprites = s_mg_msg_give_up_sprite0;
OamEntry* s_mg_msg_hi_score_sprites_german = s_mg_msg_hi_score_german_sprite0;
OamEntry* s_mg_msg_result_hi_score_sprites_english = s_mg_msg_result_hi_score_english_sprite0;
OamEntry* s_mg_msg_one_pair_sprites_english = s_mg_msg_one_pair_english_sprite0;
OamEntry* s_mg_msg_quit_sprites_german = s_mg_msg_quit_german_sprite0;
OamEntry* s_mg_msg_where_sprites_spanish = s_mg_msg_where_spanish_sprite0;
OamEntry* s_mg_msg_draw_sprites_german = s_mg_msg_draw_german_sprite0;
OamEntry* s_mg_msg_goal_sprites_french = s_mg_msg_goal_french_sprite0;
OamEntry* s_mg_msg_quit_sprites_french = s_mg_msg_quit_french_sprite0;
OamEntry* s_mg_msg_start_sprites_english = s_mg_msg_start_english_sprite0;
OamEntry* s_mg_msg_dislike_sprites_english = s_mg_msg_dislike_english_sprite0;
OamEntry* s_mg_msg_goal_sprites_german = s_mg_msg_goal_german_sprite0;
OamEntry* s_mg_msg_start_sprites_italian = s_mg_msg_start_italian_sprite0;
OamEntry* s_mg_msg_three_card_sprites_english = s_mg_msg_three_card_english_sprite0;
OamEntry* s_mg_msg_perfect_sprites_spanish = s_mg_msg_perfect_spanish_sprite0;
OamEntry* s_mg_msg_three_card_sprites_german = s_mg_msg_three_card_german_sprite0;
OamEntry* s_mg_msg_perfect_sprites_italian = s_mg_msg_perfect_italian_sprite0;
OamEntry* s_mg_msg_hi_score_sprites_french = s_mg_msg_hi_score_french_sprite0;
OamEntry* s_mg_msg_dislike_sprites_german = s_mg_msg_dislike_german_sprite0;
OamEntry* s_mg_msg_level_sprites_english = s_mg_msg_level_english_sprite0;
OamEntry* s_mg_msg_game_over_sprites_german = s_mg_msg_game_over_german_sprite0;
OamEntry* s_mg_msg_esper_sprites_spanish = s_mg_msg_esper_spanish_sprite0;
OamEntry* s_mg_msg_result_hi_score_sprites_french = s_mg_msg_result_hi_score_french_sprite0;
OamEntry* s_mg_msg_hate_sprites_italian = s_mg_msg_hate_italian_sprite0;
OamEntry* s_mg_msg_hi_score_sprites_spanish = s_mg_msg_hi_score_spanish_sprite0;
OamEntry* s_mg_msg_super_esper_sprites_italian = s_mg_msg_super_esper_italian_sprite0;
OamEntry* s_mg_msg_full_house_sprites_french = s_mg_msg_full_house_french_sprite0;
OamEntry* s_mg_msg_goal_sprites_italian = s_mg_msg_goal_italian_sprite0;
OamEntry* s_mg_msg_no_pair_sprites_spanish = s_mg_msg_no_pair_spanish_sprite0;
OamEntry* s_mg_msg_four_card_sprites_english = s_mg_msg_four_card_english_sprite0;
OamEntry* s_mg_msg_hate_sprites_spanish = s_mg_msg_hate_spanish_sprite0;
OamEntry* s_mg_msg_five_card_sprites_german = s_mg_msg_five_card_german_sprite0;
OamEntry* s_mg_msg_super_esper_sprites_german = s_mg_msg_super_esper_german_sprite0;
OamEntry* s_mg_msg_hi_score_sprites_english = s_mg_msg_hi_score_english_sprite0;
OamEntry* s_mg_msg_too_bad_sprites_french = s_mg_msg_too_bad_french_sprite0;
OamEntry* s_mg_msg_draw_sprites_french = s_mg_msg_draw_french_sprite0;
OamEntry* s_mg_msg_love_sprites_italian = s_mg_msg_love_italian_sprite0;
OamEntry* s_mg_msg_love_sprites_french = s_mg_msg_love_french_sprite0;
OamEntry* s_mg_msg_start_sprites_spanish = s_mg_msg_start_spanish_sprite0;
OamEntry* s_mg_msg_dislike_sprites_french = s_mg_msg_dislike_french_sprite0;
OamEntry* s_mg_msg_no_pair_sprites_french = s_mg_msg_no_pair_french_sprite0;
OamEntry* s_mg_msg_esper_sprites_german = s_mg_msg_esper_german_sprite0;
OamEntry* s_mg_msg_draw_sprites_english = s_mg_msg_draw_english_sprite0;
OamEntry* s_mg_msg_you_win_sprites_french = s_mg_msg_you_win_french_sprite0;
OamEntry* s_mg_msg_love_sprites_spanish = s_mg_msg_love_spanish_sprite0;
OamEntry* s_mg_msg_dislike_sprites_italian = s_mg_msg_dislike_italian_sprite0;
OamEntry* s_mg_msg_retry_sprites_spanish = s_mg_msg_retry_spanish_sprite0;
OamEntry* s_mg_msg_game_over_sprites_english = s_mg_msg_game_over_english_sprite0;
OamEntry* s_mg_msg_five_card_sprites_spanish = s_mg_msg_five_card_spanish_sprite0;
OamEntry* s_mg_msg_super_esper_sprites_french = s_mg_msg_super_esper_french_sprite0;
OamEntry* s_mg_msg_love_sprites_german = s_mg_msg_love_german_sprite0;
OamEntry* s_mg_msg_esper_sprites_italian = s_mg_msg_esper_italian_sprite0;
OamEntry* s_mg_msg_result_hi_score_sprites_german = s_mg_msg_result_hi_score_german_sprite0;
OamEntry* s_mg_msg_time_over_sprites_spanish = s_mg_msg_time_over_spanish_sprite0;
OamEntry* s_mg_msg_full_house_sprites_german = s_mg_msg_full_house_german_sprite0;
OamEntry* s_mg_msg_five_card_sprites_french = s_mg_msg_five_card_french_sprite0;
}
static EntryTable s_mg_banner_file_template = { { { 0, 0 }, { 0x140, &s_mg_msg_give_up_sprites } } };
extern OamEntry* s_mg_button_frame_sprites;
extern int s_mg_top_screen_y_offset;
extern int s_mg_banner_buttons_armed;
extern unsigned char s_mg_banner_gfx_slot_used[];

enum MgBannerCharOffset {
    MG_BANNER_SLOT0_CHARS = 0x7000,
    MG_BANNER_SLOT1_CHARS = 0x6000,
    MG_BANNER_SLOT2_CHARS = 0x6800
};
extern elem_fn s_banner_update_table[];
extern elem_fn s_banner_setup_table[];
extern elem_fn s_banner_draw_table[];
extern void* s_mg_banner_files[];
extern OamEntry* s_mg_banner_sprites[];

OamEntry** s_mg_msg_where_sprites_by_language[] = { &s_mg_msg_where_sprites_english,
                                                   &s_mg_msg_where_sprites_spanish,
                                                   &s_mg_msg_where_sprites_french,
                                                   &s_mg_msg_where_sprites_german,
                                                   &s_mg_msg_where_sprites_italian };
OamEntry** s_mg_msg_like_sprites_by_language[] = { &s_mg_msg_like_sprites_english,
                                                  &s_mg_msg_like_sprites_spanish,
                                                  &s_mg_msg_like_sprites_french,
                                                  &s_mg_msg_like_sprites_german,
                                                  &s_mg_msg_like_sprites_italian };
OamEntry** s_mg_msg_love_sprites_by_language[] = { &s_mg_msg_love_sprites_english,
                                                  &s_mg_msg_love_sprites_spanish,
                                                  &s_mg_msg_love_sprites_french,
                                                  &s_mg_msg_love_sprites_german,
                                                  &s_mg_msg_love_sprites_italian };
OamEntry** s_mg_msg_dislike_sprites_by_language[] = { &s_mg_msg_dislike_sprites_english,
                                                     &s_mg_msg_dislike_sprites_spanish,
                                                     &s_mg_msg_dislike_sprites_french,
                                                     &s_mg_msg_dislike_sprites_german,
                                                     &s_mg_msg_dislike_sprites_italian };
OamEntry** s_mg_msg_esper_sprites_by_language[] = { &s_mg_msg_esper_sprites_english,
                                                   &s_mg_msg_esper_sprites_spanish,
                                                   &s_mg_msg_esper_sprites_french,
                                                   &s_mg_msg_esper_sprites_german,
                                                   &s_mg_msg_esper_sprites_italian };
OamEntry** s_mg_msg_super_esper_sprites_by_language[] = { &s_mg_msg_super_esper_sprites_english,
                                                         &s_mg_msg_super_esper_sprites_spanish,
                                                         &s_mg_msg_super_esper_sprites_french,
                                                         &s_mg_msg_super_esper_sprites_german,
                                                         &s_mg_msg_super_esper_sprites_italian };
OamEntry** s_mg_msg_goal_sprites_by_language[] = { &s_mg_msg_goal_sprites_english,
                                                  &s_mg_msg_goal_sprites_spanish,
                                                  &s_mg_msg_goal_sprites_french,
                                                  &s_mg_msg_goal_sprites_german,
                                                  &s_mg_msg_goal_sprites_italian };
int s_mg_msg_one_pair_ncg_by_language[] = { 273, 274, 270, 271, 272 };
int s_mg_msg_two_pair_ncg_by_language[] = { 278, 279, 275, 276, 277 };
int s_mg_msg_four_card_ncg_by_language[] = { 288, 289, 285, 286, 287 };
OamEntry** s_mg_msg_hate_sprites_by_language[] = { &s_mg_msg_hate_sprites_english,
                                                  &s_mg_msg_hate_sprites_spanish,
                                                  &s_mg_msg_hate_sprites_french,
                                                  &s_mg_msg_hate_sprites_german,
                                                  &s_mg_msg_hate_sprites_italian };
int s_mg_msg_five_card_ncg_by_language[] = { 293, 294, 290, 291, 292 };
int s_mg_msg_draw_ncg_by_language[] = { 303, 304, 300, 301, 302 };
int s_mg_msg_no_pair_ncg_by_language[] = { 359, 360, 356, 357, 358 };
OamEntry** s_mg_msg_time_over_sprites_by_language[] = { &s_mg_msg_time_over_sprites_english,
                                                       &s_mg_msg_time_over_sprites_spanish,
                                                       &s_mg_msg_time_over_sprites_french,
                                                       &s_mg_msg_time_over_sprites_german,
                                                       &s_mg_msg_time_over_sprites_italian };
int s_mg_msg_game_over_ncg_by_language[] = { 318, 319, 315, 316, 317 };
int s_mg_msg_level_clear_ncg_by_language[] = { 339, 340, 336, 337, 338 };
int s_mg_msg_hi_score_ncg_by_language[] = { 334, 335, 331, 332, 333 };
int s_mg_msg_perfect_ncg_by_language[] = { 364, 365, 361, 362, 363 };
int s_mg_msg_result_hi_score_ncg_by_language[] = { 374, 375, 371, 372, 373 };
int s_mg_msg_quit_ncg_by_language[] = { 369, 370, 366, 367, 368 };
int s_mg_msg_retry_ncg_by_language[] = { 379, 380, 376, 377, 378 };
int s_mg_msg_level_ncg_by_language[] = { 344, 345, 341, 342, 343 };
int s_mg_msg_too_bad_ncg_by_language[] = { 399, 400, 396, 397, 398 };
int s_mg_msg_you_win_ncg_by_language[] = { 410, 411, 407, 408, 409 };
int s_mg_msg_where_ncg_by_language[] = { 404, 405, 401, 402, 403 };
int s_mg_msg_like_ncg_by_language[] = { 349, 350, 346, 347, 348 };
int s_mg_msg_love_ncg_by_language[] = { 354, 355, 351, 352, 353 };
int s_mg_msg_dislike_ncg_by_language[] = { 298, 299, 295, 296, 297 };
int s_mg_msg_esper_ncg_by_language[] = { 308, 309, 305, 306, 307 };
int s_mg_msg_super_esper_ncg_by_language[] = { 389, 390, 386, 387, 388 };
int s_mg_msg_goal_ncg_by_language[] = { 324, 325, 321, 322, 323 };
OamEntry** s_mg_msg_no_pair_sprites_by_language[] = { &s_mg_msg_no_pair_sprites_english,
                                                     &s_mg_msg_no_pair_sprites_spanish,
                                                     &s_mg_msg_no_pair_sprites_french,
                                                     &s_mg_msg_no_pair_sprites_german,
                                                     &s_mg_msg_no_pair_sprites_italian };
OamEntry** s_mg_msg_one_pair_sprites_by_language[] = { &s_mg_msg_one_pair_sprites_english,
                                                      &s_mg_msg_one_pair_sprites_spanish,
                                                      &s_mg_msg_one_pair_sprites_french,
                                                      &s_mg_msg_one_pair_sprites_german,
                                                      &s_mg_msg_one_pair_sprites_italian };
OamEntry** s_mg_msg_two_pair_sprites_by_language[] = { &s_mg_msg_two_pair_sprites_english,
                                                      &s_mg_msg_two_pair_sprites_spanish,
                                                      &s_mg_msg_two_pair_sprites_french,
                                                      &s_mg_msg_two_pair_sprites_german,
                                                      &s_mg_msg_two_pair_sprites_italian };
OamEntry** s_mg_msg_three_card_sprites_by_language[] = { &s_mg_msg_three_card_sprites_english,
                                                        &s_mg_msg_three_card_sprites_spanish,
                                                        &s_mg_msg_three_card_sprites_french,
                                                        &s_mg_msg_three_card_sprites_german,
                                                        &s_mg_msg_three_card_sprites_italian };
OamEntry** s_mg_msg_four_card_sprites_by_language[] = { &s_mg_msg_four_card_sprites_english,
                                                       &s_mg_msg_four_card_sprites_spanish,
                                                       &s_mg_msg_four_card_sprites_french,
                                                       &s_mg_msg_four_card_sprites_german,
                                                       &s_mg_msg_four_card_sprites_italian };
OamEntry** s_mg_msg_five_card_sprites_by_language[] = { &s_mg_msg_five_card_sprites_english,
                                                       &s_mg_msg_five_card_sprites_spanish,
                                                       &s_mg_msg_five_card_sprites_french,
                                                       &s_mg_msg_five_card_sprites_german,
                                                       &s_mg_msg_five_card_sprites_italian };
int s_mg_msg_hate_ncg_by_language[] = { 329, 330, 326, 327, 328 };
OamEntry** s_mg_msg_draw_sprites_by_language[] = { &s_mg_msg_draw_sprites_english,
                                                  &s_mg_msg_draw_sprites_spanish,
                                                  &s_mg_msg_draw_sprites_french,
                                                  &s_mg_msg_draw_sprites_german,
                                                  &s_mg_msg_draw_sprites_italian };
OamEntry** s_mg_msg_full_house_sprites_by_language[] = { &s_mg_msg_full_house_sprites_english,
                                                        &s_mg_msg_full_house_sprites_spanish,
                                                        &s_mg_msg_full_house_sprites_french,
                                                        &s_mg_msg_full_house_sprites_german,
                                                        &s_mg_msg_full_house_sprites_italian };
OamEntry** s_mg_msg_game_over_sprites_by_language[] = { &s_mg_msg_game_over_sprites_english,
                                                       &s_mg_msg_game_over_sprites_spanish,
                                                       &s_mg_msg_game_over_sprites_french,
                                                       &s_mg_msg_game_over_sprites_german,
                                                       &s_mg_msg_game_over_sprites_italian };
int s_mg_msg_time_over_ncg_by_language[] = { 394, 395, 391, 392, 393 };
OamEntry** s_mg_msg_level_clear_sprites_by_language[] = { &s_mg_msg_level_clear_sprites_english,
                                                         &s_mg_msg_level_clear_sprites_spanish,
                                                         &s_mg_msg_level_clear_sprites_french,
                                                         &s_mg_msg_level_clear_sprites_german,
                                                         &s_mg_msg_level_clear_sprites_italian };
OamEntry** s_mg_msg_hi_score_sprites_by_language[] = { &s_mg_msg_hi_score_sprites_english,
                                                      &s_mg_msg_hi_score_sprites_spanish,
                                                      &s_mg_msg_hi_score_sprites_french,
                                                      &s_mg_msg_hi_score_sprites_german,
                                                      &s_mg_msg_hi_score_sprites_italian };
OamEntry** s_mg_msg_perfect_sprites_by_language[] = { &s_mg_msg_perfect_sprites_english,
                                                     &s_mg_msg_perfect_sprites_spanish,
                                                     &s_mg_msg_perfect_sprites_french,
                                                     &s_mg_msg_perfect_sprites_german,
                                                     &s_mg_msg_perfect_sprites_italian };
int s_mg_msg_start_ncg_by_language[] = { 384, 385, 381, 382, 383 };
OamEntry** s_mg_msg_result_hi_score_sprites_by_language[] = { &s_mg_msg_result_hi_score_sprites_english,
                                                             &s_mg_msg_result_hi_score_sprites_spanish,
                                                             &s_mg_msg_result_hi_score_sprites_french,
                                                             &s_mg_msg_result_hi_score_sprites_german,
                                                             &s_mg_msg_result_hi_score_sprites_italian };
OamEntry** s_mg_msg_quit_sprites_by_language[] = { &s_mg_msg_quit_sprites_english,
                                                  &s_mg_msg_quit_sprites_spanish,
                                                  &s_mg_msg_quit_sprites_french,
                                                  &s_mg_msg_quit_sprites_german,
                                                  &s_mg_msg_quit_sprites_italian };
OamEntry** s_mg_msg_retry_sprites_by_language[] = { &s_mg_msg_retry_sprites_english,
                                                   &s_mg_msg_retry_sprites_spanish,
                                                   &s_mg_msg_retry_sprites_french,
                                                   &s_mg_msg_retry_sprites_german,
                                                   &s_mg_msg_retry_sprites_italian };
OamEntry** s_mg_msg_start_sprites_by_language[] = { &s_mg_msg_start_sprites_english,
                                                   &s_mg_msg_start_sprites_spanish,
                                                   &s_mg_msg_start_sprites_french,
                                                   &s_mg_msg_start_sprites_german,
                                                   &s_mg_msg_start_sprites_italian };
OamEntry** s_mg_msg_level_sprites_by_language[] = { &s_mg_msg_level_sprites_english,
                                                   &s_mg_msg_level_sprites_spanish,
                                                   &s_mg_msg_level_sprites_french,
                                                   &s_mg_msg_level_sprites_german,
                                                   &s_mg_msg_level_sprites_italian };
OamEntry** s_mg_msg_too_bad_sprites_by_language[] = { &s_mg_msg_too_bad_sprites_english,
                                                     &s_mg_msg_too_bad_sprites_spanish,
                                                     &s_mg_msg_too_bad_sprites_french,
                                                     &s_mg_msg_too_bad_sprites_german,
                                                     &s_mg_msg_too_bad_sprites_italian };
OamEntry** s_mg_msg_you_win_sprites_by_language[] = { &s_mg_msg_you_win_sprites_english,
                                                     &s_mg_msg_you_win_sprites_spanish,
                                                     &s_mg_msg_you_win_sprites_french,
                                                     &s_mg_msg_you_win_sprites_german,
                                                     &s_mg_msg_you_win_sprites_italian };
int s_mg_msg_full_house_ncg_by_language[] = { 313, 314, 310, 311, 312 };
int s_mg_msg_three_card_ncg_by_language[] = { 283, 284, 280, 281, 282 };

void mg_free_banner_files(void)
{
    int i;
    for (i = 0; i < MG_BANNER_FILE_NUM; i++) {
        deallocate(s_mg_banner_files[i]);
        s_mg_banner_files[i] = 0;
    }
}

void mg_load_banner_files(void)
{
    int i;

    EntryTable entries = s_mg_banner_file_template;

    entries.e[MG_BANNER_RETRY].file = s_mg_msg_retry_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_RETRY].sprites = s_mg_msg_retry_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_QUIT].file = s_mg_msg_quit_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_QUIT].sprites = s_mg_msg_quit_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_LEVEL_CLEAR].file = s_mg_msg_level_clear_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_LEVEL_CLEAR].sprites = s_mg_msg_level_clear_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_GOAL].file = s_mg_msg_goal_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_GOAL].sprites = s_mg_msg_goal_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_HI_SCORE].file = s_mg_msg_hi_score_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_HI_SCORE].sprites = s_mg_msg_hi_score_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_PERFECT].file = s_mg_msg_perfect_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_PERFECT].sprites = s_mg_msg_perfect_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_RESULT_HI_SCORE].file = s_mg_msg_result_hi_score_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_RESULT_HI_SCORE].sprites
            = s_mg_msg_result_hi_score_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_GAME_OVER].file = s_mg_msg_game_over_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_GAME_OVER].sprites = s_mg_msg_game_over_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_YOU_WIN].file = s_mg_msg_you_win_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_YOU_WIN].sprites = s_mg_msg_you_win_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_TOO_BAD].file = s_mg_msg_too_bad_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_TOO_BAD].sprites = s_mg_msg_too_bad_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_DRAW].file = s_mg_msg_draw_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_DRAW].sprites = s_mg_msg_draw_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_START].file = s_mg_msg_start_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_START].sprites = s_mg_msg_start_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_LEVEL].file = s_mg_msg_level_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_LEVEL].sprites = s_mg_msg_level_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_TIME_OVER].file = s_mg_msg_time_over_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_TIME_OVER].sprites = s_mg_msg_time_over_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_WHERE].file = s_mg_msg_where_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_WHERE].sprites = s_mg_msg_where_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_LIKE].file = s_mg_msg_like_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_LIKE].sprites = s_mg_msg_like_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_HATE].file = s_mg_msg_hate_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_HATE].sprites = s_mg_msg_hate_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_LOVE].file = s_mg_msg_love_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_LOVE].sprites = s_mg_msg_love_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_DISLIKE].file = s_mg_msg_dislike_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_DISLIKE].sprites = s_mg_msg_dislike_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_ESPER].file = s_mg_msg_esper_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_ESPER].sprites = s_mg_msg_esper_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_SUPER_ESPER].file = s_mg_msg_super_esper_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_SUPER_ESPER].sprites = s_mg_msg_super_esper_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_NO_PAIR].file = s_mg_msg_no_pair_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_NO_PAIR].sprites = s_mg_msg_no_pair_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_ONE_PAIR].file = s_mg_msg_one_pair_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_ONE_PAIR].sprites = s_mg_msg_one_pair_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_TWO_PAIR].file = s_mg_msg_two_pair_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_TWO_PAIR].sprites = s_mg_msg_two_pair_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_THREE_CARD].file = s_mg_msg_three_card_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_THREE_CARD].sprites = s_mg_msg_three_card_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_FULL_HOUSE].file = s_mg_msg_full_house_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_FULL_HOUSE].sprites = s_mg_msg_full_house_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_FOUR_CARD].file = s_mg_msg_four_card_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_FOUR_CARD].sprites = s_mg_msg_four_card_sprites_by_language[get_game_language()];
    entries.e[MG_BANNER_FIVE_CARD].file = s_mg_msg_five_card_ncg_by_language[get_game_language()];
    entries.e[MG_BANNER_FIVE_CARD].sprites = s_mg_msg_five_card_sprites_by_language[get_game_language()];

    for (i = 0; i < MG_BANNER_FILE_NUM; i++) {
        s_mg_banner_files[i] = load_file(entries.e[i].file);
        s_mg_banner_sprites[i] = *entries.e[i].sprites;
    }
}

void banner_free(MinigameBanner* e)
{
    e->m_file_index = MG_BANNER_FILE_NUM;
    s_mg_banner_gfx_slot_used[e->m_gfx_slot] = 0;
}

void banner_draw(MinigameBanner* e)
{
    if (e->m_file_index == MG_BANNER_FILE_NUM)
        return;
    if (e->m_render != 0) {
        (e->*(e->m_render))();
        return;
    }
    e->draw_plain();
}

void banner_update(MinigameBanner* e)
{
    if (e->m_file_index == MG_BANNER_FILE_NUM)
        return;
    if (e->m_behavior == 0)
        return;
    (e->*(e->m_behavior))();
}

extern "C" void banner_init(MinigameBanner* e, int file, short x, short y, int screen, int priority, short style)
{
    u8 *chars, *mirror_chars;

    if (g_mg_scene->get_display_mode() == MG_DISPLAY_D3D) {
        chars = (u8*)HW_OBJ_VRAM;
        mirror_chars = 0;
    } else {
        chars = (u8*)HW_DB_OBJ_VRAM;
        mirror_chars = (u8*)HW_OBJ_VRAM;
    }

    switch (file) {
        case MG_BANNER_LEVEL_CLEAR:
        case MG_BANNER_GOAL:
        case MG_BANNER_HI_SCORE:
        case MG_BANNER_PERFECT:
        case MG_BANNER_GAME_OVER:
        case MG_BANNER_YOU_WIN:
        case MG_BANNER_TOO_BAD:
        case MG_BANNER_DRAW:
        case MG_BANNER_START:
        case MG_BANNER_TIME_OVER:
        case MG_BANNER_LIKE:
        case MG_BANNER_HATE:
        case MG_BANNER_LOVE:
        case MG_BANNER_DISLIKE:
        case MG_BANNER_ESPER:
        case MG_BANNER_SUPER_ESPER:
            if (s_mg_banner_gfx_slot_used[0] != 0)
                return;
            decompress_lz16(s_mg_banner_files[file], chars + MG_BANNER_SLOT0_CHARS);
            if (mirror_chars != 0)
                decompress_lz16(s_mg_banner_files[file], mirror_chars + MG_BANNER_SLOT0_CHARS);
            e->m_gfx_slot = 0;
            s_mg_banner_gfx_slot_used[0] = 1;
            break;
        default:
            if (s_mg_banner_gfx_slot_used[1] == 0) {
                decompress_lz16(s_mg_banner_files[file], chars + MG_BANNER_SLOT1_CHARS);
                if (mirror_chars != 0)
                    decompress_lz16(s_mg_banner_files[file], mirror_chars + MG_BANNER_SLOT1_CHARS);
                e->m_gfx_slot = 1;
                s_mg_banner_gfx_slot_used[1] = 1;
                break;
            }
            if (s_mg_banner_gfx_slot_used[2] == 0) {
                decompress_lz16(s_mg_banner_files[file], chars + MG_BANNER_SLOT2_CHARS);
                if (mirror_chars != 0)
                    decompress_lz16(s_mg_banner_files[file], mirror_chars + MG_BANNER_SLOT2_CHARS);
                e->m_gfx_slot = 2;
                s_mg_banner_gfx_slot_used[2] = 1;
                break;
            }
            return;
    }

    e->m_file_index = file;
    e->m_x = x;
    e->m_y = y;
    e->m_target_x = e->m_x;
    e->m_target_y = e->m_y;
    e->m_screen = screen;
    e->m_priority = priority;
    e->m_arrived = 0;

    if (style != MG_BANNER_STYLE_AUTO) {
        e->m_style = style;
    } else {
        switch (file) {
            case MG_BANNER_DRAW:
                e->m_style = MG_BANNER_STYLE_ZOOM_B;
                break;
            case MG_BANNER_LEVEL_CLEAR:
            case MG_BANNER_GOAL:
            case MG_BANNER_HI_SCORE:
            case MG_BANNER_PERFECT:
            case MG_BANNER_ESPER:
            case MG_BANNER_SUPER_ESPER:
                e->m_style = MG_BANNER_STYLE_ZOOM_BURST_A;
                break;
            case MG_BANNER_GAME_OVER:
            case MG_BANNER_TIME_OVER:
                e->m_style = MG_BANNER_STYLE_POP_SPIN_A;
                break;
            case MG_BANNER_RETRY:
                e->m_style = MG_BANNER_STYLE_SLIDE_LEFT;
                break;
            case MG_BANNER_GIVE_UP:
            case MG_BANNER_QUIT:
                e->m_style = MG_BANNER_STYLE_SLIDE_RIGHT;
                break;
            case MG_BANNER_LEVEL:
                e->m_style = MG_BANNER_STYLE_LEVEL_NUMBER;
                break;
            default:
                e->m_style = MG_BANNER_STYLE_NONE;
                break;
        }
    }

    {
        SlotCharNos char_no = s_mg_banner_gfx_slot_char_no;
        e->m_oam_count = mg_copy_sprite_list(
                s_mg_banner_sprites[e->m_file_index], e->m_oam, char_no.v[e->m_gfx_slot]
        );
    }

    if (s_banner_setup_table[e->m_style])
        (e->*s_banner_setup_table[e->m_style])();

    e->m_behavior = s_banner_update_table[e->m_style];
    e->m_render = s_banner_draw_table[e->m_style];
}

void MinigameBanner::draw_level_number()
{
    int x;
    int origin_x = m_x;
    int n;
    int oam_x = m_oam->x;
    int w;
    unsigned long left;
    n = mg_get_level() + 1;
    if (oam_x > MG_BANNER_OAM_X_SIGN) {
        oam_x -= MG_BANNER_OAM_X_WRAP;
    }
    if (oam_x < 0) {
        oam_x = -oam_x;
    }
    x = m_x + oam_x + MG_BANNER_DIGIT_W;
    w = MG_BANNER_DIGIT_W;
    {
        int p = 1;
        while (p < n) {
            p *= MG_BANNER_RADIX;
            w += MG_BANNER_DIGIT_W;
        }
    }
    x = x - (w >> 1);

    left = w >> 1;
    left = origin_x - left;
    mg_render_sprite_on((OamEntry*)m_oam, left, m_y, m_screen, m_priority);
    mg_draw_big_number(x, m_y, n, m_screen, m_priority, MG_BIGNUM_START, 0);
}

void MinigameBanner::setup_none()
{ }

void MinigameBanner::draw_spin()
{
    GXOamAttr* oam = m_oam;
    int angle = (u16)m_timer;
    Mat2x2 m;
    u16 flag;
    do {
        int mm = FX_MUL(FX_SinIdx(angle >> 4), FX32_CONST(0.5));
        int cos1 = FX_CosIdx((u16)mm >> 4);
        int sin1 = FX_SinIdx((u16)mm >> 4);
        int fc = FX_MUL(cos1, FX32_ONE);
        int fs = FX_MUL(sin1, FX32_ONE);
        m.m00 = fc;
        m.m11 = fc;
        m.m01 = fs;
        m.m10 = -fs;
        mg_render_sprite_on_mtx(oam, m_x, m_y, m_screen, m_priority, &m);
        angle = (u16)(angle + DEG(90));
        flag = oam->attr3;
        oam++;
    } while (flag != MG_BANNER_OAM_END);
}

void MinigameBanner::update_spin()
{
    if (approach_linear(m_timer, m_timer_end, FX32_ONE)) {
        m_timer = 0;
    }
}

void MinigameBanner::start_spin()
{
    m_timer = 0;
    m_timer_end = FX32_CONST(39);
    m_behavior = &MinigameBanner::update_spin;
    m_render = &MinigameBanner::draw_spin;
}

void MinigameBanner::update_drop()
{
    if (m_timer < MG_BANNER_DROP_DELAY) {
        m_timer++;
        return;
    }
    if (approach_linear2(m_y, m_target_y, MG_BANNER_DROP_SPEED)) {
        start_spin();
    }
}

void MinigameBanner::setup_drop()
{
    m_timer = 0;
    m_y = -(s_mg_top_screen_y_offset + MG_BANNER_DROP_START_DY);
}

void MinigameBanner::draw_wave()
{
    GXOamAttr* oam = m_oam;
    int x = m_timer >> 2;
    int t = FX32_ONE;
    u16 flag;
    do {
        int v = FX32_ONE;
        int d = x - t;
        if (d < 0)
            d = -d;
        if (d < FX32_ONE)
            v += FX_MUL((FX32_ONE - d), FX32_CONST(0.25));
        v = FX_Inv(v);
        {
            Mat2x2 m = { 0 };
            m.m00 = v;
            m.m11 = v;
            mg_render_sprite_on_mtx(oam, m_x, m_y, m_screen, m_priority, &m);
        }
        t += FX32_ONE;
        flag = oam->attr3;
        oam++;
    } while (flag != MG_BANNER_OAM_END);
}

void MinigameBanner::update_wave()
{
    if (approach_linear(m_timer, m_timer_end, FX32_ONE)) {
        m_timer = 0;
    }
}

void MinigameBanner::start_wave_burst()
{
    int i;

    m_timer = 0;
    m_timer_end = (m_oam_count + 1) << 14;

    m_behavior = &MinigameBanner::update_wave;
    m_render = &MinigameBanner::draw_wave;

    FxVec2 burst_vel(0, -FX32_CONST(2));
    FxVec2 lift_vel(0, -FX32_CONST(1.5));
    FxVec2 ring_offset(0, -FX32_CONST(4));

    FxVec2 center(m_x << 12, m_y << 12);
    FxVec2 spawn_pos, spawn_vel;

    static FxVec2 s_banner_wave_fx_gravity(0, FX32_CONST(0.046875));

    for (i = 0; i < MG_BANNER_BURST_PARTICLES; i++) {
        spawn_pos.set_sum(&center, &ring_offset);
        burst_vel.rotate(DEG(11.25));
        ring_offset.rotate(DEG(11.25));
        spawn_vel.set_sum(&lift_vel, &burst_vel);

        mg_spawn_fx(
                0,
                RAND_FX_SCALE(MG_BANNER_BURST_LIFE_RAND) + MG_BANNER_BURST_LIFE_MIN,
                &spawn_pos,
                &spawn_vel,
                &s_banner_wave_fx_gravity
        );
    }
}

void MinigameBanner::draw_squeeze()
{
    int m, t, v;
    unsigned short term;
    if (m_timer == 0)
        return;
    m = FX_MUL(m_timer, MG_BANNER_SQUEEZE_RATE);
    {
        GXOamAttr* oam = m_oam;
        t = FX_MUL(FX_Div(m, FX32_ONE), FX32_ONE);
        v = FX_Inv(m);
        {
            Mat2x2 buf = { 0 };
            buf.m00 = v;
            buf.m11 = v;
            t = FX32_ONE - t;
            do {
                s16 x = oam->x;
                if (x > MG_BANNER_OAM_X_SIGN)
                    x -= MG_BANNER_OAM_X_WRAP;
                x = x * t >> 12;
                mg_render_sprite_on_mtx(oam, m_x - x, m_y, m_screen, m_priority, &buf);
                term = oam->attr3;
                oam++;
            } while (term != MG_BANNER_OAM_END);
        }
    }
}

void MinigameBanner::update_fall()
{
    approach_linear(m_timer, m_timer_end, FX32_ONE);
    if (approach_linear2(m_y, m_target_y, MG_BANNER_SLIDE_X_SPEED) == 0)
        return;
    start_wave_burst();
}

void MinigameBanner::setup_fall()
{
    m_timer = 0;
    m_timer_end = FX32_CONST(20);
    m_y = MG_BANNER_FALL_START_Y;
}

void MinigameBanner::draw_pop_spin_a()
{
    u16 flag;
    if (m_timer == 0)
        return;
    {
        GXOamAttr* oam = m_oam;
        if (m_timer < FX32_CONST(24)) {
            int v = FX32_CONST(2);
            if (m_timer >= FX32_CONST(20)) {
                v = FX32_ONE;
            } else {
                int t = FX_Div(FX32_ONE, FX32_CONST(24));
                v -= FX_MUL(m_timer, t);
                v = FX_Inv(v);
            }
            {
                Mat2x2 m = { 0 };
                m.m00 = v;
                m.m11 = v;
                do {
                    mg_render_sprite_on_mtx(oam, m_x, m_y, m_screen, m_priority, &m);
                    flag = oam->attr3;
                    oam++;
                } while (flag != MG_BANNER_OAM_END);
            }
        } else {
            int angle = (u16)(m_timer - FX32_CONST(24));
            Mat2x2 m2;
            do {
                int mm = FX_MUL(FX_SinIdx(angle >> 4), FX32_CONST(0.5));
                int cos1 = FX_CosIdx((u16)mm >> 4);
                int sin1 = FX_SinIdx((u16)mm >> 4);
                int fc = FX_MUL(cos1, FX32_ONE);
                int fs = FX_MUL(sin1, FX32_ONE);
                m2.m00 = fc;
                m2.m11 = fc;
                m2.m01 = fs;
                m2.m10 = -fs;
                mg_render_sprite_on_mtx(oam, m_x, m_y, m_screen, m_priority, &m2);
                angle = (u16)(angle + DEG(90));
                flag = oam->attr3;
                oam++;
            } while (flag != MG_BANNER_OAM_END);
        }
    }
}

void MinigameBanner::draw_pop_spin_b()
{
    u16 flag;
    if (m_timer == 0)
        return;
    {
        GXOamAttr* oam = m_oam;
        if (m_timer < FX32_CONST(24)) {
            int v = FX32_CONST(2);
            if (m_timer >= FX32_CONST(20)) {
                v = FX32_ONE;
            } else {
                int t = FX_Div(FX32_ONE, FX32_CONST(24));
                v -= FX_MUL(m_timer, t);
                v = FX_Inv(v);
            }
            {
                Mat2x2 m = { 0 };
                m.m00 = v;
                m.m11 = v;
                do {
                    mg_render_sprite_on_mtx(oam, m_x, m_y, m_screen, m_priority, &m);
                    flag = oam->attr3;
                    oam++;
                } while (flag != MG_BANNER_OAM_END);
            }
        } else {
            int angle = (u16)(m_timer - FX32_CONST(24));
            Mat2x2 m2;
            do {
                int mm = FX_MUL(FX_SinIdx(angle >> 4), FX32_CONST(0.5));
                int cos1 = FX_CosIdx((u16)mm >> 4);
                int sin1 = FX_SinIdx((u16)mm >> 4);
                int fc = FX_MUL(cos1, FX32_ONE);
                int fs = FX_MUL(sin1, FX32_ONE);
                m2.m00 = fc;
                m2.m11 = fc;
                m2.m01 = fs;
                m2.m10 = -fs;
                mg_render_sprite_on_mtx(oam, m_x, m_y, m_screen, m_priority, &m2);
                angle = (u16)(angle + DEG(90));
                flag = oam->attr3;
                oam++;
            } while (flag != MG_BANNER_OAM_END);
        }
    }
}

void MinigameBanner::update_pop_spin()
{
    if (approach_linear(m_timer, m_timer_end, FX32_ONE)) {
        m_timer = FX32_CONST(24);
    }
}

void MinigameBanner::setup_pop_spin()
{
    m_timer = 0;
    m_timer_end = FX32_CONST(39);
}

int banner_is_press_finished(MinigameBanner* e)
{
    if (e->m_behavior == &MinigameBanner::update_pressed && e->m_timer == e->m_timer_end)
        return 1;
    return 0;
}

void MinigameBanner::draw_pressed()
{
    GXOamAttr* oam = m_oam;
    int x = m_timer;
    u16 ang = (unsigned int)x >> 1;
    fx16 s = FX_SinIdx(ang >> 4);
    int v = FX_Inv(FX_MUL(s, FX32_CONST(0.5)) + FX32_CONST(1.0));
    Mat2x2 m = { 0 };
    u16 flag;
    m.m00 = v;
    m.m11 = v;
    do {
        mg_render_sprite_on_mtx(oam, m_x, m_y, m_screen, m_priority, &m);
        flag = oam->attr3;
        oam++;
    } while (flag != MG_BANNER_OAM_END);

    x = m_file_index;
    if (x != MG_BANNER_RETRY && x != MG_BANNER_GIVE_UP && x != MG_BANNER_QUIT)
        return;
    mg_render_sprite_on(s_mg_button_frame_sprites, m_x, m_y, m_screen, m_priority);
}

void MinigameBanner::update_pressed()
{
    approach_linear(m_timer, m_timer_end, FX32_ONE);
}

void banner_press(MinigameBanner* e)
{
    s_mg_banner_buttons_armed = 0;
    switch (e->m_file_index) {
        case MG_BANNER_RETRY:
            sound_play_bank2_2_d(NCS_SE_SYS_TITLE_BUTTON);
            break;
        case MG_BANNER_GIVE_UP:
        case MG_BANNER_QUIT:
            sound_play_bank2_2_d(NCS_SE_SYS_TITLE_RETBUTTON);
            break;
    }
    e->m_timer = 0;
    e->m_timer_end = FX32_CONST(16);
    e->m_behavior = &MinigameBanner::update_pressed;
    e->m_render = &MinigameBanner::draw_pressed;
}

void MinigameBanner::draw_plain()
{
    mg_render_sprite_on((OamEntry*)m_oam, m_x, m_y, m_screen, m_priority);
    if (m_file_index != MG_BANNER_RETRY && m_file_index != MG_BANNER_GIVE_UP
        && m_file_index != MG_BANNER_QUIT)
        return;
    mg_render_sprite_on(s_mg_button_frame_sprites, m_x, m_y, m_screen, m_priority);
}

void MinigameBanner::setup_zoom()
{
    m_timer = 0;
    m_timer_end = ((m_oam_count + 1) << 2) + MG_BANNER_ZOOM_HOLD << 0xc;
}

void MinigameBanner::draw_zoom_a()
{
    u16 flag;
    int val = m_timer;
    if (val == 0)
        return;
    {
        GXOamAttr* oam = m_oam;
        if (val < FX32_CONST(30)) {
            int d;
            int scale;
            if (val < FX32_CONST(20)) {
                int t;
                d = FX_MUL(val, FX32_CONST(0.0625));
                t = FX_Div(d, FX32_CONST(1.25));
                scale = FX_MUL(t, FX32_CONST(1.25));
            } else {
                int a = FX_MUL((val - FX32_CONST(20)), FX32_CONST(0.0249));
                int b = FX32_CONST(1.25) - a;
                int t = FX_Div(b - FX32_ONE, FX32_CONST(0.25));
                scale = (FX32_ONE - t) + FX_MUL(t, FX32_CONST(1.25));
                d = b;
            }
            d = FX_Inv(d);
            {
                Mat2x2 m = { 0 };
                m.m00 = d;
                m.m11 = d;
                scale = FX32_CONST(1.0) - scale;
                do {
                    s16 x = oam->x;
                    if (x > MG_BANNER_OAM_X_SIGN)
                        x -= MG_BANNER_OAM_X_WRAP;
                    x = x * scale >> 12;
                    mg_render_sprite_on_mtx(oam, m_x - x, m_y, m_screen, m_priority, &m);
                    flag = oam->attr3;
                    oam++;
                } while (flag != MG_BANNER_OAM_END);
            }
        } else {
            int idx = (val - FX32_CONST(30)) >> 2;
            int i = FX32_ONE;
            do {
                int diff = idx - i;
                int r = FX32_ONE;
                if (diff < 0)
                    diff = -diff;
                if (diff < FX32_ONE) {
                    r += FX_MUL((FX32_ONE - diff), FX32_CONST(0.25));
                }
                r = FX_Inv(r);
                {
                    Mat2x2 m2 = { 0 };
                    m2.m00 = r;
                    m2.m11 = r;
                    mg_render_sprite_on_mtx(oam, m_x, m_y, m_screen, m_priority, &m2);
                }
                i += FX32_ONE;
                flag = oam->attr3;
                oam++;
            } while (flag != MG_BANNER_OAM_END);
        }
    }
}

void MinigameBanner::draw_zoom_b()
{
    u16 flag;
    int val = m_timer;
    if (val == 0)
        return;
    {
        GXOamAttr* oam = m_oam;
        if (val < FX32_CONST(30)) {
            int d;
            int scale;
            if (val < FX32_CONST(20)) {
                int t;
                d = FX_MUL(val, FX32_CONST(0.0625));
                t = FX_Div(d, FX32_CONST(1.25));
                scale = FX_MUL(t, FX32_CONST(1.25));
            } else {
                int a = FX_MUL((val - FX32_CONST(20)), FX32_CONST(0.0249));
                int b = FX32_CONST(1.25) - a;
                int t = FX_Div(b - FX32_ONE, FX32_CONST(0.25));
                scale = (FX32_ONE - t) + FX_MUL(t, FX32_CONST(1.25));
                d = b;
            }
            d = FX_Inv(d);
            {
                Mat2x2 m = { 0 };
                m.m00 = d;
                m.m11 = d;
                scale = FX32_CONST(1.0) - scale;
                do {
                    s16 x = oam->x;
                    if (x > MG_BANNER_OAM_X_SIGN)
                        x -= MG_BANNER_OAM_X_WRAP;
                    x = x * scale >> 12;
                    mg_render_sprite_on_mtx(oam, m_x - x, m_y, m_screen, m_priority, &m);
                    flag = oam->attr3;
                    oam++;
                } while (flag != MG_BANNER_OAM_END);
            }
        } else {
            int idx = (val - FX32_CONST(30)) >> 2;
            int i = FX32_ONE;
            do {
                int diff = idx - i;
                int r = FX32_ONE;
                if (diff < 0)
                    diff = -diff;
                if (diff < FX32_ONE) {
                    r += FX_MUL((FX32_ONE - diff), FX32_CONST(0.25));
                }
                r = FX_Inv(r);
                {
                    Mat2x2 m2 = { 0 };
                    m2.m00 = r;
                    m2.m11 = r;
                    mg_render_sprite_on_mtx(oam, m_x, m_y, m_screen, m_priority, &m2);
                }
                i += FX32_ONE;
                flag = oam->attr3;
                oam++;
            } while (flag != MG_BANNER_OAM_END);
        }
    }
}

void MinigameBanner::update_zoom()
{
    if (approach_linear(m_timer, m_timer_end, FX32_ONE)) {
        m_timer = FX32_CONST(30);
    }
}

void MinigameBanner::setup_zoom_burst()
{
    int i;

    m_timer = 0;
    m_timer_end = (((m_oam_count + 1) << 2) + MG_BANNER_ZOOM_HOLD) << 0xc;

    FxVec2 burst_vel(0, -FX32_CONST(2));
    FxVec2 lift_vel(0, -FX32_CONST(1.5));
    FxVec2 ring_offset(0, -FX32_CONST(4));

    FxVec2 center(m_x << 12, m_y << 12);
    FxVec2 spawn_pos, spawn_vel;

    static FxVec2 s_banner_zoom_fx_gravity(0, FX32_CONST(0.046875));

    for (i = 0; i < MG_BANNER_BURST_PARTICLES; i++) {
        spawn_pos.set_sum(&center, &ring_offset);
        burst_vel.rotate(DEG(11.25));
        ring_offset.rotate(DEG(11.25));
        spawn_vel.set_sum(&lift_vel, &burst_vel);

        mg_spawn_fx(
                0,
                RAND_FX_SCALE(MG_BANNER_BURST_LIFE_RAND) + MG_BANNER_BURST_LIFE_MIN,
                &spawn_pos,
                &spawn_vel,
                &s_banner_zoom_fx_gravity
        );
    }
}

void MinigameBanner::update_slide_from_right()
{
    if (approach_linear2(m_x, m_target_x, MG_BANNER_SLIDE_X_SPEED))
        m_arrived = 1;
}

void MinigameBanner::setup_slide_from_right()
{
    m_x = MG_BANNER_OFFSCREEN_RIGHT;
}

void MinigameBanner::update_slide_from_left()
{
    if (approach_linear2(m_x, m_target_x, MG_BANNER_SLIDE_X_SPEED))
        m_arrived = 1;
}

void MinigameBanner::setup_slide_from_left()
{
    m_x = MG_BANNER_OFFSCREEN_LEFT;
}

void MinigameBanner::update_slide_from_bottom()
{
    approach_linear2(m_y, m_target_y, MG_BANNER_SLIDE_Y_SPEED);
}

void MinigameBanner::setup_slide_from_bottom()
{
    m_y = MG_BANNER_OFFSCREEN_BOTTOM;
}

void MinigameBanner::update_slide_from_top()
{
    approach_linear2(m_y, m_target_y, MG_BANNER_SLIDE_Y_SPEED);
}

void MinigameBanner::setup_slide_from_top()
{
    m_y = MG_BANNER_OFFSCREEN_TOP;
}

MinigameBanner::MinigameBanner()
{
    m_file_index = MG_BANNER_FILE_NUM;
}

extern "C" {
extern elem_fn __ptmf_null;
}

namespace StaticInitExterns {
extern "C" {
MinigameBanner g_mg_banners[3];
}
}

extern "C" {
OamEntry* s_mg_banner_sprites[MG_BANNER_FILE_NUM]
        = { s_mg_msg_retry_sprites_english,      s_mg_msg_give_up_sprites,
            s_mg_msg_quit_sprites_english,       s_mg_msg_level_clear_sprites_english,
            s_mg_msg_goal_sprites_english,       s_mg_msg_hi_score_sprites_english,
            s_mg_msg_perfect_sprites_english,    s_mg_msg_result_hi_score_sprites_english,
            s_mg_msg_game_over_sprites_english,  s_mg_msg_you_win_sprites_english,
            s_mg_msg_too_bad_sprites_english,    s_mg_msg_draw_sprites_english,
            s_mg_msg_start_sprites_english,      s_mg_msg_level_sprites_english,
            s_mg_msg_time_over_sprites_english,  s_mg_msg_where_sprites_english,
            s_mg_msg_like_sprites_english,       s_mg_msg_hate_sprites_english,
            s_mg_msg_love_sprites_english,       s_mg_msg_dislike_sprites_english,
            s_mg_msg_esper_sprites_english,      s_mg_msg_super_esper_sprites_english,
            s_mg_msg_no_pair_sprites_english,    s_mg_msg_one_pair_sprites_english,
            s_mg_msg_two_pair_sprites_english,   s_mg_msg_three_card_sprites_english,
            s_mg_msg_full_house_sprites_english, s_mg_msg_four_card_sprites_english,
            s_mg_msg_five_card_sprites_english };
elem_fn s_banner_setup_table[13] = { __ptmf_null,
                                     &MinigameBanner::setup_slide_from_top,
                                     &MinigameBanner::setup_slide_from_bottom,
                                     &MinigameBanner::setup_slide_from_left,
                                     &MinigameBanner::setup_slide_from_right,
                                     &MinigameBanner::setup_zoom_burst,
                                     &MinigameBanner::setup_pop_spin,
                                     &MinigameBanner::setup_zoom,
                                     &MinigameBanner::setup_zoom_burst,
                                     &MinigameBanner::setup_pop_spin,
                                     &MinigameBanner::setup_fall,
                                     &MinigameBanner::setup_drop,
                                     &MinigameBanner::setup_none };
elem_fn s_banner_update_table[13] = { __ptmf_null,
                                      &MinigameBanner::update_slide_from_top,
                                      &MinigameBanner::update_slide_from_bottom,
                                      &MinigameBanner::update_slide_from_left,
                                      &MinigameBanner::update_slide_from_right,
                                      &MinigameBanner::update_zoom,
                                      &MinigameBanner::update_pop_spin,
                                      &MinigameBanner::update_zoom,
                                      &MinigameBanner::update_zoom,
                                      &MinigameBanner::update_pop_spin,
                                      &MinigameBanner::update_fall,
                                      &MinigameBanner::update_drop,
                                      __ptmf_null };
elem_fn s_banner_draw_table[13] = { __ptmf_null,
                                    __ptmf_null,
                                    __ptmf_null,
                                    __ptmf_null,
                                    __ptmf_null,
                                    &MinigameBanner::draw_zoom_b,
                                    &MinigameBanner::draw_pop_spin_b,
                                    &MinigameBanner::draw_zoom_b,
                                    &MinigameBanner::draw_zoom_a,
                                    &MinigameBanner::draw_pop_spin_a,
                                    &MinigameBanner::draw_squeeze,
                                    __ptmf_null,
                                    &MinigameBanner::draw_level_number };
void* s_mg_banner_files[MG_BANNER_FILE_NUM];
}
