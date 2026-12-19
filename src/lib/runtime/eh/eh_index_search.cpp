#include "runtime/cxx_runtime.h"

struct EhIndexEntry* EH_SearchIndexTable(struct EhIndexEntry* base, int count, unsigned int key)
{
    int lo = 0, hi = count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) >> 1;
        struct EhIndexEntry* e = &base[mid];
        unsigned int v = e->start;
        if (key < v) {
            hi = mid - 1;
        } else if (key > v + (e->size_flags & ~1u)) {
            lo = mid + 1;
        } else {
            return e;
        }
    }
    return 0;
}
