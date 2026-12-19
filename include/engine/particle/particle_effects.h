#ifndef DPA_C_H
#define DPA_C_H

#include "base_types.h"

namespace Particle {
struct System;
struct Manager;
}
struct Vector3_16f;

struct dPa_c {
    struct level_c {
        class callback_c {
        public:
            virtual void SpawnParticles(Particle::System& system);
            virtual int OnUpdate(Particle::System& system, bool active);
        };

        class simpleCallback_c : public callback_c {
        public:
            s16 value;
            simpleCallback_c();

            virtual void SpawnParticles(Particle::System& system);
            virtual int OnUpdate(Particle::System& system, bool active);
        };

        class scaleCallback_c : public simpleCallback_c {
        public:
            s16 scale;
            s16 velocity;
            u8 timer;
            scaleCallback_c();

            virtual void SpawnParticles(Particle::System& system);
            virtual int OnUpdate(Particle::System& system, bool active);
        };

        class edStarKiraCallback_c : public simpleCallback_c {
        public:
            struct trackingRecordStorage_c {
                u32 words[3];
            };

            trackingRecordStorage_c trackingRecords[0x40];
            s32 mDefinitionCallbackParam;
            s16 mSystemCallbackParam;

            edStarKiraCallback_c();

            virtual void SpawnParticles(Particle::System& system);
            virtual int OnUpdate(Particle::System& system, bool active);
        };

        class checkYoganCallback_c : public simpleCallback_c {
        public:
            virtual void SpawnParticles(Particle::System& system);
            virtual int OnUpdate(Particle::System& system, bool active);
        };

        class fitWaterSimpleCallback_c : public simpleCallback_c {
        public:
            virtual int OnUpdate(Particle::System& system, bool active);
        };

        class fitWaterCallback_c : public callback_c {
        public:
            s32 waterOffset;

            fitWaterCallback_c() : waterOffset(0x3000) {}

            virtual int OnUpdate(Particle::System& system, bool active);
        };

        class checkWaterCallback_c : public callback_c {
        public:
            virtual int OnUpdate(Particle::System& system, bool active);
        };

        class bubbleCallback_c : public simpleCallback_c {
        public:
            virtual int OnUpdate(Particle::System& system, bool active);
        };

        class splashCallback_c : public simpleCallback_c {
        public:
            virtual int OnUpdate(Particle::System& system, bool active);
        };

        class clipCallback_c : public callback_c {
        public:
            u8 enabled;

            clipCallback_c() : enabled(1) {}

            virtual int OnUpdate(Particle::System& system, bool active);
        };

        class cleanParticleCallback_c : public callback_c {
        public:
            virtual int OnUpdate(Particle::System& system, bool done);
        };

        class checkWaterRippleCallback_c : public callback_c {
        public:
            virtual int OnUpdate(Particle::System& system, bool active);
        };

        struct emitter_c {
            u32 mId;
            u32 mNameId;
            u16 mSavedCallbackValue;
            u8 mStatus;
            u8 pad_00b;
            Particle::System *mEmitter;
            callback_c *mCallback;
            emitter_c *mPre;
            emitter_c *mNext;

            void cleanup();
            bool entry(u32 id, u32 nameId, Vector3 &position, const Vector3_16f *direction,
                       callback_c *callback);
        };

        u32 mLastId;
        u8 mFreeNo;
        u8 pad_005[0x3];
        emitter_c mEmitter[0x40];
        emitter_c *mTable[16];

        level_c();
        emitter_c *get(u32 id);
        void cutTable(emitter_c *emitter);
        void addTable(emitter_c *emitter);
        u32 entry(u32 nameId, Vector3 &position, const Vector3_16f *direction,
                  callback_c *callback);
        void cleanup();
        void execute();
    };

    void *mResourceFile;
    Particle::Manager *mManager;
    level_c mLevel;

