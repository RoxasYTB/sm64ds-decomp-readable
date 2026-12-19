enum daDoor_c_AssetId {
    ASSET_OBJ_DOOR0_STAR_BMD = 0x043e,
    ASSET_OBJ_DOOR0_STAR1_BMD = 0x043f,
    ASSET_OBJ_DOOR0_STAR10_BMD = 0x0440,
    ASSET_OBJ_DOOR0_STAR3_BMD = 0x0441,
    ASSET_OBJ_DOOR1_BMD = 0x0443,
    ASSET_OBJ_DOOR2_BORO_BMD = 0x0444,
    ASSET_OBJ_DOOR4_YAMI_BMD = 0x0445,
    ASSET_OBJ_DOOR5_HORROR_BMD = 0x0446,
    ASSET_DOOR_OPEN_BCA = 0x9c08,
    ASSET_OBJ_DOOR0_BMD = 0x9c09,
    ASSET_OBJ_DOOR0_KEYHOLE_BMD = 0x9c0a,
    ASSET_OBJ_DOOR3_TETSU_BMD = 0x9c0b
};

#pragma defer_codegen off

#include "game/actors/object/door.h"
#include "game/player/player_actor.h"
#include "engine/save/save_file.h"
#include "base_types.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "game/camera/camera.h"
#include "game/actors/item/key.h"
#include "engine/model/model_simple.h"
#include "engine/animation/frame_control.h"
#include "game/actor/game_actor.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

struct DoorVariantInfo {
    ModelFile *file;
    ModelFile *keyFile;     
    s8 starsNeeded;
    s8 keyIndex;
    s8 flagShift;           

    s8 pad_b;
    s16 msg;
    s16 pad_e;
};

enum DoorVariant {
    DOOR_FIRST_KEY_MODEL = 9,  

    DOOR_LAST_KEY_MODEL = 0xd, 

    DOOR_ALT_SOUND = 0x10
};

enum DoorSound {
    SND_SWING_START = 4,
    SND_SWING_END = 5,       
    SND_SWING_START_ALT = 6,
    SND_SWING_END_ALT = 7
};

enum DoorSaveFlag {
    DOOR_SAVE_HAVE_KEY = 2,          

    DOOR_SAVE_KEY_UNLOCKED = 0x100,  

    DOOR_SAVE_STAR_UNLOCKED = 0x8000 
};

#define DOOR_CAMERA_FLAGS 0xc00

enum { ACTOR_OBJ_KEY = 0x11a };

#define DOOR_POS_SHIFT 3
#define DOOR_CHAR_ROOM_FRAMES 64
#define DOOR_VOLUME_RESTORE_FRAME 10
#define DOOR_DEBUT_FRAMES 120
#define DOOR_INTRO_BEFORE_END 0x28
#define DOOR_KEY_VOICE_BEFORE_END 0x1c
#define DOOR_END_BEFORE_END 0x18
#define DOOR_KEY_COLLECT_ANIM 2
#define DOOR_KUPPA_MSG 0x87
#define DOOR_MSG_ARG 2
#define DOOR_RABBIT_KEY_INDEX 6
#define DOOR_STAR_KEY_INDEX 5
#define DOOR_MSG_RABBITS_FOUND 0x28
#define DOOR_MSG_RABBITS_MISSING 0x23
#define DOOR_MSG_NEED_KEY 0x17
#define DOOR_ANY_KEY_BITS 0xbe
#define DOOR_LAST_PLAIN_KEY_MODEL 0xb
#define DOOR_KEY_MODEL_BIAS 7
#define DOOR_KEY_IDX_BIAS 8
#define DOOR_KEY_MODEL_SKIPPED 0xc

typedef int (daDoor_c::*daDoor_StatePmf)(int);
struct daDoor_StateRecord {
    daDoor_StatePmf enter;
    daDoor_StatePmf execute;
};

struct Vector3_16;

