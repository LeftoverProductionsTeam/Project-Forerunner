#include <assert.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <strings.h>
#define _stricmp strcasecmp
#endif
#define NONE (-1)
typedef void *HANDLE;
static int deny;
static void *system_malloc(size_t bytes) { return deny ? NULL : malloc(bytes); }
#define system_free free
#include "under_test.inc"

int main(void)
{
    char names[] = "Rifle\0rifle\0Torch\0Laser\0";
    struct ce_resource items[] = {{900,0,0},{0,0,0},{6,0,0},{12,0,0},{18,0,0}};
    struct ce_resource_map map = {NULL,0,5,items,names,sizeof(names)-1,NULL};
    char long_name[257];
    int i;
    for (i = 0; i < 2; i++) {
        deny = (i == 0);
        ce_index_paths(&map);
        assert((map.path_index != NULL) == i);
        assert(ce_resource_by_path(&map, "RIFLE") == 1);
        assert(ce_resource_by_path(&map, "torch") == 3);
        assert(ce_resource_by_path(&map, "LASER") == 4);
        assert(ce_resource_by_path(&map, "absent") == NONE);
        assert(ce_resource_hashed(&map, ce_path_hash("rifle"), NULL) == 1);
        assert(ce_resource_hashed(&map, ce_path_hash("torch"), NULL) == 3);
        assert(ce_resource_hashed(&map, ce_path_hash("laser"), "missing") == NONE);
        free(map.path_index);
        map.path_index = NULL;
    }
    names[0]=(char)0xe3;
    ce_index_paths(&map);
    assert(!map.path_index && ce_resource_by_path(&map, "rifle") == 2);
    memset(long_name, 'x', sizeof(long_name)-1);
    long_name[256] = 0;
    map.paths = long_name;
    map.paths_size = 256;
    ce_index_paths(&map);
    assert(!map.path_index && ce_resource_by_path(&map, long_name) == 1);
    return 0;
}
