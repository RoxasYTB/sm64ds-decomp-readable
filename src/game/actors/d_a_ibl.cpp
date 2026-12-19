//cpp
/* daIbl_c: the rolling iron ball (IRONBALL), ov100.
 *
 * param1's low nibble is mVariant. Behavior runs that kind's handler:
 * 0 spawner, 1 free roll, 2 path (slope speed), 3 off-path (breaks at
 * mKillY), 4 path (ramps to the cap). Positions and speeds are 20.12;
 * angles are 0x10000 per turn; model and shadow matrices take pos >> 3.
 */
/* leftovers:
 * - The eight helpers' names (CheckContact through SpawnerBehavior) are
 *   coined from their bodies and gIblKindHandlers' kind order, not
 *   recovered.
 * - The spawner copies daPly_c position through a byte view of the whole object
 *   into a real Vector3. The inherited position fields remain separate scalars.
 * - Spawn still borrows this actor's flat position and angle fields through
 *   the existing reference interface; those base fields are not vector objects.
 *   CalcLib vector helpers receive temporary Vector3 pointer views over the
 *   contiguous scalar triples at call boundaries; the actor fields stay scalars.
 * - gCurrentSublevel is the level id (a signed byte). The tests 6, 0x16,
 *   0x18 and 0x19 have no level names here, and neither do the distances,
 *   speeds and kill heights chosen from them.
 * - dBgCh_Actr_UpdateContinuousNoLava_Veneer and UpdateDiscreteNoLava2Veneer are the two probes picked by that
 *   level id. PlayBank3SoundAtPosition plays a bank-3 sound at a position.
 * - InitResources shifts param1 through GetParam1(); see the accessor.
 */

#pragma defer_codegen off

#include "daIbl_c.h"
#include "types.h"
#include "nitro/fx/fx.h"
#include "common.h"
#include "SharedFilePtr.h"
#include "SpawnInfo.h"
#include "daPly_c.h"
#include "dExtSimpleModel_c.h"
#include "dActor_c.h"
#include "dBgCh_Actr.h"
#include "dCc_c.h"
#include "Sound.h"
#include "cstd.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "Particle__System.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/fx/fx_cp.h"
#include "Sublevel.h"

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1

#define IBL_SHADOW_OFFSET 0x32 /* shadow height above the ball, in units per 1.0 of scale */
#define IBL_SHADOW_DEPTH_GROUND 0x28
#define IBL_SHADOW_DEPTH_AIR 0x190
#define IBL_SHADOW_RADIUS 0xc8
#define IBL_SHADOW_ALPHA 0xf
#define IBL_KILL_MODE 3 /* UpdateKillByWallOrGround's last argument */
#define IBL_KILL_RESULT_BREAK 2 /* its result that breaks the ball */
#define IBL_SLOPE_PUSH 3 /* the floor or wall normal times this is added to its speed */
#define IBL_MAX_BALLS_BOMBHEI 3 /* live balls a spawner allows in Bob-omb Battlefield */
#define IBL_MAX_BALLS 6
#define IBL_PLAYER_POS_OFFSET 0x5c /* offset of daPly_c's x, y, z */
#define IBL_PARAM_MASK 0xf /* param1's low nibble: the kind, then the path id */
#define IBL_SPAWN_DELAY_SHORT 63
#define IBL_SPAWN_DELAY 127

/* The position overload reads mPos through its reference, so the break puff
   reloads mPos.y after the kill-height test (a scalar mPos.y reuses the test's
   load and RollOffBehavior comes out 0x1e8 against the ROM's 0x1ec).
   d_a_obj_number.cpp defines it the same way; a body in
   Particle__System.h would renumber every includer's @NNN. */
inline void *Particle::System::NewSimple(u32 id, const Vector3 &pos) {
    return NewSimple(id, pos.x, pos.y, pos.z);
}

/* Actor IDs from symbols/actor_debug_names.tsv. */
enum {
    daIbl_ACTOR_PLAYER   = 191,     /* PLAYER */
    daIbl_ACTOR_IRONBALL = 220      /* IRONBALL, this class: a spawner makes more of itself */
};

/* Bits of the ball's dCc_c hitFlags (mdCcAc_c.hitFlags). dCc_c.h says its
   bit table is a best-effort reading, so these name the table's entries. */
enum {
    daIbl_HIT_MEGA   = 0x10,    /* the table's "mega character" */
    daIbl_HIT_ATTACK = 0x3c0    /* the table's punch | kick | breakdance | slide kick */
};

/* dEnemyBase_c::mDeathState value that KillByInvincibleChar sets: the enemy is
   being knocked away spinning. */
