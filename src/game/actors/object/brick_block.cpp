#include "game/actors/object/brick_block.h"
#include "game/actors/item/coin.h"
#include "game/player/player_actor.h"
#include "game/actor/game_actor.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "game/actors/object/star_switch.h"
#include "engine/model/model_simple.h"
#include "game/stage/stage_events.h"
#include "game/actors/trigger/block_item_tag.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OBJ_BLOCK_L_STAR_MARKER_TYPE 2

#define OBJ_BLOCK_L_BYTE1_PARAM_SHIFT 8
#define OBJ_BLOCK_L_BYTE1_PARAM_MASK 0xff
#define OBJ_BLOCK_L_EVENT_ID_PARAM_MASK 15
#define OBJ_BLOCK_L_BYTE1_TRACKED_STAR 0xff
#define OBJ_BLOCK_L_STAR_SPAWN_HOW 4
#define OBJ_BLOCK_L_STAR_PARAM_FLAG 0x40
#define OBJ_BLOCK_L_NUM_COINS 3
#define OBJ_BLOCK_L_BREAK_PTCL 0xa
#define OBJ_BLOCK_L_BREAK_PTCL_LL 0xf
#define OBJ_BLOCK_L_BREAK_PTCL_FUTA 0x48
#define OBJ_BLOCK_L_BLINK_FRAMES 45
#define OBJ_BLOCK_L_VARIANT_FUTA 2

#define OBJ_BLOCK_L_CLSN_SCALE 0x199

#define ACTOR_STAR 178
#define ACTOR_ICE_BLOCK_LL 18

enum daObjBlockL_c_ActorId {
    ACTOR_HANSWITCH = 11,
    ACTOR_BLOCK_L = 15,
    ACTOR_DP_BLOCK_L = 16,
    ACTOR_BLOCK_LL = 17,
    ACTOR_SW_BLOCK_L = 19,
    ACTOR_BK_FUTA = 46,
    ACTOR_RED_COIN = 289,
    ACTOR_BLK_OKINOKO_TAG = 321,
    ACTOR_BLK_SKINOKO_TAG = 322,
    ACTOR_BLK_GNSHELL_TAG = 323,
    ACTOR_BLK_SLVSTAR_TAG = 324,
};

struct BigBrickBlockAssets {
    SharedFilePtr *modelFile;
    SharedFilePtr *clsnFile;
    CLPS_Block *clps;
};

extern BigBrickBlockAssets gBigBrickBlockAssets[];
VecFx32 sBlockLRenderScale = {0x1800, 0x1800, 0x1800};
extern s8 gCurrentSublevel;
extern u8 gCurrentStarId;

int IsStarCollectedInCurLevel(int star);

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

#pragma defer_codegen off

daObjBlockL_c::~daObjBlockL_c() {}

void daObjBlockL_c::NotifyLinkedActor() {
    dActor_c *linkedActor = mLinkedActor;
    int actorID;
    if (linkedActor == 0)
        return;

    actorID = linkedActor->actorID;
    if (actorID <= ACTOR_RED_COIN) {
        if (actorID == ACTOR_RED_COIN)
            ((daCoin_c *)linkedActor)->mInBrickBlock = 0;
        return;
    }

    switch (actorID) {
    case ACTOR_BLK_OKINOKO_TAG:
    case ACTOR_BLK_SKINOKO_TAG:
    case ACTOR_BLK_GNSHELL_TAG:
    case ACTOR_BLK_SLVSTAR_TAG:
        ((daObjBlockItemTag_c *)linkedActor)->mActionPending = 1;
    }
}

bool daObjBlockL_c::HasNonzeroAngleX() {
    return mAngle.x != 0;
}

void daObjBlockL_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    Kill();
}

void daObjBlockL_c::OnKicked(dActor_c &other) {
    int p1;
    if (IsActorID(this, ACTOR_BK_FUTA))
        Kill();
    p1 = other.param1;
    if (p1 == PLAYER_CHAR_YOSHI)
        return;
    if (IsActorID(this, ACTOR_BLOCK_LL)) {
        if (p1 != PLAYER_CHAR_WARIO)
            return;
        Kill();
    } else {
        Kill();
    }
}

void daObjBlockL_c::OnAttacked2(dActor_c &other) {
    if (IsActorID(this, ACTOR_BLOCK_LL)) {
        if (other.param1 != PLAYER_CHAR_WARIO)
            return;
        Kill();
        return;
    }
    Kill();
}

void daObjBlockL_c::OnAttacked1(dActor_c &other) {
    if (IsActorID(this, ACTOR_BLOCK_LL))
        return;
    Kill();
}