extern "C" unsigned int Sound_PlayBank3_2D(unsigned int a);
void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *b);
unsigned char NumStars(void);
extern "C" void ChangeArea(int areaID);
void ShowArea(int idx);
unsigned char IsAreaShowing(int idx);
void SetTouchScreenDelay(void);
void LoadKeyModels(int idx);
void UnloadKeyModels(int idx);
extern "C" {
int TryStartCharacterIntro(void *p);
int AngleDiff(int a, int b);
}

extern DoorVariantInfo gDoorVariantTable[19];

extern unsigned char gDoorCharacterIntroActive;

extern unsigned short sKuppaMsgBgmCountdown[];

extern daDoor_StatePmf __ptmf_null;

unsigned char sKeyModelCharacters[4] = {0x00, 0x01, 0x02, 0x00};

extern dCamera_c *gCamera;
extern unsigned char gLocalPlayerId;
extern daPly_c *gPlayers[];
extern unsigned char gGameMode;
extern signed char gNextSublevel;
extern int gMusicVolume;
extern int gSubVolume;
extern Vector3 gZeroVector3;
extern ModelFile gPowerStarModelFile;
extern ModelFile gKoopaKeyModelFile;

extern ModelFile *gKeyModelFiles[];

ModelFile gRegularDoorModelFile(ASSET_OBJ_DOOR0_BMD);
ModelFile gDoorKeyHoleModelFile(ASSET_OBJ_DOOR0_KEYHOLE_BMD);
ModelFile gObjDoor0StarModelFile(ASSET_OBJ_DOOR0_STAR_BMD);
ModelFile gObjDoor0Star1ModelFile(ASSET_OBJ_DOOR0_STAR1_BMD);
ModelFile gObjDoor0Star3ModelFile(ASSET_OBJ_DOOR0_STAR3_BMD);
ModelFile gObjDoor0Star10ModelFile(ASSET_OBJ_DOOR0_STAR10_BMD);
ModelFile gObjDoor1ModelFile(ASSET_OBJ_DOOR1_BMD);
ModelFile gObjDoor2BoroModelFile(ASSET_OBJ_DOOR2_BORO_BMD);
ModelFile gRustedMetalDoorModelFile(ASSET_OBJ_DOOR3_TETSU_BMD);
ModelFile gObjDoor4YamiModelFile(ASSET_OBJ_DOOR4_YAMI_BMD);
ModelFile gObjDoor5HorrorModelFile(ASSET_OBJ_DOOR5_HORROR_BMD);
AnimFile gDoorOpenAnimationFile(ASSET_DOOR_OPEN_BCA);

DoorVariantInfo gDoorVariantTable[19] = {
    {&gRegularDoorModelFile, 0, -1, -1, -1, 0, -1, 0},
    {&gRegularDoorModelFile, &gObjDoor0StarModelFile, -1, -1, -1, 0, -1, 0},
    {&gRegularDoorModelFile, &gObjDoor0Star1ModelFile, 1, -1, 0, 0, 25, 0},
    {&gRegularDoorModelFile, &gObjDoor0Star1ModelFile, 1, -1, 1, 0, 25, 0},
    {&gRegularDoorModelFile, &gObjDoor0Star3ModelFile, 3, -1, 2, 0, 26, 0},
    {&gRegularDoorModelFile, &gObjDoor0Star3ModelFile, 3, -1, 3, 0, 26, 0},
    {&gRegularDoorModelFile, &gObjDoor0Star10ModelFile, 8, -1, 4, 0, 27, 0},
    {&gRegularDoorModelFile, &gDoorKeyHoleModelFile, -1, 0, 0, 0, 24, 0},
    {&gRegularDoorModelFile, &gDoorKeyHoleModelFile, -1, 1, 1, 0, 24, 0},
    {&gRegularDoorModelFile, &gDoorKeyHoleModelFile, -1, 2, 2, 0, 32, 0},
    {&gRegularDoorModelFile, &gDoorKeyHoleModelFile, -1, 3, 3, 0, 33, 0},
    {&gRegularDoorModelFile, &gDoorKeyHoleModelFile, -1, 4, 4, 0, 34, 0},
    {&gRegularDoorModelFile, &gDoorKeyHoleModelFile, -1, 5, 5, 0, 24, 0},
    {&gRegularDoorModelFile, &gDoorKeyHoleModelFile, -1, 6, 6, 0, 24, 0},
    {&gObjDoor1ModelFile, 0, -1, -1, -1, 0, -1, 0},
    {&gObjDoor2BoroModelFile, 0, -1, -1, -1, 0, -1, 0},
    {&gRustedMetalDoorModelFile, 0, -1, -1, -1, 0, -1, 0},
    {&gObjDoor4YamiModelFile, 0, -1, -1, -1, 0, -1, 0},
    {&gObjDoor5HorrorModelFile, 0, -1, -1, -1, 0, -1, 0},
};

