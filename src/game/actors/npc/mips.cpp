enum daMip_c_AssetId {
    ASSET_MIP_BMD = 0x03a4,
    ASSET_MIP_HOLD_BCA = 0x03a5,
    ASSET_MIP_RUN_BCA = 0x03a6,
    ASSET_MIP_RUN_ED_BCA = 0x03a7,
    ASSET_MIP_RUN_ST_BCA = 0x03a8,
    ASSET_MIP_WAIT_BCA = 0x03a9,
    ASSET_MIP_KEY_BMD = 0x0452
};

#include "game/actors/npc/mips.h"
#include "game/actor/spawn_params.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "engine/path/path_cursor.h"
#include "menu/message/message_decls.h"
#include "menu/message/message_screen.h"
#include "engine/save/save_file.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/actors/item/rabbit_key.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"
#include "game/player/player_dialog_ids.h"

#define MIP_MSG_TALK 0x139
#define MIP_MSG_TALK_KEY_RABBIT 0x13d
#define MIP_MSG_TALK_ALT_VOICE 0x13a
#define MIP_MSG_EATEN_NEW 0x11e
#define MIP_MSG_EATEN_NEW_ALT_VOICE 0x126
#define MIP_MSG_EATEN_AGAIN 0x122
#define MIP_MSG_EATEN_AGAIN_ALT_VOICE 0x12a
#define MIP_MSG_EATEN_GLOWING 0x144
#define MIP_MSG_EATEN_GLOWING_LAST 0x145
#define MIP_MSG_EATEN_KEY_RABBIT 0x13b
#define MIP_MIRROR_AREA_ID 3
#define MIP_TALK_STATE_DROPPED 2
#define MIP_CATCH_STATE_CAUGHT 2
#define MIP_OPACITY_FULL 0xff

#define MIP_COLOR_VARIANT_GLOWING 5
#define MIP_MAX_GLOWING_RABBITS 8
#define MIP_KEY_RABBIT_ID 7
#define MIP_PARAM_RABBIT_ID_MASK 0xf00
#define MIP_PARAM_RABBIT_ID_SHIFT 8
#define MIP_PARAM_CHARACTER_MASK 0xf000
#define MIP_PARAM_CHARACTER_SHIFT 0xc

#define MIP_MSG_STATE_CAUGHT_MAIN_BASE 0x11b
#define MIP_MSG_STATE_CAUGHT_MAIN_BASE_2 0x123
#define MIP_MSG_STATE_CAUGHT_MAIN 0x12b
#define MIP_MSG_STATE_CAUGHT_MAIN_2 0x12c
#define MIP_MSG_STATE_CAUGHT_MAIN_BASE_3 0x11f
#define MIP_MSG_STATE_CAUGHT_MAIN_BASE_4 0x127
#define MIP_MSG_STATE_CAUGHT_MAIN_3 0x143
#define MIP_MSG_STATE_CAUGHT_MAIN_4 0x142
#define MIP_MSG_STATE_CAUGHT_MAIN_5 0x12d
#define MIP_MSG_STATE_CAUGHT_MAIN_6 0x12e
#define MIP_MSG_STATE_CAUGHT_MAIN_7 0x147
#define MIP_MSG_STATE_CAUGHT_MAIN_8 0x146
#define MIP_MSG_STATE_CAUGHT_MAIN_9 0x13c

#define MIP_STATE_IDLE_MAIN_STATE_TIMER_FRAMES 30
#define MIP_BEHAVIOR_SPIT_OUT_TIMER_FRAMES_LIMIT 5
#define MIP_BEHAVIOR_EATEN_TIMER_FRAMES_LIMIT 150

#define MIP_PATH_ID_PARAM_MASK 0xff

#define MIP_MSG_STATE_SAVE_TALK_MAIN 0x148

#define MIP_VOLUME_DUCKED_JINGLE 18

#define MIP_POS_SHIFT 3

#define MIP_SHADOW_ALPHA 15

#define MIP_MUSIC_FADE_DUCK 0x15ccc
#define MIP_MUSIC_FADE_RESTORE 0x7444
#define MIP_MUSIC_FADE_OUT 0x8777
#define MIP_RABBIT_ID_ALT_VOICE 6
#define MIP_ID_UNSET 0xff
#define MIP_SAVE_CHOICE_DECLINE 2
#define MIP_SAVE_STEP_ASK 0
#define MIP_SAVE_STEP_CHOOSE 1
#define MIP_SAVE_STEP_WAIT_SAVED 2
#define MIP_GLOW_KEY_PARAM 0x4d
#define MIP_NUM_PATH_NODES_TRACKED 2
#define MIP_CARRY_WARIO_ROWS 2
#define MIP_CARRY_INDEX_MASK 0xff
#define MIP_IDLE_RAND_MASK 0x1f
#define MIP_IDLE_HEADING_BIAS 0x1800
#define MIP_IDLE_HEADING_RAND_MASK 3
#define MIP_MIRROR_FLAG_BACK 0x80
#define MIP_MIRROR_FLAG_FRONT 0x40
#define MIP_GLOW_ODDS_HIGH_YOSHI 0xf
#define MIP_GLOW_ODDS_HIGH 7
#define MIP_GLOW_ODDS_LOW_YOSHI 0x1f
#define MIP_GLOW_ODDS_LOW 0xf
#define MIP_STARS_GLOW_TIER_HIGH 81
#define MIP_STARS_GLOW_TIER_LOW 40
#define MIP_GLOW_PARTICLE 0x10d

#define CAUGHT_STEP_MESSAGE 0
#define CAUGHT_STEP_WAIT_TALK_END 1

#define FLEE_STEP_RUN 0
#define FLEE_STEP_JUMP_OFF_WALL 1

#define IDLE_STEP_WAIT 0
#define IDLE_STEP_RUN_START 1
#define IDLE_STEP_RUN 2
#define IDLE_STEP_RUN_END 3

#define MIP_NO_CHARACTER 0xf

#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191
#define ACTOR_OBJ_MIP_KEY 229

int SurfaceInfo_TestFlag0x20(int *);

extern "C" int AngleDiff(int, int);
extern "C" void MTX_Concat33(void *, void *, void *);
u8 NumStars(void);
extern "C" int IsRabbitCaught(int, int);
void MarkGlowingRabbitFound(void);
void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);
typedef int (daMip_c::*daMip_cStateFn)();

struct MipStatePair {
    daMip_cStateFn a, b;
};

