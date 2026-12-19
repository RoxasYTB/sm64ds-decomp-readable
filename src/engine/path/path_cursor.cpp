#include "engine/path/path_cursor.h"
#include "game/game_common.h"

#define PATH_FLAGS_PULL_MASK 0x7f
#define PATH_FLAGS_LOOP      0x80
#define BUILD_TIME_LEN 31

extern "C" {
void read_file_by_path(const char* path, void* dst, int size);
char s_build_time_path[12] = "/BUILDTIME";

PathDef* PATH_DEFS;
Vector316* PATH_NODES;
int NUM_PATHS;
char g_build_time_string[0x20];
int g_global_timer;
int g_unused_global_timer;
}

void load_build_time_string(void)
{
    read_file_by_path(s_build_time_path, g_build_time_string, BUILD_TIME_LEN);
    g_build_time_string[BUILD_TIME_LEN] = 0;
}

PathPtr::PathPtr()
    : def(0)
    , unused_word(0)
{ }

void PathPtr::set_def(PathDef* d)
{
    def = d;
}

unsigned int PathPtr::NumNodes() const
{
    return def->numNodes;
}

unsigned int PathPtr::get_unk004() const
{
    return def->param;
}

unsigned int PathPtr::get_pull_factor() const
{
    return def->flags & PATH_FLAGS_PULL_MASK;
}

unsigned int PathPtr::Loops() const
{
    return def->flags & PATH_FLAGS_LOOP;
}

void PathPtr::get_node(Vector3& node, unsigned int idx) const
{
    Vector316* path = get_node_table() + def->first_node;
    node.x = path[idx].x << 12;
    node.y = path[idx].y << 12;
    node.z = path[idx].z << 12;
}

void PathPtr::set_node_table(void* nodes)
{
    PATH_NODES = (Vector316*)nodes;
}

Vector316* PathPtr::get_node_table()
{
    return PATH_NODES;
}

void PathPtr::set_path_table(PathDef* defs, int num_paths)
{
    PATH_DEFS = defs;
    NUM_PATHS = num_paths;
}

void PathPtr::from_id(unsigned int id)
{
    set_def(PATH_DEFS + id);
}
