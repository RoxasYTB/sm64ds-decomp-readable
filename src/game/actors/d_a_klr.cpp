//cpp
/* *
 * Bullet Bill (profile KILLER), fired by daObjBkKillerdai_c.
 *
 * State 0 flies: it hangs in the barrel for 40 frames, shivers for ten,
 * then fires with a smoke trail, homing on the player's yaw while farther
 * than 300.0 away, and blows up after 150 frames or on the first wall that
 * is not its own launcher. State 1 is being shot down: it pitches over and
 * rises for 90 frames before bursting. Behavior runs the state out of a
 * pointer-to-member table and resolves the cylinder's hit: a mega character
 * destroys it outright, a qualifying attack knocks it into state 1, and a
 * player who is not wearing the vanish cap (daPly_c::mIsVanish) takes the
 * hit and does the same.
 *
 * FUNCTION ORDER IS THE REVERSE OF THE ROM'S -- mwccarm emits one .text
 * section per function in the reverse of source order.
 *
 * What stays, and why:
 * - PlayBank3SoundAtPosition and Vec3_Add have no shared header, so
 *   they keep a local extern "C" block. gKillerBodyModelFile / gKillerFaceModelFile are
 *   the model handles, in overlay data this TU does not own.
 */

#include "daKlr_c.h"
#include "decl_common.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "Sound.h"
#include "dBgPi.h"
#include "dBgCh_Actr.h"
#include "math/Approach.h"
#include "Particle__System.h"
#include "math/CalcLib.h"
#include "sound_data.h"

#define KLR_HURT_DAMAGE 3  /* second argument of daPly_c::Hurt for this actor's attacks */
#define KLR_SHIVER_FRAMES 40 /* mStateTimer below which it only shivers at +3 speed in the barrel */
#define KLR_FIRE_FRAME 50 /* mStateTimer at which the cannon sound plays and its collision is enabled */
#define KLR_LIFETIME_FRAMES 150 /* mStateTimer after which it disappears in a poof */

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define KLR_STATE_SHOT_DOWN_STATE_TIMER_FRAMES_LIMIT 90

/* Opacity (0..31) of the drop shadow. */
#define KLR_SHADOW_ALPHA 15

/* daKlr_c::mState, the index into sKlrStates. */
#define STATE_FLY 0
#define STATE_SHOT_DOWN 1

struct BMD_File;

extern ModelFile gKillerBodyModelFile;
extern ModelFile gKillerFaceModelFile;

/* local extern: arm9 C helpers with no shared header yet. */
void PlayBank3SoundAtPosition(u32 id, const Vector3 *pos);

/* Indexed by mState: [0] StateFly, [1] StateShotDown.
   Defined at the end of this file so it does not insert a function into .text. */
typedef void (daKlr_c::*KlrStateFunc)();
extern KlrStateFunc sKlrStates[2];

enum {
    kPlayerActorID = 0xbf,
    kBurstParticle = 0x8f,
    kSmokeParticle = 0x90,
};

daKlr_c *daKlr_c_classInit() {
    return new daKlr_c();
}

s32 daKlr_c::InitResources() {
    dExtSimpleModel_c::LoadFile(gKillerBodyModelFile);
    dExtSimpleModel_c::LoadFile(gKillerFaceModelFile);
    if (mModel.SetFile((BMD_File *)gKillerBodyModelFile.filePtr, 1, -1) == 0)
        return 0;
    if (mModel2.SetFile((BMD_File *)gKillerFaceModelFile.filePtr, 1, -1) == 0)
        return 0;
    if (mShadow.InitCylinder() == 0)
        return 0;
    {
        Vector3 offset;
        offset.x = 0;
        offset.y = -FX32_CONST(80);
        offset.z = 0;
        mCylClsn.Init(this, offset, FX32_CONST(120), FX32_CONST(160), DCC_DISABLED | DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK);
    }
    mState = STATE_FLY;
    mStateTimer = 0;
    mWallClsn.Init(this, FX32_CONST(50), 0, 0, 0);
    mSmokeTrailID = 0;
    return 1;
}

s32 daKlr_c::Behavior() {
    int flags;
    u32 which;
    u32 id;

    MakeVanishLuigiWorkByPtr(&mCylClsn);
    UpdatePos(0);

    which = mState;
    (this->*sKlrStates[which])();

    id = mCylClsn.otherOwner;
    if (id != 0) {
        flags = mCylClsn.hitFlags;
        if (flags & DCC_MEGA_CHARACTER) {
            ((daPly_c *)FindWithID(id))->IncMegaKillCount();
            Particle::System::NewSimple(kBurstParticle, mPos.x, mPos.y, mPos.z);
            MarkForDestruction();
            PlayBank3SoundAtPosition(NCS_SE_KILLER_BOMB, &mCamSpacePos);
        } else if (flags & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK)) {
            mState = STATE_SHOT_DOWN;
            Sound::PlayBank0(NCS_SE_PT_ENEMY_HIT, mCamSpacePos);
        } else {
            dActor_c *o = FindWithID(id);
            if (o != 0) {
                int isPlayer = o->actorID == kPlayerActorID;
                if (isPlayer) {
                    if (!((daPly_c *)o)->mIsVanish) {
                        Vector3 pos;
                        pos.x = mPos.x;
                        pos.y = mPos.y;
                        pos.z = mPos.z;
                        ((daPly_c *)o)->Hurt(pos, KLR_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                        mState = STATE_SHOT_DOWN;
                        Sound::PlayBank0(NCS_SE_PT_ENEMY_HIT, mCamSpacePos);
                    }
                }
            }
        }
    }

    mStateTimer++;
    if (which != mState)
        mStateTimer = 0;

    UpdateModelAndShadow();

    mCylClsn.Clear();
    {
        Vector3 offset;
        offset.x = 0;
        offset.y = -FX32_CONST(80);
        offset.z = 0;
        mCylClsn.SetPosRelativeToActor(offset);
    }
    mCylClsn.Update();

    mPrevAngle.x = mAngle.x;
    mPrevAngle.y = mAngle.y;
    mPrevAngle.z = mAngle.z;
    return 1;
}