enum { daIbl_DEATH_KNOCKED = 8 };

/* Sound IDs, as the callers pass them; the ID-to-sound mapping itself is not
   recovered here, so the names say when the ball plays them. */
enum {
    daIbl_SND_LAND          = 0x40,     /* the frame the ball touches down */
    daIbl_SND_ROLL          = 0x8a,     /* PlayLong's looping roll sound (with its argument 3) */
    daIbl_SND_BREAK         = 0x173,    /* the ball breaks up */
    daIbl_SND_HIT_NOT_BROKEN = 0xb5     /* attacked, but not by something that breaks it */
};

/* Particle played at the ball's position where it breaks up. */
enum { daIbl_PTCL_BREAK = 0xf };

void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *p);

extern signed char gCurrentSublevel;
extern int gLevelMinY;

typedef void (daIbl_c::*IblKindHandler)();

/* This TU's statics, in the order the retail initializer
 * builds them: the ball's model handle (d_a_btfly.cpp also reads it,
 * through an extern), then one handler per kind. */
/* Runtime asset handles. IDs below 0x8000 index overlay 0's file table;
   0x9c00 + n is file n of ARCHIVE/ar1.narc. */
enum daIbl_c_AssetId {
    ASSET_IRON_BALL_BMD = 0x9c00
};

ModelFile gIronBallModelFile(ASSET_IRON_BALL_BMD);

IblKindHandler gIblKindHandlers[5] = {
    &daIbl_c::SpawnerBehavior, &daIbl_c::FreeRollBehavior, &daIbl_c::PathBehavior,
    &daIbl_c::RollOffBehavior, &daIbl_c::PathBehavior,
};

/* D1 tears the members down in reverse declaration order, then the
 * dEnemyBase_c base. D0 is that teardown plus the base operator delete. */
daIbl_c::~daIbl_c()
{
}

/* Returns 0x82000 (130 units). CheckContact adds it to the ball's Y
 * before KillByInvincibleChar. */
s32 daIbl_c::OnAimedAtWithEgg()
{
    return FX32_CONST(130);
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == daIbl_ACTOR_PLAYER;
}

/* Contact check, shared by every handler. mdCcAc_c.otherOwner is the uniqueID
   of the actor that touched the ball; when that is a daPly_c (actor 191) who is
   not vanished (mIsVanish), mdCcAc_c.hitFlags decides what happens:
     - the mega-character bit: the ball is lifted by OnAimedAtWithEgg's answer
       (130 units), handed to KillByInvincibleChar (which starts the
       mDeathState 8 knock-away that UpdateKillByWallOrGround then steps), and its
       ground flag is cleared;
     - an attack bit (punch, kick, breakdance, slide kick, per dCc_c.h's
       best-effort and unproven bit table): when the daPly_c's
       param1 is 2 (read here as its character index; index 2 is Wario in
       SaveData's unlock-bit order) the ball breaks up (particle, poof, MarkForDestruction, break
       sound); any other character only gets the not-broken sound;
     - any other contact hurts the daPly_c (daPly_c::Hurt, given the ball's
       position). */
void daIbl_c::CheckContact() {
    daPly_c *a;
    u32 fl;
    u32 id = mdCcAc_c.otherOwner;

    if (id == 0) return;
    dActor_c *actor = dActor_c::FindWithID(id);
    if (actor == 0) return;
    {
        if (!IsPlayerActor(actor))
            return;
    }
    a = static_cast<daPly_c *>(actor);
    if (a->mIsVanish != 0) return;
    fl = mdCcAc_c.hitFlags;
    if ((fl & daIbl_HIT_MEGA) != 0) {
        Vector3_16 s;
        u32 r = OnAimedAtWithEgg();
        mPos.y += r;
        s.x = 0; s.y = 0; s.z = 0;
        KillByInvincibleChar(s, *a, 0);
        mWithMeshClsn.ClearGroundFlag();
        return;
    }
    if ((fl & daIbl_HIT_ATTACK) != 0) {
        if (a->param1 == PLAYER_CHAR_WARIO) {
            Particle::System::NewSimple(daIbl_PTCL_BREAK, mPos.x, mPos.y, mPos.z);
            PoofDust();
            MarkForDestruction();
            PlayBank3SoundAtPosition(daIbl_SND_BREAK, &mCamSpacePos);
            return;
        }
        Sound::PlayBank0(daIbl_SND_HIT_NOT_BROKEN, mCamSpacePos);
        return;
    }
    {
        Vector3 v;
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        a->Hurt(v, 2, FX32_CONST(12), 1, 0, 1); /* second argument: hurt strength, above 1 plays the damage voice */
    }
}

