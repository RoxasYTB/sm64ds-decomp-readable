//cpp
/* dBgCh -- the collision-query root (ROM RTTI _ZTS5dBgCh). Owns the
 * contiguous .text run, ending where
 * d_bg_ch_actr.cpp begins. The lifecycle group is defined first: D2, D0, D1,
 * then C2 at the tail (C1 has no ROM counterpart and is deadstripped);
 * plain members follow in reverse ROM order, so the earliest (IsOwnedBy)
 * lands last.
 */

#include "dBgCh.h"
#include "dActor_c.h"

dBgCh::dBgCh()
{
    mDetectFlags = BGCH_DETECT_ENABLED;
    mOwner = 0;
    mOwnerUniqueID = -1;
}

dBgCh::~dBgCh()
{
}

void dBgCh::StopDetectingOrdinary()
{
    mDetectFlags &= ~BGCH_DETECT_ENABLED;
}

int dBgCh::IsDetectingOrdinary() const {
    return mDetectFlags & BGCH_DETECT_ENABLED;
}

void dBgCh::StartDetectingWater()
{
    mDetectFlags |= BGCH_DETECT_WATER;
}

void dBgCh::StopDetectingWater()
{
    mDetectFlags &= ~BGCH_DETECT_WATER;
}

int dBgCh::IsDetectingWater() const {
    return mDetectFlags & BGCH_DETECT_WATER;
}

void dBgCh::EnableCameraMode() {
    mDetectFlags |= BGCH_DETECT_CAMERA_MODE;
}

int dBgCh::IsCameraMode() const {
    return mDetectFlags & BGCH_DETECT_CAMERA_MODE;
}

void dBgCh::StartDetectingToxic()
{
    mDetectFlags |= BGCH_DETECT_TOXIC;
}

int dBgCh::IsDetectingToxic() const {
    return mDetectFlags & BGCH_DETECT_TOXIC;
}

void dBgCh::StartIgnoringVanishSurfaces() {
    mDetectFlags |= BGCH_IGNORE_VANISH;
}

void dBgCh::StopIgnoringVanishSurfaces() {
    mDetectFlags &= ~BGCH_IGNORE_VANISH;
}

int dBgCh::IsIgnoringVanishSurfaces() const {
    return mDetectFlags & BGCH_IGNORE_VANISH;
}

void dBgCh::StartIgnoringType14Walls() {
    mDetectFlags |= BGCH_IGNORE_TYPE14_WALLS;
}

void dBgCh::StopIgnoringType14Walls() {
    mDetectFlags &= ~BGCH_IGNORE_TYPE14_WALLS;
}

int dBgCh::IsIgnoringType14Walls() const {
    return mDetectFlags & BGCH_IGNORE_TYPE14_WALLS;
}

void dBgCh::SetActor(dActor_c *actor) {
    if (!actor) {
        mOwner = 0;
        mOwnerUniqueID = -1;
    } else {
        mOwner = actor;
        mOwnerUniqueID = actor->uniqueID;
    }
}

dBgCh &dBgCh::operator=(const dBgCh &other) {
    mDetectFlags = other.mDetectFlags;
    mOwnerUniqueID = other.mOwnerUniqueID;
    mOwner = other.mOwner;
    return *this;
}

bool dBgCh::IsOwnedBy(dActor_c *actor) const {
    if (actor == 0 || mOwner == 0)
        return false;
    u32 uniqueID = actor->uniqueID;
    if (mOwner == actor && mOwnerUniqueID == uniqueID)
        return true;
    return false;
}
