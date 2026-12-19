#ifndef PRIVATE_THROW_CONTEXT_H
#define PRIVATE_THROW_CONTEXT_H

#include "base_types.h"
#include "runtime/cxx_runtime.h"

typedef struct EhCatchInfo {
    int m_location;
    int mTypeInfo;
    int m_dtor;
    int mSublocation;
    int mPointerCopy;
    void* mStackTop;
} EhCatchInfo;

typedef struct EhExceptionSpec {
    int m_spec_count;
    int mPCOffset;
    int mCatchInfoRef;
    unsigned char* m_specs;
} EhExceptionSpec;

typedef struct EhThrowFrame {
    int m_gpr[16];

    char* mCallerSP;

    int mFrameSize;

    int mFPInfo;

    u16 mSavedRegMask;

    u8 mArgsPushed;

    u8 mHasFP;

    u8 mFPIsR7;
} EhThrowFrame;

typedef struct EhThrowContext {
    int mThrowType;
    int m_location;
    int m_dtor;

    struct EhCatchInfo* mCatchInfo;

    int mReturnAddr;
    char* mSP;

    char* m_fp;
    EhThrowFrame m_frame;
#ifdef __cplusplus
    u8* FindHandler(struct EhActionCursor*, int*);
    void UnwindToAction(EhActionIterator*, char*);
    void ReadFrameHeader(EhActionIterator*);
    void* UnwindFrame(void*);
    void SetupCatchInfo(int, int);
    void HandleUnexpected(EhActionIterator*, EhExceptionSpec*, unsigned char*);
    void JumpToLandingPad(EhActionIterator*, int);
#endif
} EhThrowContext;

typedef char ThrowContext_args_pushed_must_be_at_0x6a
        [(int)&((EhThrowContext*)0)->m_frame.mArgsPushed == 0x6a ? 1 : -1];
typedef char EhThrowContextSizeMustBe0x70[sizeof(EhThrowContext) == 0x70 ? 1 : -1];

#endif