/* The wall and floor probe. mHitWall is cleared, the collision object is
   updated (sublevel 0x19 runs dBgCh_Actr_UpdateContinuousNoLava_Veneer, every other sublevel
   UpdateDiscreteNoLava2Veneer; both unidentified), and mHitWall is set when the ball touches
   a wall and the angle between the ball's heading mPrevAngle.y and the wall
   normal's angle exceeds a quarter turn (0x4000), i.e. it is heading into
   the wall. On the ground it copies the floor normal to mFloorNormal and,
   unless it hit a wall, puts X and Z back to last frame's position and, when
   the floor normal's Y is non-zero, sets mSpeed.y to -(slope + 8
   units/frame), where slope = (n.x * vel.x + n.z * vel.z) / n.y, so the ball
   keeps to the slope. */
void daIbl_c::UpdateWallAndFloor() {
    mHitWall = 0;
    if (gCurrentSublevel == SUBLEVEL_TIBI_DEKA_T)
        dBgCh_Actr_UpdateContinuousNoLava_Veneer(&mWithMeshClsn);
    else
        mWithMeshClsn.UpdateDiscreteNoLava2Veneer();
    if (mWithMeshClsn.IsOnWall() != 0) {
        mWithMeshClsn.GetWallResult()->surface.CopyNormalTo(mWallNormal);
        short a = cstd::atan2(mWallNormal.x, mWallNormal.z);
        if (GetSubtraction(mPrevAngle.y, a) > DEG(90))
            mHitWall = 1;
    }
    if (mWithMeshClsn.IsOnGround() == 0)
        return;
    mWithMeshClsn.GetFloorResult()->surface.CopyNormalTo(mFloorNormal);
    if (mHitWall != 0) return;
    mPos.x = mPrevPos.x;
    mPos.z = mPrevPos.z;
    if (mFloorNormal.y == 0)
        return;
    int s = FX_MUL(mFloorNormal.x, mSpeed.x) + FX_MUL(mFloorNormal.z, mSpeed.z);
    mSpeed.y = -(FX_Div(s, mFloorNormal.y) + FX32_CONST(8));
}

/* Per-frame model and shadow matrices. The model matrix is the identity with
   its translation set to mPos >> 3 (the ball's position in model units). It
   is copied to the shadow's matrix, whose Y translation is then replaced with
   (50 units * scale + mPos.y) >> 3 -- 50 units times the draw scale above the
   ball's position -- and the drop shadow is cast with radius 200 units * scale,
   depth 90 units * scale on the ground (0x32 + 0x28) or 450 units * scale in
   the air (0x32 + 0x190), and opacity 0xf. "Scale" is mDrawScale.x, 0x1000
   being 1.0. */
void daIbl_c::UpdateModelMatrix() {
    mModel.mat4x3 = IDENTITY_MATRIX4X3;
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
    mShadowMtx = mModel.mat4x3;
    int k = IBL_SHADOW_OFFSET;
    mShadowMtx.t.y = (mDrawScale.x * k + mPos.y) >> 3;
    if (mWithMeshClsn.IsOnGround() != 0)
        k += IBL_SHADOW_DEPTH_GROUND;
    else
        k += IBL_SHADOW_DEPTH_AIR;
    DropShadowRadHeight(mShadowModel, mShadowMtx, mDrawScale.x * IBL_SHADOW_RADIUS, k * mDrawScale.x, IBL_SHADOW_ALPHA);
}

/* Path-node advance. mNextNodePos is the node the ball is heading for and
 * mPrevNodePos the one it last passed. Stores the atan2 heading to the node
 * in mHeadingToNode, then takes a 3-axis sign-dot of (node-prev) vs
 * (node-pos). If the actor is not still approaching the node (dot <= 0),
 * copy node->prev, advance path index (wrap), fetch next node.
 * Returns -1 when the index wrapped to 0, else 1; 0 if still approaching.
 *
 * Codegen notes (mwccarm 1.2/sp2p3):
 *  - Long-lived values use 6q variable-identity mapping so birth-order colors
 *    match the ROM (A holds C8, B holds C7, C8 holds C6, ...).
 *  - Sign result s8/s6 names are swapped vs the values they hold so free-reg
 *    dest colors land on r1/r3 like the ROM; mul uses those names accordingly.
 */