extern ModelFile gMipKeyModelFile;
extern ModelFile gMipModelFile;
extern AnimFile gMipHoldAnimationFile;
extern AnimFile gMipRunAnimationFile;
extern AnimFile gMipRunEdAnimationFile;
extern AnimFile gMipRunStAnimationFile;
extern AnimFile gMipWaitAnimationFile;
extern Vector3 sMipCarryOffsets[4];
extern MipStatePair sMipIdleState;
extern MipStatePair sStartleState;
extern MipStatePair sFleeState;
extern MipStatePair sRestState;
extern MipStatePair sCaughtState;
extern MipStatePair sReleasedState;
extern MipStatePair sMipTalkState;
extern MipStatePair sSaveTalkState;
extern daMip_cStateFn sStateIdleInitPmf;
extern daMip_cStateFn sStateIdleMainPmf;
extern daMip_cStateFn sStateStartleInitPmf;
extern daMip_cStateFn sStateStartleMainPmf;
extern daMip_cStateFn sStateFleeInitPmf;
extern daMip_cStateFn sStateFleeMainPmf;
extern daMip_cStateFn sStateRestInitPmf;
extern daMip_cStateFn sStateRestMainPmf;
extern daMip_cStateFn sStateCaughtInitPmf;
extern daMip_cStateFn sStateCaughtMainPmf;
extern daMip_cStateFn sStateReleasedInitPmf;
extern daMip_cStateFn sStateReleasedMainPmf;
extern daMip_cStateFn sMipStateTalkInitPmf;
extern daMip_cStateFn sMipStateTalkMainPmf;
extern daMip_cStateFn sStateSaveTalkInitPmf;
extern daMip_cStateFn sStateSaveTalkMainPmf;
extern int sGlowingRabbitsFound;

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

static inline int IsFlagSet(dActor_c *actor, u32 flag) {
    return (actor->mFlags & flag) != 0;
}

static inline int IsBitSet(u32 flags, u32 bit) {
    return (flags & bit) != 0;
}

#pragma defer_codegen off

daMip_c::~daMip_c()
{
}

int daMip_c::TestWaterBelow()
{
    dBgCh_Gnd rg;
    rg.StartDetectingWater();
    Vector3 v(mPos.x, mPos.y + FX32_CONST(200), mPos.z);
    rg.SetObjAndPos(v, this);
    if (rg.DetectClsn()) {
        mFloorY = rg.clsnY;
        if (SurfaceInfo_TestFlag0x20((int *)&rg.surface))
            return 1;
    }
    return 0;
}

void daMip_c::UpdateGrab()
{
    extern MipStatePair sCaughtState;
    extern MipStatePair sReleasedState;

    unsigned int id = mdCcAc_c.otherOwner;
    if (id == 0) return;
    daPly_c *o = static_cast<daPly_c *>(dActor_c::FindWithID(id));
    if (o == 0) return;
    if (!IsPlayerActor(o))
        return;
    if ((mdCcAc_c.hitFlags & DCC_GRAB) == 0) return;
    if (o->TryGrab(*this) == 0)
        return;
    mTalkingPlayer = o;
    mdCcAc_c.flags |= DCC_CHAR_MOVEMENT;
    if (mCatchState == 0) {
        SetState(&sCaughtState);
    } else {
        SetState(&sReleasedState);
    }
}

int daMip_c::StateSaveTalkMain()
{
    extern unsigned char gMsgChoiceResult;
    extern unsigned char gMsgBoxOpen;
    extern MipStatePair sReleasedState;

    daPly_c *player = mSaveTalkPlayer;
    Vector3 vec;
    unsigned char gb;
    int state;

    mTargetAngY = Vec3_HorzAngle(&mPos, &player->mPos);
    ApproachAngle(&mPrevAngle.y, mTargetAngY, 1, DEG(7.03125), DEG(7.03125));

    gb = gMsgChoiceResult;
    vec = mPos;
    vec.y += FX32_CONST(60);

    state = mActionStep;
    switch (state) {
    case MIP_SAVE_STEP_ASK:
        if (player->ShowMessage(*this, MIP_MSG_STATE_SAVE_TALK_MAIN, &vec, 0, 0)) {
            Sound_PlayBank2_2D(NCS_SE_SYS_SMALL_HAPPY);
            mActionStep++;
        }
        break;
    case MIP_SAVE_STEP_CHOOSE:
        if (gMsgBoxOpen == 0) {
            if (gb == 1) {
                Sound_PlayBank2_2D(NCS_SE_SYS_QUIT_WITH_SAVE);
                Message::DisplaySaving(MSG_SAVING);
                mActionStep++;
            } else if (gb == MIP_SAVE_CHOICE_DECLINE) {
                Sound_PlayBank2_2D(NCS_SE_SYS_MENU_DECIDE);
                player->mStateFlags &= ~PLAYER_SF_HELD_BY_MESSAGE;
                Message::EndTalk();
                SetState(&sReleasedState);
            }
        }
        break;
    case MIP_SAVE_STEP_WAIT_SAVED:
        if (gMsgBoxOpen == 0) {
            player->mStateFlags &= ~PLAYER_SF_HELD_BY_MESSAGE;
            Message::EndTalk();
            SetState(&sReleasedState);
        }
        break;
    }
    return 1;
}

