#include "Ov007Fixed.h"
#include "dsmt/math.h"

void Math_FindMinMaxIndices(int *arr, int n, int *pmin, int *pmax) {
    int i;
    int maxv = OV007_INT_MIN;
    int minv = OV007_INT_MAX;
    for (i = 0; i < n; i++) {
        int v = arr[i];
        if (v < minv) {
            *pmin = i;
            minv = v;
        }
        if (v > maxv) {
            *pmax = i;
            maxv = v;
        }
    }
}
