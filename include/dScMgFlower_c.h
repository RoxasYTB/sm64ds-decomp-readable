/* SIZE 0x5ff8, from the factory's own `_ZN7fBase_cnwEm(0x5ff8)`
 * (dScMgFlower_c_classInit, at the end of src/minigames/d_s_mg_flower.cpp).
 *
 * FACTORY AND DESTRUCTOR AGREE MEMBER FOR MEMBER. The factory builds
 * mPetals at 0x4f38 (0x16 elements of 0x20, with Petal's own constructor)
 * and then mFace at 0x51f8;
 * the destructor destroys mFace first, then mPetals. Both are members, so
 * the compiler does it, and nothing is left over either way.
 *
 * mFace is the 0xdac-byte FlowerFace (include/FlowerFace.h). Nothing reads
 * the 0x14 bytes between its end and the first own-tail field at 0x5fb8.
 *
 * OWN TAIL, 0x5fb8..0x5ff6: seventeen fields carried over verbatim from
 * this header's previous auto-generated form, all real matched access out
 * of dScMgFlower_c's own methods, at unchanged offsets and widths. The
 * trailing two bytes are alignment.
 *
 * THREE FIELDS THE OLD HEADER DECLARED BELOW 0x4f38 ARE NOT DROPPED BUT
 * MOVED: unk_0c0, unk_0c3 and unk_0c4 are dScMgBase_c's own, two levels
 * up. unk_0c3 was already declared there; unk_0c0 and unk_0c4 were sitting
 * inside that header's pad_0c0/pad_0c4 and are split out by this slice.
 * This class is NOT the first to touch them -- roughly 25 ov006 files
 * already spell the same idiom by raw offset, including two of this
 * slice's own siblings -- so the width and signedness in dScMgBase_c.h are
 * taken from that class's OWN render path instead. See its note.
 *
 * THE D2 THE ROM DOES NOT HAVE IS NOT A CONTRADICTION -- IT IS THE REASON.
 * mwccarm emits _ZN13dScMgFlower_cD2Ev, but D1 and D0 reproduce the cartridge
 * with the body inlined rather than chained, so nothing references it, and
 * no module's configured symbol table gives that spelling a home.
 * An unreferenced variant is what a linker drops; the cartridge having D1 and
 * D0 but no D2 is that drop, already performed. The TU licenses it as a plain
 * deadstrip in its manifest's compiler_only_output block, and objisolate proves
 * no retained section depends on it before removing it.
 *
 * Declared first and out of line, the destructor is this class's KEY FUNCTION,
 * so the TU that DEFINES it emits _ZTV/_ZTI/_ZTS plus the whole ancestor chain's
 * typeinfo. That is src/minigames/d_s_mg_flower.cpp, which licenses all thirteen
 * records in the same block; each has a cartridge home outside this TU's
 * licensed .text range, so dsd delinks them independently.
 *
 * No separate operator delete is needed -- dScMgBase_c, two levels up,
 * already provides one.
 */
#ifndef DSCMGFLOWER_C_H
#define DSCMGFLOWER_C_H
#include "dScMgSingle3DBase_c.h"
#include "FlowerFace.h"
#include "Vector2.h"

struct dScMgFlower_c : dScMgSingle3DBase_c {
    /* Declared first and defined out of line, in src/minigames/d_s_mg_flower.cpp:
       see the file banner for the four rounds that settled the form. Its body's
       two explicit calls are the ROM's own order -- the 0x51f8 object, then
       mPetals -- the reverse of the factory's construction order. Everything
       after them in the emitted body (the own-vtable store, mParticle's
       destruction and the chain to ~dScMgBase_c) is the compiler's own inlining
       of dScMgSingle3DBase_c's already-inline destructor. */
    virtual ~dScMgFlower_c();

    /* Defined inline at the end of src/minigames/d_s_mg_flower.cpp, where the
       factory's `new` expands it: mPetals through __cxa_vec_ctor, then the
       0x51f8 object. */
    dScMgFlower_c();

