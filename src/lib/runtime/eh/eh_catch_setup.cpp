#include "base_types.h"
#include "runtime/eh_throw_context.h"

void EhThrowContext::SetupCatchInfo(int off, int add)
{
    EhCatchInfo* info = (EhCatchInfo*)(mFP + off);
    info->mLocation = mLocation;
    info->mTypeInfo = mThrowType;
    info->mDtor = mDtor;
    u8* typeName = (u8*)mThrowType;
    if (*typeName != '*') {
        info->mSublocation = mLocation + add;
        return;
    }
    info->mSublocation = (int)&info->mPointerCopy;
    int* thrown = (int*)mLocation;
    info->mPointerCopy = *thrown + add;
}
