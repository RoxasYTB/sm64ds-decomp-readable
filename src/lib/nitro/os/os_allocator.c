#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_allocator.h"

#define ALIGNMENT 32
#define ROUND(n, a) (((u32)(n) + (a) - 1) & ~((a) - 1))
#define TRUNC(n, a) (((u32)(n)) & ~((a) - 1))

typedef struct Cell {
    struct Cell* prev;
    struct Cell* next;
    long size;
} Cell;

typedef struct HeapDesc {
    long size;
    Cell* free;
    Cell* allocated;
} HeapDesc;

typedef struct OSHeapInfo {
    int current_heap;
    int num_heaps;
    void* arena_start;
    void* arena_end;
    HeapDesc* heap_array;
} OSHeapInfo;

#define HEADERSIZE ROUND(sizeof(Cell), ALIGNMENT)
#define MINOBJSIZE (HEADERSIZE + ALIGNMENT)

OSHeapInfo* s_heap_info_table[9];

Cell* block_list_add_front(Cell* list, Cell* cell)
{
    cell->next = list;
    cell->prev = 0;
    if (list != 0)
        list->prev = cell;
    return cell;
}

Cell* block_list_extract(Cell* list, Cell* cell)
{
    if (cell->next != 0)
        cell->next->prev = cell->prev;
    if (cell->prev == 0)
        return cell->next;
    cell->prev->next = cell->next;
    return list;
}

Cell* block_list_insert(Cell* original, Cell* inserted)
{
    Cell* prev_cell = 0;
    Cell* next_cell = original;

    for (; next_cell != 0; prev_cell = next_cell, next_cell = next_cell->next) {
        if (inserted <= next_cell)
            break;
    }

    inserted->next = next_cell;
    inserted->prev = prev_cell;
    if (next_cell != 0) {
        next_cell->prev = inserted;
        if ((char*)inserted + inserted->size == (char*)next_cell) {
            inserted->size += next_cell->size;
            next_cell = next_cell->next;
            inserted->next = next_cell;
            if (next_cell != 0)
                next_cell->prev = inserted;
        }
    }
    if (prev_cell != 0) {
        prev_cell->next = inserted;
        if ((char*)prev_cell + prev_cell->size == (char*)inserted) {
            prev_cell->size += inserted->size;
            prev_cell->next = next_cell;
            if (next_cell != 0)
                next_cell->prev = prev_cell;
        }
        return original;
    }
    return inserted;
}

void* OS_AllocFromHeap(int id, OSHeapHandle heap, u32 size)
{
    OSHeapInfo* heap_info;
    HeapDesc* hd;
    Cell* cell;
    Cell* new_cell;
    long leftover_size;
    OSIntrMode saved_irq = OS_DisableInterrupts();

    heap_info = s_heap_info_table[id];
    if (heap_info == 0) {
        OS_RestoreInterrupts(saved_irq);
        return 0;
    }
    if (heap < 0)
        heap = heap_info->current_heap;

    hd = &heap_info->heap_array[heap];

    size += HEADERSIZE;
    size = ROUND(size, ALIGNMENT);

    for (cell = hd->free; cell != 0; cell = cell->next) {
        if ((long)size <= cell->size)
            break;
    }

    if (cell == 0) {
        OS_RestoreInterrupts(saved_irq);
        return 0;
    }

    leftover_size = cell->size - (long)size;
    if (leftover_size < MINOBJSIZE) {
        hd->free = block_list_extract(hd->free, cell);
    } else {
        cell->size = (long)size;

        new_cell = (Cell*)((char*)cell + size);
        new_cell->size = leftover_size;

        new_cell->prev = cell->prev;
        new_cell->next = cell->next;
        if (new_cell->next != 0)
            new_cell->next->prev = new_cell;
        if (new_cell->prev != 0)
            new_cell->prev->next = new_cell;
        else
            hd->free = new_cell;
    }

    hd->allocated = block_list_add_front(hd->allocated, cell);

    OS_RestoreInterrupts(saved_irq);
    return (char*)cell + HEADERSIZE;
}

void OS_FreeToHeap(int id, OSHeapHandle heap, void* ptr)
{
    OSHeapInfo* heap_info;
    HeapDesc* hd;
    Cell* cell;
    OSIntrMode saved_irq = OS_DisableInterrupts();

    heap_info = s_heap_info_table[id];
    if (heap < 0)
        heap = heap_info->current_heap;

    cell = (Cell*)((char*)ptr - HEADERSIZE);
    hd = &heap_info->heap_array[heap];

    hd->allocated = block_list_extract(hd->allocated, cell);
    hd->free = block_list_insert(hd->free, cell);

    OS_RestoreInterrupts(saved_irq);
}

void* OS_InitAlloc(int id, void* arena_start, void* arena_end, int max_heaps)
{
    OSHeapInfo* heap_info;
    u32 array_size;
    int i;
    OSIntrMode saved_irq = OS_DisableInterrupts();

    heap_info = (OSHeapInfo*)arena_start;
    s_heap_info_table[id] = heap_info;

    array_size = sizeof(HeapDesc) * max_heaps;
    heap_info->heap_array = (HeapDesc*)((u32)arena_start + sizeof(OSHeapInfo));
    heap_info->num_heaps = max_heaps;

    for (i = 0; i < heap_info->num_heaps; i++) {
        HeapDesc* hd = &heap_info->heap_array[i];
        hd->size = -1;
        hd->free = hd->allocated = 0;
    }

    heap_info->current_heap = -1;

    arena_start = (void*)((char*)heap_info->heap_array + array_size);
    arena_start = (void*)ROUND(arena_start, ALIGNMENT);
    heap_info->arena_start = arena_start;
    heap_info->arena_end = (void*)TRUNC(arena_end, ALIGNMENT);

    OS_RestoreInterrupts(saved_irq);
    return heap_info->arena_start;
}
