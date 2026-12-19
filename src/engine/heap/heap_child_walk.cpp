#include "nnsys/fnd/nns_foundation.h"

#define NNS_HEAP_OPTION_MASK 0xffu
#define NNS_HEAP_LINK_OFFSET 4

extern "C" {
int sRootListInitialized;
NNSFndList sRootList;

#define OBJ_TO_LINK(list, obj) ((NNSFndLink *)((char *)(obj) + (list)->offset))

NNSiFndHeapHead *FindContainHeap(NNSFndList *list, const void *memBlock) {
    NNSiFndHeapHead *heap = 0;

    while ((heap = (NNSiFndHeapHead *)NNS_FndGetNextListObject(list, heap)) != 0) {
        if (heap->heapStart <= memBlock && memBlock < heap->heapEnd) {
            NNSiFndHeapHead *ret = FindContainHeap(&heap->childList, memBlock);
            if (ret == 0)
                ret = heap;
            return ret;
        }
    }
    return 0;
}

NNSFndList *FindListContainHeap(const void *memBlock) {
    NNSFndList *ret = &sRootList;
    NNSiFndHeapHead *heap = FindContainHeap(&sRootList, memBlock);
    if (heap != 0)
        ret = &heap->childList;
    return ret;
}

void NNSi_FndInitHeapHead(NNSiFndHeapHead *heap, u32 signature, void *heapStart, void *heapEnd,
                          u16 optFlag) {
    heap->signature = signature;
    heap->heapStart = heapStart;
    heap->heapEnd = heapEnd;
    heap->attribute = 0;
    heap->attribute &= ~NNS_HEAP_OPTION_MASK;
    heap->attribute |= optFlag & NNS_HEAP_OPTION_MASK;
    NNS_FndInitList(&heap->childList, NNS_HEAP_LINK_OFFSET);
    if (!sRootListInitialized) {
        NNS_FndInitList(&sRootList, NNS_HEAP_LINK_OFFSET);
        sRootListInitialized = 1;
    }
    NNS_FndAppendListObject(FindListContainHeap(heap), heap);
}

void NNSi_FndFinalizeHeap(NNSiFndHeapHead *heap) {
    NNS_FndRemoveListObject(FindListContainHeap(heap), heap);
}

void NNS_FndInitList(NNSFndList *list, u16 offset) {
    list->headObject = 0;
    list->tailObject = 0;
    list->numObjects = 0;
    list->offset = offset;
}

void SetFirstObject(NNSFndList *list, void *object) {
    NNSFndLink *link = OBJ_TO_LINK(list, object);
    link->nextObject = 0;
    link->prevObject = 0;
    list->headObject = object;
    list->tailObject = object;
    list->numObjects++;
}

void NNS_FndAppendListObject(NNSFndList *list, void *object) {
    if (list->headObject == 0) {
        SetFirstObject(list, object);
    } else {
        NNSFndLink *link = OBJ_TO_LINK(list, object);
        link->prevObject = list->tailObject;
        link->nextObject = 0;
        OBJ_TO_LINK(list, list->tailObject)->nextObject = object;
        list->tailObject = object;
        list->numObjects++;
    }
}

void NNS_FndPrependListObject(NNSFndList *list, void *object) {
    if (list->headObject == 0) {
        SetFirstObject(list, object);
    } else {
        NNSFndLink *link = OBJ_TO_LINK(list, object);
        link->prevObject = 0;
        link->nextObject = list->headObject;
        OBJ_TO_LINK(list, list->headObject)->prevObject = object;
        list->headObject = object;
        list->numObjects++;
    }
}

void NNS_FndInsertListObject(NNSFndList *list, void *target, void *object) {
    if (target == 0) {
        NNS_FndAppendListObject(list, object);
    } else if (target == list->headObject) {
        NNS_FndPrependListObject(list, object);
    } else {
        NNSFndLink *link = OBJ_TO_LINK(list, object);
        void *prevObject = OBJ_TO_LINK(list, target)->prevObject;
        NNSFndLink *prevLink = OBJ_TO_LINK(list, prevObject);
        link->prevObject = prevObject;
        link->nextObject = target;
        prevLink->nextObject = object;
        OBJ_TO_LINK(list, target)->prevObject = object;
        list->numObjects++;
    }
}

void NNS_FndRemoveListObject(NNSFndList *list, void *object) {
    NNSFndLink *link = OBJ_TO_LINK(list, object);
    if (link->prevObject == 0)
        list->headObject = link->nextObject;
    else
        OBJ_TO_LINK(list, link->prevObject)->nextObject = link->nextObject;
    if (link->nextObject == 0)
        list->tailObject = link->prevObject;
    else
        OBJ_TO_LINK(list, link->nextObject)->prevObject = link->prevObject;
    link->prevObject = 0;
    link->nextObject = 0;
    list->numObjects--;
}

void *NNS_FndGetNextListObject(NNSFndList *list, void *object) {
    if (object == 0)
        return list->headObject;
    return OBJ_TO_LINK(list, object)->nextObject;
}

void *NNS_FndGetPrevListObject(NNSFndList *list, void *object) {
    if (object == 0)
        return list->tailObject;
    return OBJ_TO_LINK(list, object)->prevObject;
}
}
