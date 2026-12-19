#include "menu/util/fixed_point.h"
#include "menu/util/menu_math.h"

void math_find_min_max_indices(int* arr, int count, int* pmin, int* pmax)
{
    int index;
    int maxv = OV007_INT_MIN;
    int minv = OV007_INT_MAX;
    for (index = 0; index < count; index++) {
        int v = arr[index];
        if (v < minv) {
            *pmin = index;
            minv = v;
        }
        if (v > maxv) {
            *pmax = index;
            maxv = v;
        }
    }
}
