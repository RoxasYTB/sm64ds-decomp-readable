#include "engine/particle/particle_engine.h"

#define PA_EMITTERS_PER_LEVEL   0x40
#define PA_NUM_BUCKETS          16
#define PA_BUCKET_MASK          0xf
#define PA_SYSTEM_FLAG_4000     0x4000
#define PA_FIXED_POLYGON_ID     5

bool dPa_c::level_c::emitter_c::entry(u32 id, u32 nameId, Vector3 &position,
                                      const Vector3_16f *direction, callback_c *callback) {
    Particle::SystemDefinition::Data &data = *gParticleControl->mManager->mDefinitions[nameId].data;
    data.flags &= ~PA_SYSTEM_FLAG_4000;
    mEmitter = gParticleControl->mManager->AddSystem(nameId, position);
    if (mEmitter == 0)
        return false;
    if (nameId == 0x52 || nameId == 0x50) {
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
