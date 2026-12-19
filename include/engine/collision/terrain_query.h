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

struct SurfaceParams;
struct dActor_c;

struct dBgCh {
    u8 m_detect_flags;
    u8 pad_005[0x3];
    s32 m_owner_unique_id;
    dActor_c* m_owner;

    virtual ~dBgCh();

    dBgCh();

    static bool should_pass_through_impl(void* p, const SurfaceParams& clps, const dBgCh& bg, bool flag);

    void set_actor(dActor_c*);

    bool is_owned_by(dActor_c*) const;

    dBgCh& operator=(const dBgCh&);

    int is_ignoring_vanish_surfaces() const;
    void stop_ignoring_vanish_surfaces();
    void start_ignoring_vanish_surfaces();
    int is_ignoring_type14_walls() const;
    void stop_ignoring_type14_walls();
    void start_ignoring_type14_walls();

    int is_detecting_ordinary() const;
    int is_detecting_water() const;
    int is_detecting_toxic() const;
    int is_camera_mode() const;
    void enable_camera_mode();
    void start_detecting_toxic();
    void start_detecting_water();
    void stop_detecting_ordinary();
    void stop_detecting_water();
};

typedef char DBgChSizeMustBe0x10[sizeof(dBgCh) == 0x10 ? 1 : -1];

#endif
