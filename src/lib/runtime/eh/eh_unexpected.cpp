#include "runtime/eh_throw_context.h"

void EhThrowContext::HandleUnexpected(EhActionIterator* it, EhExceptionSpec* spec, unsigned char* action)
{
    EhCatchInfo* catch_info;
    int off;

    UnwindToAction(it, (char*)action);

    off = spec->mCatchInfoRef;
    catch_info = (EhCatchInfo*)(m_fp + off);
    catch_info->m_location = m_location;
    catch_info->mTypeInfo = mThrowType;
    catch_info->m_dtor = m_dtor;
    catch_info->mStackTop = action;

    JumpToLandingPad(it, it->mFuncStart + spec->mPCOffset);
}
