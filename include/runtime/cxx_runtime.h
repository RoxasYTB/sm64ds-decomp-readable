#ifndef MWCPLUSLIB_H
#define MWCPLUSLIB_H

typedef void (*ctor_t)(void*);
typedef void (*dtor_t)(void*);

#ifdef __cplusplus
extern "C" {
#endif
void __cxa_vec_cleanup(void*, unsigned int, unsigned int, dtor_t);
void __cxa_vec_ctor(void*, unsigned int, unsigned int, ctor_t, dtor_t);
#ifdef __cplusplus
}
#endif

struct EhIndexEntry {
    unsigned int start;
    unsigned int size_flags;
    int table;
};

typedef struct EhActionIterator {
    int mFuncStart;
    unsigned char* mActionTable;
    unsigned char* m_action;
    struct EhIndexEntry* indexBegin;
    struct EhIndexEntry* indexEnd;
} EhActionIterator;

typedef char
        ActionIterator_indexBegin_must_be_at_0x0c[(int)&((EhActionIterator*)0)->indexBegin == 0x0c ? 1 : -1];
typedef char ActionIterator_indexEnd_must_be_at_0x10[(int)&((EhActionIterator*)0)->indexEnd == 0x10 ? 1 : -1];
typedef char EhActionIteratorSizeMustBe0x14[sizeof(EhActionIterator) == 0x14 ? 1 : -1];

#endif
