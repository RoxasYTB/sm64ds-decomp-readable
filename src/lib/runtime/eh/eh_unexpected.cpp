#include "runtime/eh_throw_context.h"

void ThrowContext::HandleUnexpected(ActionIterator *it, ExSpecification *spec, unsigned char *action) {
    CatchInfo *catchInfo;
    int off;

    UnwindToAction(it, (char *)action);

    off = spec->mCatchInfoRef;
    catchInfo = (CatchInfo *)(mFP + off);
    catchInfo->mLocation = mLocation;
    catchInfo->mTypeInfo = mThrowType;
    catchInfo->mDtor = mDtor;
    catchInfo->mStackTop = action;

    JumpToLandingPad(it, it->mFuncStart + spec->mPCOffset);
}
