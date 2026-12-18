//cpp
/**
 * daObjHmMaruta_c -- Tall, Tall Mountain's rolling log (HM_MARUTA).
 *
 * The whole class is three forwarders. daObjMaruta_c leaves InitResources,
 * CleanupResources and Behavior pure; each leaf fills them by handing
 * `this` and its own per-stage table to the shared ov080 bodies in
 * src/game/actors/d_a_obj_maruta.cpp. ov022's daObjFlMaruta_c is the other
 * leaf and does the same with its own tables.
 *
 * NAME: daObjHmMaruta_c is the cartridge's RTTI spelling -- _ZTS at ov030
 * _ZTS15daObjHmMaruta_c is the byte string "15daObjHmMaruta_c", _ZTI
 * reads [__si_class_type_info+8, that string, _ZTI13daObjMaruta_c (ov022)],
 * and the typeinfo word of the vtable storage points at that
 * _ZTI. The tree's earlier spelling, RollingLogTtm, was coined.
 *
 * THIS TU IS THE CLASS'S KEY-FUNCTION TU, so it also emits
 * _ZTV15daObjHmMaruta_c, _ZTI15daObjHmMaruta_c and _ZTS15daObjHmMaruta_c as
 * vague linkage, with daObjMaruta_c's, dBgActor_c's, dActor_c's, dBase_c's
 * and fBase_c's RTTI records. Every one has a configured ROM home, so all
 * thirteen license as deadstrip-data.
 *
 * THE DESTRUCTOR is declared and defined inline and empty in
 * include/daObjHmMaruta_c.h, which puts the key function on Behavior and
 * makes the vtable's slots 16 and 17 emit D1 then D0
 * -- the cartridge order -- with no D2. There is deliberately
 * no destructor text in this .cpp; both
 * variants score through that inline header definition.
 *
 * Written in reverse ROM order: mwccarm emits one .text section per
 * function, last-defined first. daObjHmMaruta_c_classInit (historical alias
 * RollingLogTtm_Spawn, folded in from fold-lane-c-0929, daObjHmMaruta_c_classInit..
 * daMky_c::~daMky_c) is highest and so comes first in source, ahead of
 * InitResources.
 *
 * Note: the ov080 helpers keep their linker names and C linkage. They are
 * defined in d_a_obj_maruta.cpp and shared with daObjFlMaruta_c, so they
 * become members together with both leaves. The CLPS block is stage data
 * (src/game/stages/d_s_map_ov030.c) and keeps its placeholder name there.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjHmMaruta_c_AssetId { ASSET_HM_MARUTA_BMD = 0x061a, ASSET_HM_MARUTA_KCL = 0x061b };

#include "daObjHmMaruta_c.h"
#include "SharedFilePtr.h"

#include "ResourceDescriptor.h"

/* The model/collision/CLPS triple InitResourcesFrom and CleanupResourcesFrom take.
 * ov030's copy: its three words relocate to gHmMarutaModelFile and gHmMarutaCollisionFile, this
 * overlay's model and collision SharedFilePtrs, and to the stage's CLPS block.
 **/
extern ResourceDescriptor sHmMarutaResources;
extern struct CLPS_Block data_ov030_02114f24;

extern "C" {
/* The helpers live in ov080, out of branch range of this overlay, so the ROM
 * reaches them with the pooled `ldr ip,[pc]; bx ip` tail call. long_calls is
 * positional and binds at the declaration; closed again straight after. */
#pragma long_calls on
#pragma long_calls off
}

extern int sHmMarutaMaxRollDistance;

/* Reconstructed source-style name: SM64DS proves daObjHmMaruta_c through
 * RTTI, allocation size, vtable identity, and the HM_MARUTA registry
 * profile; later EAD lineage supplies classInit. Exact original spelling is
 * not preserved. Historical alias: RollingLogTtm_Spawn.
 *
 * Written first in source (this TU has no #pragma defer_codegen, so mwccarm
 * emits one .text section per function, last-defined first): this factory
 * is the highest ROM address, so it must be first here for the
 * three explicitly-written functions below to keep coming out in their
 * documented ROM order. */
daObjHmMaruta_c *daObjHmMaruta_c_classInit() {
    return new daObjHmMaruta_c();
}

/* Vtable slot 0. */
int daObjHmMaruta_c::InitResources() {
    return this->InitResourcesFrom(&sHmMarutaResources);
}

/* Vtable slot 6. The word handed over reads 0x412000 on the cartridge. */
int daObjHmMaruta_c::Behavior() {
    return this->UpdateRolling(&sHmMarutaMaxRollDistance);
}

/* Vtable slot 3. */
int daObjHmMaruta_c::CleanupResources() {
    return this->CleanupResourcesFrom(&sHmMarutaResources);
}

/* Retail construction order: model 1562, then collision 1563.
 * mwcc emits __sinit_d_a_obj_hm_maruta.cpp. */
ModelFile gHmMarutaModelFile(ASSET_HM_MARUTA_BMD);
ClsnFile gHmMarutaCollisionFile(ASSET_HM_MARUTA_KCL);

ResourceDescriptor sHmMarutaResources = {
    &gHmMarutaModelFile,
    &gHmMarutaCollisionFile,
    &data_ov030_02114f24,
};