int daIbl_c::AdvancePath() {
    int px = mNextNodePos.x;
    int ax = mPos.x;
    int prevx = mPrevNodePos.x;
    /* name A  = node.x - prev.x  (C8)  -- high-priority web -> r8 */
    int A = px - prevx;
    int pz = mNextNodePos.z;
    int az = mPos.z;
    int prevz = mPrevNodePos.z;
    int py = mNextNodePos.y;
    int prevy = mPrevNodePos.y;
    /* name B  = node.y - prev.y  (C7) */
    int B = py - prevy;
    /* name C8 = node.z - prev.z  (C6) */
    int C8 = pz - prevz;
    int ay = mPos.y;
    /* name C7 = node.y - pos.y   (Csl) */
    int C7 = py - ay;
    /* name C6 = node.x - pos.x   (true A) */
    int C6 = px - ax;
    /* name Csl= node.z - pos.z   (true B) */
    int Csl = pz - az;
    int sA, sB, s8, s7, s6, ssl;
    int dot;

    mHeadingToNode = cstd::atan2(C6, Csl);

    /* s6/s8 dest names swapped vs the values they store (free-reg coloring). */
    if (A != 0) {
        if (A < 0)
            s6 = -1;
        else
            s6 = 1;
    } else {
        s6 = 0;
    }
    if (B != 0) {
        if (B < 0)
            s7 = -1;
        else
            s7 = 1;
    } else {
        s7 = 0;
    }
    if (C8 != 0) {
        if (C8 < 0)
            s8 = -1;
        else
            s8 = 1;
    } else {
        s8 = 0;
    }
    if (C6 != 0) {
        if (C6 < 0)
            sA = -1;
        else
            sA = 1;
    } else {
        sA = 0;
    }
    if (C7 != 0) {
        if (C7 < 0)
            ssl = -1;
        else
            ssl = 1;
    } else {
        ssl = 0;
    }
    if (Csl != 0) {
        if (Csl < 0)
            sB = -1;
        else
            sB = 1;
    } else {
        sB = 0;
    }

    /* s6=sign(C8), s8=sign(C6) after the dest-name swap above */
    dot = s6 * sA + s7 * ssl + s8 * sB;
    if (dot <= 0) {
        int v = mNextNodePos.x;
        mPrevNodePos.x = v;
        v = mNextNodePos.y;
        mPrevNodePos.y = v;
        v = mNextNodePos.z;
        mPrevNodePos.z = v;
        mPathNodeIndex++;
        if (mPathNodeIndex >= mNumPathNodes) {
            mPathNodeIndex = 0;
        }
        mPathPtr.GetNode(mNextNodePos, mPathNodeIndex);
        return (mPathNodeIndex == 0) ? -1 : 1;
    }
    return 0;
}

/* Kinds 2 and 4, the path followers. First the knock-away death that
 * KillByInvincibleChar starts: UpdateKillByWallOrGround steps it (0 = not dying, 1 = still spinning, 2 = it just ended; with
 * the flags 3 passed here it also spawns the coin and calls
 * KillAndTrackInDeathTable itself before returning 2) and, on 2, the ball
 * puffs (a Particle) and plays the break sound. Then the contact check, and with mDeathState 8 the handler
 * is done. Otherwise AdvancePath advances along the path and the
 * heading mPrevAngle.y turns toward mHeadingToNode by at most 0x800 (11.25
 * degrees) a frame. When the path index wraps (-1) the ball becomes kind 3
 * and, if it is on the ground, has its vertical speed zeroed and is lifted 15
 * units (so it falls again); otherwise it runs the probe. If the path index
 * did not wrap it probes, then: a wall newly hit reflects the heading
 * and restarts the roll sound; on the ground a touch-down plays the landing
 * sound and dust and bounces it up at half the impact speed when it fell
 * faster than 20 units/frame, while a roll plays the rolling sound; and
 * horizontal speed is capped at 0x23000 (35 units/frame) -- below the cap, kind
 * 4 ramps toward it by 0x400 (0.25 units/frame) a frame, and kind 2 adds
 * the floor normal's X and Z to its velocity. Last comes the collision
 * update. */
