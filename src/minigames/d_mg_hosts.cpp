//cpp
/* The hosts of the card, cup, sound and flower minigames: the card games'
 * dealer and the Toad that walks his table (MascotWalker), the presenter face
 * of the cup and sound games, the flower game's Yoshi (FlowerFace) and its
 * falling petals, and the minigame camera helpers. The cartridge names none of these
 * records, so every type name here is descriptive. */

#define HOST_BLEND_FRAMES        8 /* SetAnim cross-fade length */
#define HOST_BLEND_FRAMES_QUICK  4
#define HOST_LAMP_ON             0x1f /* 5-bit colour channel, full */
#define HOST_LAMP_DIM            0x14
#define HOST_LIFE_FRAMES         0xb4 /* 3 seconds */
#define HOST_SWAY_DAMPING        0xE00 /* the sway keeps 0xE00/0x1000 of itself each frame */
#define HOST_WALK_SPEED          0x1a9 /* fraction (20.12) of the path direction covered per frame */
#define HOST_PAUSE_FRAMES        120
#define HOST_WALK_FRAMES_MIN     0x258 /* a walk lasts 600 to 1199 frames */
#define HOST_ASPECT              FX32_CONST(4.0 / 3.0) /* screen aspect ratio of the minigame cameras */
#define HOST_SCREEN_HALF_H       FX32_CONST(95.5)  /* half the 191-px usable height, 20.12 */
#define HOST_SCREEN_HALF_W       FX32_CONST(127.5) /* half the 255-px usable width, 20.12 */
#define HOST_SHUFFLE_FIRST_LEFT  4
#define HOST_SHUFFLE_FIRST_DEAL_AT 3
#define HOST_SHUFFLE_ROUNDS      5
#define HOST_NUM_LAMP_PATTERNS   7
#define HOST_NUM_LAMPS           3
#define HOST_THROW_SOUND_FRAME   0x14
#define HOST_WIN_CLAPS           5
#define HOST_HEAD_BONE           6
#define HOST_TURN_DIVISOR        8 /* UpdateAngle closes 1/8 of the remaining angle per frame... */
#define HOST_TURN_MAX_STEP       DEG(2.8125) /* ...at most this much */
#define HOST_TURN_MAX_STEP_SLOW  DEG(1.40625)
#define HOST_PATH_LAST           3
#define HOST_CHEER_VOICE         3 /* voice of character slot 0 played with the presenter's surprised animation */
#define HOST_SHUFFLE_SOUND_FRAME 4 /* frame of the shuffle animation that plays NCS_SE_MGM_C_SHUFFLE */
#define HOST_DEAL_SOUND_FRAME    5 /* frame of the deal animation that plays NCS_SE_MGM_C_KUBARU */
#define HOST_MAT_LIGHT0          1 /* material flags are POLYGON_ATTR bits: bit 0 enables light 0 */
#define HOST_MAT_LIGHT1          2 /* bit 1 enables light 1 */
#define HOST_DEALER_MAT_DURING_THROW   1 /* dealer material shown only while the throw animation plays */
#define HOST_DEALER_MAT_OUTSIDE_THROW  2 /* dealer material hidden during the throw, shown again after it */

#include "types.h"
#include "dFdBrightness_c.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/hw/registers.h"
#include "nitro/gx/g3imm_light.h"
#include "common.h"
#include "SharedFilePtr.h"
#include "PlayerInput.h"
#include "nitro/gx/g3_util.h"
#include "dClipper.h"
#include "MascotWalker.h"
#include "Presenter.h"
#include "Dealer.h"
#include "Mascot.h"
#include "FlowerFace.h"
#include "BMD_File.h"
#include "dExtAnmTexPat_c.h"
#include "dExtAnmTexSRT_c.h"
#include "nitro/gx/gx_bgcnt.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "dScMgBase_c.h"
#include "MWCPlusLib.h"
#include "LevelRng.h"
#include "MgCamera.h"
#include "math/Quaternion.h"
#include "nitro/fx/fx_cp.h"
#include "sound_data.h"
#include "dExtFrameCtrl_c.h"

/* File ids of the models, animations and texture sequences loaded below. */
#define ASSET_FACE_LOSE_BCA             0x01f0
#define ASSET_FACE_LOSE_BTP             0x01f1
#define ASSET_FACE_LOSE_ED_BCA          0x01f2
#define ASSET_FACE_LOSE_ED_BTP          0x01f3
#define ASSET_FACE_LOSE_ST_BCA          0x01f4
#define ASSET_FACE_LOSE_ST_BTP          0x01f5
#define ASSET_FACE_MISTAKE_BCA          0x01f6
#define ASSET_FACE_MISTAKE_BTP          0x01f7
#define ASSET_FACE_SMILE_BCA            0x01f8
#define ASSET_FACE_SMILE_BTP            0x01f9
#define ASSET_FACE_SURPRISED_BCA        0x01fa
#define ASSET_FACE_SURPRISED_BTP        0x01fb
#define ASSET_FACE_WAIT_BCA             0x01fc
#define ASSET_FACE_WAIT_BTP             0x01fd
#define ASSET_FACE_WIN_BCA              0x01fe
#define ASSET_FACE_WIN_BTP              0x01ff
#define ASSET_F_DEMO_BACK_BMD           0x0200
#define ASSET_F_PARTS_BMD               0x0201
#define ASSET_KINO_D_BMD                0x0205
#define ASSET_KINO_WAIT_BCA             0x0206
#define ASSET_KINO_WALK_BCA             0x0207
#define ASSET_LUIGI_D_BMD               0x0208
#define ASSET_LUIGI_D_DEAL_BCA          0x0209
#define ASSET_LUIGI_D_DEAL_END_BCA      0x020a
#define ASSET_LUIGI_D_DEAL_END2_BCA     0x020b
#define ASSET_LUIGI_D_DEAL_START_BCA    0x020c
#define ASSET_LUIGI_D_DEAL_WAIT_BCA     0x020d
#define ASSET_LUIGI_D_LOSE_BCA          0x020e
#define ASSET_LUIGI_D_SHUFFLE_BCA       0x020f
#define ASSET_LUIGI_D_SHUFFLE_START_BCA 0x0210
#define ASSET_LUIGI_D_THROW_BCA         0x0211
#define ASSET_LUIGI_D_WAIT_BCA          0x0212
#define ASSET_LUIGI_D_WIN_BCA           0x0213
#define ASSET_LUIGI_D_WIN_END_BCA       0x0214
#define ASSET_LUIGI_D_WIN_START_BCA     0x0215
#define ASSET_YOSHI_HATE_BCA            0x0220
#define ASSET_YOSHI_LIKE_BCA            0x0221
#define ASSET_YOSHI_MODEL_BMD           0x0222
#define ASSET_YOSHI_PICK_BCA            0x0223
#define ASSET_YOSHI_WAIT_BCA            0x0224
#define ASSET_FACE_DEMO_MARIO_BMD       0x0286

struct Sound {
    static void PlayBank2_2D(unsigned int);
};

void CopyToViewMat(const Matrix4x3 *);

/* One of the four walks MascotWalker::mPath points at: a point count, then
   the points (coined). */
struct WalkPath {
    int count;
    Vector3 *points;
};

/* local extern: address-named arm9 routines, no owning header. */

unsigned int PlayCharVoice2D(unsigned int, unsigned int);
extern "C" {
void Vec3_CrossInto(void *, void *, void *, void *);
}

/* The overlay's own identity matrix, which the flower model loads. */
Matrix4x3 sFlowerFaceInitialMatrix = {0x1000, 0x0, 0x0,    0x0, 0x1000, 0x0,
                                 0x0,    0x0, 0x1000, 0x0, 0x0,    0x0};
/* The scene-shared start position and rotation of the dealer and the walker. */
extern Vector3 gZeroVector3;
extern Vector3_16 gZeroRotation;
/* Per-record constants and tables in arm9. */
extern Vector3 sPetalUpAxis;
/* 20.12 point the paused walker aims at. */
extern "C" const VecFx32 sMascotWalkerOffset = {0, 0x8000, 0x100000};
extern Vector3 sPresenterScale;
Matrix4x3 sDealerIdentityMtx = {0x1000, 0x0, 0x0,    0x0, 0x1000, 0x0,
                                0x0,    0x0, 0x1000, 0x0, 0x0,    0x0};
/* Lamp blink frames for patterns 0..7. Pattern 0 is unused; the cycle is 1..7. */
extern "C" const short sDealerLampTimes[8] = {120, 30, 30, 120, 30, 30, 180, 120};
/* The mascot walker's four routes, each paired with its reverse; 20.12 world
   points the walk cycle visits in order. */
