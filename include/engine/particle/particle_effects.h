#ifndef DPA_C_H
#define DPA_C_H

#include "base_types.h"

namespace ParticleFx {
struct EffectSystem;
struct Coordinator;
}
struct Vector316f;

struct dPa_c {
    struct level_c {
        class callback_c {
        public:
            virtual void emit_particles(ParticleFx::EffectSystem& system);
            virtual int on_update(ParticleFx::EffectSystem& system, bool active);
        };

        class simpleCallback_c : public callback_c {
        public:
            s16 value;
            simpleCallback_c();

            virtual void emit_particles(ParticleFx::EffectSystem& system);
            virtual int on_update(ParticleFx::EffectSystem& system, bool active);
        };

        class scaleCallback_c : public simpleCallback_c {
        public:
            s16 scale;
            s16 velocity;
            u8 timer;
            scaleCallback_c();

            virtual void emit_particles(ParticleFx::EffectSystem& system);
            virtual int on_update(ParticleFx::EffectSystem& system, bool active);
        };

        class edStarKiraCallback_c : public simpleCallback_c {
        public:
            struct TrackingRecordStorageC {
                u32 words[3];
            };

            TrackingRecordStorageC tracking_records[0x40];
            s32 m_definition_callback_param;
            s16 m_system_callback_param;

            edStarKiraCallback_c();

            virtual void emit_particles(ParticleFx::EffectSystem& system);
            virtual int on_update(ParticleFx::EffectSystem& system, bool active);
        };

        class checkYoganCallback_c : public simpleCallback_c {
        public:
            virtual void emit_particles(ParticleFx::EffectSystem& system);
            virtual int on_update(ParticleFx::EffectSystem& system, bool active);
        };

        class fitWaterSimpleCallback_c : public simpleCallback_c {
        public:
            virtual int on_update(ParticleFx::EffectSystem& system, bool active);
        };

        class fitWaterCallback_c : public callback_c {
        public:
            s32 water_offset;

            fitWaterCallback_c()
                : water_offset(0x3000)
            { }

            virtual int on_update(ParticleFx::EffectSystem& system, bool active);
        };

        class checkWaterCallback_c : public callback_c {
        public:
            virtual int on_update(ParticleFx::EffectSystem& system, bool active);
        };

        class bubbleCallback_c : public simpleCallback_c {
        public:
            virtual int on_update(ParticleFx::EffectSystem& system, bool active);
        };

        class splashCallback_c : public simpleCallback_c {
        public:
            virtual int on_update(ParticleFx::EffectSystem& system, bool active);
        };

        class clipCallback_c : public callback_c {
        public:
            u8 enabled;

            clipCallback_c()
                : enabled(1)
            { }

            virtual int on_update(ParticleFx::EffectSystem& system, bool active);
        };

        class cleanParticleCallback_c : public callback_c {
        public:
            virtual int on_update(ParticleFx::EffectSystem& system, bool done);
        };

        class checkWaterRippleCallback_c : public callback_c {
        public:
            virtual int on_update(ParticleFx::EffectSystem& system, bool active);
        };

        struct LevelEmitter {
            u32 m_id;
            u32 m_name_id;
            u16 m_saved_callback_value;
            u8 m_status;
            u8 pad_00b;
            ParticleFx::EffectSystem* m_emitter;
            callback_c* m_callback;
            LevelEmitter* m_pre;
            LevelEmitter* m_next;

            void release_all();
            bool
            entry(u32 id, u32 name_id, FxVec3& position, const Vector316f* direction, callback_c* callback);
        };

        u32 m_last_id;
        u8 m_free_no;
        u8 pad_005[0x3];
        LevelEmitter m_emitter[0x40];
        LevelEmitter* m_table[16];

        level_c();
        LevelEmitter* find_emitter(u32 id);
        void cut_table(LevelEmitter* emitter);
        void add_table(LevelEmitter* emitter);
        u32 entry(u32 name_id, FxVec3& position, const Vector316f* direction, callback_c* callback);
        void release_all();
        void tick_emitters();
    };

    void* m_resource_file;
    ParticleFx::Coordinator* m_manager;
    level_c m_level;

