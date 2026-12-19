#include "game/actor/capturable_enemy.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/enemy_decls.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "game/game_mode.h"

#define CAP_POS_TO_MODEL_SHIFT 3
#define CAP_SPAWN_PARAM_BASE 0x1012

#define ACTOR_FLAG_OFF_SCREEN 0x8
#define ACTOR_FLAG_IN_MOUTH   0x20000
#define CAP_ACTOR_ID          0x10d

extern "C" {
extern SharedFilePtr *gCapModelFiles[];

extern unsigned char gGameMode;
extern unsigned char gMatchPlayerCount;
extern daPly_c *gPlayers[];
}

static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & ACTOR_FLAG_OFF_SCREEN) != 0;
}

dCapEnemy_c::dCapEnemy_c() {}

void PinD1(dCapEnemy_c *self) {
    self->~dCapEnemy_c();
}

#pragma never_inline on
inline dCapEnemy_c::~dCapEnemy_c() {}
#pragma never_inline off

void dCapEnemy_c::UnloadCapModel()
{
    s32 idx = mCapId & CAP_ID_MASK;
    if (idx >= CAP_ID_NONE) return;
    gCapModelFiles[idx]->Release();
}

int dCapEnemy_c::AddCap(unsigned int param)
{
    mIsDormant = 0;
    if (param >= CAP_ID_NONE) {
        mCapId = CAP_ID_NONE;
        return CAP_ID_NONE;
    }

    mCapId = (int)param % CAPS_PER_BANK;

    if (param >= CAPS_PER_BANK) {
        mCapBank = 1;
        if (mHadBank1Cap == 0) mHadBank1Cap = 1;
    } else {
        mCapBank = 0;
    }

    BMD_File *file = dExtSimpleModel_c::LoadFile(*gCapModelFiles[mCapId]);
    int ok = mModel.SetFile(file, 1, -1);
    if (ok == 0) {
        mCapId = CAP_ID_NONE;
        gCapModelFiles[mCapId]->Release();
        return;
    }

    mFlags &= ~1;
    mCapIcon.Link(this, mCapId, mHadBank1Cap, mCapBank != 0);

    int result = IsCapCharacterInPlay();
    if (result != 0) {
        unsigned char *p = (unsigned char *)(&mCapId);
        result = *p | CAP_ID_HIDDEN;
        *p = result;
    }
    return result;
}

void dCapEnemy_c::UpdateCapPos(const Vector3& pos, const Vector3_16& rot)
{
    struct CapFlags {
        unsigned char bank : 1;
        unsigned char real : 1;
        unsigned char unlinked : 1;
        unsigned char rest : 5;
    };
    if (((CapFlags *)&mCapIcon.mFlags)->unlinked != 0 ||
        ((CapFlags *)&mCapIcon.mFlags)->real == 0) {
        if ((mCapId & CAP_ID_BANK_MASK) < CAP_ID_NONE) {
            mCapId |= CAP_ID_HIDDEN;
        }
    } else {
        mCapId &= CAP_ID_MASK;
    }
    if (mCapId >= CAP_ID_NONE) return;

    Vector3 sum, asr;
    Vec3_Add(&sum, &mPos, &pos);
    Vec3_Asr(&asr, &sum, CAP_POS_TO_MODEL_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, asr.x, asr.y, asr.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, rot.x, rot.y, rot.z);
    mModel.mat4x3 = gScratchMtx;
}

void dCapEnemy_c::RenderCapModel(const Vector3 * v)
{
    if (mCapId >= CAP_ID_NONE) return;
    mModel.Render(v);
}

struct dActor_c *dCapEnemy_c::ReleaseCap(const Vector3 &v) {
    struct dActor_c *ret = 0;

    if ((mCapId & CAP_ID_MASK) < CAP_ID_NONE) {
        UnlinkCapIcon();
        if (mCapId < CAP_ID_NONE) {
            Vector3 out;
            Vec3_Add(&out, &mPos, &v);
            ret = dActor_c::Spawn(CAP_ACTOR_ID, CAP_SPAWN_PARAM_BASE | (mCapId << 8), out, &mAngle, mAreaId, -1);
            if (mCapBank != 0) {
                mCapId |= CAP_ID_RELEASED_BANK1;
            } else {
                mCapId |= CAP_ID_HIDDEN;
            }
        } else {
            ret = this;
        }
    }
    return ret;
}

