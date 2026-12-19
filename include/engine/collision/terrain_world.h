#ifndef DBGW_H
#define DBGW_H

#define NUM_MESH_COLLIDERS          24
#define BGW_CLIP_RADIUS_FROM_OWNER  (-0x1000)
#define BGW_HIT_FLOOR 0x1
#define BGW_HIT_WALL  0x2
#define BGW_HIT_UNDER 0x4

#include "base_types.h"

struct dActor_c;
struct dBgPi;
struct dBgCh_Gnd;
struct dBgCh_Lin;
struct dBgCh_SphCrr;
struct SurfaceInfo;

#ifndef VECTOR3_16_DEFINED
#define VECTOR3_16_DEFINED
struct Vector3_16 { s16 x, y, z; };
#endif

#include "engine/heap/memory_api.h"

struct dBgW;

typedef void (*BeforeClsnCallback)(dBgW &self, dActor_c *actor, dBgPi &res, Vector3 &pos,
                                   Vector3_16 *motionAng, Vector3_16 *ang);

typedef void (*StoodOnCallback)(dBgW *, dActor_c *, dActor_c *);

struct dBgW {
    dActor_c *owner;
    s32 ownerUniqueID;

    fx32 clipRadius;
    fx32 clipOffsetY;
    u8 slotIdx;
    u8 pad_15[3];
    BeforeClsnCallback beforeClsnCallback;

    StoodOnCallback stoodOnCallback;

    virtual ~dBgW();
    virtual void Virtual08();
    virtual void GetSurfaceInfo(s16 triID, SurfaceInfo &res) = 0;
    virtual void GetNormal(s16 triID, Vector3 &res) = 0;
    virtual void GetTriangleOrigin(s16 triID, Vector3 &res) = 0;
    virtual int DetectClsn(dBgCh_Gnd &ray);
    virtual int DetectClsn(dBgCh_Lin &ray);
    virtual int DetectClsn(dBgCh_SphCrr &sphere);
    virtual void BeforeClsn(dBgPi &res, dActor_c *actor, Vector3 &pos,
                            Vector3_16 *motionAng, Vector3_16 *ang);
    virtual int TransformPos(const Vector3 &pos, Vector3 &res);
    virtual s16 GetAngularVelY();
    virtual void GetVelocity(Vector3 &res);

    dBgW();

    int Enable(dActor_c *actor);
    int Disable();
    int IsEnabled();

    void Reset();
    void SetActor(dActor_c *);
    dActor_c *GetActor() const;
    s32 GetActorUniqueID() const;
    int GetSlotIndex() const;
    void SetSlotIndex(int);
    void ClearSlotIndex();
    void SetClipRadius(fx32);
    fx32 GetClipRadius() const;
    void SetClipOffsetY(fx32);
    fx32 GetClipOffsetY() const;
    void SetBeforeClsnCallback(BeforeClsnCallback);
    BeforeClsnCallback GetBeforeClsnCallback() const;
    void SetStoodOnCallback(StoodOnCallback);
    StoodOnCallback GetStoodOnCallback() const;

    static void UpdatePosAndAngs(dBgW &clsn, dActor_c *clsnActor,
                                 dBgPi &res, Vector3 &pos,
                                 Vector3_16 *motionAng, Vector3_16 *ang);
    static void UpdatePosWithVelocity(dBgW &clsn, dActor_c *clsnActor,
                                      dBgPi &res, Vector3 &pos,
                                      Vector3_16 *motionAng, Vector3_16 *ang);
    static void UpdatePosWithTransform(dBgW &clsn, dActor_c *clsnActor,
                                       dBgPi &res, Vector3 &pos,
                                       Vector3_16 *motionAng, Vector3_16 *ang);
    static void UpdateAngsWithAngularVelY(dBgW &clsn, dActor_c *clsnActor,
                                          dBgPi &res, Vector3 &pos,
                                          Vector3_16 *motionAng, Vector3_16 *ang);
};

extern "C" dBgW *gActiveMeshColliders[];

typedef char dBgW_size_must_be_0x20[sizeof(dBgW) == 0x20 ? 1 : -1];

#endif
