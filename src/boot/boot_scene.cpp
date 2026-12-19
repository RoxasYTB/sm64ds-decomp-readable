#include "boot/boot_scene.h"

#pragma defer_codegen off

dScBoot_c::~dScBoot_c()
{
}

dScBoot_c *d_sc_boot_c_class_init(void) {
    return new dScBoot_c();
}

u8 s_boot_job_done[4];
