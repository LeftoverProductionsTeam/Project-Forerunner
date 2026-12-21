/* Exercise the production HMV reader and writer with Spark output. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "forge_files.c"
#define TRUE 1
#define FALSE 0
typedef int boolean;
typedef float real;
static real forge_catalog_grid;
/* 300 loaded definitions. Matching eligible item is beyond the first page. */
#define NONE (-1)
struct tag_iterator { long index; };
static int guest, remote, roster_checks;
static int forge_has_remote_players(void) { roster_checks++; return remote; }
static int game_in_progress(void) { return TRUE; }
static int network_game_forge_hosting(void) { return TRUE; }
static int network_game_host_cheats_refused(void) { return FALSE; }
static int network_game_distributed_client(void) { return guest; }
static void tag_iterator_new(struct tag_iterator *it, long group) { it->index = 0; }
static long tag_iterator_next(struct tag_iterator *it) { return it->index < 300 ? it->index++ : NONE; }
static int forge_catalog_definition_allowed(long definition, long group) { return definition != 298; }
static char const *tag_get_name(long definition) { return definition >= 298 ? "weapons\\assault_rifle" : "weapons\\pistol"; }
#include "search.inc"
#include "version.inc"

static unsigned char bytes[FORGE_FILE_MAXIMUM_SIZE];
static struct forge_file_layout layout;

int main(int argc, char **argv)
{
    FILE *file;
    char why[256] = {0};
    int size, status;
    long catalog[256];
    if (argc != 2 && argc != 3) return 1;
    if (cheats_forge_catalog_search(1, catalog, 256, "") != 256 ||
        cheats_forge_catalog_search(1, catalog, 256, "assault rifle") != 1 || catalog[0] != 299) return 10;
    if (cheats_forge_catalog_search('scen', catalog, 256, "rifle") != 1 || roster_checks != 1) return 12;
    remote = 1;
    if (cheats_forge_catalog_search('scen', catalog, 256, "") || roster_checks != 2) return 13;
    guest = 1;
    if (cheats_forge_catalog_search(1, catalog, 256, "rifle")) return 11;
    if (cheats_forge_grid(FALSE) || cheats_forge_grid(TRUE) != .05f ||
        cheats_forge_grid(TRUE) != .25f || cheats_forge_grid(TRUE) != .5f ||
        cheats_forge_grid(TRUE) || fabsf(forge_catalog_snap(-1.12f,.1f,.25f)+1.15f) > .0001f ||
        fabsf(forge_catalog_snap(1.39f,.1f,.25f)-1.35f) > .0001f) return 8;
    if (!forge_search_matches("vehicles\\ghost_mp", "ost m") ||
        !forge_search_matches("weapons\\assault rifle", "ASSAULT-RIFLE") ||
        forge_search_matches("vehicles\\ghost_mp", "vehicles") ||
        forge_search_matches(NULL, "x") || !forge_search_matches("ghost", "")) return 2;
    file = fopen(argv[1], "rb");
    if (!file) return 3;
    size = (int)fread(bytes, 1, sizeof(bytes), file);
    fclose(file);
    if (forge_file_decode(bytes, size, argc == 3 ? "b30" : "beavercreek", &layout, why, sizeof(why)) != _forge_file_ok)
    {
        puts(why);
        return 4;
    }
    if (argc == 3)
    {
        if (layout.record_count != 1 || layout.path_count != 1 || layout.records[0].flags != 0x11 ||
            strcmp(layout.paths[0].path, "scenery\\c_storage\\c_storage") ||
            strcmp(layout.description, "Spark Live 13") ||
            fabsf(layout.records[0].position[0] - 29.490856f) > .00001f) return 9;
    }
    else if (layout.record_count != 2 || layout.path_count != 1 ||
        strcmp(layout.paths[0].path, "powerups\\over shield") ||
        !(layout.records[0].flags & 0x10) || !(layout.records[1].flags & 0x20) ||
        fabsf(layout.records[1].angles[0] - .78539816f) > .00001f ||
        layout.records[1].position[0] != 9.f) return 5;
    size = forge_file_encode(&layout, bytes, sizeof(bytes), &status);
    if (size <= 0 || status != _forge_file_ok) return 6;
    /* A concurrent Spark edit can keep both the default credits and file size. */
    forge_hmv_version = forge_slot_fingerprint(bytes, size);
    forge_sidecar_version = forge_slot_fingerprint("abc", 3);
    if (forge_slot_changed(forge_hmv_version, forge_slot_fingerprint(bytes, size)) ||
        !forge_slot_changed(forge_hmv_version, forge_slot_fingerprint(NULL, 0)) ||
        !forge_slot_changed(forge_sidecar_version, forge_slot_fingerprint("abd", 3))) return 20;
    float original_x = layout.records[0].position[0];
    layout.records[0].position[0] += 1.f;
    if (forge_file_encode(&layout, bytes, sizeof(bytes), &status) != size ||
        !forge_slot_changed(forge_hmv_version, forge_slot_fingerprint(bytes, size))) return 21;
    layout.records[0].position[0] = original_x;
    if (forge_file_encode(&layout, bytes, sizeof(bytes), &status) != size ||
        forge_slot_changed(forge_hmv_version, forge_slot_fingerprint(bytes, size))) return 22;
    file = fopen("returned.hmv", "wb");
    if (!file || fwrite(bytes, 1, size, file) != (size_t)size || fclose(file)) return 7;
    return 0;
}
