#ifndef MWCPLUSLIB_H
#define MWCPLUSLIB_H

typedef void (*ctor_t)(void *);
typedef void (*dtor_t)(void *);

#ifdef __cplusplus
extern "C" {
#endif
void __cxa_vec_cleanup(void *, unsigned int, unsigned int, dtor_t);
void __cxa_vec_ctor(void *, unsigned int, unsigned int, ctor_t, dtor_t);
#ifdef __cplusplus
}
#endif

struct EHIndexEntry {
    unsigned int start;
    unsigned int sizeFlags;
    int table;
};

typedef struct ActionIterator {
    int mFuncStart;
    unsigned char *mActionTable;
    unsigned char *mAction;
    struct EHIndexEntry *indexBegin;
    struct EHIndexEntry *indexEnd;
} ActionIterator;

typedef char
    ActionIterator_indexBegin_must_be_at_0x0c[(int)&((ActionIterator *)0)->indexBegin == 0x0c ? 1
                                                                                              : -1];
typedef char
    ActionIterator_indexEnd_must_be_at_0x10[(int)&((ActionIterator *)0)->indexEnd == 0x10 ? 1 : -1];
typedef char ActionIterator_must_be_0x14_bytes[sizeof(ActionIterator) == 0x14 ? 1 : -1];

#endif
