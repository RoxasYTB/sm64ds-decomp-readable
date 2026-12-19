#ifndef CLPS_BLOCK_REF_H
#define CLPS_BLOCK_REF_H

struct CLPSBlock;

struct CLPSBlockRef {
    CLPSBlock *ptr;

    CLPSBlockRef();
    ~CLPSBlockRef();
    CLPSBlockRef &operator=(CLPSBlock &block);
};

typedef char CLPSBlockRefSizeMustBe0x4[
    sizeof(CLPSBlockRef) == 0x4 ? 1 : -1];

#endif
