#include "runtime/eh_throw_context.h"

void EhThrowContext::HandleUnexpected(EhActionIterator* it, EhExceptionSpec* spec, unsigned char* action)
{
    EhCatchInfo* catch_info;
    int off;

    UnwindToAction(it, (char*)action);

    off = spec->mCatchInfoRef;
    catch_info = (EhCatchInfo*)(mFP + off);
    catch_info->mLocation = mLocation;
    catch_info->mTypeInfo = mThrowType;
    catch_info->mDtor = mDtor;
    catch_info->mStackTop = action;

    JumpToLandingPad(it, it->mFuncStart + spec->mPCOffset);
}
