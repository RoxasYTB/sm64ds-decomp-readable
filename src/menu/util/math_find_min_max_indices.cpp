#include "menu/util/fixed_point.h"
#include "menu/util/menu_math.h"

void math_find_min_max_indices(int* arr, int n, int* pmin, int* pmax)
{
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
