#ifndef DAOBJCLOCK_C_H
#define DAOBJCLOCK_C_H

#include "types.h"
#include "dActor_c.h"
#include "dExtSimpleModel_c.h"

/* daObjClock_c -- the two rotating hands of the clock painting.
 *
 * THE NAME COMES OUT OF THE CARTRIDGE. The vtable header
 * is {0, &_ZTI12daObjClock_c}; that _ZTI is the three-word
 * __si_class_type_info record -- first word __si_class_type_info's
 * vtable+8, second the length-prefixed string "12daObjClock_c",
 * third _ZTI8dActor_c in config/arm9/symbols.txt. So the ROM states the name
 * and the `: dActor_c` base. The file was ClockPaintingHandShort.h until that
 * read renamed it; _ZTV22ClockPaintingHandShort was a coined alias sitting on
 * the same address point and is gone from symbols.txt.
 *
 * ONE CLASS, TWO PROFILES. CLOCK_SHORT (actor 292) and CLOCK_LONG (actor 293)
 * each own a descriptor and a separate factory, and both install this
 * one vtable and the same 0x128 allocation. InitResources tells them apart at
 * run time by actorID and stores the answer in mHandIndex.
 *
 * LAYOUT: dActor_c occupies 0x000..0x0cf; four bytes of derived padding precede
 * the owned dExtSimpleModel_c the implicit constructor builds at +0xd4 (_ZN17dExtSimpleModel_cC1Ev);
 * the one-byte hand index follows it at 0x124. UpdateModelTransform writes
 * mModel.mat4x3 from mAngle.x/.y/.z and its translation row from
 * mPos.x/.y/.z >> 3.
 */

#ifdef __cplusplus

struct daObjClock_c : dActor_c {
    dExtSimpleModel_c mModel; /* 0x0d4 */
    u8 mHandIndex;            /* 0x124 -- 0 = long hand, 1 = short hand */
    u8 pad_125[0x3];          /* 0x125 */

    /* --- vtable. The destructor is INLINE, and that is load-bearing rather
       than a style choice. Out of line, mwccarm emits D0 before D1 -- the
       reverse of the ROM's D1 / D0 order, which makes
       objisolate refuse the whole TU -- and additionally emits a D2 that has
       no home anywhere in the cartridge. Inline, it emits exactly the retail
       D1/D0 pair in ROM order and no D2. Nothing derives from this class, so
       no descendant needs to `bl` a D2.

       Declared FIRST, deliberately: with the destructor inline the key
       function is the first DECLARED non-inline virtual, so this ordering is
       what makes src/game/actors/d_a_obj_clock.cpp the TU that emits the
       _ZTV/_ZTI/_ZTS group -- exactly what the promotion needs it to be. --- */
    virtual ~daObjClock_c() {} /* slots 16 (D1), 17 (D0) */

    /* --- overrides of inherited fBase_c slots dActor_c left untouched.
       The ROM installs all four in the vtable. Matching an
       inherited virtual signature already makes an override virtual without
       repeating the keyword. These explicit declarations document that role;
       the inline destructor and declaration order above control TU emission. --- */
    virtual int InitResources();    /* slot 0 */
    virtual int CleanupResources(); /* slot 3 */
    virtual int Behavior();         /* slot 6 */
    virtual int Render();           /* slot 9 */

    /* Rebuilds mModel.mat4x3 from the angles and position; daObjClock_c::UpdateModelTransform. */
    void UpdateModelTransform();
};

/* Holds the chain to the size both factories' operator new(0x128) evidences.
   A silently-added member anywhere fails this. */
typedef char daObjClock_c_size_must_be_0x128[sizeof(daObjClock_c) == 0x128 ? 1 : -1];

#endif /* __cplusplus */

#endif /* DAOBJCLOCK_C_H */
