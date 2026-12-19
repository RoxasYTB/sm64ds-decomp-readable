#include "game/actor/terrain_actor.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/collision/terrain_query_actor.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_trigonometry.h"

extern "C" {
int dBgCh_Actr_IsOnCeiling(dBgCh_Actr *clsn);
void *dBgCh_Actr_GetUnderResult(void *clsn);
void MarkHitLevelObject(daPly_c *player);
}

static inline int IsActorID(const dActor_c *actor, int id) {
    return actor->actorID == id;
}

#include "engine/collision/terrain_event.h"
#include "audio/sound_ids.h"

#define MODEL_POS_SHIFT 3

#define BG_ACTOR_ID_PLAYER    0xbf
#define BG_ACTOR_ID_KI_HASIRA 0x3a
#define BG_ACTOR_ID_SLIDE_BOX 0x139
#define BG_CHAR_WARIO         2
#define BG_PUNCH_REACH        0x64
#define BG_KICK_REACH         0x96
#define BG_WARIO_REACH        0x82
#define ACTOR_FLAG_OFF_SCREEN 0x8
#define BG_MEGA_KNOCKBACK_FRAMES 30

int BgChEvt::NotifyFloorGroundPounded(dActor_c *other) {
    dBgCh_Actr *clsn = (dBgCh_Actr *)this;
    if (clsn->IsOnGround()) {
        dBgPi *hit = clsn->GetFloorResult();
        if (hit->GetClsnID() != -1) {
            dActor_c *owner = dActor_c::FindWithID(hit->GetClsnID());
            if (owner != 0) {
                owner->OnGroundPounded(*other);
                return 1;
            }
        }
    }
    return 0;
}

int BgChEvt::NotifyWallAttacked1(dActor_c *other) {
    dBgCh_Actr *clsn = (dBgCh_Actr *)this;
    if (clsn->IsOnWall()) {
        dBgPi *hit = clsn->GetWallResult();
        if (hit->GetClsnID() != -1) {
            dActor_c *owner = dActor_c::FindWithID(hit->GetClsnID());
            if (owner != 0) {
                owner->OnAttacked1(*other);
                return 1;
            }
        }
    }
    return 0;
}

int BgChEvt::NotifyFrontAttacked2(dActor_c *mover) {
    Vector3 start, end;

    dBgCh_Lin line;

    Vector3 *pos = &mover->mPos;
    int x = pos->x;
    start.x = x;
    int y = pos->y;
    start.y = y;
    int z = pos->z;
    end.x = x;
    end.z = z;
    start.z = z;
    start.y = y + FX32_CONST(60);
    end.y = y + FX32_CONST(60);

    int reach = BG_PUNCH_REACH;
    if (mover->param1 == BG_CHAR_WARIO)
        reach = BG_WARIO_REACH;
    end.x += reach * FX_SinIdx((u16)mover->mAngle.y >> 4);
    end.z += reach * FX_CosIdx((u16)mover->mAngle.y >> 4);

    line.SetObjAndLine(start, end, mover);
    if (line.DetectClsn()) {
        if (IsActorID(mover, BG_ACTOR_ID_PLAYER))
            ((daPly_c *)mover)->MarkHitLevelObject();
        dBgPi hit(line);
        if (hit.GetClsnID() != -1) {
            dActor_c *owner = dActor_c::FindWithID(hit.GetClsnID());
            if (owner) {
                owner->OnAttacked2(*mover);
                return 1;
            }
        }
    }
    return 0;
}

int BgChEvt::NotifyFrontKicked(dActor_c *mover) {
    Vector3 start, end;

    dBgCh_Lin line;

    Vector3 *pos = &mover->mPos;
    int x = pos->x;
    start.x = x;
    int y = pos->y;
    start.y = y;
    int z = pos->z;
    end.x = x;
    end.z = z;
    start.z = z;
    start.y = y + FX32_CONST(60);
    end.y = y + FX32_CONST(60);

    int reach = BG_KICK_REACH;
    if (mover->param1 == BG_CHAR_WARIO)
        reach = BG_WARIO_REACH;

    end.x += reach * FX_SinIdx((u16)mover->mAngle.y >> 4);
    end.z += reach * FX_CosIdx((u16)mover->mAngle.y >> 4);

    line.SetObjAndLine(start, end, mover);

    if (line.DetectClsn()) {
        if (IsActorID(mover, BG_ACTOR_ID_PLAYER))
            ((daPly_c *)mover)->MarkHitLevelObject();

        dBgPi hit(line);
        if (hit.GetClsnID() != -1) {
            dActor_c *owner = dActor_c::FindWithID(hit.GetClsnID());
            if (owner) {
                owner->OnKicked(*mover);
                return 1;
            }
        }
    }

    return 0;
}

