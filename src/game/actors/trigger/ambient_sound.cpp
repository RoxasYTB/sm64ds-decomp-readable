#include "game/actors/trigger/ambient_sound.h"
#include "game/actor/spawn_params.h"
#include "game/camera/camera.h"
#include "audio/sound_player.h"
#include "engine/save/save_file.h"
#include "game/stage/area_ids.h"
#include "audio/sound_ids.h"

#define SET_SE_SOUND_ID_PARAM_MASK 15
#define SET_SE_FIRST_AMBIENT_EFFECT 1
#define SET_SE_LAST_AMBIENT_EFFECT 4

int sSetSeSoundIds[] = {
    0x18d, 0x100, 0x101, 0x102, 0x103, 0x81, 0x89, 0x9c, 0x9d, 0x9e,
};
extern int gWaterfallSoundsDisabled[];
extern int gCurrentMusicID;
extern dCamera_c *gCamera;
extern s8 gCurrentSublevel;
extern u8 gCurrentStarId;
extern u8 gGameMode;
extern int gRunningKuppaScript;

int IsStarCollectedInLevel(s8 levelID, int starID);

static inline int IsGameMode(int mode) {
    return gGameMode == mode;
}

static inline int IsKuppaScriptRunning() {
    return gRunningKuppaScript != 0;
}

daSetSE_c *daSetSE_c_classInit() {
    return new daSetSE_c();
}

extern "C" SpawnInfo<daSetSE_c> g_profile_SET_SE = {
    daSetSE_c_classInit,
    0x015e,
    0x015e,
    0x64800000,
    0,
    0x00001000,
    0,
    0,
};

int daSetSE_c::InitResources()
{
    int disabled;

    if (gCurrentSublevel == SUBLEVEL_KAIZOKU_IRIE && (gCurrentStarId == 1 || IsStarCollectedInLevel(COURSE_WATER_LAND, 1) == 0))
        return 0;

    int soundID = param1 & SET_SE_SOUND_ID_PARAM_MASK;
    param1 = soundID;

    if (IsGameMode(0) && (gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) == 0 &&
        !IsKuppaScriptRunning())
        disabled = 1;
    else
        disabled = 0;

    gWaterfallSoundsDisabled[0] = disabled;
    return 1;
}

int daSetSE_c::Behavior()
{
    u32 effect;
    int music;
    dCamera_c *cam;

    if (gWaterfallSoundsDisabled[0] != 0)
        return 1;

    effect = param1;
    if (effect >= SET_SE_FIRST_AMBIENT_EFFECT && effect <= SET_SE_LAST_AMBIENT_EFFECT) {
        cam = gCamera;
        music = gCurrentMusicID;
        if (music == NCS_BGM_FIRE || music == NCS_BGM_MUTEKI || music == NCS_BGM_METAL ||
            cam->IsUnderwater())
            return 1;
    }

    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, sSetSeSoundIds[param1], mCamSpacePos, 0);
    return 1;
}

int daSetSE_c::Render()
{
    return 1;
}

void daSetSE_c::OnPendingDestroy()
{
}

int daSetSE_c::CleanupResources()
{
    return 1;
}
