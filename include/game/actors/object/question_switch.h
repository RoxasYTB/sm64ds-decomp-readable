#ifndef DAOBJHATENASWITCH_C_H
#define DAOBJHATENASWITCH_C_H

#include "engine/model/model_animated.h"
#include "game/actor/terrain_actor.h"
#include "engine/collision/terrain_mesh_moving.h"

struct daPly_c;

struct daObjHatenaSwitch_c : dBgActor_c {
    dBgW_KcMbg *mActiveMeshCollider;
    dBgW_KcMbg mStaticMeshCollider;
    dBgW_KcMbg mMovingMeshCollider;
    dExtAnmModel_c mAnmModel;
    u8 mPressTimer;
    u8 pad_719[0x1];
    u8 mPressedThisFrame;
    u8 mTalking;
    u16 mSoundDelay;
    daPly_c *mTalkingPlayer;

    virtual ~daObjHatenaSwitch_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnGroundPounded(dActor_c &other);

private:

    s32 UpdateClsnState();
    void UpdateClsnTransform();
    void UpdateModelTransform();
    void HandleClsn(dActor_c &other);
    static void AfterClsnCallback(
        dBgW *collider, dActor_c *owner, dActor_c *other);
};

typedef char daObjHatenaSwitch_c_size_must_be_0x724[
    sizeof(daObjHatenaSwitch_c) == 0x724 ? 1 : -1];

#endif