int BgChEvt::NotifyWallPushed(dActor_c *other) {
    dBgCh_Actr *clsn = (dBgCh_Actr *)this;
    if (clsn->IsOnWall()) {
        dBgPi *hit = clsn->GetWallResult();
        if (hit->GetClsnID() != -1) {
            dActor_c *owner = dActor_c::FindWithID(hit->GetClsnID());
            if (owner != 0) {
                owner->OnPushed(*other);
                return 1;
            }
        }
    }
    return 0;
}

int BgChEvt::NotifyWallHitByCannonBlastedChar(dActor_c *other) {
    dBgCh_Actr *clsn = (dBgCh_Actr *)this;
    if (clsn->IsOnWall()) {
        dBgPi *hit = clsn->GetWallResult();
        if (hit->GetClsnID() != -1) {
            dActor_c *owner = dActor_c::FindWithID(hit->GetClsnID());
            if (owner != 0) {
                owner->OnHitByCannonBlastedChar(*other);
                return 1;
            }
        }
    }
    return 0;
}

int BgChEvt::NotifyHitByMegaChar(daPly_c *player) {
    dBgCh_Actr *clsn = (dBgCh_Actr *)this;
    dBgPi *hit;
    dActor_c *owner;
    if (clsn->IsOnWall() || clsn->IsOnGround() || dBgCh_Actr_IsOnCeiling(clsn)) {
        hit = clsn->GetSphereResult();
        if (hit->GetClsnID() != -1) {
            owner = dActor_c::FindWithID(hit->GetClsnID());
            if (owner) {
                owner->OnHitByMegaChar(*player);
                return 1;
            }
        }
    }
    return 0;
}

int BgChEvt::NotifyCeilingHitFromUnderneath(dActor_c *other) {
    dBgCh_Actr *clsn = (dBgCh_Actr *)this;
    if (dBgCh_Actr_IsOnCeiling(clsn)) {
        dBgPi *hit = clsn->GetSphereResult();
        if (hit->GetClsnID() != -1) {
            dActor_c *owner = dActor_c::FindWithID(hit->GetClsnID());
            if (owner != 0) {
                owner->OnHitFromUnderneath(*other);
                return 1;
            }
        }
    }
    return 0;
}

int BgChEvt::CheckHazardSurfaces(dActor_c *player) {
    dBgCh_Actr *clsn = (dBgCh_Actr *)this;
    dActor_c *owner;

    if (!IsActorID(player, BG_ACTOR_ID_PLAYER))
        return 0;

    if (dBgCh_Actr_IsOnCeiling(clsn)) {
        dBgPi hit(*(const dBgPi *)dBgCh_Actr_GetUnderResult(clsn));
        if (hit.GetClsnID() != -1) {
            owner = dActor_c::FindWithID(hit.GetClsnID());
            if (owner != 0 && IsActorID(owner, BG_ACTOR_ID_KI_HASIRA)) {
                Vector3 hurtFrom;
                {
                    Vector3 *from = &player->mPos;
                    hurtFrom.x = from->x;
                    hurtFrom.y = from->y;
                    hurtFrom.z = from->z;
                }
                ((daPly_c *)player)->Hurt(hurtFrom, 3, FX32_CONST(12), 1, 0, 1);
                return 1;
            }
        }
    }

    if (clsn->IsOnWall()) {
        dBgPi *wallHit = clsn->GetWallResult();
        if (wallHit->GetClsnID() != -1) {
            owner = dActor_c::FindWithID(wallHit->GetClsnID());
            if (owner != 0 && IsActorID(owner, BG_ACTOR_ID_SLIDE_BOX)) {
                Vector3 hurtFrom2;
                {
                    Vector3 *from = &owner->mPos;
                    hurtFrom2.x = from->x;
                    hurtFrom2.y = from->y;
                    hurtFrom2.z = from->z;
                }
                if (((daPly_c *)player)->Hurt(hurtFrom2, 1, FX32_CONST(12), 1, 0, 1) != 0)
                    Sound::PlayBank0(NCS_SE_PT_ENEMY_HIT, owner->mCamSpacePos);
                return 1;
            }
        }
    }
    return 0;
}

dBgActor_c::dBgActor_c()
{
}

