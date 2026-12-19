#include "boot/boot_scene.h"

#pragma defer_codegen off

dScBoot_c::~dScBoot_c()
{
}

dScBoot_c *dScBoot_c_classInit(void) {
    return new dScBoot_c();
}

u8 sBootJobDone[4];
