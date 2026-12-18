#ifndef DAOBJMC_METALNET_C_H
#define DAOBJMC_METALNET_C_H

#include "types.h"
#include "dBgActor_c.h"

/* Peach's Castle chain-link net (profile MC_METALNET / METAL_NET 339). A
 * climbable mesh with no state of its own. ov009 is mixed -- CASTLE_WATER
 * (338) and FLAG (342) sit next door -- this is the net, not those.
 * daObjFl_Amilift_c (ov064, _ZTV17daObjFl_Amilift_c) is a different class.
 *
 * WHAT THE CARTRIDGE PROVES ABOUT THE NAME AND THE SHAPE:
 * _ZTS _ZTS18daObjMc_Metalnet_c "18daObjMc_Metalnet_c"
 * _ZTI _ZTI18daObjMc_Metalnet_c __si_class_type_info (vptr); +8 ->
 * _ZTI10dBgActor_c, so the DIRECT
 *                           base is dBgActor_c and nothing else.
 * _ZTV _ZTV18daObjMc_Metalnet_c the ADDRESS POINT itself: V-8 is a zero
 *                           offset-to-top, V-4 is &_ZTI, V+0 is slot 0
 * (InitResources).
 *   size  0x320             daObjMc_Metalnet_c_classInit's own literal (800),
 *                           which is also dBgActor_c's: this class adds no
 *                           field.
 * profile g_profile_MC_METALNET.
 *
 * THE VTABLE was diffed slot by slot against _ZTV10dBgActor_c at ov002
 * Exactly the slots declared below differ; all other words are
 * the base's own, including slot 31 (Kill). Slot 12 is the one
 * this family usually leaves alone: fBase_c::OnPendingDestroy
 * is replaced by a 4-byte empty body.
 */
struct daObjMc_Metalnet_c : dBgActor_c {
    /* No field of its own. dBgActor_c ends at 0x31e and rounds to 0x320. */

    /* MEASURED -- INLINE ON PURPOSE. Out of line, mwccarm 2004/b56 emits D0
       before D1 (the reverse of the cartridge's D1 / D0)
       and a homeless D2, and objisolate rejects the whole translation unit.
       Defined in the class body it emits D1 then D0 and no D2. Safe here
       because the class is a leaf: nothing derives from it. */
    virtual ~daObjMc_Metalnet_c() {}        /* slots 16 (D1), 17 (D0) */

    virtual s32   InitResources();          /* slot  0 */
    virtual s32   CleanupResources();       /* slot  3 */
    virtual s32   Behavior();               /* slot  6 */
    virtual s32   Render();                 /* slot  9 */
    /* fBase_c's slot, overridden with an empty body -- 4 bytes, a bare `bx lr`
       The override exists only to stop the base's own
       OnPendingDestroy from running. */
    virtual void  OnPendingDestroy();       /* slot 12 */
};

typedef char daObjMc_Metalnet_c_size_must_be_0x320[sizeof(daObjMc_Metalnet_c) == 0x320 ? 1 : -1];

#endif /* DAOBJMC_METALNET_C_H */
