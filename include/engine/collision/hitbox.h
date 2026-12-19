#ifndef DCC_C_H
#define DCC_C_H

#include "base_types.h"

#define DCC_DISABLED         0x00000001
#define DCC_CHAR_MOVEMENT    0x00000002
#define DCC_CHAR_PROJECTILE  0x00000004
#define DCC_CHAR_BODY        0x00000008
#define DCC_MEGA_CHARACTER   0x00000010
#define DCC_GROUND_POUND     0x00000020
#define DCC_PUNCH            0x00000040
#define DCC_KICK             0x00000080
#define DCC_BREAKDANCE       0x00000100
#define DCC_SLIDE_KICK       0x00000200
#define DCC_DIVE             0x00000400
#define DCC_GRAB             0x00001000
#define DCC_EGG              0x00002000
#define DCC_EXPLOSION        0x00004000
#define DCC_YOSHI_TONGUE     0x00008000
#define DCC_FIRE             0x00040000
#define DCC_COLLECTABLE      0x00100000
#define DCC_ENEMY            0x00200000
#define DCC_PLAYER           0x00400000
#define DCC_PLAYER_INTERACT  0x00800000
#define DCC_TREE             0x01000000
#define DCC_HANDSTAND        0x02000000

#define DCC_TOUCH            0x04000000
#define DCC_TOUCHED          0x08000000

struct dCc_c {
    fx32 radius;
    fx32 height;
    FxVec3 pushback;
    u32 flags;
    u32 vuln_flags;
    u32 hit_flags;
    u32 other_owner;
    dCc_c* prev;
    dCc_c* next;

    virtual ~dCc_c();
    virtual FxVec3& get_pos() = 0;
    virtual u32 get_owner_id() = 0;

    dCc_c();

    void init(fx32 radius, fx32 height, u32 flags, u32 vuln_flags);
    void clear();

    void unlink();
    void refresh_frame();
    void start_player_climb(u32);
    static void process();

    static dCc_c* s_list_head;
};

typedef char DCcCSizeMustBe0x30[sizeof(dCc_c) == 0x30 ? 1 : -1];

#endif