int dBgActor_c::IsClsnInRangeOnScreen(fx32 radius, fx32 yOffset) {
    int offScreen = (mFlags & ACTOR_FLAG_OFF_SCREEN) != 0;
    if (offScreen) {
        if (mMeshCollider.IsEnabled())
            mMeshCollider.Disable();
        return 0;
    }
    if (radius == 0) {
        if (!mMeshCollider.IsEnabled())
            mMeshCollider.Enable(this);
    } else {
        Vector3 center;
        center.x = mPos.x;
        center.y = mPos.y;
        center.z = mPos.z;
        if (yOffset == 0)
            center.y += mClipOffsetY;
        else
            center.y += yOffset;
        daPly_c *player = ClosestPlayer();
        int dist = Vec3_Dist(&center, &player->mPos);
        if (dist > radius) {
            if (mMeshCollider.IsEnabled())
                mMeshCollider.Disable();
            return 0;
        }
        if (!mMeshCollider.IsEnabled())
            mMeshCollider.Enable(this);
    }
    return 1;
}

int dBgActor_c::IsClsnInRange(fx32 radius, fx32 yOffset) {
    Vector3 center;
    center.x = mPos.x;
    center.y = mPos.y;
    center.z = mPos.z;
    if (radius == 0)
        radius = mClipRadius << 3;
    if (yOffset == 0)
        center.y += mClipOffsetY;
    else
        center.y += yOffset;
    daPly_c *player = ClosestPlayer();
    int dist = Vec3_Dist(&center, &player->mPos);
    if (dist > radius) {
        if (mMeshCollider.IsEnabled())
            mMeshCollider.Disable();
        return 0;
    }
    if (!mMeshCollider.IsEnabled())
        mMeshCollider.Enable(this);
    return 1;
}

void dBgActor_c::UpdateModelPosAndRotY()
{
    Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

void dBgActor_c::UpdateClsnPosAndRot()
{
    mClsnMat = mModel.mat4x3;
    mClsnMat.t.x = mPos.x;
    mClsnMat.t.y = mPos.y;
    mClsnMat.t.z = mPos.z;
    mMeshCollider.Transform(mClsnMat, mAngle.y);
}

int dBgActor_c::UpdateKillByMegaChar(s16 angStepX, s16 angStepY, s16 angStepZ, fx32 pivotY) {
    Vector3 probe;
    Vector3 rayEnd;
    Vector3 sum;

    if (mMegaKnockback == 0)
        return 0;

    probe.x = 0;
    probe.y = 0;
    probe.z = FX32_CONST(200);
    rayEnd.x = 0;
    rayEnd.y = 0;
    rayEnd.z = 0;
    Matrix4x3_FromRotationY(&gScratchMtx, mPrevAngle.y);
    MTX_MultVec43(&probe, &gScratchMtx, &rayEnd);
    Vec3_Add(&sum, &mPos, &rayEnd);
    rayEnd = sum;

    dBgCh_Lin ray;
    ray.SetObjAndLine(mPos, rayEnd, this);
    if (ray.DetectClsn())
        mPrevAngle.y += DEG(180);
    mAngle.x += angStepX;
    mAngle.y += angStepY;
    mAngle.z += angStepZ;
    UpdatePos(0);
    if (DecIfAbove0_Byte(&mMegaKnockbackTimer) == 0)
        Kill();
    UpdateModelMatrixAboutPivot(pivotY);
    return 1;
}

void dBgActor_c::UpdateModelMatrixAboutPivot(int pivotY) {
    Vector3 modelPos;
    Vec3_Asr(&modelPos, &mPos, MODEL_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, modelPos.x, modelPos.y, modelPos.z);
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, pivotY >> 3, 0);
    Matrix4x3_ApplyInPlaceToRotationZXYExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, -pivotY >> 3, 0);
    mModel.mat4x3 = gScratchMtx;
}

void dBgActor_c::Kill()
{
    Vector3 pos;
    Vector3 dustPos;
    fx32 x = mPos.x;
    fx32 y = mPos.y + FX32_CONST(100);
    fx32 z = mPos.z;
    pos.x = x;
    pos.y = y;
    pos.z = z;
    Particle::System::NewSimple(kPtclBgActorBreak, pos.x, pos.y, pos.z);
    dustPos.x = pos.x;
    dustPos.y = pos.y;
    dustPos.z = pos.z;
    PoofDustAt(dustPos);
    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
    MarkForDestruction();
}

void dBgActor_c::KillByMegaChar(daPly_c &player) {
    Vector3 v;
    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    Earthquake(v, FX32_CONST(1500));
    mMegaKnockback = 1;
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mHorzSpeed = FX32_CONST(20);
    mSpeed.y = FX32_CONST(30);
    mPrevAngle.y = Vec3_HorzAngle(&player.mPos, &mPos);
    mMegaKnockbackTimer = BG_MEGA_KNOCKBACK_FRAMES;
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
}