void daIbl_c::PathBehavior() {
    int r;
    int vy;

    MakeVanishLuigiWork(mdCcAc_c);
    r = this->UpdateKillByWallOrGround(&mWithMeshClsn, &mModel, IBL_KILL_MODE);
    if (r != 0) {
        if (r != IBL_KILL_RESULT_BREAK)
            return;
        Particle::System::NewSimple(daIbl_PTCL_BREAK, mPos.x, mPos.y, mPos.z);
        PlayBank3SoundAtPosition(daIbl_SND_BREAK, &mCamSpacePos);
        return;
    }

    CheckContact();
    if (mDeathState == daIbl_DEATH_KNOCKED)
        return;

    r = AdvancePath();
    ApproachLinear(mPrevAngle.y, mHeadingToNode, DEG(11.25));

    if (r == -1) {
        mVariant = daIbl_KIND_ROLL_OFF;
        /* mVariant was just set to 3, so the != 4 test cannot fail here. */
        if (mVariant != daIbl_KIND_PATH_RAMP && mWithMeshClsn.IsOnGround() != 0) {
            mSpeed.y = 0;
            mPos.y += FX32_CONST(15);
        } else {
            UpdateWallAndFloor();
        }
    } else {
        int had = (mHitWall != 0);
        vy = mSpeed.y;
        UpdateWallAndFloor();
        if (mHitWall != 0 && had == 0) {
            mPrevAngle.y = ReflectAngle(mWallNormal.x, mWallNormal.z, mPrevAngle.y);
            mRollSoundHandle = 0;
        } else if (mWithMeshClsn.IsOnGround() != 0) {
            if (mWithMeshClsn.JustHitGround() != 0) {
                PlayBank3SoundAtPosition(daIbl_SND_LAND, &mCamSpacePos);
                LandingDust(1);
                if (vy < -FX32_CONST(20))
                    mSpeed.y = (int)(-vy + ((u32)-vy >> 31)) >> 1;
                mRollSoundHandle = 0;
            } else {
                mRollSoundHandle =
                    Sound::PlayLong(mRollSoundHandle, NCS_SEQARC_SCENE, daIbl_SND_ROLL, mCamSpacePos, 0);
            }
            if (mHorzSpeed >= FX32_CONST(35)) {
                mHorzSpeed = FX32_CONST(35);
            } else if (mVariant == daIbl_KIND_PATH_RAMP) {
                ApproachLinear(mHorzSpeed, FX32_CONST(35), FX32_CONST(0.25));
            } else {
                mSpeed.x += mFloorNormal.x;
                mSpeed.z += mFloorNormal.z;
                mHorzSpeed = Vec3_HorzLen(&mSpeed);
            }
        }
    }

    UpdatePos(0);
    UpdateModelMatrix();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
}

/* Kind 3, the ball that has left its path. After the knock-away death step
   (see PathBehavior) and the contact check, it breaks up in a triple
   poof when it is below the kill height mKillY or the probe says it hit a
   wall. Otherwise, on the ground it adds three times the floor normal's X and Z
   to its velocity (so it rolls downhill), points its heading along that
   velocity, and on touch-down plays the landing sound and dust and, when the
   vertical speed the probe just left (-(slope + 8 units/frame)) is below
   -8 units/frame, replaces it with 1.5 times its magnitude; in a roll it
   plays the rolling sound. Vertical speed falls by gravity down
   to the terminal velocity, then the position updates from speed alone. */
void daIbl_c::RollOffBehavior() {
    int r;

    MakeVanishLuigiWork(mdCcAc_c);
    r = this->UpdateKillByWallOrGround(&mWithMeshClsn, &mModel, IBL_KILL_MODE);
    if (r != 0) {
        if (r != IBL_KILL_RESULT_BREAK)
            return;

        Particle::System::NewSimple(daIbl_PTCL_BREAK, mPos.x, mPos.y, mPos.z);
        PlayBank3SoundAtPosition(daIbl_SND_BREAK, &mCamSpacePos);
        return;
    }

    CheckContact();
    UpdateWallAndFloor();

    if (mPos.y < mKillY || mHitWall != 0) {
        Particle::System::NewSimple(daIbl_PTCL_BREAK, mPos);
        PlayBank3SoundAtPosition(daIbl_SND_BREAK, &mCamSpacePos);
        TriplePoofDust();
        MarkForDestruction();
        return;
    }

    if (mWithMeshClsn.IsOnGround()) {
        mSpeed.x += mFloorNormal.x * IBL_SLOPE_PUSH;
        mSpeed.z += mFloorNormal.z * IBL_SLOPE_PUSH;
        mHorzSpeed = Vec3_HorzLen(&mSpeed);

        mPrevAngle.y = cstd::atan2(mSpeed.x, mSpeed.z);

        if (mWithMeshClsn.JustHitGround()) {
            PlayBank3SoundAtPosition(daIbl_SND_LAND, &mCamSpacePos);
            LandingDust(1);

            if (mSpeed.y < -FX32_CONST(8))
                mSpeed.y = mSpeed.y * -3 / 2 /* a rebound keeps 3/2 of the fall speed, reversed */;
        } else {
            mRollSoundHandle =
                Sound::PlayLong(mRollSoundHandle, NCS_SEQARC_SCENE, daIbl_SND_ROLL, mCamSpacePos, 0);
        }
    }

    {
        int v;
        int lim;

        v = mSpeed.y + mVertAccel;
        lim = mTerminalVelocity;
        if (v >= lim)
            lim = v;
        mSpeed.y = lim;
    }

    UpdatePosWithOnlySpeed(0);
    UpdateModelMatrix();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
}

