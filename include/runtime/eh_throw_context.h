#ifndef PRIVATE_THROW_CONTEXT_H
#define PRIVATE_THROW_CONTEXT_H

#include "base_types.h"
#include "runtime/cxx_runtime.h"

typedef struct CatchInfo {
    int mLocation;
    int mTypeInfo;
    int mDtor;
    int mSublocation;
    int mPointerCopy;
    void *mStackTop;
} CatchInfo;

typedef struct ExSpecification {
    int mSpecCount;
    int mPCOffset;
    int mCatchInfoRef;
    unsigned char *mSpecs;
} ExSpecification;

typedef struct ThrowFrame {
    int mGPR[16];

    char *mCallerSP;

    int mFrameSize;

    int mFPInfo;

    u16 mSavedRegMask;

    u8 mArgsPushed;

    u8 mHasFP;

    u8 mFPIsR7;
} ThrowFrame;

typedef struct ThrowContext {
    int mThrowType;
    int mLocation;
    int mDtor;

    struct CatchInfo *mCatchInfo;

    int mReturnAddr;
    char *mSP;

    char *mFP;
    ThrowFrame mFrame;
#ifdef __cplusplus
    u8 *FindHandler(struct ActionCursor *, int *);
    void UnwindToAction(ActionIterator *, char *);
    void ReadFrameHeader(ActionIterator *);
    void *UnwindFrame(void *);
    void SetupCatchInfo(int, int);
    void HandleUnexpected(ActionIterator *, ExSpecification *, unsigned char *);
    void JumpToLandingPad(ActionIterator *, int);
#endif
} ThrowContext;

typedef char ThrowContext_args_pushed_must_be_at_0x6a
    [(int)&((ThrowContext *)0)->mFrame.mArgsPushed == 0x6a ? 1 : -1];
typedef char ThrowContext_must_be_0x70_bytes[sizeof(ThrowContext) == 0x70 ? 1 : -1];

#endif