s32 daKlr_c::Render() {
    mModel.Render(0);
    mModel2.Render(0);
    return 1;
}

s32 daKlr_c::CleanupResources() {
    gKillerBodyModelFile.Release();
    gKillerFaceModelFile.Release();
    return 1;
}

/* State 0: wait in the barrel, shiver, then fly. */
void daKlr_c::StateFly() {
    Vector3 nose;
    u16 timer = this->mStateTimer;
    if (timer < KLR_SHIVER_FRAMES) {
        this->mHorzSpeed = FX32_CONST(3);
        return;
    }
    if (timer < KLR_FIRE_FRAME) {
        if (timer % 2)
            this->mHorzSpeed = FX32_CONST(3);
        else
            this->mHorzSpeed = -FX32_CONST(3);
        return;
    }
    this->UpdateWMClsn(this->mWallClsn, 0);
    this->mHorzSpeed = -FX32_CONST(30);
    this->UpdatePosWithHorzSpeedAndAng();
    Vec3_Add(&nose, &this->mPos, &this->mSpeed);
    this->mSmokeTrailID =
        Particle::System::New(this->mSmokeTrailID, kSmokeParticle, nose.x, nose.y, nose.z, 0, 0);
    this->mHorzSpeed = FX32_CONST(30);
    if (this->DistToCPlayer() > FX32_CONST(300))
        ApproachLinear(this->mPrevAngle.y, this->HorzAngleToCPlayer(), DEG(2.8125));
    this->mAngle.y = this->mPrevAngle.y;
    if (this->mStateTimer == KLR_FIRE_FRAME) {
        PlayBank3SoundAt(NCS_SE_SCT_TAIHOU, &this->mCamSpacePos);
        this->mCylClsn.flags &= ~DCC_DISABLED;
    }
    {
        int hit = 0;
        if (this->mStateTimer > KLR_LIFETIME_FRAMES)
            hit = 1;
        if (this->mWallClsn.IsOnWall() != 0) {
            dBgPi *wall = this->mWallClsn.GetWallResult();
            if (wall->GetClsnID() != (u32)-1) {
                if (dActor_c::FindWithID(wall->GetClsnID()) != this->mLauncher)
                    hit = 1;
            } else {
                hit = 1;
            }
        }
        if (hit == 0)
            return;
    }
    if (this->mStateTimer > KLR_LIFETIME_FRAMES) {
        PlayBank3SoundAtPosition(NCS_SE_KILLER_DISAPPEAR, &this->mCamSpacePos);
        this->PoofDust();
    } else {
        PlayBank3SoundAtPosition(NCS_SE_KILLER_BOMB, &this->mCamSpacePos);
        Particle::System::NewSimple(kBurstParticle, nose.x, nose.y, nose.z);
    }
    this->MarkForDestruction();
}

/* State 1: shot down -- pitch over and climb, then burst after 90 frames. */
void daKlr_c::StateShotDown() {
    if (this->mStateTimer == 0) {
        this->mHorzSpeed = -FX32_CONST(30);
        this->mCylClsn.flags |= DCC_DISABLED;
    }
    this->mAngle.x += DEG(45);
    this->mPos.y += FX32_CONST(20);
    if (this->mStateTimer <= KLR_STATE_SHOT_DOWN_STATE_TIMER_FRAMES_LIMIT)
        return;
    Particle::System::NewSimple(kBurstParticle, this->mPos.x, this->mPos.y, this->mPos.z);
    PlayBank3SoundAtPosition(NCS_SE_KILLER_BOMB, &this->mCamSpacePos);
    this->MarkForDestruction();
}

/* Pose both models from the actor and drop the shadow under them. */
void daKlr_c::UpdateModelAndShadow() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
    /* One 0x30-byte block copy. Matrix4x3's own assignment goes member by
       member through Vector3 and comes out 0x18 bytes longer. */
    mModel2.mat4x3 = mModel.mat4x3;
    DropShadowRadHeight(mShadow, mModel.mat4x3, FX32_CONST(80), FX32_CONST(80), KLR_SHADOW_ALPHA);
}

int daKlr_c::OnAimedAtWithEgg() {
    return 0;
}

/* NOT WRITTEN HERE ON PURPOSE. The inline destructor in the header
   emits D1 then D0 -- the cartridge's order -- and no D2. */

/* Behavior indexes this by mState. The compiler copies the two
   pointer-to-member descriptors into it at overlay load. */
KlrStateFunc sKlrStates[2] = {
    &daKlr_c::StateFly,
    &daKlr_c::StateShotDown,
};
