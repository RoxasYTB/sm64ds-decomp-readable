#ifndef PATHPTR_H
#define PATHPTR_H
#include "base_types.h"

struct Vector3;
struct Vector3_16;

struct PathDef {
    u16 firstNode;
    u8  numNodes;
    u8  pad_003;
    u8  param;
    u8  flags;
};

struct PathPtr {
    struct PathDef *def;
    s32 unusedWord;
#ifdef __cplusplus

    PathPtr();
    void FromID(unsigned int id);
    unsigned int Loops() const;
    unsigned int NumNodes() const;
    unsigned int GetPullFactor() const;
    unsigned int GetUnk004() const;
    void GetNode(Vector3 &node, unsigned int idx) const;
    void SetDef(PathDef *def);
    static void SetPathTable(PathDef *defs, int numPaths);
    static void SetNodeTable(void *nodes);
    static Vector3_16 *GetNodeTable();
#endif
};

typedef char PathDef_size_must_be_0x6[sizeof(struct PathDef) == 0x6 ? 1 : -1];
typedef char PathPtr_size_must_be_0x8[sizeof(struct PathPtr) == 0x8 ? 1 : -1];

#endif
