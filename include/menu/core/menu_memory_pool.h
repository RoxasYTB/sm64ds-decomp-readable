#ifndef DSMT_MENU_MEM_H
#define DSMT_MENU_MEM_H

#include "base_types.h"

void *MenuMem_DefaultAlloc(unsigned int size);
void MenuMem_DefaultFree(void *ptr);

#endif
