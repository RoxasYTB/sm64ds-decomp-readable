#include "runtime/eh_throw_context.h"

void ThrowContext::HandleUnexpected(ActionIterator* it, ExSpecification* spec, unsigned char* action)
{
    CatchInfo* catch_info;
    int off;

    UnwindToAction(it, (char*)action);

    off = spec->mCatchInfoRef;
    catch_info = (CatchInfo*)(mFP + off);
    catch_info->mLocation = mLocation;
    catch_info->mTypeInfo = mThrowType;
    catch_info->mDtor = mDtor;
    catch_info->mStackTop = action;

    JumpToLandingPad(it, it->mFuncStart + spec->mPCOffset);
}