    s32 mRunningSlidingDustSystemID;
    level_c::simpleCallback_c mRunningSlidingDustCallback;
    s32 mMegaRunningSlidingDustSystemID;
    level_c::simpleCallback_c mMegaRunningSlidingDustCallback;
    s32 mBigSplashSystemID;
    level_c::splashCallback_c mBigSplashCallback;
    s32 mSplashSystemID;
    level_c::splashCallback_c mSplashCallback;
    s32 mBubbleSystemID;
    level_c::bubbleCallback_c mBubbleCallback;
    s32 mRippleSystemID;
    level_c::fitWaterSimpleCallback_c mRippleCallback;
    s32 mRedFlameSystemID;
    level_c::simpleCallback_c mRedFlameCallback;
    s32 mBlueFlameSystemID;
    level_c::simpleCallback_c mBlueFlameCallback;
    s32 mFlamethrowerRedASystemID;
    level_c::scaleCallback_c mFlamethrowerRedACallback;
    s32 mFlamethrowerRedBSystemID;
    level_c::scaleCallback_c mFlamethrowerRedBCallback;
    s32 mFlamethrowerBlueASystemID;
    level_c::scaleCallback_c mFlamethrowerBlueACallback;
    s32 mFlamethrowerBlueBSystemID;
    level_c::scaleCallback_c mFlamethrowerBlueBCallback;
    level_c::checkWaterCallback_c mCheckWaterCallback;
    level_c::checkWaterRippleCallback_c mCheckWaterRippleCallback;
    level_c::fitWaterCallback_c mFitWaterCallback;
    level_c::fitWaterCallback_c mFitWaterRaisedCallback;
    level_c::checkYoganCallback_c mCheckYoganCallback;
    level_c::clipCallback_c mWeatherCallback;
    level_c::cleanParticleCallback_c mCleanParticleCallback;

    dPa_c();
    ~dPa_c();
    void Initialise();
    void Update();
};

typedef char dPa_callback_c_size_must_be_0x4[
    sizeof(dPa_c::level_c::callback_c) == 0x4 ? 1 : -1];
typedef char dPa_simpleCallback_c_size_must_be_0x8[
    sizeof(dPa_c::level_c::simpleCallback_c) == 0x8 ? 1 : -1];
typedef char dPa_scaleCallback_c_size_must_be_0xc[
    sizeof(dPa_c::level_c::scaleCallback_c) == 0xc ? 1 : -1];
typedef char dPa_edStarKiraCallback_c_size_must_be_0x310[
    sizeof(dPa_c::level_c::edStarKiraCallback_c) == 0x310 ? 1 : -1];
typedef char dPa_checkYoganCallback_c_size_must_be_0x8[
    sizeof(dPa_c::level_c::checkYoganCallback_c) == 0x8 ? 1 : -1];
typedef char dPa_fitWaterSimpleCallback_c_size_must_be_0x8[
    sizeof(dPa_c::level_c::fitWaterSimpleCallback_c) == 0x8 ? 1 : -1];
typedef char dPa_fitWaterCallback_c_size_must_be_0x8[
    sizeof(dPa_c::level_c::fitWaterCallback_c) == 0x8 ? 1 : -1];
typedef char dPa_checkWaterCallback_c_size_must_be_0x4[
    sizeof(dPa_c::level_c::checkWaterCallback_c) == 0x4 ? 1 : -1];
typedef char dPa_bubbleCallback_c_size_must_be_0x8[
    sizeof(dPa_c::level_c::bubbleCallback_c) == 0x8 ? 1 : -1];
typedef char dPa_splashCallback_c_size_must_be_0x8[
    sizeof(dPa_c::level_c::splashCallback_c) == 0x8 ? 1 : -1];
typedef char dPa_clipCallback_c_size_must_be_0x8[
    sizeof(dPa_c::level_c::clipCallback_c) == 0x8 ? 1 : -1];
typedef char dPa_level_c_size_must_be_0x748[sizeof(dPa_c::level_c) == 0x748 ? 1 : -1];
typedef char
    dPa_level_c_emitter_c_size_must_be_0x1c[sizeof(dPa_c::level_c::emitter_c) == 0x1c ? 1 : -1];
typedef char dPa_cleanParticleCallback_c_size_must_be_0x4[
    sizeof(dPa_c::level_c::cleanParticleCallback_c) == 0x4 ? 1 : -1];
typedef char dPa_checkWaterRippleCallback_c_size_must_be_0x4[
    sizeof(dPa_c::level_c::checkWaterRippleCallback_c) == 0x4 ? 1 : -1];
typedef char dPa_c_size_must_be_0x81c[sizeof(dPa_c) == 0x81c ? 1 : -1];

#endif