extern "C" VecFx32 sMascotWalkerPath0Points[4];
extern "C" VecFx32 sMascotWalkerPath1Points[4];
extern "C" VecFx32 sMascotWalkerPath2Points[3];
extern "C" VecFx32 sMascotWalkerPath3Points[3];
WalkPath sMascotWalkerPaths[] = {
    {4, (Vector3 *)sMascotWalkerPath0Points},
    {4, (Vector3 *)sMascotWalkerPath1Points},
    {3, (Vector3 *)sMascotWalkerPath2Points},
    {3, (Vector3 *)sMascotWalkerPath3Points},
};

VecFx32 sMascotWalkerPath0Points[4] = {
    {0x27000, 0, -0x34000},
    {0xc000, 0, -0x34000},
    {-0x4000, 0, -0x11000},
    {-0x27000, 0, -0x11000},
};
VecFx32 sMascotWalkerPath1Points[4] = {
    {-0x27000, 0, -0x11000},
    {-0x4000, 0, -0x11000},
    {0xc000, 0, -0x34000},
    {0x27000, 0, -0x34000},
};
VecFx32 sMascotWalkerPath2Points[3] = {
    {0x27000, 0, -0x11000},
    {0xc000, 0, -0x11000},
    {-0x27000, 0, -0x11000},
};
VecFx32 sMascotWalkerPath3Points[3] = {
    {-0x27000, 0, -0x11000},
    {0xc000, 0, -0x11000},
    {0x27000, 0, -0x11000},
};
extern Quaternion gIdentityQuaternion; /* identity */
extern dClipper gClipper;
extern dFdBrightness_c *gSceneFader;
/* The presenter's BTA images: each name starts a file the face plays. */
extern BTA_File sPresenterLoseLoopTexAnim;
extern BTA_File sPresenterSmileTexAnim;
extern BTA_File sPresenterLoseTexAnim;
extern BTA_File sPresenterIdleTexAnim;
extern BTA_File sPresenterMissTexAnim;
extern BTA_File sPresenterTextureAnim;
extern BTA_File sPresenterCheerTexAnim;
extern BTA_File sPresenterMatchTexAnim;

/* ---- FallingPetal::FallingPetal ---- */
/* mModel is the only member with a constructor. */
FallingPetal::FallingPetal() {}

/* ---- FlowerFace::FlowerFace ---- */
/* The petals, the model and the six file handles are members, so the
   compiler builds them in declaration order: the petal array through
   __cxa_vec_ctor with FallingPetal's own constructor and destructor. */
FlowerFace::FlowerFace()
    : mModelFile(ASSET_YOSHI_MODEL_BMD), mPetalFile(ASSET_F_PARTS_BMD),
      mWaitAnim(ASSET_YOSHI_WAIT_BCA), mPickAnim(ASSET_YOSHI_PICK_BCA),
      mLikeAnim(ASSET_YOSHI_LIKE_BCA), mHateAnim(ASSET_YOSHI_HATE_BCA) {}

/* ---- FlowerFace::~FlowerFace ---- */
/* Releases every file; the members' destructors then run in reverse
   declaration order: the four animations, the two models' files, the
   model and the petal array. */
FlowerFace::~FlowerFace() {
    mModelFile.Release();
    mPetalFile.Release();
    mWaitAnim.Release();
    mPickAnim.Release();
    mLikeAnim.Release();
    mHateAnim.Release();
}

/* ---- FallingPetal::~FallingPetal ---- */
FallingPetal::~FallingPetal() {}

int FlowerFace::Load() {
    BMD_File *bmd = dExtSimpleModel_c::LoadFile(mModelFile);
    mModel.SetFile(bmd, 1, -1);
    dExtFrameCtrl_c::LoadFile(mWaitAnim);
    dExtFrameCtrl_c::LoadFile(mPickAnim);
    dExtFrameCtrl_c::LoadFile(mLikeAnim);
    dExtFrameCtrl_c::LoadFile(mHateAnim);
    PlayIdle();
    BMD_File *petalFile = dExtSimpleModel_c::LoadFile(mPetalFile);
    for (int i = 0; i < PETAL_NUM; i++) {
        mPetals[i].SetModel(petalFile);
        mPetals[i].mActive = 0;
    }
    return 1;
}

void FlowerFace::Update() {
    (this->*mState)();
    mModel.Advance();
    int i = 0;
    do {
        if (mPetals[i].mActive != 0)
            mPetals[i].Update();
        i++;
    } while (i < PETAL_NUM);
}

void FlowerFace::Draw() {
    Vector3 light;
    int i;

    light.x = 0;
    light.y = 0;
    light.z = -FX32_CONST(0.998);
    Vec3_RotateX(&light, 0);
    Vec3_RotateY(&light, DEG(8.4375));

    G3_LightVector(GX_LIGHTID_0, light.x, light.y, light.z);

    mModel.SetDiffuseColor(GX_RGB(31, 31, 10));
    mModel.SetAmbientColor(GX_RGB(17, 16, 4));

    mModel.mat4x3 = sFlowerFaceInitialMatrix;

    mModel.Render(0);

    for (i = 0; i < PETAL_NUM; i++) {
        if (mPetals[i].mActive != 0)
            mPetals[i].Draw();
    }
}

void FlowerFace::Reset() {
    for (int i = 0; i < PETAL_NUM; i++)
        mPetals[i].mActive = 0;
    PlayIdle();
}

int FlowerFace::IsIdle() {
    return mState == &FlowerFace::StateIdle;
}

/* MgCamera preset: sets the look-at point, position and fov angle, then
 * tail-calls Camera_UpdateMatrices. Sibling of Camera_InitPresenterView.
 */

void Camera_InitFlowerView(MgCamera *camera) {
    camera->mLookAt.x = FX32_CONST(27);
    camera->mLookAt.y = FX32_CONST(23.375);
    camera->mLookAt.z = -FX32_CONST(34.9375);
    camera->mPos.x = FX32_CONST(56);
    camera->mPos.y = FX32_CONST(34.3125);
    camera->mPos.z = -FX32_CONST(81.125);
    camera->mFovAngle = DEG(15.732);
    Camera_UpdateMatrices(camera);
}

void FlowerFace::PlayIdle() {
    mModel.SetAnim((BCA_File *)mWaitAnim.filePtr, ANIM_LOOP, FX32_CONST(0.5), 0);
    mState = &FlowerFace::StateIdle;
}

void FlowerFace::StateIdle() {}

