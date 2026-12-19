#include "runtime/cxx_runtime.h"

struct EHIndexEntry* EH_SearchIndexTable(struct EHIndexEntry* base, int count, unsigned int key)
{
    int lo = 0, hi = count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) >> 1;
        struct EHIndexEntry* e = &base[mid];
        unsigned int v = e->start;
        if (key < v) {
            hi = mid - 1;
        } else if (key > v + (e->sizeFlags & ~1u)) {
            lo = mid + 1;
        } else {
            return e;
        }
    }
    return 0;
}
