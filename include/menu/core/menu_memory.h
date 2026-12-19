#ifndef OV007_MENU_MEM_H
#define OV007_MENU_MEM_H

typedef int (*Ov007QueryHook)(void);
typedef void (*Ov007FreeHook)(void *);
typedef void *(*Ov007AllocHook)(unsigned int size);

void menu_mem_set_alloc_hook(int);
void menu_mem_set_free_hook(int);
void menu_mem_set_max_alloc_size_hook(int);

#ifdef __cplusplus
extern "C" {
#endif

extern Ov007FreeHook g_menu_free_hook;
extern Ov007AllocHook g_menu_alloc_hook;

void *menu_mem_alloc(const char *, int);
void *menu_mem_alloc_clear(const char *, int);
void menu_mem_free(void *);
int menu_mem_get_max_alloc_size(void);

#ifdef __cplusplus
}
#endif

#endif