int dCapEnemy_c::GetCapEatenOffIt(const Vector3 &v) {
    Vector3 local = v;
    dActor_c *p;
    p = ReleaseCap(local);
    if (p != 0 && p != this) {
        unsigned char idx;
        p->mEatingPlayer = mEatingPlayer;
        mEatingPlayer->mObjInMouth = p;
        p->mFlags |= ACTOR_FLAG_IN_MOUTH;
        mFlags &= ~ACTOR_FLAG_IN_MOUTH;
        mEatingPlayer = 0;
        if (mCapBank == 0) {
            idx = mCapId & CAP_ID_MASK;
            mCapIcon.Link(this, idx, 0, 0);
        }
        return 1;
    }
    return 0;
}

struct dActor_c * dCapEnemy_c::RespawnIfHasCap()
{
    struct dActor_c *r;
    UnlinkCapIcon();
    if ((mCapId & CAP_ID_BANK_MASK) >= CAP_ID_NONE)
        return 0;
    r = dActor_c::Spawn(actorID, param1, mPos, &mAngle, mAreaId, -1);
    if (!r) return r;
    ((dCapEnemy_c *)r)->mIsDormant = 1;
    ((dCapEnemy_c *)r)->mDormantFlags = r->mFlags;
    ((dEnemyBase_c *)r)->mCoinType = 0;
    {
        r->mFlags &= ~1;
        r->mFlags &= ~0x10000000;
    }
    return r;
}

int dCapEnemy_c::GetCapState() {
    if (mIsDormant == 0) {
        return CAP_STATE_ACTIVE;
    }

    if (!IsVsMode()) {
        daPly_c *p = ClosestPlayer();
        if (p != 0) {
            int s = mCapId & CAP_ID_MASK;
            int ps = p->param1;
            if (s == ps) {
                return CAP_STATE_DORMANT;
            }
        }
    }

    unsigned int b = mCapIcon.mFlags;
    b = (b << 0x1e) >> 0x1f;
    if (b != 0) {
        mIsDormant = 0;
        mFlags = mDormantFlags;
        mCapId &= CAP_ID_MASK;
        return CAP_STATE_WOKEN;
    }
    return CAP_STATE_DORMANT;
}

int dCapEnemy_c::DestroyIfCapNotNeeded() {
    if (mCapId >= CAP_ID_NONE)
        return 1;
    if (IsVsMode())
        return 1;
    daPly_c *p = ClosestPlayer();
    if (p == 0) {
        UnlinkCapIcon();
        return 0;
    }
    if (mCapId != p->mCharacter)
        return 1;
    UnlinkCapIcon();
    return 0;
}

void dCapEnemy_c::UnlinkCapIcon() {
    if (((unsigned)mCapIcon.mFlags << 29) >> 31)
        return;
    mCapIcon.Unlink();
}

int dCapEnemy_c::IsCapCharacterInPlay()
{
    int i;
    int n;
    if (IsVsMode()) {
        n = gMatchPlayerCount;
        for (i = 0; i < n; i++) {
            daPly_c *p = gPlayers[i];
            if (p != 0) {
                if (p->param1 == mCapId) return 1;
            }
        }
        return 0;
    } else {
        daPly_c *p = ClosestPlayer();
        int r1;
        if (p != 0) r1 = p->param1;
        else r1 = mCapId;
        return r1 == mCapId;
    }
}

void dCapEnemy_c::RefreshCapOwnership()
{
    if (!(mCapId & CAP_ID_HIDDEN)) return;
    if (!IsOffScreen(this) && !IsVsMode())
        return;
    mCapId &= CAP_ID_MASK;
    if (IsCapCharacterInPlay())
        mCapId |= CAP_ID_HIDDEN;
}