void daIbl_c::FreeRollBehavior() {
    int r;
    MakeVanishLuigiWork(mdCcAc_c);
    r = this->UpdateKillByWallOrGround(&mWithMeshClsn, &mModel, IBL_KILL_MODE);
    if (r != 0) {
        if (r != IBL_KILL_RESULT_BREAK)
            return;
        Particle::System::NewSimple(daIbl_PTCL_BREAK, mPos.x, mPos.y, mPos.z);
        PlayBank3SoundAtPosition(daIbl_SND_BREAK, &mCamSpacePos);
        return;
    }

    CheckContact();
    if (mDeathState == daIbl_DEATH_KNOCKED)
        return;
    UpdateWallAndFloor();

    if (mHitWall != 0) {
        mPrevAngle.y = ReflectAngle(mWallNormal.x, mWallNormal.z, mPrevAngle.y);
        mSpeed.x = FX_MUL(mHorzSpeed, FX_SinIdx((u16)mPrevAngle.y >> 4));
        mSpeed.z = FX_MUL(mHorzSpeed, FX_CosIdx((u16)mPrevAngle.y >> 4));
        mSpeed.x -= mWallNormal.x * IBL_SLOPE_PUSH;
        mSpeed.z -= mWallNormal.z * IBL_SLOPE_PUSH;
        mHorzSpeed = Vec3_HorzLen(&mSpeed);
    } else if (mWithMeshClsn.IsOnGround()) {
        mSpeed.x += mFloorNormal.x * IBL_SLOPE_PUSH;
        mSpeed.z += mFloorNormal.z * IBL_SLOPE_PUSH;
        mHorzSpeed = Vec3_HorzLen(&mSpeed);
        if (mFloorNormal.y == FX32_ONE && mHorzSpeed > FX32_CONST(28)) {
            mHorzSpeed = FX32_CONST(28);
            mPrevAngle.y = cstd::atan2(mSpeed.x, mSpeed.z);
            UpdatePosWithHorzSpeedAndAng();
        }

        if (mWithMeshClsn.JustHitGround()) {
            PlayBank3SoundAtPosition(daIbl_SND_LAND, &mCamSpacePos);
            LandingDust(1);
        } else {
            mRollSoundHandle =
                Sound::PlayLong(mRollSoundHandle, NCS_SEQARC_SCENE, daIbl_SND_ROLL, mCamSpacePos, 0);
        }
    }

    {
        int nv = mSpeed.y + mVertAccel;
        int lim = mTerminalVelocity;
        if (nv >= lim)
            lim = nv;
        mSpeed.y = lim;
    }
    UpdatePosWithOnlySpeed(0);
    UpdateModelMatrix();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
}

/* Kind 0, the spawner. mStateTimer is its countdown. When it is zero, and the
   spawner has fewer than 3 balls out in sublevel 6 or 6 elsewhere
   (mLiveBalls), it looks at the closest player: unless the ball it would
   spawn is kind 4 (see below), the player must be more than 40 units below it
   (0x28000), and the horizontal distance to the player must lie within
   mMinSpawnDist..mMaxSpawnDist. In sublevel 0x16 a player lower than -2500
   units stops it. Passing all that reloads mStateTimer (with 0x3f in sublevel
   0x16, 0x7f otherwise) and spawns another IRONBALL (actor 220) at its own
   position with its own param1, area ID and angles. param1 was shifted down by
   four in InitResources, so what the new ball takes as its kind (the low
   nibble) is the spawner's second nibble, and (param1 & 0xf) != 4 is the test
   for "the spawned ball is not kind 4". The new ball stores the spawner in
   mDispenser, and mLiveBalls counts it. */
