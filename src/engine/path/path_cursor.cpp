#include "engine/path/path_cursor.h"
#include "game/game_common.h"

#define PATH_FLAGS_PULL_MASK 0x7f
#define PATH_FLAGS_LOOP      0x80
#define BUILD_TIME_LEN 31

extern "C" {
void read_file_by_path(const char* path, void* dst, int size);
char s_build_time_path[12] = "/BUILDTIME";

PathInfo* g_path_infos;
Vector316* g_path_points;
int g_path_count;
char g_build_time_string[0x20];
int g_global_timer;
int g_unused_global_timer;
}

void load_build_time_string(void)
{
    read_file_by_path(s_build_time_path, g_build_time_string, BUILD_TIME_LEN);
    g_build_time_string[BUILD_TIME_LEN] = 0;
}

PathRef::PathRef()
    : def(0)
    , unused_word(0)
{ }

void PathRef::set_def(PathInfo* d)
{
    def = d;
}

unsigned int PathRef::count_points() const
{
    return def->numNodes;
}

unsigned int PathRef::get_unk004() const
{
    return def->param;
}

unsigned int PathRef::get_pull_factor() const
{
    return def->flags & PATH_FLAGS_PULL_MASK;
}

unsigned int PathRef::is_looping() const
{
    return def->flags & PATH_FLAGS_LOOP;
}

void PathRef::get_node(FxVec3& node, unsigned int idx) const
{
    Vector316* path = get_node_table() + def->first_node;
    node.x = path[idx].x << 12;
    node.y = path[idx].y << 12;
    node.z = path[idx].z << 12;
}

void PathRef::set_node_table(void* nodes)
{
    g_path_points = (Vector316*)nodes;
}

Vector316* PathRef::get_node_table()
{
    return g_path_points;
}

void PathRef::set_path_table(PathInfo* defs, int num_paths)
{
    g_path_infos = defs;
    g_path_count = num_paths;
}

void PathRef::from_id(unsigned int id)
{
    set_def(g_path_infos + id);
}