daDoor_StateRecord sStayClosedState = {__ptmf_null,
                                          (daDoor_StatePmf)&daDoor_c::St_StayClosed_Main};
daDoor_StateRecord sTalkingToPlayerState = {(daDoor_StatePmf)&daDoor_c::St_TalkingToPlayer_Init,
                                          (daDoor_StatePmf)&daDoor_c::St_TalkingToPlayer_Main};
daDoor_StateRecord sUnlockingWithStarState = {(daDoor_StatePmf)&daDoor_c::St_UnlockingWithStar_Init,
                                          (daDoor_StatePmf)&daDoor_c::St_UnlockingWithStar_Main};
daDoor_StateRecord sUnlockingWithKeyState = {(daDoor_StatePmf)&daDoor_c::St_UnlockingWithKey_Init,
                                          (daDoor_StatePmf)&daDoor_c::St_UnlockingWithKey_Main};
daDoor_StateRecord sOpenCloseState = {(daDoor_StatePmf)&daDoor_c::St_OpenClose_Init,
                                          (daDoor_StatePmf)&daDoor_c::St_OpenClose_Main};
daDoor_StateRecord sCharChangeState = {(daDoor_StatePmf)&daDoor_c::St_CharChange_Init,
                                          (daDoor_StatePmf)&daDoor_c::St_CharChange_Main};
daDoor_StateRecord sOpenCloseNearEndState = {(daDoor_StatePmf)&daDoor_c::St_OpenClose_InitNearEnd,
                                          (daDoor_StatePmf)&daDoor_c::St_OpenClose_Main};
daDoor_StateRecord sWaitState = {__ptmf_null, (daDoor_StatePmf)&daDoor_c::St_Wait_Main};
daDoor_StateRecord sCharIntroState = {__ptmf_null,
                                          (daDoor_StatePmf)&daDoor_c::St_CharIntro_Main};

daDoor_c::~daDoor_c() {}

int daDoor_c::St_CharIntro_Main(int p) {
    if (!UpdateCharIntro((daPly_c *)p)) {
        gDoorCharacterIntroActive = 0;
        if (param1 != DOOR_LAST_KEY_MODEL) {
            SaveData::SetCharacterIntro(mKeyModelIdx - 1);
        } else {
            Sound::ChangeMusicVolume(SOUND_VOLUME_MAX, FX32_CONST(12.7));
        }
        SetState(&sStayClosedState, p);
    }
    return 1;
}

int daDoor_c::St_Wait_Main(int a1) {
    if (daDoor_c::FadeOutKuppaMsgBgm()) {
        SetState(&sStayClosedState, a1);
    }
    return 1;
}

