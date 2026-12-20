#include "game/actors/trigger/sound_object.h"
#include "audio/sound_player.h"
#include "audio/sound_ids.h"

#define ACTOR_SOUND_OBJ 359
#define SOUND_OBJ_LAST_ROW 7
#define SOUND_OBJ_ROW_KEEP_ON_LOUD_MUSIC 6
#define SOUND_OBJ_MAX_QUIET_FRAMES 10
#define SOUND_OBJ_FADE_OUT_FRAMES 15
#define SOUND_OBJ_LOOP_FADE_DIVISOR 5

#pragma opt_loop_invariants off

struct SoundObjRow {
    s32 soundID;
    s32 volume;
    u16 counter_limit;
    bool loop;
    u8 pad_0b;
};
typedef char SoundObjRowSizeMustBe0x0c[sizeof(SoundObjRow) == 0x0c ? 1 : -1];

struct SoundObjectCallbackOwner;

typedef int (SoundObjectCallbackOwner::*sound_object_callback)(u16*);

extern "C" {
extern SoundObjRow g_sound_obj_rows[];
extern int g_sub_sound_id;
extern int g_music_volume;
extern int g_sub_volume;
}

extern int play_star_sound(dActor_c* actor, u16* counter);
int sound_obj_play_row_sound(daSoundObj_c* self, u16* counter);
int sound_obj_play_row_sound_looped(daSoundObj_c* self, u16* counter);

namespace Audio {
int play_secret_sound(dActor_c* actor, u16* counter);
int play_small_secret_sound(dActor_c* actor, u16* counter);
}

struct SoundObjStarter {
    int irq_handler;
    int this_adjust;
};

SoundObjStarter s_play_small_secret_sound_starter = { (int)&Audio::play_small_secret_sound, 0 };
SoundObjStarter s_sound_obj_param5_starter = { (int)&sound_obj_play_row_sound, 0 };
SoundObjStarter s_play_star_sound_starter = { (int)&play_star_sound, 0 };
SoundObjStarter s_sound_obj_param6_starter = { (int)&sound_obj_play_row_sound, 0 };
SoundObjStarter s_sound_obj_param4_starter = { (int)&sound_obj_play_row_sound_looped, 0 };
SoundObjStarter s_sound_obj_param3_starter = { (int)&sound_obj_play_row_sound, 0 };
SoundObjStarter s_play_secret_sound_starter = { (int)&Audio::play_secret_sound, 0 };

sound_object_callback s_sound_obj_starters_by_param[7] = {
    *(sound_object_callback*)&s_play_secret_sound_starter,
    *(sound_object_callback*)&s_play_small_secret_sound_starter,
    *(sound_object_callback*)&s_play_star_sound_starter,
    *(sound_object_callback*)&s_sound_obj_param3_starter,
    *(sound_object_callback*)&s_sound_obj_param4_starter,
    *(sound_object_callback*)&s_sound_obj_param5_starter,
    *(sound_object_callback*)&s_sound_obj_param6_starter,
};

daSoundObj_c* da_sound_obj_c_class_init()
{
    return new daSoundObj_c();
}

int daSoundObj_c::init_resources()
{
    dActor_c* actor;
    int current;

    if (create_param > SOUND_OBJ_LAST_ROW)
        return 0;

    m_sound_id = g_sound_obj_rows[create_param].soundID;
    m_volume = g_sound_obj_rows[create_param].volume;
    m_counter_limit = g_sound_obj_rows[create_param].counter_limit;
    m_loop = g_sound_obj_rows[create_param].loop;

    actor = 0;
    current = g_sub_sound_id;

    if (current == NCS_BGM_NAZO || current == NCS_BGM_HAPPY || current == NCS_BGM_STAR
        || current == NCS_BGM_DROPSTAR || current == NCS_BGM_VSDROPSTAR
        || (current >= NCS_BGM_SLVSTAR1 && current <= NCS_BGM_SLVSTAR5) || current == NCS_BGM_VSCLEAR
        || current == NCS_BGM_CLEAR || current == NCS_BGM_FIRSTCAP || current == NCS_BGM_STAR)

        while (1) {
            actor = find_with_actor_id(ACTOR_SOUND_OBJ, actor);
            if (actor == 0)
                break;
            if (actor != this) {
                actor->mark_for_destruction();
                Audio::play_sub(current, SOUND_VOLUME_MAX, 0, FX32_CONST(127), 0);
            }
        }

    m_counter = 0;
    m_area_id = -1;
    return 1;
}

int daSoundObj_c::behavior()
{
    SoundObjectCallbackOwner* owner = (SoundObjectCallbackOwner*)this;
    int done = (owner->*s_sound_obj_starters_by_param[create_param])(&m_counter);
    if (done != 0 || m_sound_id != g_sub_sound_id
        || (m_counter > SOUND_OBJ_MAX_QUIET_FRAMES && g_sub_volume <= SOUND_VOLUME_MAX)) {
        mark_for_destruction();
        if (g_sub_sound_id != NCS_BGM_CLEAR) {
            Audio::play_sub(g_sub_sound_id, SOUND_VOLUME_MAX, 0, FX32_CONST(127), 0);
        }
    }
    if (create_param != SOUND_OBJ_ROW_KEEP_ON_LOUD_MUSIC) {
        if (g_music_volume < m_volume)
            m_counter = m_counter_limit;
    }
    return 1;
}

static const int POOL_DIST = 0x8777;

int sound_obj_play_row_sound(daSoundObj_c* self, u16* counter)
{
    if (*counter < self->m_counter_limit - SOUND_OBJ_FADE_OUT_FRAMES) {
        int vol = self->m_volume;
        Audio::play_sub(
                self->m_sound_id, vol, SOUND_VOLUME_MAX, (SOUND_VOLUME_MAX - vol) << 12, self->m_loop
        );
        *counter += 1;
    } else if (Audio::play_sub(self->m_sound_id, SOUND_VOLUME_MAX, 0, POOL_DIST, self->m_loop)) {
        return 1;
    }
    return 0;
}

int sound_obj_play_row_sound_looped(daSoundObj_c* self, u16* counter)
{
    if (counter[0] < self->m_counter_limit) {
        int vol = self->m_volume;
        if (Audio::play_sub(
                    self->m_sound_id,
                    vol,
                    SOUND_VOLUME_MAX,
                    ((SOUND_VOLUME_MAX - vol) << 12) / SOUND_OBJ_LOOP_FADE_DIVISOR,
                    1
            )
            != 0)
            self->m_counter_limit = 1;
        counter[0]++;
    } else if (self->m_counter_limit == 0) {
        if (Audio::play_sub(self->m_sound_id, SOUND_VOLUME_MAX, 0, FX32_CONST(12.7), 1) != 0)
            return 1;
    }
    return 0;
}
