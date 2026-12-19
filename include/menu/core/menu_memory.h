#ifndef OV007_MENU_MEM_H
#define OV007_MENU_MEM_H

typedef int (*Ov007QueryHook)(void);
typedef void (*Ov007FreeHook)(void *);
typedef void *(*Ov007AllocHook)(unsigned int size);

void MenuMem_SetAllocHook(int);
void MenuMem_SetFreeHook(int);
void MenuMem_SetMaxAllocSizeHook(int);

#ifdef __cplusplus
extern "C" {
#endif

extern Ov007FreeHook gMenuFreeHook;
extern Ov007AllocHook gMenuAllocHook;

void *MenuMem_Alloc(const char *, int);
void *MenuMem_AllocClear(const char *, int);
void MenuMem_Free(void *);
int MenuMem_GetMaxAllocSize(void);

#ifdef __cplusplus
}
#endif

#endif