    s32 m_running_sliding_dust_system_id;
    level_c::simpleCallback_c m_running_sliding_dust_callback;
    s32 m_mega_running_sliding_dust_system_id;
    level_c::simpleCallback_c m_mega_running_sliding_dust_callback;
    s32 m_big_splash_system_id;
    level_c::splashCallback_c m_big_splash_callback;
    s32 m_splash_system_id;
    level_c::splashCallback_c m_splash_callback;
    s32 m_bubble_system_id;
    level_c::bubbleCallback_c m_bubble_callback;
    s32 m_ripple_system_id;
    level_c::fitWaterSimpleCallback_c m_ripple_callback;
    s32 m_red_flame_system_id;
    level_c::simpleCallback_c m_red_flame_callback;
    s32 m_blue_flame_system_id;
    level_c::simpleCallback_c m_blue_flame_callback;
    s32 m_flamethrower_red_a_system_id;
    level_c::scaleCallback_c m_flamethrower_red_a_callback;
    s32 m_flamethrower_red_b_system_id;
    level_c::scaleCallback_c m_flamethrower_red_b_callback;
    s32 m_flamethrower_blue_a_system_id;
    level_c::scaleCallback_c m_flamethrower_blue_a_callback;
    s32 m_flamethrower_blue_b_system_id;
    level_c::scaleCallback_c m_flamethrower_blue_b_callback;
    level_c::checkWaterCallback_c m_check_water_callback;
    level_c::checkWaterRippleCallback_c m_check_water_ripple_callback;
    level_c::fitWaterCallback_c m_fit_water_callback;
    level_c::fitWaterCallback_c m_fit_water_raised_callback;
    level_c::checkYoganCallback_c m_check_yogan_callback;
    level_c::clipCallback_c m_weather_callback;
    level_c::cleanParticleCallback_c m_clean_particle_callback;

    dPa_c();
    ~dPa_c();
    void initialise();
    void refresh_frame();
};

typedef char DPaCallbackCSizeMustBe0x4[sizeof(dPa_c::level_c::callback_c) == 0x4 ? 1 : -1];
typedef char DPaSimpleCallbackCSizeMustBe0x8[sizeof(dPa_c::level_c::simpleCallback_c) == 0x8 ? 1 : -1];
typedef char DPaScaleCallbackCSizeMustBe0xc[sizeof(dPa_c::level_c::scaleCallback_c) == 0xc ? 1 : -1];
typedef char
        DPaEdStarKiraCallbackCSizeMustBe0x310[sizeof(dPa_c::level_c::edStarKiraCallback_c) == 0x310 ? 1 : -1];
typedef char
        DPaCheckYoganCallbackCSizeMustBe0x8[sizeof(dPa_c::level_c::checkYoganCallback_c) == 0x8 ? 1 : -1];
typedef char DPaFitWaterSimpleCallbackCSizeMustBe0x8
        [sizeof(dPa_c::level_c::fitWaterSimpleCallback_c) == 0x8 ? 1 : -1];
typedef char DPaFitWaterCallbackCSizeMustBe0x8[sizeof(dPa_c::level_c::fitWaterCallback_c) == 0x8 ? 1 : -1];
typedef char
        DPaCheckWaterCallbackCSizeMustBe0x4[sizeof(dPa_c::level_c::checkWaterCallback_c) == 0x4 ? 1 : -1];
typedef char DPaBubbleCallbackCSizeMustBe0x8[sizeof(dPa_c::level_c::bubbleCallback_c) == 0x8 ? 1 : -1];
typedef char DPaSplashCallbackCSizeMustBe0x8[sizeof(dPa_c::level_c::splashCallback_c) == 0x8 ? 1 : -1];
typedef char DPaClipCallbackCSizeMustBe0x8[sizeof(dPa_c::level_c::clipCallback_c) == 0x8 ? 1 : -1];
typedef char DPaLevelCSizeMustBe0x748[sizeof(dPa_c::level_c) == 0x748 ? 1 : -1];
typedef char DPaLevelCEmitterCSizeMustBe0x1c[sizeof(dPa_c::level_c::LevelEmitter) == 0x1c ? 1 : -1];
typedef char DPaCleanParticleCallbackCSizeMustBe0x4
        [sizeof(dPa_c::level_c::cleanParticleCallback_c) == 0x4 ? 1 : -1];
typedef char DPaCheckWaterRippleCallbackCSizeMustBe0x4
        [sizeof(dPa_c::level_c::checkWaterRippleCallback_c) == 0x4 ? 1 : -1];
typedef char DPaCSizeMustBe0x81c[sizeof(dPa_c) == 0x81c ? 1 : -1];

#endif