int daDoor_c::St_CharChange_Main(daPly_c *pl) {
    mModel.Advance();
    if (mModel.Finished() != 0) {
        if (mTimer == 0) {
            if (param1 != DOOR_LAST_KEY_MODEL) {
                unsigned int ch = sKeyModelCharacters[mKeyModelIdx - 1];
                if (ch == gSaveBlock.file.mCharacter)
                    ch = SAVE_CHAR_YOSHI;
                pl->SetRealCharacter(ch);
                if (gDoorCharacterIntroActive != 0) {
                    pl->mHasNoCap = 1;
                    Sound_PlayBank3_2D(NCS_SE_SCT_ENTER_CHARROOM);
                    mTimer = DOOR_CHAR_ROOM_FRAMES;
                    Sound::ChangeMusicVolume(0, FX32_CONST(25.4));
                } else {
                    Sound_PlayBank3_2D(NCS_SE_SCT_ENTER_CHARROOM_1);
                }
            } else {
                mTimer = DOOR_CHAR_ROOM_FRAMES;
                if (gDoorCharacterIntroActive != 0)
                    Sound_PlayBank2_2D(NCS_SE_SYS_EMPTY_ROOM);
                else
                    Sound_PlayBank2_2D(NCS_SE_SYS_EMPTY_ROOM_1);
                Sound::ChangeMusicVolume(0, FX32_CONST(25.4));
            }
            PlayBank3SoundAtPosition(param1 == DOOR_ALT_SOUND ? SND_SWING_END_ALT : SND_SWING_END,
                          &mCamSpacePos);
        }
        if (DecIfAbove0_Byte(&mTimer) == 0) {
            void *r1 = gDoorCharacterIntroActive != 0 ? 0 : &sOpenCloseState;
            if (TryOpenDoor(r1, pl) != 0) {
                if (gDoorCharacterIntroActive != 0)
                    pl->OpenBigDoor();
            } else {
                mTimer += 1;
            }
        } else {
            if (gDoorCharacterIntroActive == 0 && mTimer == DOOR_VOLUME_RESTORE_FRAME && param1 == DOOR_LAST_KEY_MODEL) {
                Sound::ChangeMusicVolume(SOUND_VOLUME_MAX, FX32_CONST(12.7));
            }
        }
    }
    return 1;
}

void daDoor_c::St_CharChange_Init(daPly_c *r1) {
    r1->OpenBigDoor();
    mTimer = 0;
    St_OpenClose_Init(r1, 0);
}

int daDoor_c::St_OpenClose_Main(daPly_c *player) {
    mModel.Advance();
    if (gDoorCharacterIntroActive != 0) {
        int f = mModel.currFrame;
        if ((unsigned)(f << 4) >> 16 > (u16)(mModel.GetFrameCount() - DOOR_INTRO_BEFORE_END))
            UpdateCharIntro(player);
    }

    if (mModel.Finished() != 0) {
        int t;
        if (gDoorCharacterIntroActive != 0)
            SetState(&sCharIntroState, (int)player);
        else
            SetState(&sStayClosedState, (int)player);
        if (mScale.z < 0)
            t = mAngle.x;
        else
            t = mAngle.z;
        t = (s8)t;
        player->mAreaId = t;
        ChangeArea(t);
        {
            gCamera->mFlags &= ~DOOR_CAMERA_FLAGS;
        }
        PlayBank3SoundAtPosition(param1 == DOOR_ALT_SOUND ? SND_SWING_END_ALT : SND_SWING_END, &mCamSpacePos);
    } else if (mKeyModelIdx != 0) {
        if (mModel.WillHitFrame((u16)(mModel.GetFrameCount() - DOOR_KEY_VOICE_BEFORE_END)) != 0) {
            gCamera->mFlags &= ~DOOR_CAMERA_FLAGS;
            if (param1 != DOOR_LAST_KEY_MODEL) {
                Sound::PlayCharVoice(gSaveBlock.file.mCharacter, NCS_SE_VO_AFTER_CHG, mCamSpacePos);
            } else if (gDoorCharacterIntroActive == 0) {
                player->PlayMammaMiaSound();
            }
        }
    } else {
        if (mModel.WillHitFrame((u16)(mModel.GetFrameCount() - DOOR_END_BEFORE_END)) != 0) {
            if (gNextSublevel >= 0)
                mModel.speed = 0;
            gCamera->GoBehindPlayer(gLocalPlayerId);
        }
    }
    return 1;
}