    /*       Spelled WITHOUT the `virtual` keyword, the way include/daObjMarioCap_c.h
       and include/daObjRc_Dorifu_c.h spell theirs -- an override of a virtual an
       ancestor already declares is implicitly virtual either way, so each reuses
       an existing slot and adds no field, and the 0x5ff8 assert below still
       holds. The destructor above is declared first and out of line, so it is
       this class's KEY FUNCTION and the TU that DEFINES it -- and only that one
       -- emits _ZTV13dScMgFlower_c. See the banner. */
    s32 InitResources();              /* slot  0 */
    virtual void StartRound(int arg); /* slot 18 */
    s32 Behavior();                   /* slot  6 */
    s32 Render();                     /* slot  9 */

    /* scene helpers */
    void UpdatePetals(); /* per-frame petal update */
    void DealPetals();   /* round setup / restart */

    /* The petal record. Its constructor and destructor are empty and out of
       line: the scene's constructor and
       destructor run them over mPetals through __cxa_vec_ctor and
       __cxa_vec_cleanup. */
    struct Petal {
        Petal();
        ~Petal();

        u8 active;       /* 0x00 */
        u8 released;     /* 0x01, detached from the flower */
        u8 held;         /* 0x02, follows the stylus */
        u8 counted;      /* 0x03, pull already counted in the round */
        Vector2 pos;     /* 0x04, fx32 screen position; y at 0x08 */
        s32 driftX;      /* 0x0c */
        s32 fallSpeed;   /* 0x10 */
        s32 touchStartX; /* 0x14, cursor position when picked up */
        s32 touchStartY; /* 0x18 */
        u16 angle;       /* 0x1c */
        u8 pad_1e[2];
    };
    static const int PETAL_NUM = 22;
    Petal mPetals[PETAL_NUM]; /* 0x4f38, 0x20-byte records */
    FlowerFace mFace;   /* 0x51f8 -- Yoshi and the falling petals; the
                              FlowerFace_* helpers take its address */
    u8 pad_5fa4[0x14];  /* 0x5fa4 -- untouched up to mCursor */
    Vector2 mCursor;    /* 0x5fb8 -- fx32 stylus position, from the touch
                              sample gTouchInfo x/y << 12 */
    Vector2 mPrevCursor; /* 0x5fc0 -- last tick's mCursor; the drag delta */
    s32 mHeldPetal;     /* 0x5fc8 -- mPetals index being dragged, -1 for none */
    u8 mPetalToggle;    /* 0x5fcc -- flips on every petal pulled; picks the
                              "loves me" or "loves me not" banner and sound */
    u8 mPetalsSettled;  /* 0x5fcd, no attached, held or falling petals */
    u8 pad_5fce[0x2];   /* 0x5fce */
    s32 mHintTimer;     /* 0x5fd0 -- held at 0x3c while a petal is dragged,
                              counts down otherwise */
    s32 mResultTimer;   /* 0x5fd4 -- 0x3c frames the banner stays up */
    s32 mPetalsLeft;    /* 0x5fd8 -- petals still on the flower; one goes on
                              each pull, 0 ends the round */
    s32 mWinStreak;     /* 0x5fdc -- consecutive "loves me" rounds; at 3 the
                              round payout is 3 points instead of 1 */
    s32 mLoseStreak;    /* 0x5fe0 -- the mirror count, pays nothing */
    s32 mHoldTimer;     /* 0x5fe4 -- incremented by StartRound;
                              above 0x14 triggers the special round */
    s32 mState;         /* 0x5fe8 -- 0 playing, 1 over */
    s32 mFaceSprite;    /* 0x5fec -- index into sFlowerFaceSprites, the
                              flower's face */
    s32 mScore;         /* 0x5ff0 -- clamped to 9999 */
    u16 mBgScrollPhase; /* 0x5ff4 -- += 0xc0 a frame; indexes the sine table
                              for both background layers */
    u8 pad_5ff6[0x2];   /* 0x5ff6 -- rounds up to the 0x5ff8 boundary */
};

typedef char dScMgFlower_c_petal_size_must_be_0x20[sizeof(dScMgFlower_c::Petal) == 0x20 ? 1 : -1];
typedef char dScMgFlower_c_size_must_be_0x5ff8[sizeof(dScMgFlower_c) == 0x5ff8 ? 1 : -1];

#endif