void FlowerFace::PlayPetalPulled() {
    int i;
    /* The spawn point and velocity, and the copies Spawn is handed. */
    struct PetalSpawn {
        VecFx32 pos, vel;
        VecFx32 pos2, vel2;
    } b;

    mModel.SetAnim((BCA_File *)mPickAnim.filePtr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

    mModel.currFrame = 0; /* rewind */

    for (i = 0; i < PETAL_NUM; i++) {
        if (mPetals[i].mActive == 0) {
            b.pos.x = FX32_CONST(2);
            b.pos.y = FX32_CONST(10);
            b.pos.z = FX32_ONE;
            b.vel.x = FX32_CONST(0.375);
            b.vel.y = FX32_CONST(0.625);
            b.vel.z = FX32_CONST(0.625);
            /* Each component gets 0..0x3ff of jitter from a fresh random. */
            b.vel.x += RAND_FX() >> 2;
            b.vel.y += RAND_FX() >> 2;
            b.vel.z += RAND_FX() >> 2;
            b.pos2.x = b.pos.x;
            b.pos2.y = b.pos.y;
            b.pos2.z = b.pos.z;
            b.vel2.x = b.vel.x;
            b.vel2.y = b.vel.y;
            b.vel2.z = b.vel.z;
            mPetals[i].Spawn(&b.pos2, &b.vel2);
            break;
        }
    }

    mState = &FlowerFace::StatePick;
}

void FlowerFace::StatePick() {
    if (mModel.Finished() == 0)
        return;
    PlayIdle();
}

void FlowerFace::PlayLike() {
    mModel.SetAnim((BCA_File *)mLikeAnim.filePtr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mState = &FlowerFace::StateLike;
}

void FlowerFace::StateLike() {}

void FlowerFace::PlayHate() {
    mModel.SetAnim((BCA_File *)mHateAnim.filePtr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mState = &FlowerFace::StateHate;
}

void FlowerFace::StateHate() {}

void FallingPetal::SetModel(BMD_File *model) {
    mModel.SetFile(model, 1, -1);
    mActive = 0;
}

void FallingPetal::Spawn(const VecFx32 *pos, const VecFx32 *vel) {
    /* Every petal spins about +Y. Constructed on the first spawn: mwcc emits
       the guard test, the three stores and the ~Vector3() registration here. */
    static Vector3 sAxis(0, FX32_ONE, 0);

    mPos.x = pos->x;
    mPos.y = pos->y;
    mPos.z = pos->z;
    mVel.x = vel->x;
    mVel.y = vel->y;
    mVel.z = vel->z;
    mAccel.x = 0;
    mAccel.y = -FX32_CONST(0.015625);
    mAccel.z = 0;
    mLife = HOST_LIFE_FRAMES;
    mAxis.x = sAxis.x;
    mAxis.y = sAxis.y;
    mAxis.z = sAxis.z;
    Vec3_RotateX(&mAxis, RandomIntInternal(&gActorRng.value));
    mRot[0] = gIdentityQuaternion.x;
    mRot[1] = gIdentityQuaternion.y;
    mRot[2] = gIdentityQuaternion.z;
    mRot[3] = gIdentityQuaternion.w;
    Quaternion_FromVector3(mRot, &sAxis, &mAxis);
    mActive = 1;
}

void FallingPetal::Update() {
    Vector3 sway;
    Vector3 flow;
    Vector3 drag;
    Vector3 dir;
    Quaternion target;
    int phase;
    int wave;
    int dot;

    if (ApproachLinear2(mLife, 0, 1) != 0) {
        mActive = 0;
        return;
    }
    VEC_Add(&mPos, &mVel, &mPos);
    mAccel.y = -FX32_CONST(0.015625);
    VEC_Add(&mVel, &mAccel, &mVel);
    phase = ((mPos.y >> 1) << 16) >> 20;
    wave = FX_SinIdx(phase);
    sway.x = wave;
    sway.y = 0;
    sway.z = wave;
    Vec3_MulScalarInPlace(&sway, FX32_CONST(0.25));
    Vec3_Add(&flow, &mVel, &sway);
    dot = VEC_DotProduct(&mAxis, &flow);
    Vec3_MulScalar(&drag, &mAxis, dot);
    Vec3_MulScalarInPlace(&drag, FX32_CONST(0.1875));
    VEC_Subtract(&mVel, &drag, &mVel);
    dir.x = flow.x;
    dir.y = flow.y;
    dir.z = flow.z;
    if (NormalizeVec3IfNonZero(&dir) == 0)
        return;
    Quaternion turn = gIdentityQuaternion;
    Quaternion_FromVector3(&target, &mAxis, &dir);
    Quaternion_SLerp((int *)&turn, (int *)&target, FX32_CONST(0.125), (int *)&turn);
    Quaternion_Normalize((int *)&turn);
    Quaternion_Multiply(mRot, &turn, mRot);
}

void FallingPetal::Draw() {
    UpdateMatrix();
    /* Stored z, y, x: the ROM's order (measured; x, y, z moves two words). */
    Vector3 scale;
    scale.z = FX32_ONE;
    scale.y = FX32_ONE;
    scale.x = FX32_ONE;
    mModel.Render(&scale);
}

void FallingPetal::UpdateMatrix() {
    Matrix4x3 rot;
    Matrix4x3_FromQuaternion(reinterpret_cast<const Quaternion *>(mRot), &rot);
    MTX_MultVec33(&sPetalUpAxis, &rot.r, &mAxis);
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    MTX_Concat43(&rot, &gScratchMtx, &gScratchMtx);
    mModel.mat4x3 = gScratchMtx;
}

/* ---- Presenter::Presenter ---- */
/* The four model parts and the eighteen file handles are members, so the
   compiler builds them in declaration order before the body runs. */
Presenter::Presenter()
    : mFaceModel(ASSET_FACE_DEMO_MARIO_BMD), mBackModel(ASSET_F_DEMO_BACK_BMD),
      mWaitAnim(ASSET_FACE_WAIT_BCA), mMistakeAnim(ASSET_FACE_MISTAKE_BCA),
      mWinAnim(ASSET_FACE_WIN_BCA), mLoseAnim(ASSET_FACE_LOSE_BCA),
      mLoseStartAnim(ASSET_FACE_LOSE_ST_BCA), mLoseEndAnim(ASSET_FACE_LOSE_ED_BCA),
      mSmileAnim(ASSET_FACE_SMILE_BCA), mSurprisedAnim(ASSET_FACE_SURPRISED_BCA),
      mWaitTexSeq(ASSET_FACE_WAIT_BTP), mMistakeTexSeq(ASSET_FACE_MISTAKE_BTP),
      mWinTexSeq(ASSET_FACE_WIN_BTP), mLoseTexSeq(ASSET_FACE_LOSE_BTP),
      mLoseStartTexSeq(ASSET_FACE_LOSE_ST_BTP), mLoseEndTexSeq(ASSET_FACE_LOSE_ED_BTP),
      mSmileTexSeq(ASSET_FACE_SMILE_BTP), mSurprisedTexSeq(ASSET_FACE_SURPRISED_BTP) {
    mTouchLocked = 0;
    mQuiet = 0;
}

/* ---- Presenter::~Presenter ---- */
/* Releases every file; the members' destructors then run in reverse
   declaration order: the sixteen animation handles, the two model files,
   then mTexAnim, mTexSeq, mBack and mFace. */
Presenter::~Presenter() {
    mFaceModel.Release();
    mBackModel.Release();
    mWaitAnim.Release();
    mMistakeAnim.Release();
    mWinAnim.Release();
    mLoseAnim.Release();
    mLoseStartAnim.Release();
    mLoseEndAnim.Release();
    mSmileAnim.Release();
    mSurprisedAnim.Release();
    mWaitTexSeq.Release();
    mMistakeTexSeq.Release();
    mWinTexSeq.Release();
    mLoseTexSeq.Release();
    mLoseStartTexSeq.Release();
    mLoseEndTexSeq.Release();
    mSmileTexSeq.Release();
    mSurprisedTexSeq.Release();
}

int Presenter::Load() {
    BMD_File *faceFile;
    BMD_File *backFile;

    faceFile = dExtSimpleModel_c::LoadFile(mFaceModel);
    backFile = dExtSimpleModel_c::LoadFile(mBackModel);
    dExtFrameCtrl_c::LoadFile(mWaitAnim);
    dExtFrameCtrl_c::LoadFile(mMistakeAnim);
    dExtFrameCtrl_c::LoadFile(mWinAnim);
    dExtFrameCtrl_c::LoadFile(mLoseAnim);
    dExtFrameCtrl_c::LoadFile(mLoseStartAnim);
    dExtFrameCtrl_c::LoadFile(mLoseEndAnim);
    dExtFrameCtrl_c::LoadFile(mSmileAnim);
    dExtFrameCtrl_c::LoadFile(mSurprisedAnim);
    dExtAnmTexPat_c::LoadFile(mWaitTexSeq);
    dExtAnmTexPat_c::LoadFile(mMistakeTexSeq);
    dExtAnmTexPat_c::LoadFile(mWinTexSeq);
    dExtAnmTexPat_c::LoadFile(mLoseTexSeq);
    dExtAnmTexPat_c::LoadFile(mLoseStartTexSeq);
    dExtAnmTexPat_c::LoadFile(mLoseEndTexSeq);
    dExtAnmTexPat_c::LoadFile(mSmileTexSeq);
    dExtAnmTexPat_c::LoadFile(mSurprisedTexSeq);

    if (!mFace.SetFile(faceFile, 1, -1))
        return 0;

    mFace.SetMaterialFlags(HOST_MAT_LIGHT1);

    dExtAnmTexPat_c::Prepare(*faceFile, *(BTP_File *)mWaitTexSeq.filePtr);
    dExtAnmTexPat_c::Prepare(*faceFile, *(BTP_File *)mMistakeTexSeq.filePtr);
    dExtAnmTexPat_c::Prepare(*faceFile, *(BTP_File *)mWinTexSeq.filePtr);
    dExtAnmTexPat_c::Prepare(*faceFile, *(BTP_File *)mLoseTexSeq.filePtr);
    dExtAnmTexPat_c::Prepare(*faceFile, *(BTP_File *)mLoseStartTexSeq.filePtr);
    dExtAnmTexPat_c::Prepare(*faceFile, *(BTP_File *)mLoseEndTexSeq.filePtr);
    dExtAnmTexPat_c::Prepare(*faceFile, *(BTP_File *)mSmileTexSeq.filePtr);
    dExtAnmTexPat_c::Prepare(*faceFile, *(BTP_File *)mSurprisedTexSeq.filePtr);

    dExtAnmTexSRT_c::Prepare(*faceFile, sPresenterIdleTexAnim);
    dExtAnmTexSRT_c::Prepare(*faceFile, sPresenterMissTexAnim);
    dExtAnmTexSRT_c::Prepare(*faceFile, sPresenterMatchTexAnim);
    dExtAnmTexSRT_c::Prepare(*faceFile, sPresenterLoseLoopTexAnim);
    dExtAnmTexSRT_c::Prepare(*faceFile, sPresenterLoseTexAnim);
    dExtAnmTexSRT_c::Prepare(*faceFile, sPresenterTextureAnim);
    dExtAnmTexSRT_c::Prepare(*faceFile, sPresenterCheerTexAnim);
    dExtAnmTexSRT_c::Prepare(*faceFile, sPresenterSmileTexAnim);

    PlayIdle();
    mPos.x = 0;
    mPos.y = 0;
    mPos.z = 0;
    UpdateMatrix();

    if (!mBack.SetFile(backFile, 1, -1))
        return 0;

    Matrix4x3_FromTranslation(&gScratchMtx, 0, 0, 0);
    mBack.mat4x3 = gScratchMtx;
    return 1;
}

/* Eases the four mSway words (Presenter::Draw adds them to two face
   materials' texture offsets) a quarter of the way toward targets set by
   the stylus point (x, y), taken as fx32 screen fractions x / 255, y / 192. */
#define PRESENTER_TRACK(c, x, y) \
    { \
        int fracX = ((x) << 12) / 255; \
        int fracY = ((y) << 12) / 192; \
        int below = 0x1000 - fracY; \
        int tiltX; \
        int tiltY; \
        if (fracX > 0x800) { \
            int dist = (fracX - 0x800) << 1; \
            tiltX = FX_MUL(dist, -0x100); \
            tiltY = FX_MUL(dist, -0x260); \
        } else { \
            int dist = (0x800 - fracX) << 1; \
            tiltX = FX_MUL(dist, 0x260); \
            tiltY = FX_MUL(dist, 0x100); \
        } \
        { \
            int lift = FX_MUL(fracY, 0x20) + FX_MUL(below, 0x500); \
            int sway0 = c->mSway[0]; \
            int sway2 = c->mSway[2]; \
            tiltY -= sway2; \
            int sway1 = c->mSway[1]; \
            int sway3 = c->mSway[3]; \
            c->mSway[0] += (tiltX - sway0) >> 2; \
            c->mSway[2] += tiltY >> 2; \
            sway1 = lift - sway1; \
            c->mSway[1] += sway1 >> 2; \
            sway3 = lift - sway3; \
            c->mSway[3] += sway3 >> 2; \
        } \
    }

void Presenter::TrackStylus() {
    if (mTouchLocked != 0) {
        int x = mTouchX;
        int y = mTouchY;
        PRESENTER_TRACK(this, x, y);
        return;
    }
    if (IsIdle() != 0) {
        int i = gActivePlayerSlot;
        if (gTouchInfo[i].held != 0) {
            int x = gTouchInfo[i].x;
            int y = gTouchInfo[i].y;
            PRESENTER_TRACK(this, x, y);
            return;
        }
    }
    mSway[0] = FX_MUL(mSway[0], HOST_SWAY_DAMPING);
    mSway[1] = FX_MUL(mSway[1], HOST_SWAY_DAMPING);
    mSway[2] = FX_MUL(mSway[2], HOST_SWAY_DAMPING);
    mSway[3] = FX_MUL(mSway[3], HOST_SWAY_DAMPING);
}

void Presenter::Update() {
    TrackStylus();
    if (mState)
        (this->*mState)();
    mTexSeq.Advance();
    mTexAnim.Advance();
    mFace.Advance();
    UpdateMatrix();
}

void Presenter::Draw() {
    Vector3 keyLight;
    Vector3 fillLight;
    int *materials;
    ModelComponents *components;

    keyLight.x = 0;
    keyLight.y = 0;
    keyLight.z = -FX32_CONST(0.998);
    fillLight.x = 0;
    fillLight.y = 0;
    fillLight.z = -FX32_CONST(0.998);
    mFace.SetAmbientColor(GX_RGB(13, 11, 15));
    Vec3_RotateX(&keyLight, -DEG(45));
    Vec3_RotateY(&keyLight, DEG(45));
    Vec3_RotateX(&fillLight, DEG(92.8125));
    Vec3_RotateY(&fillLight, DEG(157.5));

    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    G3_LightVector(GX_LIGHTID_0, keyLight.x, keyLight.y, keyLight.z);
    components = &mFace.data;
    G3_LightColor(GX_LIGHTID_1, GX_RGB(11, 10, 10));
    G3_LightVector(GX_LIGHTID_1, fillLight.x, fillLight.y, fillLight.z);

    /* Materials 5 and 6, texture offsets at +0x14 and +0x18. */
    materials = (int *)components->materials;
    mTexSeq.Update(*components);
    mTexAnim.Update(*components);
    materials[0x41] -= mSway[2]; /* material 0x41, 0x42, 0x4d and 0x4e: texture offsets of the sway */
    materials[0x42] += mSway[3]; /* material 0x42: offset by mSway[3] */
    materials[0x4d] += mSway[0]; /* material 0x4d: offset by mSway[0] */
    materials[0x4e] += mSway[1]; /* material 0x4e: offset by mSway[1] */
    mFace.Render(0);
    mBack.Render(&sPresenterScale);
}

int Presenter::IsIdle() {
    return mState == &Presenter::StateIdle;
}

/* Presenter::IsAnimDone (ov006) -- veneer: add r0,r0,#0x58; b dExtFrameCtrl_c::Finished(). */

int Presenter::IsAnimDone() {
    return mFace.Finished();
}

void Presenter::ResetPose() {
    PlayIdle();
    if (gSceneFader->IsAtEnd() == 0)
        return;
    mSway[1] = 0;
    mSway[0] = mSway[1];
    mSway[3] = 0;
    mSway[2] = mSway[3];
    /* Rewind each frame control to frame 0. */
    mFace.currFrame = 0;
    mTexSeq.currFrame = 0;
    mTexAnim.currFrame = 0;
}

void Presenter::PlayIdle() {
    if (mFace.file != mWaitAnim.filePtr) {
        int blendFrames = 0;
        if (gSceneFader->IsAtEnd() == 0) {
            if (mFace.Finished() == 0 || mFace.file == mSurprisedAnim.filePtr) {
                blendFrames = HOST_BLEND_FRAMES;
            }
        }
        mFace.SetAnim(*(BCA_File *)mWaitAnim.filePtr, blendFrames, ANIM_LOOP, FX32_CONST(0.5), 0);
        mTexSeq.SetFile(*(BTP_File *)mWaitTexSeq.filePtr, ANIM_LOOP, FX32_CONST(0.5), 0);
        mTexAnim.SetFile(sPresenterIdleTexAnim, ANIM_LOOP, FX32_CONST(0.5), 0);
    }
    mState = &Presenter::StateIdle;
}

void Presenter::StateIdle() {
    if (!mFace.Finished())
        return;
    mFace.SetAnim(*(BCA_File *)mWaitAnim.filePtr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
    mTexSeq.SetFile(*(BTP_File *)mWaitTexSeq.filePtr, ANIM_LOOP, FX32_CONST(0.5), 0);
    mTexAnim.SetFile(sPresenterIdleTexAnim, ANIM_LOOP, FX32_CONST(0.5), 0);
}

void Presenter::PlayMatch() {
    if (mQuiet == 0) {
        PlayCharVoice2D(0, 0x1c); /* voice 0x1c of character slot 0 */
    }
    mFace.SetAnim(*(BCA_File *)mWinAnim.filePtr, HOST_BLEND_FRAMES_QUICK, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mTexSeq.SetFile(*(BTP_File *)mWinTexSeq.filePtr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mTexAnim.SetFile(sPresenterMatchTexAnim, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mState = &Presenter::StateWin;
}

void Presenter::StateWin() {
    int r = IsAnimDone();
    if (r == 0)
        return;
    PlayIdle();
}

void Presenter::PlayMiss() {
    mFace.SetAnim(*(BCA_File *)mMistakeAnim.filePtr, HOST_BLEND_FRAMES_QUICK, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mTexSeq.SetFile(*(BTP_File *)mMistakeTexSeq.filePtr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mTexAnim.SetFile(sPresenterMissTexAnim, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mState = &Presenter::StateMistake;
}

void Presenter::StateMistake() {
    int r = IsAnimDone();
    if (r == 0)
        return;
    PlayIdle();
}

void Presenter::PlayCheer() {
    if ((mQuiet) == 0) {
        PlayCharVoice2D(0, HOST_CHEER_VOICE);
    }
    mFace.SetAnim(*(BCA_File *)mSurprisedAnim.filePtr, HOST_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mTexSeq.SetFile(*(BTP_File *)mSurprisedTexSeq.filePtr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mTexAnim.SetFile(sPresenterCheerTexAnim, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mState = &Presenter::StateSurprisedThenSmile;
}

void Presenter::StateSurprisedThenSmile() {
    if (!IsAnimDone())
        return;
    if (mFace.file != mSurprisedAnim.filePtr)
        return;
    if (mQuiet == 0)
        Sound::PlayBank2_2D(NCS_SE_MGS_MVKANKI);
    mFace.SetAnim(*(BCA_File *)mSmileAnim.filePtr, HOST_BLEND_FRAMES, ANIM_LOOP, FX32_CONST(0.5), 0);
    mTexSeq.SetFile(*(BTP_File *)mSmileTexSeq.filePtr, ANIM_LOOP, FX32_CONST(0.5), 0);
    mTexAnim.SetFile(sPresenterSmileTexAnim, ANIM_LOOP, FX32_CONST(0.5), 0);
}

void Presenter::PlayLose() {
    if (mQuiet == 0)
        Sound::PlayBank2_2D(NCS_SE_MGS_MVFALL1);
    mFace.SetAnim(*(BCA_File *)mLoseStartAnim.filePtr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mTexSeq.SetFile(*(BTP_File *)mLoseStartTexSeq.filePtr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mTexAnim.SetFile(sPresenterLoseTexAnim, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mState = &Presenter::StateLoseStart;
}

void Presenter::StateLoseStart() {
    if (!IsAnimDone())
        return;
    if (mFace.file != mLoseStartAnim.filePtr)
        return;
    mFace.SetAnim(*(BCA_File *)mLoseAnim.filePtr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
    mTexSeq.SetFile(*(BTP_File *)mLoseTexSeq.filePtr, ANIM_LOOP, FX32_CONST(0.5), 0);
    mTexAnim.SetFile(sPresenterLoseLoopTexAnim, ANIM_LOOP, FX32_CONST(0.5), 0);
}

void Presenter::PlayCheerLoop() {
    if (mQuiet == 0) {
        PlayCharVoice2D(0, HOST_CHEER_VOICE);
    }
    mFace.SetAnim(*(BCA_File *)mSurprisedAnim.filePtr, HOST_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mTexSeq.SetFile(*(BTP_File *)mSurprisedTexSeq.filePtr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mTexAnim.SetFile(sPresenterCheerTexAnim, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mState = &Presenter::StateSurprisedThenIdle;
}

void Presenter::StateSurprisedThenIdle() {
    int r = IsAnimDone();
    if (r == 0)
        return;
    PlayIdle();
}

void Presenter::UpdateMatrix() {
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    mFace.mat4x3 = gScratchMtx;
}

/* Matched byte-for-byte with mwccarm 1.2/sp2p3 (ov006).
 */

void Camera_InitPresenterView(MgCamera *camera) {
    camera->mLookAt.x = 0;
    camera->mLookAt.y = 0;
    camera->mLookAt.z = 0;
    camera->mPos.x = 0;
    camera->mPos.y = 0;
    camera->mPos.z = FX32_CONST(45);
    camera->mFovAngle = DEG(11.25);
    Camera_UpdateMatrices(camera);
}

/* ---- Mascot::Mascot ---- */
/* The two file handles and the model are members, so the compiler builds
   them in declaration order before the body runs. */
Mascot::Mascot() : mModelFile(ASSET_KINO_D_BMD), mWaitAnimFile(ASSET_KINO_WAIT_BCA) {
    mLooking = 0;
}

/* ---- Mascot::~Mascot ---- */
/* Releases both files; the members' destructors then run in reverse
   declaration order: the model, the animation, the model file. */
Mascot::~Mascot() {
    mModelFile.Release();
    mWaitAnimFile.Release();
}

void Mascot::Load() {
    BMD_File *f;
    f = dExtSimpleModel_c::LoadFile(mModelFile);
    mModel.SetFile(f, 1, -1);
    dExtFrameCtrl_c::LoadFile(mWaitAnimFile);
    mModel.SetAnim(*(BCA_File *)mWaitAnimFile.filePtr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
    mModel.HideMaterial(7, 0); /* material 7 of kino_d.bmd is hidden from the start */
    mPos.x = FX32_CONST(13);
    mPos.y = 0;
    mPos.z = 0;
    mRot[0] = 0;
    mRot[1] = -DEG(28.125);
    mRot[2] = 0;
}

/* Mascot::Update (ov006) -- veneer: add r0,r0,#0x10; b dExtBlendAnmModel_c::Advance(). */

void Mascot::Update() {
    mModel.Advance();
}

void Mascot::Draw() {
    if (mLooking != 0) {
        s16 horzAngle = Vec3_HorzAngle(&mPos, &mLookTarget);
        s16 vertAngle = Vec3_VertAngle(&mPos, &mLookTarget);
        /* Turn the body toward the target, the head toward the body. */
        s16 deltaYaw = (horzAngle - mRot[1]);
        if (deltaYaw < -DEG(56.25))
            deltaYaw = -DEG(56.25);
        else if (deltaYaw > DEG(56.25))
            deltaYaw = DEG(56.25);
        if (vertAngle < -DEG(22.5))
            vertAngle = -DEG(22.5);
        else if (vertAngle > DEG(22.5))
            vertAngle = DEG(22.5);
        UpdateAngle(mHeadYaw, deltaYaw, HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);
        UpdateAngle(mHeadPitch, vertAngle, HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);
        deltaYaw = (horzAngle - deltaYaw);
        UpdateAngle(mRot[1], deltaYaw, HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);
    } else {
        UpdateAngle(mHeadPitch, 0, HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);
        UpdateAngle(mHeadYaw, DEG(11.25), HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);
        UpdateAngle(mRot[1], -DEG(28.125), HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);
    }
    UpdateMatrix();
    mModel.dExtSimpleModel_c::Render(0);
}

void Mascot::UpdateMatrix() {
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mRot[1]);
    mModel.mat4x3 = gScratchMtx;
    mModel.UpdateVerts();
    /* bone 6, the head */
    gScratchMtx = mModel.data.transforms[HOST_HEAD_BONE];
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mHeadYaw);
    Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, mHeadPitch);
    mModel.data.transforms[HOST_HEAD_BONE] = gScratchMtx;
}

void Mascot::LookAt(int *src) {
    if (src != 0) {
        mLookTarget.x = src[0];
        mLookTarget.y = src[1];
        mLookTarget.z = src[2];
    } else {
        mLookTarget.x = 0;
        mLookTarget.y = FX32_CONST(2);
        mLookTarget.z = -FX32_CONST(2);
    }
    mLooking = 1;
}

void Mascot::StopLooking() {
    mLooking = 0;
}

/* MgCamera preset: sets the look-at point, position and fov angle, then
 * tail-calls Camera_UpdateMatrices. Sibling of Camera_InitPresenterView.
 */

void Camera_InitSlotsView(MgCamera *camera) {
    camera->mLookAt.x = 0;
    camera->mLookAt.y = FX32_CONST(14);
    camera->mLookAt.z = -FX32_CONST(34.9375);
    camera->mPos.x = 0;
    camera->mPos.y = FX32_CONST(15);
    camera->mPos.z = FX32_CONST(50);
    camera->mFovAngle = DEG(15.46875);
    Camera_UpdateMatrices(camera);
}

/* ---- Dealer::Dealer ---- */
/* mModel, mTable, mWalker and the two model files are members with
   constructors, so the compiler builds them in declaration order; the
   animation handles take their files in the body. */
Dealer::Dealer()
    : mHand(0), mShuffleRound(0), mReserved(0), mModelFile(ASSET_LUIGI_D_BMD), mTableFile(0),
      mWaitAnim(ASSET_LUIGI_D_WAIT_BCA), mShuffleStartAnim(ASSET_LUIGI_D_SHUFFLE_START_BCA),
      mShuffleAnim(ASSET_LUIGI_D_SHUFFLE_BCA), mDealStartAnim(ASSET_LUIGI_D_DEAL_START_BCA),
      mDealAnim(ASSET_LUIGI_D_DEAL_BCA), mDealEndAnim(ASSET_LUIGI_D_DEAL_END_BCA),
      mDealEnd2Anim(ASSET_LUIGI_D_DEAL_END2_BCA), mDealWaitAnim(ASSET_LUIGI_D_DEAL_WAIT_BCA),
      mThrowAnim(ASSET_LUIGI_D_THROW_BCA), mWinStartAnim(ASSET_LUIGI_D_WIN_START_BCA),
      mWinAnim(ASSET_LUIGI_D_WIN_BCA), mWinEndAnim(ASSET_LUIGI_D_WIN_END_BCA),
      mLoseAnim(ASSET_LUIGI_D_LOSE_BCA) {
    mModelData = 0;
    mTableData = 0;
    mShuffleSoundPlayed = 0;
    mDealSoundPlayed = 0;
}

/* ---- Dealer::~Dealer ---- */
/* Releases every file; the members' destructors then run in reverse
   declaration order: the thirteen animations, the two model files, the
   walker, the table and the model. */
Dealer::~Dealer() {
    mModelFile.Release();
    mTableFile.Release();
    mWaitAnim.Release();
    mShuffleStartAnim.Release();
    mShuffleAnim.Release();
    mDealStartAnim.Release();
    mDealAnim.Release();
    mDealEndAnim.Release();
    mDealEnd2Anim.Release();
    mDealWaitAnim.Release();
    mThrowAnim.Release();
    mWinStartAnim.Release();
    mWinAnim.Release();
    mWinEndAnim.Release();
    mLoseAnim.Release();
}

int Dealer::Load() {
    void *file;
    BMD_Material *materials;

    dExtShadowModel_c::CleanAll();
    mModelData = dExtSimpleModel_c::LoadFile(mModelFile);
    mTableData = dExtSimpleModel_c::LoadFile(mTableFile);
    file = mModelData;
    if (file == 0 || mModel.SetFile((BMD_File *)file, 1, -1) == 0) {
        return 0;
    }
    dExtFrameCtrl_c::LoadFile(mWaitAnim);
    dExtFrameCtrl_c::LoadFile(mShuffleStartAnim);
    dExtFrameCtrl_c::LoadFile(mShuffleAnim);
    dExtFrameCtrl_c::LoadFile(mDealStartAnim);
    dExtFrameCtrl_c::LoadFile(mDealAnim);
    dExtFrameCtrl_c::LoadFile(mDealEndAnim);
    dExtFrameCtrl_c::LoadFile(mDealEnd2Anim);
    dExtFrameCtrl_c::LoadFile(mDealWaitAnim);
    dExtFrameCtrl_c::LoadFile(mThrowAnim);
    dExtFrameCtrl_c::LoadFile(mWinStartAnim);
    dExtFrameCtrl_c::LoadFile(mWinAnim);
    dExtFrameCtrl_c::LoadFile(mWinEndAnim);
    dExtFrameCtrl_c::LoadFile(mLoseAnim);
    mModel.SetAnim(*(BCA_File *)mWaitAnim.filePtr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
    ResetMatrices();
    mPos.x = gZeroVector3.x;
    mPos.y = gZeroVector3.y;
    mPos.z = gZeroVector3.z;
    mRot[0] = gZeroRotation.x;
    mRot[1] = gZeroRotation.y;
    mRot[2] = gZeroRotation.z;
    mDealCounter = 0;
    mModel.HideMaterial(HOST_DEALER_MAT_DURING_THROW, 0);
    PlayIdle();
    file = mTableData;
    if (file == 0 || mTable.SetFile((BMD_File *)file, 1, -1) == 0) {
        return 0;
    }
    materials = mTable.data.materials;
    materials[0].flags &= ~HOST_MAT_LIGHT0;
    materials[5].flags &= ~HOST_MAT_LIGHT0; /* table material 5: light 0 off, as for material 0 */
    materials[4].flags |= HOST_MAT_LIGHT1; /* table material 4: gains light 1 (its emission is the fixed grey set in Draw) */
    mWalker.Load();
    mLampTimer = 0;
    mLampPattern = 1;
    mLightAngle = 0;
    return 1;
}

void Dealer::Update() {
    if (mState)
        (this->*mState)();
    mModel.Advance();
    if (ApproachLinear2(mLampTimer, 0, 1) != 0) {
        mLampPattern++;
        if (mLampPattern > HOST_NUM_LAMP_PATTERNS)
            mLampPattern = 1;
        mLampTimer = sDealerLampTimes[mLampPattern];
    }
    mLightAngle += DEG(5.625);
    mWalker.Update();
}

void Dealer::Draw() {
    Vector3 keyLight, spinLight;
    short angle;
    unsigned char lamp[3];
    int i;

    keyLight.x = 0;
    keyLight.y = 0;
    keyLight.z = -FX32_CONST(0.998);
    spinLight.x = 0;
    spinLight.y = 0;
    spinLight.z = -FX32_CONST(0.998);
    Vec3_RotateX(&keyLight, -DEG(22.5));
    Vec3_RotateY(&keyLight, DEG(22.5));

    angle = mLightAngle;
    Vec3_RotateY(&spinLight, angle);

    G3_LightVector(GX_LIGHTID_0, keyLight.x, keyLight.y, keyLight.z);
    G3_LightVector(GX_LIGHTID_1, spinLight.x, spinLight.y, spinLight.z);

    mModel.SetDiffuseColor(GX_RGB(31, 31, 31));
    mModel.SetAmbientColor(GX_RGB(16, 16, 16));

    {
        short pattern = mLampPattern;
        /* Filled through a walking pointer with an if/else body: indexing the
           array, or a value-select, moves 3 words (measured). */
        unsigned char *p = lamp;
        for (i = 0; i < HOST_NUM_LAMPS; i++) {
            if ((pattern >> i) & 1)
                *p = HOST_LAMP_ON;
            else
                *p = HOST_LAMP_DIM;
            p++;
        }
    }

    mTable.SetMaterialEmissionColor(0, (unsigned short)(lamp[0] | (lamp[1] << 5) | (lamp[2] << 10)));
    mTable.SetMaterialEmissionColor(4, GX_RGB(24, 24, 24)); /* the table's fixed grey emission */
    mTable.SetMaterialEmissionColor(5, (unsigned short)(lamp[1] | (lamp[2] << 5) | (lamp[0] << 10))); /* material 5: the lamp channels rotated one place against material 0 */

    mModel.Render(0);
    mWalker.Draw();
    mTable.Render(0);

    dExtShadowModel_c::RenderAll();
}

void Dealer::PlayIdle() {
    if (mHand == DEALER_HAND_LOSE_FIRST) {
        mModel.SetAnim(*(BCA_File *)mDealWaitAnim.filePtr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
        if (mDealSoundPlayed == 0) {
            Sound::PlayBank2_2D(NCS_SE_MGM_L_PROMPT);
            mDealSoundPlayed = 1;
        }
    } else {
        mModel.SetAnim(*(BCA_File *)mWaitAnim.filePtr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
    }
    mState = &Dealer::StateIdle;
}

void Dealer::StateIdle() {}

int Dealer::IsIdle() {
    return mState == &Dealer::StateIdle;
}

int Dealer::IsIdleAtRest() {
    return mState == &Dealer::StateIdle && mModel.file == mWaitAnim.filePtr;
}

void Dealer::StartShuffle(int, short count, s16 *counter) {
    if (mShuffleRound == 0) {
        mShuffleLeft = HOST_SHUFFLE_FIRST_LEFT;
        mDealDoneAt = HOST_SHUFFLE_FIRST_DEAL_AT;
    } else {
        mShuffleLeft = 1;
        mDealDoneAt = 1;
    }
    if (ApproachLinear2(mShuffleRound, HOST_SHUFFLE_ROUNDS, 1) != 0) {
        mShuffleRound = 0;
    }
    mDealSoundPlayed = 0;
    mDealLeft = count;
    mDealCounter = counter;
    mModel.SetAnim(*(BCA_File *)mShuffleStartAnim.filePtr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mState = &Dealer::StateShuffle;
}

void Dealer::StateShuffle() {
    if (mShuffleSoundPlayed == 0) {
        Sound::PlayBank2_2D(NCS_SE_MGM_L_START);
        mShuffleSoundPlayed = 1;
    }

    if (mModel.file == mShuffleStartAnim.filePtr) {
        if (mModel.Finished())
            mModel.SetAnim(*(BCA_File *)mShuffleAnim.filePtr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
        return;
    }

    if (mModel.WillHitFrame(0)) {
        if (mShuffleLeft-- <= 0) {
            StartDeal(mDealLeft, mDealCounter);
            return;
        }
    }

    if (!mModel.WillHitFrame(HOST_SHUFFLE_SOUND_FRAME))
        return;

    Sound::PlayBank2_2D(NCS_SE_MGM_C_SHUFFLE);
    if (mShuffleLeft == mDealDoneAt) {
        dScMgBase_c *scene = gMgScene;
        if (scene)
            scene->OnDealDone();
    }
}

void Dealer::StartDeal(short count, s16 *counter) {
    mDealLeft = count;
    mDealCounter = counter;
    if (IsIdle() && mModel.file != mDealWaitAnim.filePtr) {
        mModel.SetAnim(*(BCA_File *)mShuffleStartAnim.filePtr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    } else {
        mModel.SetAnim(*(BCA_File *)mDealStartAnim.filePtr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    }
    mState = &Dealer::StateDeal;
}

void Dealer::StateDeal() {
    BCA_File *anim = mModel.file;

    if (anim == mDealStartAnim.filePtr) {
        if (mModel.Finished()) {
            mModel.SetAnim(*(BCA_File *)mDealAnim.filePtr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
        }
    }

    anim = mModel.file;
    if (anim == mDealEndAnim.filePtr || anim == mDealEnd2Anim.filePtr) {
        if (mModel.Finished()) {
            mDealCounter = 0;
            PlayIdle();
        }
        return;
    }

    if (anim == mDealAnim.filePtr) {
        if (mModel.WillHitFrame(0)) {
            if (mDealLeft-- <= 0) {
                short state = mHand;
                if (state == 0) {
                    mModel.SetAnim(*(BCA_File *)mDealEndAnim.filePtr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
                    if (mDealSoundPlayed != 0)
                        return;
                    Sound::PlayBank2_2D(NCS_SE_MGM_L_PROMPT);
                    mDealSoundPlayed = 1;
                    return;
                } else if (state == DEALER_HAND_DEAL_END2) {
                    mModel.SetAnim(*(BCA_File *)mDealEnd2Anim.filePtr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
                    if (mDealSoundPlayed != 0)
                        return;
                    Sound::PlayBank2_2D(NCS_SE_MGM_L_PROMPT);
                    mDealSoundPlayed = 1;
                    return;
                } else {
                    PlayIdle();
                    return;
                }
            }
        }

        if (mDealCounter == 0)
            return;
        if (!mModel.WillHitFrame(HOST_DEAL_SOUND_FRAME))
            return;
        Sound::PlayBank2_2D(NCS_SE_MGM_C_KUBARU);
        *mDealCounter += 1;
        return;
    }

    if (anim == mShuffleStartAnim.filePtr) {
        if (mModel.Finished()) {
            mModel.SetAnim(*(BCA_File *)mDealStartAnim.filePtr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
        }
    }
}

void Dealer::StartReveal(int count, s16 *counter) {
    mDealLeft = count;
    mDealCounter = counter;
    mModel.SetAnim(*(BCA_File *)mDealAnim.filePtr, HOST_BLEND_FRAMES, ANIM_LOOP, FX32_CONST(0.5), 0);
    mState = &Dealer::StateReveal;
}

void Dealer::StateReveal() {
    if (mModel.file == mDealAnim.filePtr) {
        if (mModel.WillHitFrame(0)) {
            if (mDealLeft-- <= 0) {
                int hand;
                mDealCounter = 0;
                hand = mHand;
                if (hand == 0) {
                    mModel.SetAnim(*(BCA_File *)mDealEndAnim.filePtr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
                    if (mDealSoundPlayed != 0)
                        return;
                    Sound::PlayBank2_2D(NCS_SE_MGM_L_PROMPT);
                    mDealSoundPlayed = 1;
                    return;
                } else if (hand == DEALER_HAND_DEAL_END2) {
                    mModel.SetAnim(*(BCA_File *)mDealEnd2Anim.filePtr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
                    if (mDealSoundPlayed != 0)
                        return;
                    Sound::PlayBank2_2D(NCS_SE_MGM_L_PROMPT);
                    mDealSoundPlayed = 1;
                    return;
                } else {
                    PlayIdle();
                    return;
                }
            }
        }

        if (mDealCounter != 0 && mModel.WillHitFrame(HOST_DEAL_SOUND_FRAME)) {
            Sound::PlayBank2_2D(NCS_SE_MGM_C_KUBARU);
            *mDealCounter += 1;
        }
        return;
    }

    if (mModel.file == (BCA_File *)mDealEndAnim.filePtr || mModel.file == mDealEnd2Anim.filePtr) {
        if (mModel.Finished())
            PlayIdle();
    }
}

int Dealer::IsBusy() {
    return mState == &Dealer::StateDeal || mState == &Dealer::StateReveal;
}

/* Dealer::IsAnimDone (ov006) -- veneer: add r0,r0,#0x6c; b dExtFrameCtrl_c::Finished(). */

int Dealer::IsAnimDone() {
    return mModel.Finished();
}

void Dealer::StartSwap() {
    mModel.SetAnim(*(BCA_File *)mThrowAnim.filePtr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mModel.HideMaterial(HOST_DEALER_MAT_OUTSIDE_THROW, 0);
    mModel.ShowMaterial(HOST_DEALER_MAT_DURING_THROW, 0);
    mState = &Dealer::StateSwap;
}

void Dealer::StateSwap() {
    if (mShuffleSoundPlayed == 0) {
        Sound::PlayBank2_2D(NCS_SE_MGM_L_START);
        mShuffleSoundPlayed = 1;
    }
    /* 0x6c is the dExtFrameCtrl_c inside mModel (its +0x50). */
    if (mModel.file == (BCA_File *)mThrowAnim.filePtr && mModel.Finished()) {
        mModel.HideMaterial(HOST_DEALER_MAT_DURING_THROW, 0);
        mModel.ShowMaterial(HOST_DEALER_MAT_OUTSIDE_THROW, 0);
        return;
    }
    if (mModel.WillHitFrame(HOST_THROW_SOUND_FRAME))
        Sound::PlayBank2_2D(NCS_SE_MGM_RL_THROW);
}

void Dealer::PlayLose() {
    if (mHand == DEALER_HAND_LOSE_FIRST) {
        mModel.SetAnim(*(BCA_File *)mDealEndAnim.filePtr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    } else {
        Sound::PlayBank2_2D(NCS_SE_MGM_L_LOSE);
        mModel.SetAnim(*(BCA_File *)mLoseAnim.filePtr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    }
    mState = &Dealer::StateLose;
}

void Dealer::StateLose() {
    if (!mModel.Finished())
        return;
    if (mModel.file == mLoseAnim.filePtr) {
        PlayIdle();
        return;
    }
    Sound::PlayBank2_2D(NCS_SE_MGM_L_LOSE);
    mHand = 0;
    mModel.SetAnim(*(BCA_File *)mLoseAnim.filePtr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
}

void Dealer::PlayWin() {
    Sound::PlayBank2_2D(NCS_SE_MGM_L_CLAP);
    mModel.SetAnim(*(BCA_File *)mWinStartAnim.filePtr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mShuffleLeft = HOST_WIN_CLAPS;
    mState = &Dealer::StateWin;
}

void Dealer::StateWin() {
    if (mModel.file == (BCA_File *)mWinStartAnim.filePtr && mModel.Finished()) {
        mModel.SetAnim(*(BCA_File *)mWinAnim.filePtr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
        return;
    }
    if (mModel.file == (BCA_File *)mWinAnim.filePtr && mModel.WillHitFrame(0)) {
        mShuffleLeft -= 1;
        if (mShuffleLeft == 0) {
            mModel.SetAnim(*(BCA_File *)mWinEndAnim.filePtr, 0, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
            return;
        }
    }
    if (mModel.file == (BCA_File *)mWinEndAnim.filePtr && mModel.Finished()) {
        PlayIdle();
    }
}

void Dealer::ResetMatrices() {
    Matrix4x3 identity = sDealerIdentityMtx;
    mModel.mat4x3 = sDealerIdentityMtx;
    mTable.mat4x3 = identity;
}

/* MgCamera preset: sets the look-at point, position and fov angle, then
 * tail-calls Camera_UpdateMatrices. Sibling of Camera_InitPresenterView.
 */

void Camera_InitDealerView(MgCamera *camera) {
    camera->mLookAt.x = FX32_CONST(0.125);
    camera->mLookAt.y = FX32_CONST(9.375);
    camera->mLookAt.z = -FX32_CONST(34.9375);
    camera->mPos.x = -FX32_CONST(0.0625);
    camera->mPos.y = FX32_CONST(16.3125);
    camera->mPos.z = FX32_CONST(30.875);
    camera->mFovAngle = DEG(16.436);
    Camera_UpdateMatrices(camera);
}

/* ---- MascotWalker::MascotWalker ---- */
/* The file handles, the model and the shadow are members, so the compiler
   constructs them in declaration order before the body runs. */
MascotWalker::MascotWalker()
    : mModelFile(ASSET_KINO_D_BMD), mPauseAnimFile(ASSET_KINO_WAIT_BCA),
      mWalkAnimFile(ASSET_KINO_WALK_BCA) {
    mPathIndex = 0;
    mHeadAngle = 0;
    mPaused = 0;
}

/* ---- MascotWalker::~MascotWalker ---- */
/* Releases the three files; the members' destructors then run in reverse
   declaration order: shadow, model, walk, pause, model file. */
MascotWalker::~MascotWalker() {
    mModelFile.Release();
    mWalkAnimFile.Release();
    mPauseAnimFile.Release();
}

void MascotWalker::Load() {
    {
        BMD_File *bmd = dExtSimpleModel_c::LoadFile(mModelFile);
        mModel.SetFile(bmd, 1, -1);
    }
    dExtFrameCtrl_c::LoadFile(mWalkAnimFile);
    dExtFrameCtrl_c::LoadFile(mPauseAnimFile);
    mModel.SetAnim(*(BCA_File *)mPauseAnimFile.filePtr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
    mModel.SetPolygonID(1);
    mShadow.InitCylinder();
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mPos.x = gZeroVector3.x;
    mPos.y = gZeroVector3.y;
    mPos.z = gZeroVector3.z;
    mAngleX = gZeroRotation.x;
    mAngleY = gZeroRotation.y;
    mAngleZ = gZeroRotation.z;
    StartNextPath();
}

void MascotWalker::Update() {
    (this->*mState)();

    mModel.Advance();

    if (mPaused != 0) {
        Vector3 target;
        target.x = sMascotWalkerOffset.x;
        target.y = sMascotWalkerOffset.y;
        target.z = sMascotWalkerOffset.z;
        short turn;
        int angle;
        angle = Vec3_HorzAngle(&mPos, &target);
        turn = (angle - mAngleY);
        if (turn < -DEG(67.5))
            turn = -DEG(67.5);
        else if (turn > DEG(67.5))
            turn = DEG(67.5);
        UpdateAngle(mHeadAngle, turn, HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);

        if (mState == &MascotWalker::StateWalk)
            return;
        turn = (angle - turn);
        UpdateAngle(mAngleY, turn, HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);
    } else {
        UpdateAngle(mHeadAngle, 0, HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP);
    }
}

void MascotWalker::Draw() {
    UpdateMatrix();
    mShadow.InitModel(&mModel.mat4x3, FX32_CONST(60), FX32_CONST(20), FX32_CONST(60), 0xc /* shadow alpha/size parameter */);
    /* dExtSimpleModel_c's own render, called directly, as Mascot::Draw does. */
    mModel.dExtSimpleModel_c::Render(0);
}

void MascotWalker::UpdateMatrix() {
    mModel.UpdateVerts();
    /* Bone 6 takes the head angle. */
    gScratchMtx = mModel.data.transforms[HOST_HEAD_BONE];
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mHeadAngle);
    mModel.data.transforms[HOST_HEAD_BONE] = gScratchMtx;
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngleY);
    mModel.mat4x3 = gScratchMtx;
}

void MascotWalker::StartNextPath() {
    Vector3 toNext;
    Vector3 target;
    mModel.SetAnim(*(BCA_File *)mWalkAnimFile.filePtr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
    if (mPathIndex < HOST_PATH_LAST) {
        mPathIndex += 1;
    } else {
        mPathIndex = 0;
    }
    mPath = &sMascotWalkerPaths[mPathIndex];
    mPathPoint = 0;
    {
        Vector3 *point = &mPath->points[mPathPoint];
        mPos.x = point->x;
        mPos.y = point->y;
        mPos.z = point->z;
    }
    mPathPoint += 1;
    Vec3_Sub(&toNext, &mPos, &mPath->points[mPathPoint]);
    mDir.x = toNext.x;
    mDir.y = toNext.y;
    mDir.z = toNext.z;
    if (NormalizeVec3IfNonZero(&mDir) == 0) {
        mDir.x = FX32_CONST(0.707);
        mDir.y = FX32_CONST(0.707);
        mDir.z = 0;
    }
    {
        Vector3 *point = &mPath->points[mPathPoint];
        target.x = point->x;
        target.y = point->y;
        target.z = point->z;
    }
    mTargetAngle = Vec3_HorzAngle(&mPos, &target);
    mState = &MascotWalker::StateWalk;
}

void MascotWalker::StateWalk() {
    int dx, dz;
    int stepX, stepZ;
    int doneX, doneZ;

    UpdateAngle(mAngleY, mTargetAngle, HOST_TURN_DIVISOR, HOST_TURN_MAX_STEP_SLOW);

    dx = mDir.x;
    if (dx < 0)
        dx = -dx;
    stepX = FX_MUL(dx, HOST_WALK_SPEED);

    dz = mDir.z;
    if (dz < 0)
        dz = -dz;

    doneX = ApproachLinear(mPos.x, mPath->points[mPathPoint].x, stepX);

    stepZ = FX_MUL(dz, HOST_WALK_SPEED);

    doneZ = ApproachLinear(mPos.z, mPath->points[mPathPoint].z, stepZ);

    if (doneX != 0 && doneZ != 0) {
        if (mPathPoint < mPath->count - 1) {
            Vector3 dir;
            Vector3 next;

            mPathPoint++;

            Vec3_Sub(&dir, &mPos, &mPath->points[mPathPoint]);

            mDir.x = dir.x;
            mDir.y = dir.y;
            mDir.z = dir.z;

            if (NormalizeVec3IfNonZero(&mDir) == 0) {
                mDir.x = FX32_CONST(0.707);
                mDir.y = FX32_CONST(0.707);
                mDir.z = 0;
            }

            {
                Vector3 *point = &mPath->points[mPathPoint];
                next.x = point->x;
                next.y = point->y;
                next.z = point->z;
            }

            mTargetAngle = Vec3_HorzAngle(&mPos, &next);
            return;
        }

        StartNextPath();
        return;
    }

    if (ApproachLinear2(mStateTimer, 0, 1) == 0)
        return;

    if (mModel.WillHitFrame(0) == 0)
        return;

    StartPause();
}

void MascotWalker::StartPause() {
    mModel.SetAnim(*(BCA_File *)mPauseAnimFile.filePtr, HOST_BLEND_FRAMES, ANIM_LOOP, FX32_CONST(0.5), 0);
    mStateTimer = HOST_PAUSE_FRAMES;
    mPaused = 1;
    mState = &MascotWalker::StatePause;
}

void MascotWalker::StatePause() {
    if (ApproachLinear2(mStateTimer, 0, 1) == 0)
        return;
    mModel.SetAnim(*(BCA_File *)mWalkAnimFile.filePtr, 0, ANIM_LOOP, FX32_CONST(0.5), 0);
    /* Walk for 0x258 to 0x4af frames. */
    mStateTimer = RAND_FX_SCALE(HOST_WALK_FRAMES_MIN) + HOST_WALK_FRAMES_MIN;
    mPaused = 0;
    mState = &MascotWalker::StateWalk;
}

/* Matched byte-for-byte with mwccarm 1.2/sp2p3 (ov006).
 */

void Camera_UpdateMatrices(MgCamera *camera) {
    VecFx32 up;
    Vector3 forward;
    Vector3 right;
    Vector3 scratch0;
    Vector3 scratch1;

    up.x = 0;
    up.y = FX32_ONE;
    up.z = 0;

    VEC_Subtract(&camera->mLookAt, &camera->mPos, &forward);
    if (NormalizeVec3IfNonZero(&forward)) {
        Vec3_CrossInto(&scratch0, &right, &forward, &up);
        if (NormalizeVec3IfNonZero(&right)) {
            Vec3_CrossInto(&scratch1, &up, &right, &forward);
        } else {
            up.x = 0;
            up.y = 0;
            up.z = FX32_ONE;
        }
    }

    G3i_PerspectiveW_(FX_SinIdx(camera->mFovAngle >> 4), FX_CosIdx(camera->mFovAngle >> 4), HOST_ASPECT,
                      FX32_ONE, FX32_CONST(5000), FX32_ONE, 1, (Matrix4x3 *)camera->mProjMtx);

    G3i_LookAt_(&camera->mPos, &up, &camera->mLookAt, true, &camera->mViewMtx);

    CopyToViewMat((Matrix4x3 *)&camera->mViewMtx);

    gClipper.SetProjection(HOST_ASPECT, camera->mFovAngle, FX32_ONE, FX32_CONST(5000));
}


void Camera_ProjectToScreen(MgCamera *camera, void *pos, int *screenX, int *screenY) {
    VecFx32 view;
    MTX_MultVec43((const VecFx32 *)pos, &camera->mViewMtx, &view);
    int fovIdx = camera->mFovAngle >> 4;
    int tanFov = FX_Div(FX_SinIdx(fovIdx), FX_CosIdx(fovIdx));
    int height = FX_MUL(tanFov, -view.z);
    int fracY = FX_Div(view.y, height);
    int pixelY = FX_MUL(fracY, HOST_SCREEN_HALF_H);
    screenY[0] = -((pixelY - HOST_SCREEN_HALF_H) >> 12);
    int width = FX_MUL(height, HOST_ASPECT);
    int fracX = FX_Div(view.x, width);
    int pixelX = FX_MUL(fracX, HOST_SCREEN_HALF_W);
    screenX[0] = (pixelX + HOST_SCREEN_HALF_W) >> 12;
}


void Camera_ProjectToScreen16(MgCamera *camera, void *pos, short *screen) {
    VecFx32 view;
    MTX_MultVec43((const VecFx32 *)pos, &camera->mViewMtx, &view);
    int fovIdx = camera->mFovAngle >> 4;
    int tanFov = FX_Div(FX_SinIdx(fovIdx), FX_CosIdx(fovIdx));
    int height = FX_MUL(tanFov, -view.z);
    int fracY = FX_Div(view.y, height);
    int pixelY = FX_MUL(fracY, HOST_SCREEN_HALF_H);
    screen[1] = -((pixelY - HOST_SCREEN_HALF_H) >> 12);
    int width = FX_MUL(height, HOST_ASPECT);
    int fracX = FX_Div(view.x, width);
    int pixelX = FX_MUL(fracX, HOST_SCREEN_HALF_W);
    screen[0] = (pixelX + HOST_SCREEN_HALF_W) >> 12;
}