void daObjBlockL_c::OnGroundPounded(dActor_c &other) {
    if (other.param1 == PLAYER_CHAR_YOSHI)
        return;
    if (IsActorID(this, ACTOR_BLOCK_LL)) {
        if (other.param1 != PLAYER_CHAR_WARIO)
            return;
        Kill();
    } else {
        Kill();
    }
}

void daObjBlockL_c::Kill() {
    Vector3 starPos;
    Vector3 pos;
    Vector3 coinPos;
    Vector3 dustPos;

    int is11 = (actorID == ACTOR_BLOCK_LL);
    if (is11 && mStarID != 0) {
        starPos.x = mPos.x;
        starPos.y = mPos.y;
        starPos.z = mPos.z;
        starPos.y += FX32_CONST(150);

        if (((param1 >> 8) & OBJ_BLOCK_L_BYTE1_PARAM_MASK) == OBJ_BLOCK_L_BYTE1_TRACKED_STAR) {
            UntrackAndSpawnStar(mTrackStarID, mStarID, starPos, OBJ_BLOCK_L_STAR_SPAWN_HOW);
        } else {
            Spawn(ACTOR_STAR, mStarID | OBJ_BLOCK_L_STAR_PARAM_FLAG, starPos, 0, mAreaId, -1);
        }
    } else {
        int isF = (actorID == ACTOR_BLOCK_L);
        if (isF || is11) {
            if (mLinkedActor == 0) {
                coinPos.x = mPos.x;
                coinPos.y = mPos.y;
                coinPos.z = mPos.z;
                SpawnCoins(coinPos, OBJ_BLOCK_L_NUM_COINS, FX32_CONST(15), 0);
            }
        }
    }

    {
        fx32 z = mPos.z;
        fx32 y = mPos.y + FX32_CONST(100);
        fx32 x = mPos.x;
        pos.x = x;
        pos.z = z;
        pos.y = y;
    }

    u32 kind = OBJ_BLOCK_L_BREAK_PTCL;
    if (IsActorID(this, ACTOR_BLOCK_LL)) {
        pos.y = mPos.y + FX32_CONST(150);
        kind = OBJ_BLOCK_L_BREAK_PTCL_LL;
    }
    if (IsActorID(this, ACTOR_BK_FUTA)) {
        kind = OBJ_BLOCK_L_BREAK_PTCL_FUTA;
    }
    Particle::System::NewSimple(kind, pos.x, pos.y, pos.z);

    dustPos.x = pos.x;
    dustPos.y = pos.y;
    dustPos.z = pos.z;
    PoofDustAt(dustPos);

    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);

    NotifyLinkedActor();

    if (IsActorID(this, ACTOR_SW_BLOCK_L)) {
        mBroken = 1;
        return;
    }

    if (HasNonzeroAngleX()) {
        SpawnSoundObj(1);
    }
    MarkForDestruction();
}

int daObjBlockL_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    gBigBrickBlockAssets[mVariant].modelFile->Release();
    gBigBrickBlockAssets[mVariant].clsnFile->Release();
    return 1;
}

int daObjBlockL_c::Render() {
    if (IsActorID(this, ACTOR_SW_BLOCK_L)) {
        if (!(Event::GetBit(mEventID) != 0 && mBroken == 0)) {
            return 1;
        } else {
            if (mSwitch != 0) {
                unsigned short d = (unsigned short)(mSwitch->mTimeLimit - mSwitch->mTimer);
                if (d < OBJ_BLOCK_L_BLINK_FRAMES) {
                    if ((d & 1) != 0)
                        return 1;
                }
            }
        }
    }
    if (IsActorID(this, ACTOR_DP_BLOCK_L)) {
        VecFx32 v = sBlockLRenderScale;
        mModel.Render(&v);
    } else {
        mModel.Render(0);
    }
    return 1;
}

int daObjBlockL_c::Behavior() {
    if (IsActorID(this, ACTOR_SW_BLOCK_L)) {
        if (mPrevEventBit != Event::GetBit(mEventID))
            mBroken = 0;

        if (mSwitch == 0) {
            do {
                mSwitch = (daObjSwitch_c *)FindWithActorID(ACTOR_HANSWITCH, mSwitch);
            } while (mSwitch == 0 || mEventID != mSwitch->mEventBit);
        }

        if (Event::GetBit(mEventID) == 0 || mBroken != 0) {
            if (mMeshCollider.IsEnabled() != 0)
                mMeshCollider.Disable();
        } else {
            mMeshCollider.SetClipRadius(FX32_CONST(350));
            mMeshCollider.SetClipOffsetY(FX32_CONST(100));
            IsClsnInRangeOnScreen(FX32_CONST(336), 0);
        }

        mPrevEventBit = Event::GetBit(mEventID);
    } else {
        int clipRadius = FX32_CONST(350);
        int clipOffsetY = FX32_CONST(100);
        if (IsActorID(this, ACTOR_DP_BLOCK_L) || IsActorID(this, ACTOR_BLOCK_LL) || IsActorID(this, ACTOR_BK_FUTA)) {
            clipRadius = FX32_CONST(450);
            clipOffsetY = FX32_CONST(150);
        }
        mMeshCollider.SetClipRadius(clipRadius);
        mMeshCollider.SetClipOffsetY(clipOffsetY);
        IsClsnInRangeOnScreen(FX32_CONST(1536), 0);
    }
    return 1;
}

