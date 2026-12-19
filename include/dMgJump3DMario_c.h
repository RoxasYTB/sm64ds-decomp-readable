#ifndef DMGJUMP3DMARIO_C_H
#define DMGJUMP3DMARIO_C_H

#include "dExtAnmModel_c.h"
#include "nitro/fx/fx.h"

/* dMgJump3DMario_c -- one of the three Marios in Bounce and Pounce (MG_JUMP)
 * and its sequel (MG_JUMP2), ov006.
 *
 * Both class names and the inheritance edge are carried by ov006 RTTI:
 * dMgJump3DMario_c : dMg3DHeyhoObjAdapter_c. The base is abstract (all three
 * vtable slots null) and this class is its only derived class. The destructor
 * is not virtual, so the key function is the first declared virtual,
 * GetPos, and src/minigames/d_mg_jump3d_mario.cpp emits the vtable.
 *
 * There is no factory: the owning scenes hold `dMgJump3DMario_c mPlayers[3]`
 * (dScMgJump_c +0x506c, dScMgJump2_c +0x500c) and array-construct it. The base
 * ctor fixes the 0x4c split (it builds dExtAnmModel_c at +0x4c next); the array
 * helpers fix sizeof at 0xb8.
 *
 * Field names are proven by this TU's own uses; the virtual names stay
 * address-derived (RTTI proves ownership and slot order, not spelling).
 */

/* mAnchor, mPos and mVel are the game's Vector3. The one cost the swap from
 * VecFx32 was held back for (notes/experiments/jump3d-2711-members-vector3.md)
 * is this TU defining _ZN7Vector3D1Ev, which StateMove's Vector3 local already
 * does; config/tu_manifest.d/ov006/dMgJump3DMario_c.json licenses it as a
 * deadstrip-duplicate. */

struct dMgJump3DMario_c;
typedef void (dMgJump3DMario_c::*Jump3DState)();

struct dMg3DHeyhoObjAdapter_c {
    dMg3DHeyhoObjAdapter_c();
    ~dMg3DHeyhoObjAdapter_c() {}

    virtual void *GetPos() = 0;      /* slot 0 -- returns &mPos */
    virtual void *GetVelocity() = 0; /* slot 1 -- returns &mVel */
    virtual int IsLaunched() = 0;    /* slot 2 -- 0 in StateIdle or StateWindUp, 1 once launched */

    /* The point EnterHold measures mPos against; written by the owning scene, never in this TU. */
    Vector3 mAnchor;        /* 0x04 */
    u16 mCommand;           /* 0x10 -- the scene's command: 1 = hit, 2 = hold; consumed (cleared) by the State* handlers. The one field the base ctor touches */
    u8 pad_012[2];          /* 0x12 */
    Vector3 mPos;           /* 0x14 -- position (20.12); advanced by mVel every update */
    Vector3 mVel;           /* 0x20 -- velocity (20.12) */
    u8 pad_02c[2];          /* 0x2c */
    s16 mAngleY;            /* 0x2e -- facing angle; eased toward the direction of travel */
    u8 pad_030[2];          /* 0x30 */
    s16 mTimer;             /* 0x32 -- state countdown */
    u8 pad_034;             /* 0x34 */
    u8 mVisible;            /* 0x35 -- render gate */
    s16 mScreenX;           /* 0x36 -- projected screen x */
    s16 mScreenY;           /* 0x38 -- projected screen y */
    u8 pad_03a[2];          /* 0x3a */
    Jump3DState mState;     /* 0x3c -- the state handler, installed from the ROM records */
    int mAnimIdx;           /* 0x44 -- selects the anim-file slot (0/1/2) */
    u8 pad_048[4];          /* 0x48 */
};

/* The fifteen State* and Enter* names below are COINED: the cartridge proves each
 * member's address, size, and -- for the nine reached through mState -- which
 * 8-byte record installs it and which member writes that record, but no
 * spelling. `State*` is a handler the object dispatches to through mState;
 * `Enter*` is a member whose measured effect includes installing one:
 *
 * Eight further members keep the address as the method name
 * (UpdateModelMatrix, Draw, Update,
 * StartFallOut, StartRiseOut, StartWindUp,
 * HideAndIdle, LoadResources). The front helpers at the
 * bottom of the TU (Jump3D_SetTuning..Jump3D_InitPool) call them
 * as members. Those names are inferred labels and carry no claim about
 * the original spellings.
 */
struct dMgJump3DMario_c : dMg3DHeyhoObjAdapter_c {
    dMgJump3DMario_c();
    ~dMgJump3DMario_c();

    virtual void *GetPos();      /* slot 0 */
    virtual void *GetVelocity(); /* slot 1 */
    virtual int IsLaunched();    /* slot 2 */

    void UpdateModelMatrix();
    void Draw();
    void Update();
    void StateDamp();
    void EnterDamp();
    void StateHold();
    void EnterHold();
    void StateMove();
    void EnterMove();
    void StateFallOut();
    void StartFallOut();
    void StateRiseOut();
    void StartRiseOut();
    void EnterHit();
    void StateBounce();
    void EnterBounce();
    void StateWindUp();
    void StartWindUp(int timer);
    void StateIdle();
    void HideAndIdle();
    void StateRespawn();
    void EnterRespawn();
    int LoadResources();

    dExtAnmModel_c mAnmModel; /* 0x4c */
    u8 pad_0b0[0x08];     /* 0xb0 -- untouched by every member; proven only by sizeof */
};

typedef char dMg3DHeyhoObjAdapter_c_size_must_be_0x4c[
    sizeof(dMg3DHeyhoObjAdapter_c) == 0x4c ? 1 : -1];
typedef char dMgJump3DMario_c_size_must_be_0xb8[
    sizeof(dMgJump3DMario_c) == 0xb8 ? 1 : -1];

#endif
