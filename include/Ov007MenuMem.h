#ifndef OV007_MENU_MEM_H
#define OV007_MENU_MEM_H

void MenuMem_SetAllocHook(int);
void MenuMem_SetFreeHook(int);
void MenuMem_SetMaxAllocSizeHook(int);

#ifdef __cplusplus
extern "C" {
#endif

void *MenuMem_Alloc(const char *, int);
void *MenuMem_AllocClear(const char *, int);
void MenuMem_Free(void *);
int MenuMem_GetMaxAllocSize(void);

#ifdef __cplusplus
}
#endif

#endif