int daDoor_c::St_OpenClose_InitNearEnd() {
    int n = mModel.GetFrameCount();
    int f = ((unsigned short)(n - DOOR_END_BEFORE_END)) << 12;
    mModel.currFrame = f;
    mTimer = 0;
    return 1;
}

int daDoor_c::St_OpenClose_Init(daPly_c *pl, int unused) {
    mModel.currFrame = 0;
    ShowArea((signed char)mAngle.x);
    ShowArea((signed char)mAngle.z);
    gCamera->mFlags |= DOOR_CAMERA_FLAGS;
    PlayBank3SoundAtPosition((param1 == DOOR_ALT_SOUND) ? SND_SWING_START_ALT : SND_SWING_START,
                  &mCamSpacePos);
    mTimer = 0;
    return 1;
}

int daDoor_c::St_UnlockingWithKey_Main(daPly_c *a2) {
    if (!a2->IsUnlockingKeyDoor()) {
        signed char sh =
            (((signed char *)gDoorVariantTable) +
             (param1
              << 4))[0xa];
        gSaveBlock.file.flags1 |= DOOR_SAVE_KEY_UNLOCKED << sh;
        SetState(&sStayClosedState, (int)a2);
    }
    return 1;
}

int daDoor_c::St_UnlockingWithKey_Init(daPly_c *p) {
    Vector3 pos;
    DoorVariantInfo *e;

    p->OpenBigDoor();

    static Vector3 sFrontOff(FX32_CONST(75), 0, FX32_CONST(110));
    static Vector3 sBackOff(FX32_CONST(75), 0, -FX32_CONST(110));

    PlacePlayer(p, &sFrontOff, &sBackOff);

    static Vector3 sKeyOff(-FX32_CONST(76), 0, FX32_CONST(109));

    e = &gDoorVariantTable[param1];

    Vec3_RotateYAndTranslate(&pos, &p->mPos, p->mAngle.y, &sKeyOff);

    {
        void *actor = dActor_c::Spawn(ACTOR_OBJ_KEY, e->keyIndex, pos, &p->mAngle, p->mAreaId, -1);
        if (actor != 0) {
            ((daObjKey_c *)actor)->SetCollectAnim(DOOR_KEY_COLLECT_ANIM);
        }
    }

    if (mKeyModelIdx != 0) {
        gDoorCharacterIntroActive = 1;
    }

    return 1;
}

int daDoor_c::St_UnlockingWithStar_Main(daPly_c *a2) {
    if (!a2->IsOpeningDoorWithStar()) {
        signed char sh =
            (((signed char *)gDoorVariantTable) +
             (param1
              << 4))[0xa];
        gSaveBlock.file.flags1 |= DOOR_SAVE_STAR_UNLOCKED << sh;
        TryOpenDoor(&sOpenCloseState, a2);
    }
    return 1;
}

int daDoor_c::St_UnlockingWithStar_Init() {
    return 1;
}

int daDoor_c::St_TalkingToPlayer_Main(daPly_c *r1) {
    daDoor_c::UpdateKuppaMsgBgm();
    if (r1->GetTalkState() == PLAYER_TALK_NONE) {
        if (IsInFrontOfPlayer(r1) == 0) {
            SetState(&sWaitState, (int)r1);
        }
    }
    return 1;
}

int daDoor_c::St_TalkingToPlayer_Init() {
    PlayBank3SoundAtPosition(NCS_SE_SCT_KPP_MESSAGE_MUTE, &mCamSpacePos);
    daDoor_c::StartKuppaMsgBgm(DOOR_KUPPA_MSG);
    return 1;
}

