#include "base_types.h"
#include "runtime/eh_throw_context.h"

void ThrowContext::SetupCatchInfo(int off, int add) {
    CatchInfo *info = (CatchInfo *)(mFP + off);
    info->mLocation = mLocation;
    info->mTypeInfo = mThrowType;
    info->mDtor = mDtor;
    u8 *typeName = (u8 *)mThrowType;
    if (*typeName != '*') {
        info->mSublocation = mLocation + add;
        return;
    }
    info->mSublocation = (int)&info->mPointerCopy;
    int *thrown = (int *)mLocation;
    info->mPointerCopy = *thrown + add;
}
