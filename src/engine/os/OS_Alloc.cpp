#include "nitro/os/system.h"
#include "nitro/os/alloc.h"

#define ALIGNMENT 32
#define ROUND(n, a) (((u32)(n) + (a) - 1) & ~((a) - 1))
#define TRUNC(n, a) (((u32)(n)) & ~((a) - 1))

typedef struct Cell {
    struct Cell *prev;
    struct Cell *next;
    long size;
} Cell;

typedef struct HeapDesc {
    long size;
    Cell *free;
    Cell *allocated;
} HeapDesc;

typedef struct OSHeapInfo {
    int currentHeap;
    int numHeaps;
    void *arenaStart;
    void *arenaEnd;
    HeapDesc *heapArray;
} OSHeapInfo;

#define HEADERSIZE ROUND(sizeof(Cell), ALIGNMENT)
#define MINOBJSIZE (HEADERSIZE + ALIGNMENT)

extern "C" {
OSHeapInfo *OSiHeapInfo[9];

Cell *DLAddFront(Cell *list, Cell *cell) {
    cell->next = list;
    cell->prev = 0;
    if (list != 0)
        list->prev = cell;
    return cell;
}

Cell *DLExtract(Cell *list, Cell *cell) {
    if (cell->next != 0)
        cell->next->prev = cell->prev;
    if (cell->prev == 0)
        return cell->next;
    cell->prev->next = cell->next;
    return list;
}

Cell *DLInsert(Cell *original, Cell *inserted) {
    Cell *prevCell = 0;
    Cell *nextCell = original;

    for (; nextCell != 0; prevCell = nextCell, nextCell = nextCell->next) {
        if (inserted <= nextCell)
            break;
    }

    inserted->next = nextCell;
    inserted->prev = prevCell;
    if (nextCell != 0) {
        nextCell->prev = inserted;
        if ((char *)inserted + inserted->size == (char *)nextCell) {
            inserted->size += nextCell->size;
            nextCell = nextCell->next;
            inserted->next = nextCell;
            if (nextCell != 0)
                nextCell->prev = inserted;
        }
    }
    if (prevCell != 0) {
        prevCell->next = inserted;
        if ((char *)prevCell + prevCell->size == (char *)inserted) {
            prevCell->size += inserted->size;
            prevCell->next = nextCell;
            if (nextCell != 0)
                nextCell->prev = prevCell;
        }
        return original;
    }
    return inserted;
}

void *OS_AllocFromHeap(int id, OSHeapHandle heap, u32 size) {
    OSHeapInfo *heapInfo;
    HeapDesc *hd;
    Cell *cell;
    Cell *newCell;
    long leftoverSize;
    OSIntrMode enabled = OS_DisableInterrupts();

    heapInfo = OSiHeapInfo[id];
    if (heapInfo == 0) {
        OS_RestoreInterrupts(enabled);
        return 0;
    }
    if (heap < 0)
        heap = heapInfo->currentHeap;

    hd = &heapInfo->heapArray[heap];

    size += HEADERSIZE;
    size = ROUND(size, ALIGNMENT);

    for (cell = hd->free; cell != 0; cell = cell->next) {
        if ((long)size <= cell->size)
            break;
    }

    if (cell == 0) {
        OS_RestoreInterrupts(enabled);
        return 0;
    }

    leftoverSize = cell->size - (long)size;
    if (leftoverSize < MINOBJSIZE) {
        hd->free = DLExtract(hd->free, cell);
    } else {
        cell->size = (long)size;

        newCell = (Cell *)((char *)cell + size);
        newCell->size = leftoverSize;

        newCell->prev = cell->prev;
        newCell->next = cell->next;
        if (newCell->next != 0)
            newCell->next->prev = newCell;
        if (newCell->prev != 0)
            newCell->prev->next = newCell;
        else
            hd->free = newCell;
    }

    hd->allocated = DLAddFront(hd->allocated, cell);

    OS_RestoreInterrupts(enabled);
    return (char *)cell + HEADERSIZE;
}

void OS_FreeToHeap(int id, OSHeapHandle heap, void *ptr) {
    OSHeapInfo *heapInfo;
    HeapDesc *hd;
    Cell *cell;
    OSIntrMode enabled = OS_DisableInterrupts();

    heapInfo = OSiHeapInfo[id];
    if (heap < 0)
        heap = heapInfo->currentHeap;

    cell = (Cell *)((char *)ptr - HEADERSIZE);
    hd = &heapInfo->heapArray[heap];

    hd->allocated = DLExtract(hd->allocated, cell);
    hd->free = DLInsert(hd->free, cell);

    OS_RestoreInterrupts(enabled);
}

void *OS_InitAlloc(int id, void *arenaStart, void *arenaEnd, int maxHeaps) {
    OSHeapInfo *heapInfo;
    u32 arraySize;
    int i;
    OSIntrMode enabled = OS_DisableInterrupts();

    heapInfo = (OSHeapInfo *)arenaStart;
    OSiHeapInfo[id] = heapInfo;

    arraySize = sizeof(HeapDesc) * maxHeaps;
    heapInfo->heapArray = (HeapDesc *)((u32)arenaStart + sizeof(OSHeapInfo));
    heapInfo->numHeaps = maxHeaps;

    for (i = 0; i < heapInfo->numHeaps; i++) {
        HeapDesc *hd = &heapInfo->heapArray[i];
        hd->size = -1;
        hd->free = hd->allocated = 0;
    }

    heapInfo->currentHeap = -1;

    arenaStart = (void *)((char *)heapInfo->heapArray + arraySize);
    arenaStart = (void *)ROUND(arenaStart, ALIGNMENT);
    heapInfo->arenaStart = arenaStart;
    heapInfo->arenaEnd = (void *)TRUNC(arenaEnd, ALIGNMENT);

    OS_RestoreInterrupts(enabled);
    return heapInfo->arenaStart;
}
}
