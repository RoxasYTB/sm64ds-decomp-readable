enum daObjShell_c_AssetId {
    ASSET_OBJ_SHELL_BMD = 0x048c,
    ASSET_OBJ_SHELL_CLOSE_BCA = 0x048d,
    ASSET_OBJ_SHELL_OPEN_BCA = 0x048e
};

#include "game/actors/enemy/clam.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/hitbox.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define OBJ_SHELL_HURT_DAMAGE 2

#define OBJ_SHELL_BEHAVIOR_SHUT_TIMER_FRAMES 10
#define OBJ_SHELL_CLOSE_SNAP_FRAME 0x19
#define OBJ_SHELL_OPEN_FRAME_SKIP 8
#define OBJ_SHELL_OPEN_FRAME_CLSN_OFF 0xf
#define OBJ_SHELL_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT 150

enum { ACTOR_PLAYER = 191 };

enum { STATE_SHUT = 0, STATE_LUNGE = 1 };

extern AnimFile gObjShellCloseAnimationFile;
extern ModelFile gObjShellModelFile;
extern AnimFile gObjShellOpenAnimationFile;

daObjShell_c *daObjShell_c_classInit() {
    return new daObjShell_c();
}

int daObjShell_c::InitResources() {
    dExtFrameCtrl_c::LoadFile(gObjShellOpenAnimationFile);
    dExtFrameCtrl_c::LoadFile(gObjShellCloseAnimationFile);
    BMD_File *modelFile = dExtSimpleModel_c::LoadFile(gObjShellModelFile);
    mAnmModel.SetFile(modelFile, 1, -1);
    mAnmModel.SetAnim((BCA_File *)gObjShellCloseAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mdCcAc_c.Init(this, FX32_CONST(100), FX32_CONST(100), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    UpdateModelTransform();
    mState = STATE_SHUT;
    return 1;
}

int daObjShell_c::Behavior() {
    switch (mState) {
    case STATE_SHUT:
        if (mAnmModel.WillHitFrame(OBJ_SHELL_CLOSE_SNAP_FRAME)) {
            PlayBank3SoundAt(NCS_SE_SCT_SHELL_CLOSE, &mCamSpacePos);
            Vector3 shutPuff = mPos;
            shutPuff.y += FX32_CONST(50);
            Particle::System::NewSimple(kPtclClamShut, shutPuff.x, shutPuff.y, shutPuff.z);
            mShutTimer = OBJ_SHELL_BEHAVIOR_SHUT_TIMER_FRAMES;
            mStateTimer = 0;
            mdCcAc_c.flags &= ~DCC_DISABLED;
        } else {
            if (mStateTimer > OBJ_SHELL_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT && DistToCPlayer() < FX32_CONST(500)) {
                PlayBank3SoundAt(NCS_SE_SCT_SHELL_OPEN, &mCamSpacePos);
                Vector3 lungePuff = mPos;
                lungePuff.y += FX32_CONST(50);
                Particle::System::NewSimple(kPtclClamLunge, lungePuff.x, lungePuff.y, lungePuff.z);
                mStateTimer = 0;
                mState = STATE_LUNGE;
                mAnmModel.SetAnim((BCA_File *)gObjShellOpenAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
            } else {
                if (mShutTimer != 0)
                    mShutTimer--;
            }
        }
        break;
    case STATE_LUNGE:
        if (mStateTimer > OBJ_SHELL_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT) {
            mState = STATE_SHUT;
            mAnmModel.SetAnim((BCA_File *)gObjShellCloseAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
            mStateTimer = 0;
        } else {
            if (!mAnmModel.WillHitFrame(OBJ_SHELL_OPEN_FRAME_SKIP)) {
                if (mAnmModel.WillHitFrame(OBJ_SHELL_OPEN_FRAME_CLSN_OFF))
                    mdCcAc_c.flags |= DCC_DISABLED;
            }
        }
        break;
    }

    mStateTimer++;

    if (mdCcAc_c.otherOwner != 0) {
        daPly_c *touched = static_cast<daPly_c *>(dActor_c::FindWithID(mdCcAc_c.otherOwner));
        if (touched != 0) {
            int isPlayer = touched->actorID == ACTOR_PLAYER;
            if (isPlayer != 0) {
                Vector3 hurtFrom = mPos;
                touched->Hurt(hurtFrom, OBJ_SHELL_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
            }
        }
    }

    mAnmModel.Advance();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daObjShell_c::Render() {
    mAnmModel.Render(0);
    return 1;
}

int daObjShell_c::CleanupResources() {
    gObjShellModelFile.Release();
    gObjShellOpenAnimationFile.Release();
    gObjShellCloseAnimationFile.Release();
    return 1;
}

void daObjShell_c::UpdateModelTransform() {
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
}

ModelFile gObjShellModelFile(ASSET_OBJ_SHELL_BMD);
AnimFile gObjShellOpenAnimationFile(ASSET_OBJ_SHELL_OPEN_BCA);
AnimFile gObjShellCloseAnimationFile(ASSET_OBJ_SHELL_CLOSE_BCA);