int daMip_c::StateSaveTalkInit()
{
    extern AnimFile gMipWaitAnimationFile;

    mActionStep = 0;
    MarkGlowingRabbitFound();
    mAnmModel.SetAnim((BCA_File *)gMipWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daMip_c::StateTalkMain()
{
    extern MipStatePair sReleasedState;

    daPly_c *player;
    Vector3 pos;
    Vector3 pp;
    s16 angle;
    unsigned int id;

    player = mSaveTalkPlayer;
    const Vector3 &playerPos = player->mPos;
    pos = mPos;
    pp = playerPos;
    angle = Vec3_HorzAngle(&mPos, &pp);

    id = MIP_MSG_TALK;
    switch (player->GetTalkState()) {
    case PLAYER_TALK_STARTING:
        pos.y = pos.y + FX32_CONST(70);
        if (mRabbitId == MIP_KEY_RABBIT_ID) {
            id = MIP_MSG_TALK_KEY_RABBIT;
        }
        if (mRabbitId == MIP_RABBIT_ID_ALT_VOICE) {
            id = MIP_MSG_TALK_ALT_VOICE;
        }
        if (ApproachLinear(mPrevAngle.y, angle, DEG(11.25))) {
            if (Sound::PlaySub(NCS_BGM_USAGI_0, MIP_VOLUME_DUCKED_JINGLE, SOUND_VOLUME_MAX, MIP_MUSIC_FADE_DUCK, 0)) {
                Message::PrepareTalk();
                player->ShowMessage(*this, id, &pos, 0, 0);
            }
        }
        break;
    case PLAYER_TALK_ACTIVE:
        break;
    default:
        if (Sound::PlaySub(NCS_BGM_USAGI_0, SOUND_VOLUME_MAX, 0, MIP_MUSIC_FADE_RESTORE, 0)) {
            Message::EndTalk();
            SetState(&sReleasedState);
        }
        break;
    }
    return 1;
}

int daMip_c::StateTalkInit()
{
    mActionStep = 0;
    return 1;
}

int daMip_c::StateReleasedMain()
{
    extern MipStatePair sMipTalkState;

    unsigned short h;
    daPly_c *o;
    daPly_c *cp;
    int a;
    int flags;
    daPly_c *obj;

    obj = mTalkingPlayer;
    if (obj != 0) {
        flags = mFlags;

        a = (flags & ACTOR_FLAG_THROWN) != 0;
        if (a || IsBitSet(flags, ACTOR_FLAG_DROPPED)) {
            if (a && obj != 0)
                mPrevAngle.y = obj->mAngle.y;
            mdCcAc_c.flags = mdCcAc_c.flags & ~DCC_CHAR_MOVEMENT;
            mTalkingPlayer = 0;
        }
        if (!IsFlagSet(this, ACTOR_FLAG_HELD))
            mTalkingPlayer = 0;
        obj = mTalkingPlayer;
        if (obj != 0) {
            if (obj->mIsUnderwater != 0) {
                mTalkingPlayer = 0;
            }
        }
    }

    cp = ClosestPlayer();
    if (cp != 0) {
        h = cp->mStateFlags;
        h = (unsigned short)(h & PLAYER_SF_HELD_BY_MESSAGE);
        if (h != 0)
            return 1;
    }

    if ((mdCcAc_c.hitFlags & DCC_TOUCHED) != 0) {
        o = static_cast<daPly_c *>(dActor_c::FindWithID(mdCcAc_c.otherOwner));
        if (o != 0) {
            if (IsPlayerActor(o)) {
                mSaveTalkPlayer = o;
                o = mSaveTalkPlayer;
                if (o->StartTalk(*this, 0) != 0) {
                    SetState(&sMipTalkState);
                }
            }
        }
    }

    return 1;
}

int daMip_c::StateReleasedInit()
{
    extern AnimFile gMipWaitAnimationFile;

    mVertAccel = -FX32_CONST(1.0);
    mCatchState = 1;
    mdCcAc_c.vulnFlags &= ~DCC_GRAB;
    mdCcAc_c.flags |= DCC_TOUCH;
    mdCcAc_c.radius = FX32_CONST(120);
    mdCcAc_c.vulnFlags &= ~DCC_YOSHI_TONGUE;
    mAnmModel.SetAnim((BCA_File *)gMipWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daMip_c::StateCaughtMain()
{
    extern MipStatePair sMipIdleState;
    extern MipStatePair sReleasedState;
    extern MipStatePair sSaveTalkState;
    extern u8 gMsgBoxOpen;
    extern u8 gMsgState;

    daPly_c *pl;
    Vector3 pv;
    Vector3 pos;
    Vector3 pos7;
    Vector3 posR;
    int soundId;
    int msg;

    pl = mTalkingPlayer;
    if (pl == 0) {
        SetState(&sMipIdleState);
        return 1;
    }

    if (mActionStep == CAUGHT_STEP_MESSAGE) {
        {
            const Vector3 &playerPos = pl->mPos;
            pv = playerPos;
        }

        if (mCatchState != 0) {
            s16 ang = Vec3_HorzAngle(&mPos, &pv);
            ApproachLinear(mPrevAngle.y, ang, DEG(11.25));
            if (AngleDiff(mPrevAngle.y, ang) > DEG(2.8125))
                return 1;
        }

        if ((IsFlagSet(this, ACTOR_FLAG_CARRIED) || mCatchState == MIP_CATCH_STATE_CAUGHT) && pl->StartTalk(*this, 1) != 0) {
            pos = mPos;
            soundId = 0;

            if (mRabbitId != MIP_KEY_RABBIT_ID) {
                if (IsRabbitCaught(mRabbitId, pl->param1) == 0) {
                    if (pl->param1 != PLAYER_CHAR_YOSHI) {
                        Message::PrepareTalk();
                        Sound::PlaySub(NCS_BGM_USAGI_1, MIP_VOLUME_DUCKED_JINGLE, SOUND_VOLUME_MAX, MIP_MUSIC_FADE_DUCK, false);
                        if (mRabbitId != MIP_RABBIT_ID_ALT_VOICE) {
                            msg = (s16)((s32)pl->param1 + MIP_MSG_STATE_CAUGHT_MAIN_BASE);
                            soundId = NCS_SE_SCT_USAGI_1_CAUGHT;
                        } else {
                            msg = (s16)((s32)pl->param1 + MIP_MSG_STATE_CAUGHT_MAIN_BASE_2);
                            soundId = NCS_SE_SCT_USAGI_0_CAUGHT;
                        }
                    } else {
                        if (mRabbitId != MIP_RABBIT_ID_ALT_VOICE)
                            msg = MIP_MSG_STATE_CAUGHT_MAIN;
                        else
                            msg = MIP_MSG_STATE_CAUGHT_MAIN_2;
                    }
                } else {
                    if (pl->param1 != PLAYER_CHAR_YOSHI) {
                        Message::PrepareTalk();
                        if (mIsGlowing == 0) {
                            Sound::PlaySub(NCS_BGM_USAGI_0, MIP_VOLUME_DUCKED_JINGLE, SOUND_VOLUME_MAX, MIP_MUSIC_FADE_DUCK, false);
                            if (mRabbitId != MIP_RABBIT_ID_ALT_VOICE) {
                                msg = (s16)((s32)pl->param1 + MIP_MSG_STATE_CAUGHT_MAIN_BASE_3);
                                soundId = NCS_SE_SCT_USAGI_1_CAUGHT;
                            } else {
                                msg = (s16)((s32)pl->param1 + MIP_MSG_STATE_CAUGHT_MAIN_BASE_4);
                                soundId = NCS_SE_SCT_USAGI_0_CAUGHT;
                            }
                        } else {
                            Sound::PlaySub(NCS_BGM_USAGI_1, MIP_VOLUME_DUCKED_JINGLE, SOUND_VOLUME_MAX, MIP_MUSIC_FADE_DUCK, false);
                            if (SaveData::NumGlowingRabbitsFound() == MIP_MAX_GLOWING_RABBITS - 1) {
                                msg = MIP_MSG_STATE_CAUGHT_MAIN_3;
                                soundId = NCS_SE_SCT_USAGI_0_EATEN;
                            } else {
                                soundId = NCS_SE_SCT_USAGI_1_EATEN;
                                msg = MIP_MSG_STATE_CAUGHT_MAIN_4;
                            }
                        }
                    } else {
                        if (mIsGlowing == 0) {
                            if (mRabbitId != MIP_RABBIT_ID_ALT_VOICE)
                                msg = MIP_MSG_STATE_CAUGHT_MAIN_5;
                            else
                                msg = MIP_MSG_STATE_CAUGHT_MAIN_6;
                        } else {
                            if (SaveData::NumGlowingRabbitsFound() == MIP_MAX_GLOWING_RABBITS - 1)
                                msg = MIP_MSG_STATE_CAUGHT_MAIN_7;
                            else
                                msg = MIP_MSG_STATE_CAUGHT_MAIN_8;
                        }
                    }
                }
            } else {
                msg = MIP_MSG_STATE_CAUGHT_MAIN_9;
            }

            pos.y += FX32_CONST(100);
            if (pl->ShowMessage(*this, msg, &pos, 0, 0) == 1) {
                mActionStep = CAUGHT_STEP_WAIT_TALK_END;
                if (soundId != 0)
                    PlayBank3SoundAtPosition(soundId, &mCamSpacePos);
            }
            return 1;
        }
    }

    if (mActionStep != CAUGHT_STEP_WAIT_TALK_END)
        return 1;

    if (pl->GetTalkState() != PLAYER_TALK_NONE) {
        if (gMsgBoxOpen != 0 && gMsgState == MSG_STATE_CLOSED &&
            (mRabbitId == MIP_KEY_RABBIT_ID || IsRabbitCaught(mRabbitId, pl->param1) == 0 || mIsGlowing != 0)) {
            Sound::PlaySub(NCS_BGM_USAGI_1, MIP_VOLUME_DUCKED_JINGLE, 0, MIP_MUSIC_FADE_OUT, false);
        }
        return 1;
    }

    pl->DropActor();
    mdCcAc_c.flags = mdCcAc_c.flags & ~DCC_CHAR_MOVEMENT;
    mHorzSpeed = 0;

    if (mRabbitId == MIP_KEY_RABBIT_ID) {
        pos7 = mPos;
        pos7.y += FX32_CONST(50);
        {
            dActor_c *spawned = dActor_c::Spawn(ACTOR_OBJ_MIP_KEY, mRabbitId, pos7, &mAngle, mAreaId, -1);
            if (spawned != 0)
                ((daObj_Mip_Key_c *)spawned)->mMipUniqueId = uniqueID;
        }
        Sound_PlayBank2_2D(NCS_SE_SYS_SMALL_HAPPY);
        mTalkState = 0;
        mTalkingPlayer = 0;
        SetState(&sReleasedState);
        return 1;
    }

    if (IsRabbitCaught(mRabbitId, pl->param1) == 0 ||
        (mIsGlowing != 0 && SaveData::NumGlowingRabbitsFound() == MIP_MAX_GLOWING_RABBITS - 1)) {
        posR = mPos;
        {
            u32 param = mRabbitId;
            if (mIsGlowing != 0) {
                param = MIP_GLOW_KEY_PARAM;
                MarkGlowingRabbitFound();
            }
            posR.y += FX32_CONST(50);
            {
                dActor_c *spawned = dActor_c::Spawn(ACTOR_OBJ_MIP_KEY, param, posR, 0, mAreaId, -1);
                if (spawned != 0)
                    ((daObj_Mip_Key_c *)spawned)->mMipUniqueId = uniqueID;
            }
            Sound_PlayBank2_2D(NCS_SE_SYS_SMALL_HAPPY);
            mTalkState = 0;
            pl->mStateFlags |= PLAYER_SF_HELD_BY_MESSAGE;
        }
    } else {
        if (mTalkState == MIP_TALK_STATE_DROPPED) {
            pl->mStateFlags &= ~PLAYER_SF_HELD_BY_MESSAGE;
            mTalkState = 0;
        }
        if (mIsGlowing == 0) {
            Sound::PlaySub(NCS_BGM_USAGI_0, SOUND_VOLUME_MAX, 0, MIP_MUSIC_FADE_RESTORE, 0);
            Message::EndTalk();
        }
    }

    mTalkingPlayer = 0;

    if (mIsGlowing == 0 || SaveData::NumGlowingRabbitsFound() == MIP_MAX_GLOWING_RABBITS) {
        SetState(&sReleasedState);
    } else {
        pl->mStateFlags |= PLAYER_SF_HELD_BY_MESSAGE;
        mSaveTalkPlayer = pl;
        SetState(&sSaveTalkState);
    }
    return 1;
}

int daMip_c::StateCaughtInit()
{
    extern AnimFile gMipHoldAnimationFile;

    mActionStep = CAUGHT_STEP_MESSAGE;
    mHorzSpeed = 0;
    mdCcAc_c.radius = FX32_CONST(40);
    mAnmModel.SetAnim((BCA_File *)gMipHoldAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daMip_c::StateRestMain()
{
    extern MipStatePair sMipIdleState;

    if (mAnmModel.Finished() != 0) {
        SetState(&sMipIdleState);
    }
    return 1;
}

int daMip_c::StateRestInit()
{
    extern AnimFile gMipRunEdAnimationFile;

    mAnmModel.SetAnim((BCA_File *)gMipRunEdAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    return 1;
}

int daMip_c::StateFleeMain() {
    extern MipStatePair sRestState;

    daPly_c *pl;
    s32 len;
    s32 lim;
    s16 ang;
    int idx;
    int ysave;
    pl = ClosestPlayer();
    if (pl != 0) {
        VecFx32 v = pl->mPos;
        if (Vec3_Dist(&mPos, &v) > FX32_CONST(1200)) {
            SetState(&sRestState);
            return 1;
        }
    }
    {
        u16 t = mAnmModel.currFrame >> 12;
        if (t == 0) {
            if (TestWaterBelow() == 1) {
                PlayBank3SoundAtPosition(NCS_SE_SCT_USA_JUMP_W, &mCamSpacePos);
                Particle::System::NewSplash(mPos.x, mFloorY + FX32_CONST(3), mPos.z);
            } else {
                PlayBank3SoundAtPosition(NCS_SE_SCT_USA_JUMP_F, &mCamSpacePos);
            }
        }
    }

    if (TestWaterBelow() == 1) {
        Vector3 pos;
        s32 z = mPos.z;
        s32 y = mFloorY + FX32_CONST(3);
        s32 x = mPos.x;
        pos.x = x;
        pos.y = y;
        pos.z = z;
        mDustParticle =
            Particle::System::NewFitWater(mDustParticle, kPtclWaterSurfaceMove, pos.x, pos.y, z, 0);
    }

    PathPtr pathptr;
    Vector3 node;
    Vector3 node2;
    Vector3 delta;
    Vector3 scaled;
    pathptr.FromID(mPathId);
    pathptr.GetNode(node, mPathNodeIndex);
    ang = Vec3_HorzAngle(&mPos, &node);
    ApproachAngle(&mPrevAngle.y, ang, 1, DEG(22.5), DEG(22.5));
    idx = mPathNodeIndex + mPathDir;
    if (idx < 0) {
        idx = mNumPathNodes - 1;
    }
    if (idx >= mNumPathNodes) {
        idx = 0;
    }
    pathptr.GetNode(node2, idx);
    lim = FX32_CONST(38);
    if (mRabbitId == MIP_KEY_RABBIT_ID) {
        lim = lim >> 1;
    }
    {
        s32 y = mPos.y;
        node.y = y;
        Vec3_Sub(&delta, &mPos, &node);
        len = VEC_Mag(&delta);
    }
    if ((len == 0) || (len <= lim)) {
        mPos = node;
        mPathNodeIndex += mPathDir;
        if (mPathNodeIndex >= mNumPathNodes) {
            mPathNodeIndex = 0;
        }
        if (mPathNodeIndex < 0) {
            mPathNodeIndex = mNumPathNodes - 1;
        }
    } else {
        ang = Vec3_HorzAngle(&mPos, &node);
        if (AngleDiff(ang, mPrevAngle.y) < DEG(45)) {
            ysave = mPos.y;
            {
                int s = FX_Div(lim, len);
                Vec3_MulScalar(&scaled, &delta, s);
                VEC_Subtract(&mPos, &scaled, &mPos);
            }
            if (mSpeed.y > 0) {
                mPos.y = ysave;
            }
            if (mActionStep == FLEE_STEP_RUN) {
                if (mWithMeshClsn.IsOnWall() != 0) {
                    mSpeed.y = FX32_CONST(10);
                    mActionStep = FLEE_STEP_JUMP_OFF_WALL;
                }
            }
        }
    }
    return 1;
}

int daMip_c::StateFleeInit()
{
    extern AnimFile gMipRunAnimationFile;

    Vector3 v;
    Vector3 nodes[2];
    int i;
    int d0;

    daPly_c *p = ClosestPlayer();
    mActionStep = FLEE_STEP_RUN;
    if (p) {
        const Vector3 &playerPos = p->mPos;
        v = playerPos;
        PathPtr pathptr;
        int indices[2];
        pathptr.FromID(mPathId);

        indices[0] = mPathNodeIndex - 1;
        if (mPathNodeIndex - 1 < 0)
            indices[0] = mNumPathNodes - 1;
        indices[1] = mPathNodeIndex + 1;
        if (mPathNodeIndex + 1 >= mNumPathNodes)
            indices[1] = 0;

        for (i = 0; i < MIP_NUM_PATH_NODES_TRACKED; i++)
            pathptr.GetNode(nodes[i], indices[i]);

        mPathDir = 1;
        d0 = Vec3_Dist(&v, &nodes[0]);
        if (d0 > Vec3_Dist(&v, &nodes[1]))
            mPathDir = -1;
    }

    mAnmModel.SetAnim((BCA_File *)gMipRunAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daMip_c::StateStartleMain()
{
    extern MipStatePair sFleeState;

    if (mAnmModel.Finished() != 0)
        SetState(&sFleeState);
    return 1;
}

int daMip_c::StateStartleInit()
{
    extern AnimFile gMipRunStAnimationFile;

    mAnmModel.SetAnim((BCA_File *)gMipRunStAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    return 1;
}

int daMip_c::StateIdleMain()
{
    extern MipStatePair sStartleState;
    extern AnimFile gMipRunAnimationFile;
    extern AnimFile gMipRunEdAnimationFile;
    extern AnimFile gMipWaitAnimationFile;
    extern AnimFile gMipRunStAnimationFile;

    daPly_c *player = ClosestPlayer();
    if (player == 0) return 1;

    if (TestWaterBelow() == 1) {
        Vector3 sp(mPos.x, mFloorY + FX32_CONST(3), mPos.z);
        mDustParticle = Particle::System::NewFitWater(mDustParticle, kPtclWaterSurfaceMove, sp.x,
                                                      sp.y, sp.z, 0);
    }

    Vector3 pp;
    const Vector3 &playerPos = player->mPos;
    pp = playerPos;
    int lim = FX32_CONST(1000);
    if (mRabbitId == MIP_KEY_RABBIT_ID) lim = FX32_CONST(750);

    if (Vec3_HorzDist(&mPos, &pp) < lim) {
        int t = mRabbitId;
        int cond = 0;
        if (t == MIP_KEY_RABBIT_ID || t == 1 ||
            (t == 4 && mCharacterId == PLAYER_CHAR_LUIGI) ||
            (t == 4 && mCharacterId == PLAYER_CHAR_YOSHI)) {
            if (mPos.y + FX32_CONST(100) <= pp.y)
                cond = 1;
        }
        if (!cond) {
            mHorzSpeed = 0;
            SetState(&sStartleState);
            return 1;
        }
    }

    u32 r = (u32)RandomIntInternal(&gActorRng.value) >> 8;
    if (mRabbitId == 1) {
        if (Vec3_HorzDist(&mPos, &pp) < FX32_CONST(1200)) {
            mTargetAngY = Vec3_HorzAngle(&mPos, &pp) + DEG(180);
            mStateTimer = MIP_STATE_IDLE_MAIN_STATE_TIMER_FRAMES;
        }
    }

    if (mAnmModel.Finished() != 0) {
        switch (mActionStep) {
        case IDLE_STEP_RUN_START:
            mHorzSpeed = FX32_CONST(4);
            mAnmModel.SetAnim((BCA_File *)gMipRunAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
            (mActionStep)++;
            break;
        case IDLE_STEP_RUN:
            mAnmModel.SetAnim((BCA_File *)gMipRunEdAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
            mHorzSpeed = 0;
            (mActionStep)++;
            break;
        case IDLE_STEP_RUN_END:
            mStateTimer = (s16)((r & MIP_IDLE_RAND_MASK) + MIP_STATE_IDLE_MAIN_STATE_TIMER_FRAMES);
            mAnmModel.SetAnim((BCA_File *)gMipWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
            mActionStep = IDLE_STEP_WAIT;
            break;
        }
    }

    if (mActionStep == IDLE_STEP_WAIT && mStateTimer == 0) {
        mTargetAngY = Vec3_HorzAngle(&mPos, &mIdlePos);
        mTargetAngY += MIP_IDLE_HEADING_BIAS - ((r & MIP_IDLE_HEADING_RAND_MASK) << 12);
        mAnmModel.SetAnim((BCA_File *)gMipRunStAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mActionStep = IDLE_STEP_RUN_START;
    }

    ApproachAngle(&mPrevAngle.y, mTargetAngY, 1, DEG(7.03125), DEG(7.03125));
    return 1;
}

int daMip_c::StateIdleInit()
{
    extern AnimFile gMipWaitAnimationFile;

    mAnmModel.SetAnim((BCA_File *)gMipWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mIdlePos = mPos;
    mActionStep = IDLE_STEP_WAIT;
    mStateTimer = 0;
    return 1;
}

int daMip_c::SetState(void *record)
{
    MipStatePair *state;

    mState = (s32)record;
    state = (MipStatePair *)mState;
    if (state->a == 0)
        return 1;
    return (this->*(state->a))();
}

void daMip_c::UpdateMatrixAndShadow()
{
    Matrix4x3 result;
    Vector3 t;
    Vec3_Asr(&t, &mPos, MIP_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, t.x, t.y, t.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3 = gScratchMtx;
    MTX_Concat43(mAnmModel.data.transforms, &mAnmModel.mat4x3, &result);
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x >> 3, (mPos.y - FX32_CONST(14)) >> 3, mPos.z >> 3);
    mShadowMtx = gScratchMtx;
    DropShadowRadHeight(mShadowModel1, mShadowMtx, FX32_CONST(70), FX32_CONST(600), MIP_SHADOW_ALPHA);
}

void daMip_c::UpdateCarriedMatrix()
{
    int idx;
    Matrix4x3 *res;
    if (!mTalkingPlayer) return;
    if (!mTalkingPlayer->mCarryMatrix)
        return;
    idx = 0;
    if (mTalkingPlayer->IsFrontSliding() || mTalkingPlayer->LostGrabbedObject()) {
        idx = 1;
    }
    if (mTalkingPlayer->param1 == PLAYER_CHAR_WARIO) {
        idx = (idx + MIP_CARRY_WARIO_ROWS) & MIP_CARRY_INDEX_MASK;
    }
    res = UpdateCarry(*mTalkingPlayer, sMipCarryOffsets[idx]);
    mAnmModel.mat4x3 = *res;
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x >> 3, (mPos.y - FX32_CONST(12)) >> 3, mPos.z >> 3);
    mShadowMtx = gScratchMtx;
    DropShadowRadHeight(mShadowModel1, mShadowMtx, FX32_CONST(70), FX32_CONST(600), MIP_SHADOW_ALPHA);
}

void daMip_c::UpdateMirrorShadow()
{
    Vector3 v;
    Vector3 res;
    Vector3 vd;

    v.x = 0; v.y = 0; v.z = 0;
    res.x = 0; res.y = 0; res.z = 0;
    vd.x = 0; vd.y = 0; vd.z = 0;

    vd = mPos;
    vd.x = FX32_CONST(4230);
    v.z = Vec3_HorzDist(&mPos, &vd);
    Matrix4x3_FromRotationY(&gScratchMtx, Vec3_HorzAngle(&mPos, &vd));
    MTX_MultVec43(&v, &gScratchMtx, &res);
    {
        int t;
        vd.x = vd.x + res.x;
        t = mPos.y;
        vd.y = t;
        vd.z = vd.z + res.z;
        Matrix4x3_FromTranslation(&gScratchMtx, vd.x >> 3, (t - FX32_CONST(12)) >> 3, vd.z >> 3);
    }
    mMirrorMtx = gScratchMtx;
    DropShadowRadHeight(mShadowModel2, mMirrorMtx, FX32_CONST(70), FX32_CONST(600), MIP_SHADOW_ALPHA);
}

int daMip_c::CleanupResources()
{
    extern ModelFile gMipKeyModelFile;
    extern AnimFile gMipHoldAnimationFile;
    extern AnimFile gMipRunAnimationFile;
    extern AnimFile gMipRunEdAnimationFile;
    extern AnimFile gMipRunStAnimationFile;
    extern AnimFile gMipWaitAnimationFile;
    extern ModelFile gMipModelFile;

    gMipKeyModelFile.Release();
    gMipHoldAnimationFile.Release();
    gMipRunAnimationFile.Release();
    gMipRunEdAnimationFile.Release();
    gMipRunStAnimationFile.Release();
    gMipWaitAnimationFile.Release();
    gMipModelFile.Release();
    return 1;
}

void daMip_c::OnPendingDestroy()
{
}

int daMip_c::Render()
{
    extern signed char gCurrentSublevel;
    extern signed char gCurrentAreaId;

    if (mIsDisabled == 1) return 1;

    if (IsInYoshiMouth(this))
        return 1;

    mScale.x = FX32_CONST(1.3125);
    mScale.z = mScale.x;
    mScale.y = mScale.z;

    {
        ModelComponents *components = &mAnmModel.data;
        BMD_File *modelData = components->modelFile;
        BMD_Material *mat = (BMD_Material *)components->materials;
        for (unsigned int i = 0; i < modelData->numMaterials; i++) {
            mat->texImageParam = mMaterialColor;
            mat++;
        }
    }

    if (gCurrentSublevel == SUBLEVEL_CASTLE_2F && gCurrentAreaId == MIP_MIRROR_AREA_ID) {
        RenderMirrorImage();
    }

    mAnmModel.Render(&mScale);
    return 1;
}

void daMip_c::RenderMirrorImage()
{
    Matrix4x3 saved;
    saved = mAnmModel.mat4x3;
    mAnmModel.mat4x3.t.x = FX32_CONST(1057.5) - mAnmModel.mat4x3.t.x;
    MTX_Scale43_Veneer(&gScratchMtx, -FX32_CONST(1.0), FX32_CONST(1.0), FX32_CONST(1.0));
    MTX_Concat33(&mAnmModel.mat4x3, &gScratchMtx, &mAnmModel.mat4x3);
    mAnmModel.ClearMaterialFlags(MIP_MIRROR_FLAG_BACK);
    mAnmModel.SetMaterialFlags(MIP_MIRROR_FLAG_FRONT);
    mAnmModel.dExtAnmModel_c::Render(&mScale);
    mAnmModel.ApplyOpacity(MIP_OPACITY_FULL, 0);
    mAnmModel.SetMaterialFlags(MIP_MIRROR_FLAG_BACK);
    mAnmModel.ClearMaterialFlags(MIP_MIRROR_FLAG_FRONT);
    mAnmModel.mat4x3 = saved;
}

int daMip_c::Behavior()
{
    extern s8 gCurrentSublevel;
    extern s8 gCurrentAreaId;
    extern dActor_c *gCastleKeyRabbit;
    extern AnimFile gMipWaitAnimationFile;
    extern MipStatePair sSaveTalkState;
    extern MipStatePair sCaughtState;
    extern MipStatePair sReleasedState;
    extern MipStatePair sMipTalkState;

    daPly_c *player;

    if (gCurrentSublevel != SUBLEVEL_PLAYROOM) {
        if (mIsDisabled == 1) {
            if (gSaveBlock.file.flags2 & FILE_FLAGS2_LAKITU_TALK_DONE)
                mIsDisabled = 0;
            return 1;
        }
    } else {
        player = ClosestPlayer();
        if (player == 0)
            return 1;
        if (!(gSaveBlock.file.flags2 & FILE_FLAGS2_LAKITU_TALK_DONE) || mCharacterId != player->mCharacter) {
            mIsDisabled = 1;
            return 1;
        }
        mIsDisabled = 0;
    }

    if (mRabbitId == MIP_KEY_RABBIT_ID && !(gSaveBlock.file.flags1 & FILE_FLAGS1_RABBIT_7_KEY_TAKEN))
        gCastleKeyRabbit = this;

    if (mIsGlowing != 0) {
        Vector3 pv = mPos;
        pv.y += FX32_CONST(60);
        mGlowParticle = Particle::System::New(mGlowParticle, MIP_GLOW_PARTICLE, pv.x, pv.y, pv.z, 0, 0);
    }

    {
        u32 talkStep = mTalkState;
        if (talkStep < MIP_TALK_STATE_DROPPED) {
            if (IsInYoshiMouth(this) == 1) {
                daPly_c *talker = mTalkingPlayer;
                if (talker != 0) {
                    if (talkStep == 0) {
                        Vector3 pos = mPos;
                        int soundId;
                        int messageId;
                        int t;
                        Message::PrepareTalk();
                        t = mRabbitId;
                        if (t != MIP_KEY_RABBIT_ID) {
                            if (IsRabbitCaught(t, talker->param1) == 0) {
                                Sound::PlaySub(NCS_BGM_USAGI_1, MIP_VOLUME_DUCKED_JINGLE, SOUND_VOLUME_MAX, MIP_MUSIC_FADE_DUCK, 0);
                                if (mRabbitId != MIP_RABBIT_ID_ALT_VOICE) { soundId = NCS_SE_SCT_USAGI_1_EATEN; messageId = MIP_MSG_EATEN_NEW; }
                                else { soundId = NCS_SE_SCT_USAGI_0_EATEN; messageId = MIP_MSG_EATEN_NEW_ALT_VOICE; }
                            } else if (mIsGlowing == 0) {
                                Sound::PlaySub(NCS_BGM_USAGI_0, MIP_VOLUME_DUCKED_JINGLE, SOUND_VOLUME_MAX, MIP_MUSIC_FADE_DUCK, 0);
                                if (mRabbitId != MIP_RABBIT_ID_ALT_VOICE) { soundId = NCS_SE_SCT_USAGI_1_EATEN; messageId = MIP_MSG_EATEN_AGAIN; }
                                else { soundId = NCS_SE_SCT_USAGI_0_EATEN; messageId = MIP_MSG_EATEN_AGAIN_ALT_VOICE; }
                            } else {
                                Sound::PlaySub(NCS_BGM_USAGI_1, MIP_VOLUME_DUCKED_JINGLE, SOUND_VOLUME_MAX, MIP_MUSIC_FADE_DUCK, 0);
                                if (SaveData::NumGlowingRabbitsFound() == MIP_MAX_GLOWING_RABBITS - 1) { messageId = MIP_MSG_EATEN_GLOWING_LAST; soundId = NCS_SE_SCT_USAGI_0_EATEN; }
                                else { soundId = NCS_SE_SCT_USAGI_1_EATEN; messageId = MIP_MSG_EATEN_GLOWING; }
                            }
                        } else {
                            Sound::PlaySub(NCS_BGM_USAGI_1, MIP_VOLUME_DUCKED_JINGLE, SOUND_VOLUME_MAX, MIP_MUSIC_FADE_DUCK, 0);
                            messageId = MIP_MSG_EATEN_KEY_RABBIT; soundId = NCS_SE_SCT_USAGI_0_EATEN;
                        }
                        pos.y += FX32_CONST(100);
                        if (talker->ShowMessage(*this, messageId, 0, 0, 0) == 1) {
                            PlayBank3SoundAtPosition(soundId, &mCamSpacePos);
                            mTalkState = 1;
                        }
                    } else if (talkStep == 1 && talker->GetTalkState() == PLAYER_TALK_NONE) {
                        talker->DropActor();
                        mTalkState = MIP_TALK_STATE_DROPPED;
                        talker->mStateFlags |= PLAYER_SF_HELD_BY_MESSAGE;
                    }
                }
            }
        }
    }

    if (UpdateYoshiEat(mWithMeshClsn) != 0) {
        mdCcAc_c.Clear();
        if (mEatenByYoshi != 0) {
            if (mSpitOutTimer == MIP_BEHAVIOR_SPIT_OUT_TIMER_FRAMES_LIMIT)
                mHorzSpeed = 0;
            if (mSpitOutTimer == 0)
                mdCcAc_c.Update();
        }
        if (mEatenByYoshi == 1) {
            mEatenTimer++;
            if (mEatenTimer > MIP_BEHAVIOR_EATEN_TIMER_FRAMES_LIMIT) {
                mEatenByYoshi = 0;
                mEatenTimer = 0;
            }
        }
        UpdateMatrixAndShadow();
        mCatchState = MIP_CATCH_STATE_CAUGHT;
        SetState(&sCaughtState);
        mAnmModel.SetAnim((BCA_File *)gMipWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        if (mTalkingPlayer == 0)
            mTalkingPlayer = ClosestPlayer();
        return 1;
    }

    if (mCatchState != 0) {
        void *p = (void *)mState;
        if (p != &sCaughtState && p != &sSaveTalkState && p != &sReleasedState &&
            p != &sMipTalkState) {
            SetState(&sCaughtState);
            mAnmModel.SetAnim((BCA_File *)gMipWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        }
        mHorzSpeed = 0;
    }

    DecIfAbove0_Short(&mStateTimer);

    {
        MipStatePair *state = (MipStatePair *)mState;
        if (state->b != 0)
            (this->*(state->b))();
    }

    mAnmModel.Advance();

    if (IsFlagSet(this, ACTOR_FLAG_CARRIED))
        UpdateCarriedMatrix();
    else
        UpdateMatrixAndShadow();

    if (gCurrentSublevel == SUBLEVEL_CASTLE_2F && gCurrentAreaId == MIP_MIRROR_AREA_ID)
        UpdateMirrorShadow();

    if (!IsFlagSet(this, ACTOR_FLAG_CARRIED)) {
        if ((void *)mState != &sCaughtState || mCatchState != 0)
            UpdatePos(&mdCcAc_c);
        mAngle.x = mPrevAngle.x;
        mAngle.y = mPrevAngle.y;
        mAngle.z = mPrevAngle.z;
        UpdateWMClsn(mWithMeshClsn, 0);
        if ((void *)mState != &sCaughtState)
            UpdateGrab();
    }

    if ((void *)mState != &sCaughtState) {
        mdCcAc_c.Clear();
        mdCcAc_c.Update();
    }

    return 1;
}

int daMip_c::InitResources()
{
    extern AnimFile gMipHoldAnimationFile;
    extern AnimFile gMipRunAnimationFile;
    extern AnimFile gMipRunEdAnimationFile;
    extern AnimFile gMipRunStAnimationFile;
    extern AnimFile gMipWaitAnimationFile;
    extern ModelFile gMipKeyModelFile;
    extern ModelFile gMipModelFile;
    extern MipStatePair sMipIdleState;
    extern s32 sGlowingRabbitsFound;
    extern s8 gCurrentSublevel;

    void* player;
    void* closest;
    int rabbitId;

    dExtFrameCtrl_c::LoadFile(gMipHoldAnimationFile);
    dExtFrameCtrl_c::LoadFile(gMipRunAnimationFile);
    dExtFrameCtrl_c::LoadFile(gMipRunEdAnimationFile);
    dExtFrameCtrl_c::LoadFile(gMipRunStAnimationFile);
    dExtFrameCtrl_c::LoadFile(gMipWaitAnimationFile);
    dExtSimpleModel_c::LoadFile(gMipKeyModelFile);
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gMipModelFile), 1, -1);
    mShadowModel1.InitCylinder();
    mShadowModel2.InitCylinder();

    mPathId = param1 & MIP_PATH_ID_PARAM_MASK;
    if (mPathId == MIP_ID_UNSET)
        mPathId = 0;

    mRabbitId = ((s32)param1 & MIP_PARAM_RABBIT_ID_MASK) >> MIP_PARAM_RABBIT_ID_SHIFT;
    if (mRabbitId == MIP_ID_UNSET)
        mRabbitId = 0;

    mCharacterId = ((s32)param1 & MIP_PARAM_CHARACTER_MASK) >> MIP_PARAM_CHARACTER_SHIFT;
    if (mCharacterId == MIP_NO_CHARACTER)
        mCharacterId = PLAYER_CHAR_MARIO;

    rabbitId = mRabbitId;
    if (rabbitId != MIP_KEY_RABBIT_ID) {
        if (!(gSaveBlock.file.flags1 & FILE_FLAGS1_PLAYROOM_TOAD_TALK_DONE))
            return 0;
    }

    if ((rabbitId == 5 && mCharacterId == PLAYER_CHAR_MARIO) || (rabbitId == 1 && mCharacterId == PLAYER_CHAR_LUIGI) ||
        (rabbitId == MIP_RABBIT_ID_ALT_VOICE && mCharacterId == PLAYER_CHAR_YOSHI)) {
        if (!(gSaveBlock.file.flags2 & FILE_FLAGS2_BASEMENT_WATER_DRAINED))
            return 0;
    }

    mVertAccel = -FX32_CONST(1.0);
    mTerminalVelocity = -FX32_CONST(30);
    mdCcAc_c.Init(this, FX32_CONST(80), FX32_CONST(100), DCC_CHAR_PROJECTILE | DCC_COLLECTABLE | DCC_ENEMY | DCC_PLAYER_INTERACT, DCC_GRAB | DCC_YOSHI_TONGUE);
    mTalkingPlayer = 0;
    mAnmModel.speed = FX32_ONE;
    mWithMeshClsn.Init(this, FX32_CONST(40), FX32_CONST(40), 0, 0);
    {
        PathPtr path;
        path.FromID(mPathId);
        mPathNodeIndex = 1;
        path.GetNode(mPos, mPathNodeIndex);
        mNumPathNodes = path.NumNodes();
    }
    UpdateMatrixAndShadow();
    mEatingPlayer = 0;
    mScale.x = FX32_ONE;
    mScale.z = mScale.x;
    mScale.y = mScale.z;

    if (mRabbitId == MIP_KEY_RABBIT_ID) {
        if (gSaveBlock.file.flags1 & FILE_FLAGS1_RABBIT_7_KEY_TAKEN)
            return 0;
        mIsDisabled = 1;
    } else {
        player = ClosestPlayer();
        if (player == 0)
            return 0;
        if (gCurrentSublevel != SUBLEVEL_PLAYROOM) {
            if (mCharacterId != ((daPly_c *)player)->mCharacter)
                return 0;
        }
    }

    mColorVariant = mCharacterId + 1;
    if (mCharacterId == PLAYER_CHAR_YOSHI)
        mColorVariant = 0;

    if (mRabbitId == MIP_KEY_RABBIT_ID) {
        mColorVariant = 0;
    } else {
        closest = ClosestPlayer();
        if (closest != 0) {
            int v;
            v = ((daPly_c *)closest)->param1;
            if (gCurrentSublevel == SUBLEVEL_PLAYROOM)
                v = 1;
            if (IsRabbitCaught(mRabbitId, v) != 0 && sGlowingRabbitsFound < MIP_MAX_GLOWING_RABBITS) {
                u32 rnd = (u32)RandomIntInternal(&gActorRng.value) >> 8;
                if (NumStars() >= MIP_STARS_GLOW_TIER_HIGH) {
                    if (((daPly_c *)closest)->param1 == PLAYER_CHAR_YOSHI) {
                        if ((rnd & MIP_GLOW_ODDS_HIGH_YOSHI) == 0)
                            mColorVariant = MIP_COLOR_VARIANT_GLOWING;
                    } else {
                        if ((rnd & MIP_GLOW_ODDS_HIGH) == 0)
                            mColorVariant = MIP_COLOR_VARIANT_GLOWING;
                    }
                } else if (NumStars() >= MIP_STARS_GLOW_TIER_LOW) {
                    if (((daPly_c *)closest)->param1 == PLAYER_CHAR_YOSHI) {
                        if ((rnd & MIP_GLOW_ODDS_LOW_YOSHI) == 0)
                            mColorVariant = MIP_COLOR_VARIANT_GLOWING;
                    } else {
                        if ((rnd & MIP_GLOW_ODDS_LOW) == 0)
                            mColorVariant = MIP_COLOR_VARIANT_GLOWING;
                    }
                }
                if (mColorVariant == MIP_COLOR_VARIANT_GLOWING) {
                    sGlowingRabbitsFound += 1;
                    mIsGlowing = 1;
                }
            }
        }
    }

    if (gCurrentSublevel == SUBLEVEL_CASTLE_2F) {
        if (mAreaId == MIP_MIRROR_AREA_ID)
            mFlags = ACTOR_FLAG_CARRY_HIGH | ACTOR_FLAG_NOT_THROWABLE | ACTOR_FLAG_GRABBABLE;
    }
    mMaterialColor = (mColorVariant << 1) + mAnmModel.data.materials->texImageParam;
    SetState(&sMipIdleState);
    return 1;
}

s32 daMip_c::OnYoshiTryEat() {
  unsigned char v = mEatenByYoshi;
  if (v != 0) return YOSHI_EAT_NONE;
  return YOSHI_EAT_CARRY;
}

daMip_c *daMip_c_classInit(void) {
    return new daMip_c();
}

extern "C" SpawnInfo<daMip_c> g_profile_MIP = {
    daMip_c_classInit, 0x00bb, 0x0053, 0x00008282, 0x00064000, 0x000c8000, 0x01000000, 0x01000000};

ModelFile gMipKeyModelFile(ASSET_MIP_KEY_BMD);
ModelFile gMipModelFile(ASSET_MIP_BMD);
AnimFile gMipHoldAnimationFile(ASSET_MIP_HOLD_BCA);
AnimFile gMipRunAnimationFile(ASSET_MIP_RUN_BCA);
AnimFile gMipRunEdAnimationFile(ASSET_MIP_RUN_ED_BCA);
AnimFile gMipRunStAnimationFile(ASSET_MIP_RUN_ST_BCA);
AnimFile gMipWaitAnimationFile(ASSET_MIP_WAIT_BCA);
Vector3 sMipCarryOffsets[4] = {
    Vector3(0x1c000, -0x2a000, 0x18000),
    Vector3(0x1c000, -0x14000, 0x32000),
    Vector3(0x2b000, -0x2a000, 0x18000),
    Vector3(0x30000, -0xa000, 0x32000),
};
MipStatePair sMipIdleState = {sStateIdleInitPmf, sStateIdleMainPmf};
MipStatePair sStartleState = {sStateStartleInitPmf, sStateStartleMainPmf};
MipStatePair sFleeState = {sStateFleeInitPmf, sStateFleeMainPmf};
MipStatePair sRestState = {sStateRestInitPmf, sStateRestMainPmf};
MipStatePair sCaughtState = {sStateCaughtInitPmf, sStateCaughtMainPmf};
MipStatePair sReleasedState = {sStateReleasedInitPmf, sStateReleasedMainPmf};
MipStatePair sMipTalkState = {sMipStateTalkInitPmf, sMipStateTalkMainPmf};
MipStatePair sSaveTalkState = {sStateSaveTalkInitPmf, sStateSaveTalkMainPmf};
int sGlowingRabbitsFound = SaveData::NumGlowingRabbitsFound();
