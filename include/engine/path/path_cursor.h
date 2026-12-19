#ifndef PATHPTR_H
#define PATHPTR_H
#include "base_types.h"

struct Vector3;
struct Vector316;

struct PathDef {
    u16 first_node;
    u8  numNodes;
    u8  pad_003;
    u8  param;
    u8  flags;
};

struct PathPtr {
    struct PathDef *def;
    s32 unused_word;
#ifdef __cplusplus

    PathPtr();
    void from_id(unsigned int id);
    unsigned int Loops() const;
    unsigned int NumNodes() const;
    unsigned int get_pull_factor() const;
    unsigned int get_unk004() const;
    void get_node(Vector3 &node, unsigned int idx) const;
    void set_def(PathDef *def);
    static void set_path_table(PathDef *defs, int num_paths);
    static void set_node_table(void *nodes);
    static Vector316 *get_node_table();
#endif
};

typedef char PathDefSizeMustBe0x6[sizeof(struct PathDef) == 0x6 ? 1 : -1];
typedef char PathPtrSizeMustBe0x8[sizeof(struct PathPtr) == 0x8 ? 1 : -1];

#endif
