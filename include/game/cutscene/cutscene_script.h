#ifndef SM64DS_KUPPASCRIPT_H
#define SM64DS_KUPPASCRIPT_H

#include "base_types.h"

struct dActor_c;

s32 read_unaligned_signed_int(u8*);
u32 read_unaligned_int(u8*);
s16 read_unaligned_short(u8*);
u16 read_unaligned_ushort(u8*);

namespace CutsceneScript {
int run(u8*);
void process();
void wrap_up();
void reset();
int continue_if_necessary();

void start_dance_cutscene(s32);
void start_ending_cutscene();
void start_intro_cutscene();
int is_dance_rotate_cutscene_running();

dActor_c* find_demo_actor(u32);
dActor_c* find_script_player(u32);
dActor_c* spawn_demo_actor(u32);
dActor_c* spawn_script_player(u32);
int run_demo_command(u8*, int, int);
int run_player_command(u8*, int, int);
}

#endif