int daDoor_c::St_StayClosed_Main(daPly_c *b) {
    DoorVariantInfo *entry;

    if (IsInFrontOfPlayer(b)) {
        entry = &gDoorVariantTable[param1];
        if (entry->starsNeeded >= 0) {
            if ((gSaveBlock.file.flags1 & (DOOR_SAVE_STAR_UNLOCKED << entry->flagShift)) == 0) {
                if (NumStars() < entry->starsNeeded) {
                    if (daDoor_c::IsKuppaMsgBgmOver() == 0)
                        return 1;
                    if (b->ShowMessage(*this, entry->msg, &mSpeed, 0, DOOR_MSG_ARG) != 0) {
                        SetState(&sTalkingToPlayerState, (int)b);
                        return 1;
                    }
                } else if (b->TryTalkToDoor(0) != 0) {
                    SetState(&sUnlockingWithStarState, (int)b);
                    return 1;
                }
            }
        } else {
            int e9 = entry->keyIndex;
            if (e9 >= 0) {
                int val = gSaveBlock.file.flags1;
                if ((val & (DOOR_SAVE_KEY_UNLOCKED << entry->flagShift)) == 0) {
                    if ((val & (DOOR_SAVE_HAVE_KEY << e9)) == 0) {
                        if (daDoor_c::IsKuppaMsgBgmOver() == 0)
                            return 1;
                        {
                            int msg;
                            if (entry->keyIndex == DOOR_RABBIT_KEY_INDEX) {
                                msg = SaveData::NumGlowingRabbitsFound() ? DOOR_MSG_RABBITS_FOUND : DOOR_MSG_RABBITS_MISSING;
                            } else {
                                int idx2 = param1;
                                int sel = 1;
                                int inRange =
                                    (unsigned)idx2 >= DOOR_FIRST_KEY_MODEL && (unsigned)idx2 <= DOOR_LAST_PLAIN_KEY_MODEL;
                                if (!inRange) {
                                    if (!(gSaveBlock.file.flags1 & DOOR_ANY_KEY_BITS))
                                        sel = 0;
                                }
                                msg = sel ? entry->msg : DOOR_MSG_NEED_KEY;
                            }
                            if (b->ShowMessage(*this, (short)msg, &mSpeed, 0, DOOR_MSG_ARG) != 0) {
                                SetState(&sTalkingToPlayerState, (int)b);
                                if (entry->keyIndex == DOOR_STAR_KEY_INDEX)
                                    gSaveBlock.file.flags2 |= FILE_FLAGS2_KEY_DOOR_5_MESSAGE_SHOWN;
                                return 1;
                            }
                        }
                    } else if (b->TryTalkToKeyDoor() != 0) {
                        SetState(&sUnlockingWithKeyState, (int)b);
                        return 1;
                    }
                }
            }
        }
        TryOpenDoor((mKeyModelIdx != 0) ? &sCharChangeState : &sOpenCloseState, b);
    }
    return 1;
}

int daDoor_c::IsKuppaMsgBgmOver() {
    return *sKuppaMsgBgmCountdown == 0 && gMusicVolume == (SOUND_VOLUME_MAX << 12) && gSubVolume == 0;
}

int daDoor_c::FadeOutKuppaMsgBgm() {
    int r = daDoor_c::UpdateKuppaMsgBgm();
    if (r == 0)
        return 0;
    return Sound::PlaySub(NCS_BGM_KUPPAMSG, SOUND_VOLUME_MAX, 0, FX32_CONST(7.1333), 0);
}