void daIbl_c::SpawnerBehavior() {
    Vector3 pos;
    daPly_c *pl;
    u32 r1;

    if (mStateTimer != 0) {
        mStateTimer--;
        return;
    }

    if (gCurrentSublevel == SUBLEVEL_BOMBHEI_MAP)
        r1 = IBL_MAX_BALLS_BOMBHEI;
    else
        r1 = IBL_MAX_BALLS;
    if (mLiveBalls >= r1)
        return;

    pl = ClosestPlayer();
    if (pl == 0) return;

    {
        /* dActor_c still declares these as separate s32 subobjects at
           0x5c/0x60/0x64. Read them through the whole daPly_c representation;
           this creates neither a vector view nor an array over those fields.
           Direct named loads lose the shared address under 2004/b56. */
        const unsigned char *coords = reinterpret_cast<const unsigned char *>(pl) + IBL_PLAYER_POS_OFFSET;
        pos.x = *reinterpret_cast<const s32 *>(coords);
        pos.y = *reinterpret_cast<const s32 *>(coords + 4 /* y */);
        pos.z = *reinterpret_cast<const s32 *>(coords + 8 /* z */);
    }

    if ((param1 & IBL_PARAM_MASK) != daIbl_KIND_PATH_RAMP) {
        if (pos.y >= mPos.y - FX32_CONST(40))
            return;
    }

    {
        int d = Vec3_HorzDist(&mPos, &pos);
        if (d < mMinSpawnDist) return;
        if (d > mMaxSpawnDist) return;
    }

    if (gCurrentSublevel == SUBLEVEL_HIGH_MT) {
        if (pos.y < -FX32_CONST(2500))
            return;
        mStateTimer = IBL_SPAWN_DELAY_SHORT;
    } else {
        mStateTimer = IBL_SPAWN_DELAY;
    }

    {
        daIbl_c *a;
        int cc = mAreaId;
        a = (daIbl_c *)dActor_c::Spawn(daIbl_ACTOR_IRONBALL, param1, mPos, &mPrevAngle, cc, -1);
        if (a == 0) return;
        {
            mLiveBalls++;
        }
        a->mDispenser = this;
    }
}

/* Gives a spawner's slot back: a ball made by a spawner holds it in
   mDispenser, and its count of balls out drops by one. Then the model file
   reference is released. */
int daIbl_c::CleanupResources()
{
    daIbl_c *dispenser = mDispenser;

    if (dispenser != 0) {
        (dispenser->mLiveBalls)--;
    }

    gIronBallModelFile.Release();
    return 1;
}

/* Draws the model with mDrawScale, except kind 0, the spawner, which has
   nothing to draw. */
int daIbl_c::Render()
{
    unsigned char b = mVariant;
    if (b) {
        mModel.Render(&mDrawScale);
    }
    return 1;
}

/* Calls the pointer-to-member handler for this ball's kind from the table at
   gIblKindHandlers, on this actor. */
int daIbl_c::Behavior()
{
    (this->*gIblKindHandlers[mVariant])();
    return 1;
}

/* InitResources shifts param1 down in place with a read through this
   accessor. A plain `param1 = param1 >> 4` value-numbers both sides together
   and emits an extra `add r1, r4, #8` at +0x60 (0x390, 186/228 words
   differ); the cartridge keeps the folded `ldr/lsr/str` (0x38c). Same lever
   as daDoor_c::GetParam1. */
inline u32 daIbl_c::GetParam1() const {
    return param1;
}

/* Loads the model and shadow, sets gravity (-4 units/frame^2, mVertAccel
   -0x4000) and terminal velocity (-70 units/frame, -0x46000), picks the kind
   from param1's low nibble and sets up that kind. Distances and speeds below
   are in units (0x1000 = 1). The sublevel tests read gCurrentSublevel (a signed
   byte): 6, 0x16, 0x18 and 0x19 are the sublevels this class has special
   numbers for. */