int daObjBlockL_c::InitResources() {
    u16 id = actorID;
    u8 idx;

    switch (id) {
    case ACTOR_BLOCK_L:
    case ACTOR_DP_BLOCK_L:
    case ACTOR_SW_BLOCK_L:
        mVariant = 0;
        break;
    case ACTOR_BLOCK_LL:
        mVariant = 1;
        break;
    case ACTOR_ICE_BLOCK_LL:
        break;
    case ACTOR_BK_FUTA:
        mVariant = OBJ_BLOCK_L_VARIANT_FUTA;
        break;
    }

    mModel.SetFile(dExtSimpleModel_c::LoadFile(*gBigBrickBlockAssets[mVariant].modelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    if (IsActorID(this, ACTOR_BLOCK_LL)) {
        int byte1;
        mStarID = param1;
        byte1 = (param1 >> OBJ_BLOCK_L_BYTE1_PARAM_SHIFT) & OBJ_BLOCK_L_BYTE1_PARAM_MASK;
        if (mStarID == STAR_ID_NONE)
            mStarID = 0;
        if (mStarID != 0 && byte1 == OBJ_BLOCK_L_BYTE1_TRACKED_STAR)
            mTrackStarID = TrackStar(mStarID, OBJ_BLOCK_L_STAR_MARKER_TYPE);
    }

    idx = mVariant;
    if (idx <= 1) {
        if (IsActorID(this, ACTOR_DP_BLOCK_L)) {
            KCL_File *kcl = dBgW_Kc::LoadFile(*gBigBrickBlockAssets[idx].clsnFile);
            mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.5), mAngle.y, *gBigBrickBlockAssets[idx].clps);
        } else {
            KCL_File *kcl = dBgW_Kc::LoadFile(*gBigBrickBlockAssets[idx].clsnFile);
            mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, *gBigBrickBlockAssets[idx].clps);
        }
    } else {
        KCL_File *kcl = dBgW_Kc::LoadFile(*gBigBrickBlockAssets[idx].clsnFile);
        mMeshCollider.SetFile(kcl, mClsnMat, OBJ_BLOCK_L_CLSN_SCALE, mAngle.y, *gBigBrickBlockAssets[idx].clps);
    }

    if (IsActorID(this, ACTOR_SW_BLOCK_L))
        mEventID = param1 & OBJ_BLOCK_L_EVENT_ID_PARAM_MASK;
    mPrevEventBit = Event::GetBit(mEventID);

    {
        daPly_c *pl = ClosestPlayer();
        if (pl != 0 && pl->IsEnteringLevel() != 0) {
            if (IsActorID(this, ACTOR_BLOCK_LL) && HasNonzeroAngleX()) {
                if (gCurrentSublevel == SUBLEVEL_MAIN_CASTLE)
                    return 0;
            }
        }
    }

    if (IsActorID(this, ACTOR_BK_FUTA) && gCurrentSublevel == SUBLEVEL_BATTAN_KING_MAP) {
        if (gCurrentStarId == 1 || IsStarCollectedInCurLevel(1) == 0) {
            if (mPos.y >= FX32_CONST(3500))
                return 0;
        }
    }
    return 1;
}

daObjBlockL_c *daObjBlockL_c_classInit_BK_FUTA() {
    return new daObjBlockL_c();
}

daObjBlockL_c *daObjBlockL_c_classInit_BLOCK_LL() {
    return new daObjBlockL_c();
}

daObjBlockL_c *daObjBlockL_c_classInit_SW_BLOCK_L() {
    return new daObjBlockL_c();
}

daObjBlockL_c *daObjBlockL_c_classInit_DP_BLOCK_L() {
    return new daObjBlockL_c();
}

daObjBlockL_c *daObjBlockL_c_classInit_BLOCK_L() {
    return new daObjBlockL_c();
}

extern "C" ModelFile gBrokenBlockLModelFile(1108);
extern "C" ClsnFile gBrokenBlockLCollisionFile(1109);
extern "C" ModelFile gBrokenBlockLlModelFile(1110);
extern "C" ClsnFile gBrokenBlockLlCollisionFile(1111);
extern "C" ModelFile gBkFutaModelFile(1425);
extern "C" ClsnFile gBkFutaCollisionFile(1426);
