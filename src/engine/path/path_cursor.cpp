#include "engine/path/path_cursor.h"
#include "game/game_common.h"

#define PATH_FLAGS_PULL_MASK 0x7f
#define PATH_FLAGS_LOOP      0x80
#define BUILD_TIME_LEN 31

extern "C" {
void ReadFileByPath(const char *path, void *dst, int size);
char sBuildTimePath[12] = "/BUILDTIME";

PathDef *PATH_DEFS;
Vector3_16 *PATH_NODES;
int NUM_PATHS;
char gBuildTimeString[0x20];
int gGlobalTimer;
int gUnusedGlobalTimer;
}

void LoadBuildTimeString(void) {
    ReadFileByPath(sBuildTimePath, gBuildTimeString, BUILD_TIME_LEN);
    gBuildTimeString[BUILD_TIME_LEN] = 0;
}

PathPtr::PathPtr() : def(0), unusedWord(0) {}

void PathPtr::SetDef(PathDef *d)
{
    def = d;
}

unsigned int PathPtr::NumNodes() const
{
    return def->numNodes;
}

unsigned int PathPtr::GetUnk004() const
{
    return def->param;
}

unsigned int PathPtr::GetPullFactor() const
{
    return def->flags & PATH_FLAGS_PULL_MASK;
}

unsigned int PathPtr::Loops() const
{
    return def->flags & PATH_FLAGS_LOOP;
}

void PathPtr::GetNode(Vector3 &node, unsigned int idx) const
{
    Vector3_16 *path = GetNodeTable() + def->firstNode;
    node.x = path[idx].x << 12;
    node.y = path[idx].y << 12;
    node.z = path[idx].z << 12;
}

void PathPtr::SetNodeTable(void *nodes)
{
    PATH_NODES = (Vector3_16 *)nodes;
}

Vector3_16 *PathPtr::GetNodeTable() {
    return PATH_NODES;
}

void PathPtr::SetPathTable(PathDef *defs, int numPaths)
{
    PATH_DEFS = defs;
    NUM_PATHS = numPaths;
}

void PathPtr::FromID(unsigned int id)
{
    SetDef(PATH_DEFS + id);
}
