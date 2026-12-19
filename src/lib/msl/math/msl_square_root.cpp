#include "base_types.h"
#include "nitro/cp/cp_square_root.h"

namespace CoreLib {
int sqrt(unsigned long long x)
{
    CP_SetSqrt64(x << 2);
    return ((s32)CP_GetSqrtResult32() + 1) >> 1;
}
}

struct ZeroVector3s {
    short x;
    short y;
    short z;

    ZeroVector3s()
        : x(0)
        , y(0)
        , z(0)
    { }
    ~ZeroVector3s();
};

ZeroVector3s gZeroRotation;
