#ifndef SOUND_H
#define SOUND_H

#ifdef __cplusplus

#include "base_types.h"

struct dActor_c;

extern "C" {
void play_bank3_sound_at(unsigned int, const FxVec3*);
unsigned int sound_play_bank2_2_d(unsigned int);
}

extern "C" {
void sound_play_at_with_pitch(int, int, const FxVec3*, int);
int sound_keep_looping_at_scaled(int, int, int, const FxVec3*, int, short);
int sound_keep_looping_at_with_pitch(int, int, int, int, int, const FxVec3*, short);
}

namespace Audio {
void play_bank3(u32 id, const FxVec3& pos);

struct SoundSeqInfoEntry {
    u32 sound_file_id;
    u16 bank_id;
    u8 volume;
    u8 channel_priority;
    u8 player_priority;
    u8 player_number;

    static SoundSeqInfoEntry* get_with_id(int id);
};

struct SoundBankInfoEntry {
    u32 sound_file_id;
    u16 wave_archive_ids[4];

    static SoundBankInfoEntry* get_with_id(int id);
};

struct SeqPlayer {
    static void set_playable_seq_count(int index, int count);
};

void Play(u32, u32, const FxVec3& pos);
u32 play2_d(u32, u32);
void play_bank0(u32 id, const FxVec3& pos);
u32 play_bank2_2_d(u32);
u32 play_bank3_2_d(u32);
u32 play_char_voice(u32, u32, const FxVec3& pos);
int play_long(u32 handle, u32, u32, const FxVec3& pos, s16);
bool play_sub(u32, u32, u32, fx32, int);

#define SOUND_VOLUME_MAX    0x7f
#define SOUND_VOLUME_DUCKED 0x14
#define SOUND_VOLUME_HALF   0x40
#define SOUND_PAN_MAX       63
#define SOUND_PAN_MIN       (-64)
#define NUM_SOUND_MODES     3
#define MUSIC_FADE_FRAMES   60
int change_music_volume(u32, fx32);
int play_secret_sound(dActor_c* actor, u16* counter);

void pause_music();
void unpause_music();
void load_initial_group(int group);
void load_group_and_set_bank(int, int);
void load_and_set_music_layer1(int);
void stop_loaded_music_layer1(u32);
void load_and_set_music_layer2(u32);
void stop_loaded_music_layer2();
void load_and_set_music_layer3(u32);
void stop_loaded_music_layer3();

void set_sound_range0();
void set_sound_range7();
void set_sound_range5();

void set_music(u32, u32);
void end_music(u32);

void unset_player_voice_group();
}

#endif

#endif