int daIbl_c::InitResources()
{
    int kind;
    int d;

    mModel.SetFile(dExtSimpleModel_c::LoadFile(gIronBallModelFile), 1, -1);
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mVertAccel = -FX32_CONST(4);
    mTerminalVelocity = -FX32_CONST(70);
    mVariant = param1 & IBL_PARAM_MASK;
    /* The spawn word is packed: low nibble was the variant (read above), the
     * rest shifts down in place here. */
    param1 = GetParam1() >> 4;
    kind = mVariant;

    /* Kinds 2 and 4: the path followers. The path ID is the next nibble of
       param1. mPrevNodePos is set to where the ball spawned and mNextNodePos to
       the path's node 0 (node 1 when the ball is already standing on node 0),
       the node it heads for first. */
    if (kind == daIbl_KIND_PATH_SLOPE || kind == daIbl_KIND_PATH_RAMP) {
        mPathPtr.FromID(param1 & IBL_PARAM_MASK);
        mNumPathNodes = mPathPtr.NumNodes();
        mPathNodeIndex = 0;
        mPrevNodePos.x = mPos.x;
        mPrevNodePos.y = mPos.y;
        mPrevNodePos.z = mPos.z;
        mPathPtr.GetNode(mNextNodePos, mPathNodeIndex);
        if (Vec3_Equal(&mPos, &mNextNodePos)) {
            mPathNodeIndex += 1;
            mPathPtr.GetNode(mNextNodePos, mPathNodeIndex);
        }
        AdvancePath();
        mPrevAngle.y = mHeadingToNode;
        mKillY = gLevelMinY;
        d = gCurrentSublevel;
        /* Sublevel 0x19 is the half-size ball: speed 10 units/frame, scale
           0.5 (0x800), collider radius and height 30 units. */
        if (d == SUBLEVEL_TIBI_DEKA_T) {
            mHorzSpeed = FX32_CONST(10);
            mDrawScale.x = FX32_CONST(0.5);
            mDrawScale.y = FX32_CONST(0.5);
            mDrawScale.z = FX32_CONST(0.5);
            mdCcAc_c.Init(this, FX32_CONST(30), FX32_CONST(30), DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK);
            mWithMeshClsn.Init(this, FX32_CONST(30), FX32_CONST(30), 0, 0);
            mKillY = -0x640000;        /* -1600 units */
        } else {
            mDrawScale.x = FX32_ONE;
            mDrawScale.y = FX32_ONE;
            mDrawScale.z = FX32_ONE;
            mdCcAc_c.Init(this, FX32_CONST(100), FX32_CONST(100), DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK);
            mWithMeshClsn.Init(this, FX32_CONST(100), FX32_CONST(100), 0, 0);
            /* Full size: scale 1.0, collider radius and height 100 units.
               Speed per frame: 25 units in sublevel 0x18, 20 in 6, else 10. */
            d = gCurrentSublevel;
            if (d == SUBLEVEL_TIBI_DEKA_D) {
                mHorzSpeed = FX32_CONST(25);
                mKillY = 0xfec78000;       /* -5000 units */
            } else if (d == SUBLEVEL_HIGH_MT) {
                mHorzSpeed = FX32_CONST(10);
                mKillY = 0xff63c000;       /* -2500 units */
            } else {
                if (d == SUBLEVEL_BOMBHEI_MAP)
                    mHorzSpeed = FX32_CONST(20);
                else
                    mHorzSpeed = FX32_CONST(10);
            }
        }
        UpdatePos(0);
        mWithMeshClsn.SetLimMovFlag();
    } else if (kind == daIbl_KIND_FREE_ROLL) {
        /* Kind 1, the free roller: no path. mFlags |= 1 clip-tests the ball,
           so its Behavior is skipped while it is off screen. */
        mFlags |= MFLAG_CLIP_BEHAVIOR;
        mDrawScale.x = FX32_ONE;
        mDrawScale.y = FX32_ONE;
        mDrawScale.z = FX32_ONE;
        mdCcAc_c.Init(this, FX32_CONST(100), FX32_CONST(100), DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK);
        mWithMeshClsn.Init(this, FX32_CONST(100), FX32_CONST(100), 0, 0);
        mWithMeshClsn.SetLimMovFlag();
    } else if (kind == daIbl_KIND_SPAWNER) {
        /* Kind 0, the spawner: only picks the distance band, in units.
           Sublevel 0x19: 512 to 6000. Otherwise the minimum is 1024 and the
           maximum 7000 in sublevels 0x18 and 0x16, 4600 in 6, 6500
           elsewhere. */
        d = gCurrentSublevel;
        if (d == SUBLEVEL_TIBI_DEKA_T) {
            mMinSpawnDist = FX32_CONST(512);
            mMaxSpawnDist = FX32_CONST(6000);
        } else {
            mMinSpawnDist = FX32_CONST(1024);
            if (d == SUBLEVEL_TIBI_DEKA_D)
                mMaxSpawnDist = FX32_CONST(7000);
            else if (d == SUBLEVEL_BOMBHEI_MAP)
                mMaxSpawnDist = FX32_CONST(4600);
            else if (d == SUBLEVEL_HIGH_MT)
                mMaxSpawnDist = FX32_CONST(7000);
            else
                mMaxSpawnDist = FX32_CONST(6500);
        }
    }

    mStateTimer = 0;
    mCoinType = ENEMY_COIN_NONE; /* a dEnemyBase_c byte; nothing in this file reads it */
    mRollSoundHandle = 0;
    mDispenser = 0;
    mLiveBalls = 0;
    return 1;
}

/* return new constructs the ball and its members. */
daIbl_c *daIbl_c_classInit(void) {
    return new daIbl_c;
}

/* The actor profile, in SpawnInfo's layout (include/SpawnInfo.h). The
 * retail values are unchanged. */
SpawnInfo<daIbl_c> g_profile_IRONBALL = {
    daIbl_c_classInit, /* classInit */
    0x00dc,            /* behaviorPriority: the IRONBALL registry id */
    0x0045,            /* renderPriority */
    2,                 /* actorFlags */
    0x64000,           /* clipOffsetY */
    0x7d0000,          /* clipRadius */
    0x01800000,        /* clipDistance */
    0x01800000         /* farDistance */
};
