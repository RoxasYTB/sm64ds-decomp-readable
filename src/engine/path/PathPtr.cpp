//cpp
/* PathPtr -- a read cursor over one entry of the level's path table.
 *
 * FromID binds the handle to the id'th PathDef; the accessors read through
 * def, and GetNode walks the shared flat table of 6-byte (three s16) node
 * records that def->firstNode indexes into. The table helpers are the
 * class's own plumbing: LoadPathObjects hands it the definition table and
 * LoadPathNodeObjects the node table (src/game/stages/LevelObjects.cpp).
 *
 * mwccarm emits .text in reverse source order, so the definitions below run
 * ROM-descending; the roster above reads ROM-ascending.
 *
 * leftovers:
 * - GetUnk004 keeps the decompiler name (renaming the method would rename
 *   the mangled symbol tree-wide). It returns PathDef::param, a per-path
 *   byte: ApplyCurrentFlow indexes sCurrentFlowScales with it, and
 *   UpdateParallelTrackingCamera reads 0xff as no cap, else a cap << 12.
 * - LoadBuildTimeString is unrelated to paths: it reads the ROM file
 *   sBuildTimePath names ("/BUILDTIME", here "2005-01-13 08:50:39
 *   Administrator") into gBuildTimeString, at most 0x1f chars plus a forced
 *   NUL, via ReadFileByPath. Both globals keep their linker names. */
#include "PathPtr.h"
#include "common.h"

#define PATH_FLAGS_PULL_MASK 0x7f /* GetPullFactor: the low seven bits of flags */
#define PATH_FLAGS_LOOP      0x80 /* Loops: the top bit of flags */
#define BUILD_TIME_LEN 31 /* characters read from the build time file; the string is zero-terminated after them */

extern "C" {
void ReadFileByPath(const char *path, void *dst, int size);
/* ROM path LoadBuildTimeString passes to ReadFileByPath. The twelfth byte is the NUL pad. */
char sBuildTimePath[12] = "/BUILDTIME";
/* PATH_DEFS through the administrator name buffer, then the two words that
 * finish the claimed BSS run. One claim, the symbols.txt names. */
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
