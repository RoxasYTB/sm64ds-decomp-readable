#ifndef DEXTFRAMECTRL_C_H
#define DEXTFRAMECTRL_C_H

#include "base_types.h"

#define ANIM_LOOP             0
#define ANIM_PLAY_ONCE        0x40000000
#define ANIM_FLAG_MASK        0xc0000000
#define ANIM_FRAME_COUNT_MASK 0x3fffffff

struct BCAFile;
struct SharedFileRef;

struct dExtFrameCtrl_c {
    u32 num_frames_and_flags;
    fx32 curr_frame;
    fx32 speed;

    virtual ~dExtFrameCtrl_c();

    dExtFrameCtrl_c();

    void set_animation(u16 num_frames, int flags, fx32 speed, u16 start_frame);
    void copy_state_from(const dExtFrameCtrl_c& anim);
    void advance();
    int finished();
    int get_flags();
    void set_flags(int flags);
    u32 get_frame_count() const;
    bool will_hit_frame(int frame) const;

    static BCAFile* load_file(SharedFileRef& ptr);
    static void update_file_offsets(BCAFile& file);
};

typedef char DExtFrameCtrlCSizeMustBe0x10[sizeof(dExtFrameCtrl_c) == 0x10 ? 1 : -1];

#endif
