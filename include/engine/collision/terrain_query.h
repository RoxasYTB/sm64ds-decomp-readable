#ifndef DBGCH_H
#define DBGCH_H

#define BGCH_DETECT_ENABLED      0x01
#define BGCH_DETECT_WATER        0x02
#define BGCH_DETECT_CAMERA_MODE  0x04
#define BGCH_DETECT_TOXIC        0x08
#define BGCH_IGNORE_VANISH       0x20
#define BGCH_IGNORE_TYPE14_WALLS 0x40

#include "base_types.h"

#include "base_types.h"

#include "engine/heap/memory_api.h"

struct CLPS;
struct dActor_c;

struct dBgCh {
    u8 mDetectFlags;
    u8 pad_005[0x3];
    s32 mOwnerUniqueID;
    dActor_c *mOwner;

    virtual ~dBgCh();

    dBgCh();

    static bool ShouldPassThroughImpl(void *p, const CLPS &clps, const dBgCh &bg, bool flag);

    void SetActor(dActor_c *);

    bool IsOwnedBy(dActor_c *) const;

    dBgCh &operator=(const dBgCh &);

    int IsIgnoringVanishSurfaces() const;
    void StopIgnoringVanishSurfaces();
    void StartIgnoringVanishSurfaces();
    int IsIgnoringType14Walls() const;
    void StopIgnoringType14Walls();
    void StartIgnoringType14Walls();

    int IsDetectingOrdinary() const;
    int IsDetectingWater() const;
    int IsDetectingToxic() const;
    int IsCameraMode() const;
    void EnableCameraMode();
    void StartDetectingToxic();
    void StartDetectingWater();
    void StopDetectingOrdinary();
    void StopDetectingWater();
};

typedef char dBgCh_size_must_be_0x10[sizeof(dBgCh) == 0x10 ? 1 : -1];

#endif
