//cpp
/* dPa_c::level_c.
 *
 * The level-emitter registry: 64 emitter_c slots chained in 16 hash
 * buckets by id & 0xf. emitter_c::entry and emitter_c::cleanup set one
 * slot up and tear it down. level_c walks the slots, creates a system and
 * adds it to or cuts it from the table.
 *
 * Names: `dPa_c::level_c` is ROM RTTI (the callback classes are nested in
 * it). The member names follow Twilight Princess's dPa_control_c::level_c,
 * whose routines are this algorithm; see include/dPa_c.h.
 *
 * leftovers:
 * - emitter_c::entry copies mEmitter into a local before writing the
 *   direction. Writing through the member directly DIFFs entry.
 * - execute tests mStatus through IsRequested, an int-returning inline
 *   predicate. A plain if on emitter->mStatus == 1 DIFFs execute.
 * - gParticleControl is the global dPa_c. This TU does not own it.
 */
#include "Particle__System.h"

#define PA_EMITTERS_PER_LEVEL   0x40 /* the entries of level_c::mEmitter */
#define PA_NUM_BUCKETS          16   /* the heads of mTable */
#define PA_BUCKET_MASK          0xf  /* an emitter id picks its bucket with id & this */
#define PA_SYSTEM_FLAG_4000     0x4000 /* particle system definition flag cleared on every entry (no recovered meaning) */
#define PA_FIXED_POLYGON_ID     5    /* the polygon id forced on systems 0x50 and 0x52 when their range allows it */

bool dPa_c::level_c::emitter_c::entry(u32 id, u32 nameId, Vector3 &position,
                                      const Vector3_16f *direction, callback_c *callback) {
    Particle::SystemDefinition::Data &data = *gParticleControl->mManager->mDefinitions[nameId].data;
    data.flags &= ~PA_SYSTEM_FLAG_4000;
    mEmitter = gParticleControl->mManager->AddSystem(nameId, position);
    if (mEmitter == 0)
        return false;
    if (nameId == 0x52 || nameId == 0x50) { // systems 0x50 and 0x52 (names not recovered)
        if (mEmitter->polygonIDs.min <= PA_FIXED_POLYGON_ID && mEmitter->polygonIDs.max >= PA_FIXED_POLYGON_ID)
            mEmitter->polygonIDs.current = PA_FIXED_POLYGON_ID;
    }
    mSavedCallbackValue = data.callbackValue;
    data.callbackValue = 0;
    if (direction != 0) {
        Particle::System *createdSystem = mEmitter;
        createdSystem->direction.x = direction->x;
        createdSystem->direction.y = direction->y;
        createdSystem->direction.z = direction->z;
    }
    if (callback != 0)
        callback->SpawnParticles(*mEmitter);
    mId = id;
    mNameId = nameId;
    mStatus = 1;
    mCallback = callback;
    mPre = 0;
    mNext = 0;
    return true;
}

void dPa_c::level_c::emitter_c::cleanup() {
    Particle::SystemDefinition::Data &data =
        *gParticleControl->mManager->mDefinitions[mNameId].data;
    data.callbackValue = mSavedCallbackValue;
    mEmitter->terminate = 1;
    mId = 0;
}

dPa_c::level_c::level_c() {
    emitter_c *emitter = mEmitter;
    int i;
    do {
        emitter->mId = 0;
        emitter++;
    } while (emitter != &mEmitter[PA_EMITTERS_PER_LEVEL]);
    mLastId = 0;
    mFreeNo = 0;
    for (i = 0; i < PA_NUM_BUCKETS; i++)
        mTable[i] = 0;
}

/* mStatus is 1 while the emitter was requested this frame. */
static inline int IsRequested(const dPa_c::level_c::emitter_c *emitter) {
    return emitter->mStatus == 1;
}

void dPa_c::level_c::execute() {
    emitter_c *emitter = mEmitter;
    int i;
    for (i = 0; i < PA_EMITTERS_PER_LEVEL; i++, emitter++) {
        if (emitter->mId == 0)
            continue;
        if (emitter->mCallback != 0) {
            bool callbackActive = emitter->mStatus == 1;
            if (emitter->mCallback->OnUpdate(*emitter->mEmitter, callbackActive))
                emitter->mStatus = 1;
        }
        if (IsRequested(emitter)) {
            emitter->mStatus = 0;
            continue;
        }
        cutTable(emitter);
        mFreeNo = i;
    }
}

void dPa_c::level_c::cleanup() {
    emitter_c *emitter = mEmitter;
    int i;
    for (i = 0; i < PA_EMITTERS_PER_LEVEL; i++, emitter++) {
        if (emitter->mId != 0) {
            emitter->mStatus = 0;
            cutTable(emitter);
            mFreeNo = i;
        }
    }
}

dPa_c::level_c::emitter_c *dPa_c::level_c::get(u32 id) {
    if (id == 0)
        return 0;
    emitter_c *emitter = mTable[id & PA_BUCKET_MASK];
    while (emitter) {
        if (id == emitter->mId)
            return emitter;
        emitter = emitter->mNext;
    }
    return 0;
}

u32 dPa_c::level_c::entry(u32 nameId, Vector3 &position, const Vector3_16f *direction,
                          callback_c *callback) {
    int i;
    for (i = 0; i < PA_EMITTERS_PER_LEVEL; i++) {
        if (mEmitter[mFreeNo].mId == 0) {
            ++mLastId;
            if (mLastId == 0)
                ++mLastId;
            if (!mEmitter[mFreeNo].entry(mLastId, nameId, position, direction, callback))
                return 0;
            addTable(&mEmitter[mFreeNo]);
            return mLastId;
        }
        mFreeNo = (mFreeNo + 1) % 64;
    }
    return 0;
}

void dPa_c::level_c::addTable(emitter_c *emitter) {
    int index = emitter->mId & PA_BUCKET_MASK;
    emitter_c *head = mTable[index];
    if (head == 0) {
        mTable[index] = emitter;
    } else {
        head->mPre = emitter;
        emitter->mNext = mTable[index];
        mTable[index] = emitter;
    }
}

void dPa_c::level_c::cutTable(emitter_c *emitter) {
    emitter_c *pre = emitter->mPre;
    emitter_c *next = emitter->mNext;
    if (pre == 0)
        mTable[emitter->mId & PA_BUCKET_MASK] = next;
    else
        pre->mNext = next;
    if (next != 0)
        next->mPre = pre;
    emitter->cleanup();
}
