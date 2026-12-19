#include "nnsys/fnd/nns_foundation.h"

#define NNS_HEAP_OPTION_MASK 0xffu
#define NNS_HEAP_LINK_OFFSET 4

extern "C" {
int s_root_list_initialized;
NNSFndList s_root_list;

#define OBJ_TO_LINK(list, obj) ((NNSFndLink *)((char *)(obj) + (list)->offset))

NNSiFndHeapHead* find_contain_heap(NNSFndList* list, const void* memBlock)
{
    NNSiFndHeapHead* heap = 0;

    while ((heap = (NNSiFndHeapHead*)NNS_FndGetNextListObject(list, heap)) != 0) {
        if (heap->heapStart <= memBlock && memBlock < heap->heapEnd) {
            NNSiFndHeapHead* ret = find_contain_heap(&heap->childList, memBlock);
            if (ret == 0)
                ret = heap;
            return ret;
        }
    }
    return 0;
}

NNSFndList* find_list_contain_heap(const void* memBlock)
{
    NNSFndList* ret = &s_root_list;
    NNSiFndHeapHead* heap = find_contain_heap(&s_root_list, memBlock);
    if (heap != 0)
        ret = &heap->childList;
    return ret;
}

void NNSi_FndInitHeapHead(NNSiFndHeapHead* heap, u32 signature, void* heapStart, void* heapEnd, u16 optFlag)
{
    heap->signature = signature;
    heap->heapStart = heapStart;
    heap->heapEnd = heapEnd;
    heap->attribute = 0;
    heap->attribute &= ~NNS_HEAP_OPTION_MASK;
    heap->attribute |= optFlag & NNS_HEAP_OPTION_MASK;
    NNS_FndInitList(&heap->childList, NNS_HEAP_LINK_OFFSET);
    if (!s_root_list_initialized) {
        NNS_FndInitList(&s_root_list, NNS_HEAP_LINK_OFFSET);
        s_root_list_initialized = 1;
    }
    NNS_FndAppendListObject(find_list_contain_heap(heap), heap);
}

void NNSi_FndFinalizeHeap(NNSiFndHeapHead* heap)
{
    NNS_FndRemoveListObject(find_list_contain_heap(heap), heap);
}

void NNS_FndInitList(NNSFndList* list, u16 offset)
{
    list->headObject = 0;
    list->tailObject = 0;
    list->numObjects = 0;
    list->offset = offset;
}

void set_first_object(NNSFndList* list, void* object)
{
    NNSFndLink* link = OBJ_TO_LINK(list, object);
    link->next_object = 0;
    link->prev_object = 0;
    list->headObject = object;
    list->tailObject = object;
    list->numObjects++;
}

void NNS_FndAppendListObject(NNSFndList* list, void* object)
{
    if (list->headObject == 0) {
        set_first_object(list, object);
    } else {
        NNSFndLink* link = OBJ_TO_LINK(list, object);
        link->prev_object = list->tailObject;
        link->next_object = 0;
        OBJ_TO_LINK(list, list->tailObject)->next_object = object;
        list->tailObject = object;
        list->numObjects++;
    }
}

void NNS_FndPrependListObject(NNSFndList* list, void* object)
{
    if (list->headObject == 0) {
        set_first_object(list, object);
    } else {
        NNSFndLink* link = OBJ_TO_LINK(list, object);
        link->prev_object = 0;
        link->next_object = list->headObject;
        OBJ_TO_LINK(list, list->headObject)->prev_object = object;
        list->headObject = object;
        list->numObjects++;
    }
}

void NNS_FndInsertListObject(NNSFndList* list, void* target, void* object)
{
    if (target == 0) {
        NNS_FndAppendListObject(list, object);
    } else if (target == list->headObject) {
        NNS_FndPrependListObject(list, object);
    } else {
        NNSFndLink* link = OBJ_TO_LINK(list, object);
        void* prev_object = OBJ_TO_LINK(list, target)->prev_object;
        NNSFndLink* prev_link = OBJ_TO_LINK(list, prev_object);
        link->prev_object = prev_object;
        link->next_object = target;
        prev_link->next_object = object;
        OBJ_TO_LINK(list, target)->prev_object = object;
        list->numObjects++;
    }
}

void NNS_FndRemoveListObject(NNSFndList* list, void* object)
{
    NNSFndLink* link = OBJ_TO_LINK(list, object);
    if (link->prev_object == 0)
        list->headObject = link->next_object;
    else
        OBJ_TO_LINK(list, link->prev_object)->next_object = link->next_object;
    if (link->next_object == 0)
        list->tailObject = link->prev_object;
    else
        OBJ_TO_LINK(list, link->next_object)->prev_object = link->prev_object;
    link->prev_object = 0;
    link->next_object = 0;
    list->numObjects--;
}

void* NNS_FndGetNextListObject(NNSFndList* list, void* object)
{
    if (object == 0)
        return list->headObject;
    return OBJ_TO_LINK(list, object)->next_object;
}

void* NNS_FndGetPrevListObject(NNSFndList* list, void* object)
{
    if (object == 0)
        return list->tailObject;
    return OBJ_TO_LINK(list, object)->prev_object;
}
}
