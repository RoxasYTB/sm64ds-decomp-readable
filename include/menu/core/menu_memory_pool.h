#ifndef DSMT_MENU_MEM_H
#define DSMT_MENU_MEM_H

#include "base_types.h"

void* menu_mem_default_alloc(unsigned int size);
void menu_mem_default_free(void* ptr);

#endif
