#include "game/actors/object/flamethrower.h"
#include "game/game_decls.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"

enum {
    kBigBoosHaunt = 0xc,
    kSegments = 12,
    kBbhSegments = 9,
    kPhaseFrames = 60,
    kAltParam = 0xff,
    kKindMask = 0xff,
    kSoundBank = 3,
    kOffScreen = 8,
    kPlayerActorId = 0xbf,
    kFlameSound = 0x180,
    kClsnFlags = 0x200002,
    kParticleLift = 0x32000,
    kRadiusMul = 20,
    kHeightMul = 40
};

extern signed char gCurrentSublevel;

extern const s16 sFlamethrowerSegmentScales[12] = {
    0x1000, 0x1745, 0x1e8a, 0x25cf, 0x2d14, 0x3459, 0x3b9e, 0x42e3, 0x4a28, 0x516d, 0x58b2, 0x5ff7,
};

extern const s16 sFlamethrowerSegmentScalesB[12] = {
    0x0e61, 0x14ea, 0x1b73, 0x21fc, 0x2885, 0x2f0e, 0x3597, 0x3c20, 0x42a9, 0x4932, 0x4fbb, 0x5644,
};

extern const s32 sFlamethrowerSegmentOffsetsZ[12] = {
    0x28000, 0x3a2c8, 0x4c590, 0x5e858, 0x70b20, 0x82de8,
    0x950b0, 0xa7378, 0xb9640, 0xcb908, 0xddbd0, 0xefe98,
};

daObjFlamethrower_c *daObjFlamethrower_c_classInit() {
    return new daObjFlamethrower_c;
}

int daObjFlamethrower_c::InitResources() {
    int count;
    int i;
    int im1;
    Vector3 offset;
    Vector3 dst;
    Vector3 firstPos;
    Vector3 nextPos;

    count = kSegments;
    if (gCurrentSublevel == kBigBoosHaunt)
        count = kBbhSegments;
    Matrix4x3_FromRotationXYZExt(&mTransform, mAngle.x, mAngle.y, mAngle.z);
    for (i = 0; i < count; i++) {
        im1 = i - 1;
        offset.x = 0;
        offset.y = 0;
        offset.z = 0;
        dst.x = 0;
        dst.y = 0;
        dst.z = 0;
        offset.z = sFlamethrowerSegmentOffsetsZ[i];
        MTX_MultVec43(&offset, &mTransform, &dst);
        if (im1 < 0) {
            Vec3_Add(&firstPos, &mPos, &dst);
            mFlamePositions[i] = firstPos;
        } else {
            Vec3_Add(&nextPos, &mFlamePositions[im1], &dst);
            mFlamePositions[i] = nextPos;
        }
        {
            short segmentSize = sFlamethrowerSegmentScales[i];
            mColliders[i].Init(mFlamePositions[i], segmentSize * kRadiusMul,
                               segmentSize * kHeightMul, kClsnFlags, 0);
        }
    }
    return 1;
}

int daObjFlamethrower_c::Behavior() {
    int count;
    int i;
    int im1;
    int j;
    Vector3 in;
    Vector3 dst;
    Vector3 part;
    Vector3 firstPos;
    Vector3 nextPos;
    int hidden;
    u32 id;
    dActor_c *other;
    int isPlayer;
    s16 ang;
    u8 *active;

    count = kSegments;
    if (gCurrentSublevel == kBigBoosHaunt)
        count = kBbhSegments;
    if (count <= 1)
        count = 1;
    if (count >= kSegments)
        count = kSegments;

    switch (mState) {
    case 0:
        if (mActiveFlames != 0) {
            active = &mActiveFlames;
            *active = (*active - 1);
        }
        if (DecIfAbove0_Short(&mTimer) == 0) {
            mState = 1;
            mTimer = kPhaseFrames;
        }
        break;
    case 1:
        if (mActiveFlames < (count - 1)) {
            active = &mActiveFlames;
            *active = (*active + 1);
        }
        if (DecIfAbove0_Short(&mTimer) == 0) {
            mState = 0;
            mTimer = kPhaseFrames;
        }
        break;
    }

    if (mActiveFlames != 0) {
        mSoundHandle = Sound::PlayLong(mSoundHandle, kSoundBank, kFlameSound, mCamSpacePos, 0);
    }

    if ((mFlags & kOffScreen) != 0)
        hidden = 1;
    else
        hidden = 0;
    if (hidden != 0)
        return 1;

    if (((param1 & kKindMask) != kAltParam) || (gCurrentSublevel == kBigBoosHaunt))
        Matrix4x3_FromRotationXYZExt(&mTransform, mAngle.x, mAngle.y, mAngle.z);

    if (mActiveFlames != 0) {
        for (i = 0; i < count; i++) {
            if (i == mActiveFlames)
                break;
            if (((param1 & kKindMask) != kAltParam) || (gCurrentSublevel == kBigBoosHaunt)) {
                im1 = i - 1;
                in.x = 0;
                in.y = 0;
                in.z = 0;
                dst.x = 0;
                dst.y = 0;
                dst.z = 0;
                in.z = sFlamethrowerSegmentOffsetsZ[i];
                MTX_MultVec43(&in, &mTransform, &dst);
                if (im1 < 0) {
                    Vec3_Add(&firstPos, &mPos, &dst);
                    mFlamePositions[i] = firstPos;
                } else {
                    Vec3_Add(&nextPos, &mFlamePositions[im1], &dst);
                    mFlamePositions[i] = nextPos;
                }
                if (gCurrentSublevel == kBigBoosHaunt) {
                    s16 wave = FX_SinIdx(((u16)(s16)(i * 0x1000)) >> 4);
                    mFlamePositions[i].y = mPos.y + FX_MUL(wave, -FX32_CONST(170));
                }
                mColliders[i].pos = mFlamePositions[i];
            }
            id = mColliders[i].otherOwner;
            if (id != 0) {
                other = dActor_c::FindWithID(id);
                if (other != 0) {
                    if (other->actorID == kPlayerActorId)
                        isPlayer = 1;
                    else
                        isPlayer = 0;
                    if (isPlayer != 0)
                        ((daPly_c *)other)->Burn();
                }
            }
            part = mFlamePositions[i];
            part.y += kParticleLift;
            if ((param1 & kKindMask) != kAltParam) {
                ang = sFlamethrowerSegmentScales[i];
                Particle::System::NewFlamethrowerBlueA(part.x, part.y, part.z, ang, 0);
                Particle::System::NewFlamethrowerBlueB(part.x, part.y, part.z, ang,
                                                       sFlamethrowerSegmentScalesB[i]);
            } else {
                ang = sFlamethrowerSegmentScales[i];
                Particle::System::NewFlamethrowerRedA(part.x, part.y, part.z, ang, 0);
                Particle::System::NewFlamethrowerRedB(part.x, part.y, part.z, ang,
                                                      sFlamethrowerSegmentScalesB[i]);
            }
        }
    }

    for (j = 0; j < count; j++) {
        mColliders[j].Clear();
        if (j < mActiveFlames)
            mColliders[j].dCc_c::Update();
    }
    return 1;
}