int daDoor_c::UpdateKuppaMsgBgm() {
    int r = DecIfAbove0_Short(sKuppaMsgBgmCountdown);
    if (r) {
        Sound::PlaySub(NCS_BGM_KUPPAMSG, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
    }
    return sKuppaMsgBgmCountdown[0] == 0;
}

void daDoor_c::StartKuppaMsgBgm(int v) {
    sKuppaMsgBgmCountdown[0] = v;
}

int daDoor_c::UpdateCharIntro(daPly_c *player) {
    if (param1 != DOOR_LAST_KEY_MODEL) {
        if (mTimer == 0) {
            if ((player)->TryStartCharacterIntro() != 0) {
                Sound::PlaySub(NCS_BGM_DEBUT, 0, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
                mTimer = DOOR_DEBUT_FRAMES;
            }
        } else if (DecIfAbove0_Byte(&mTimer) == 0) {
            Sound::PlaySub(NCS_BGM_DEBUT, SOUND_VOLUME_MAX, 0, FX32_CONST(7.1333), 0);
            mTimer += 1;
            return 0;
        }
    } else if (mTimer == 0) {
        mTimer = player->TryExitWhiteDoorWithStar();
    } else {
        return 0;
    }
    return 1;
}

void daDoor_c::PlacePlayer(daPly_c *pl, Vector3 *a, Vector3 *b) {
    Vector3 *v;
    if (mScale.z > 0) {
        pl->mAngle.y = mAngle.y + DEG(180);
        v = a;
    } else {
        pl->mAngle.y = mAngle.y;
        v = b;
    }
    pl->mPrevAngle.y = pl->mAngle.y;
    Vec3_RotateYAndTranslate(&pl->mPos, &mPos, mAngle.y, v);
}

int daDoor_c::TryOpenDoor(void *r5, daPly_c *r4) {
    if (r5 == 0) {
        r5 = &sOpenCloseState;
    } else if (r4->CanEnterDoor(mScale.z <= 0) == 0) {
        return 0;
    }
    static Vector3 sEnterPos(0, 0, FX32_CONST(100));
    static Vector3 sEnterNeg(0, 0, -FX32_CONST(100));
    PlacePlayer(r4, &sEnterPos, &sEnterNeg);
    SetState(r5, (int)r4);
    SetTouchScreenDelay();
    return 1;
}

static inline int Abs(int v) {
    return v < 0 ? -v : v;
}

int daDoor_c::IsInFrontOfPlayer(daPly_c *r1) {
    int a;
    if (Abs(mScale.x) <= FX32_CONST(75) && Abs(mScale.y) <= FX32_CONST(50) && Abs(mScale.z) <= FX32_CONST(110)) {
        if (mScale.z < 0)
            a = mAngle.y;
        else
            a = mAngle.y + DEG(180);
        a = (short)a;
        if (AngleDiff(a, r1->mAngle.y) < DEG(45))
            return 1;
    }
    return 0;
}

daPly_c *daDoor_c::CalculateRelativePlayerPos() {
    Vector3 v;
    daPly_c *r5 = gPlayers[gLocalPlayerId];
    Vec3_Sub(&v, &r5->mPos, &mPos);
    Vec3_RotateYAndTranslate(&mScale, &gZeroVector3, (-mAngle.y), &v);
    return r5;
}

int daDoor_c::SetState(void *p, int a2) {
    mState = p;
    daDoor_StateRecord *q = (daDoor_StateRecord *)mState;
    if (q->enter == 0)
        return 1;
    return (this->*q->enter)(a2);
}

s32 daDoor_c::CleanupResources() {
    DoorVariantInfo *e = &gDoorVariantTable[param1];
    dExtSimpleModel_c *key;
    e->file->Release();
    gDoorOpenAnimationFile.Release();
    key = mKeyModel;
    if (key != 0) {
        delete key;
        e->keyFile->Release();
    }
    if (mKeyFile != 0) {
        unsigned int v = param1;
        if (v >= DOOR_FIRST_KEY_MODEL && v <= DOOR_LAST_KEY_MODEL)
            UnloadKeyModels(v - DOOR_KEY_MODEL_BIAS);
        mKeyFile->Release();
    }
    return 1;
}

void daDoor_c::OnPendingDestroy() {}

s32 daDoor_c::Render() {
    if (IsAreaShowing((char)mAngle.x) != 0 || IsAreaShowing((char)mAngle.z) != 0) {
        dExtSimpleModel_c *key;
        mModel.Render(0);
        key = mKeyModel;
        if (key != 0) {
            key->Virtual10(*mModel.data.transforms);
            mKeyModel->Render(0);
        }
    }
    return 1;
}

s32 daDoor_c::Behavior() {
    int res = (int)CalculateRelativePlayerPos();
    daDoor_StateRecord *node = (daDoor_StateRecord *)mState;
    if (*&node->execute != 0) {
        (this->*(node->execute))(res);
    }
    return 1;
}

inline u32 daDoor_c::GetParam1() const {
    return param1;
}

s32 daDoor_c::InitResources() {
    unsigned int idx;
    DoorVariantInfo *e;
    void *f;
    void *an;
    Vector3 scaledPos;
    int r4;
    int b;
    int x;
    int y;
    int z;

    param1 = GetParam1() >> 0x10;

    static Vector3 sDoorOff(FX32_CONST(75), 0, 0);

    Vec3_RotateYAndTranslate(&mPos, &mPos, mAngle.y, &sDoorOff);

    idx = param1;
    e = &gDoorVariantTable[idx];
    f = dExtSimpleModel_c::LoadFile(*e->file);
    mModel.SetFile((BMD_File *)f, 1, 1);

    b = gGameMode;
    b = b == 0;
    if (b != 0) {
        if (e->starsNeeded > 0) {
            mKeyFile = &gPowerStarModelFile;
        } else if (e->keyIndex >= 0) {
            unsigned int t = param1;
            if (t >= DOOR_FIRST_KEY_MODEL && t <= DOOR_LAST_KEY_MODEL) {
                mKeyModelIdx = (t - DOOR_KEY_IDX_BIAS);
                LoadKeyModels(mKeyModelIdx + 1);
                mKeyFile = gKeyModelFiles[mKeyModelIdx + 1];
                if (param1 == DOOR_KEY_MODEL_SKIPPED)
                    mKeyModelIdx = 0;
            } else {
                mKeyFile = &gKoopaKeyModelFile;
            }
        }
        if (mKeyFile != 0) {
            dExtSimpleModel_c::LoadFile(*mKeyFile);
        }
    }

    an = dExtFrameCtrl_c::LoadFile(gDoorOpenAnimationFile);
    mModel.SetAnim((BCA_File *)an, ANIM_PLAY_ONCE, FX32_ONE, 0);

    Vec3_Asr(&scaledPos, &mPos, DOOR_POS_SHIFT);
    MtxStack::transS(scaledPos.x, scaledPos.y, scaledPos.z);
    MtxStack::YrotM(mAngle.y);
    mModel.mat4x3 = gScratchMtx;

    if (e->keyFile != 0) {
        mKeyModel = new dExtSimpleModel_c;
        f = dExtSimpleModel_c::LoadFile(*e->keyFile);
        mKeyModel->SetFile((BMD_File *)f, 1, -1);
        mKeyModel->mat4x3 = gScratchMtx;
    }

    {
        int w;
        y = mPos.y;
        z = mPos.z;
        x = mPos.x;
        w = y + FX32_CONST(180);
        mSpeed.x = x;
        mSpeed.y = w;
        {
            unsigned char bi = gLocalPlayerId;
            mSpeed.z = z;
            r4 = (int)gPlayers[bi];
        }
    }
    CalculateRelativePlayerPos();

    if (Abs(mScale.x) <= FX32_CONST(75) && Abs(mScale.y) <= FX32_CONST(50) && Abs(mScale.z) <= FX32_CONST(500))
        SetState(&sOpenCloseNearEndState, r4);
    else
        SetState(&sStayClosedState, r4);
    return 1;
}

daDoor_c *daDoor_c_classInit() {
    return new daDoor_c;
}
