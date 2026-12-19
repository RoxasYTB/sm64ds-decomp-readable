#include "base_types.h"
#include "runtime/eh_throw_context.h"

void EhThrowContext::SetupCatchInfo(int off, int add)
{
    EhCatchInfo* info = (EhCatchInfo*)(m_fp + off);
    info->m_location = m_location;
    info->mTypeInfo = mThrowType;
    info->m_dtor = m_dtor;
    u8* typeName = (u8*)mThrowType;
    if (*typeName != '*') {
        info->mSublocation = m_location + add;
        return;
    }
    info->mSublocation = (int)&info->mPointerCopy;
    int* thrown = (int*)m_location;
    info->mPointerCopy = *thrown + add;
}
