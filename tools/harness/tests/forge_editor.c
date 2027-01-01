/* Exercise the production HMV reader and writer with Spark output. */
#include <stdio.h>
#include <stdlib.h>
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
typedef struct { real i,j,k; } real_vector3d;
typedef union { struct { real yaw,pitch,roll; }; real n[3]; } real_euler_angles3d;
#define arctangent atan2f
struct object_datum { struct { real_vector3d position,forward,up; short owner_team_index; } object; };
static real_vector3d forge_live_position, forge_live_forward={1,0,0}, forge_live_up={0,0,1};
static long forge_live_handle=7;
static unsigned int forge_live_edit_revision=4, edits=4;
static unsigned int cheats_forge_edit_revision(long handle) { return handle==7 ? edits : 0; }
static float dot_product3d(const real_vector3d *a,const real_vector3d *b) {
    return a->i*b->i+a->j*b->j+a->k*b->k;
}
static float distance_squared3d(const real_vector3d *a,const real_vector3d *b) {
    real_vector3d d={a->i-b->i,a->j-b->j,a->k-b->k};
    return dot_product3d(&d,&d);
}
#define square_root sqrtf
#define cosine cosf
#define sine sinf
#include "pose.inc"
typedef struct { float n[3]; } real_point3d;
struct forge_sidecar_placement { int object; float scale; unsigned char physics; };
#ifndef _WIN32
#include <strings.h>
#define _strnicmp strncasecmp
#endif
#define FORGE_SIDECAR_OBJECTS 3
#define forge_copy_scale_supported(x) 1
#define forge_sidecar_object(a,b) 0
#define forge_sidecar_base_matches(a,b) (!strcmp(a,b))
#include "credit.inc"
static int credit_test(const char *name)
{
    const char *author;
    short count;
    char text[256];
    char duplicate[]="[OpenCE Forge Map]\nBase Map: beavercreek\nAuthor: A\nauthor: B\n[ForgeState]\n";
    snprintf(text,sizeof text,"[OpenCE Forge Map]\r\nBase Map: beavercreek\r\nAuthor: %s\r\n[ForgeState]\r\n",name);
    if (!forge_sidecar_parse(text,"beavercreek",NULL,&count,&author) || !author ||
        strcmp(name,author) || forge_sidecar_credit_matches(author)) return 0;
    forge_sidecar_credit_load(author);
    forge_sidecar_version=forge_slot_fingerprint("abc",3);
    if (!forge_sidecar_credit_matches(name) || forge_sidecar_credit_matches("Other") ||
        forge_sidecar_parse(duplicate,"beavercreek",NULL,&count,&author)) return 0;
    forge_sidecar_credit_load("");
    if (*forge_layout_author()) return 0;
    forge_sidecar_credit_load("1234567890123456789012345678901234567890");
    return forge_hmv_metadata.credit_unavailable;
}
static unsigned int base_crc;
static int physics_ready, allow_tag;
#define FORGE_SIDECAR_OBJECTS 3
#define cache_files_get_checksum() base_crc
#define forge_physics_supported() physics_ready
#define forge_layout_placement(group,path,...) (allow_tag && (group) == 'eqip' && *(path))
static boolean valid_real_point3d(const real_point3d *p) {
    return isfinite(p->n[0]) && isfinite(p->n[1]) && isfinite(p->n[2]);
}
#include "placement.inc"
#include "campaign.inc"

static int pose_round_trip(real_euler_angles3d input)
{
    real_euler_angles3d saved;
    real_vector3d f,u,restored_f,restored_u;
    forge_layout_axes(&input,&f,&u);
    forge_layout_angles(&f,&u,&saved);
    forge_layout_axes(&saved,&restored_f,&restored_u);
    return fabsf(f.i-restored_f.i)<1e-5f && fabsf(f.j-restored_f.j)<1e-5f && fabsf(f.k-restored_f.k)<1e-5f &&
        fabsf(u.i-restored_u.i)<1e-5f && fabsf(u.j-restored_u.j)<1e-5f && fabsf(u.k-restored_u.k)<1e-5f;
}

static unsigned char bytes[FORGE_FILE_MAXIMUM_SIZE];
static struct forge_file_layout layout;

int main(int argc, char **argv)
{
    FILE *file;
    char why[256] = {0};
    int size, status;
    long catalog[256];
    struct forge_sidecar_placement placements[3];
    struct object_datum copy={{forge_live_position,forge_live_forward,forge_live_up}};
    if (forge_live_changed(7,&copy,FALSE) || !forge_live_changed(8,&copy,FALSE)) return 24;
    edits+=2; /* Move and Undo, before the following readback. */
    if (!forge_live_changed(7,&copy,FALSE) || forge_live_changed(7,&copy,TRUE)) return 25;
    forge_live_edit_revision=edits;
    if (forge_live_changed(7,&copy,FALSE)) return 26;
    copy.object.position.i+=.125f;
    if (!forge_live_changed(7,&copy,FALSE) || !forge_live_changed(7,&copy,TRUE)) return 27;
    if (argc == 4 && !strcmp(argv[2], "seed")) {
        strcpy(layout.map_name, "b30");
        layout.map_hash = strtoul(argv[3], NULL, 10);
        strcpy(layout.title, "Campaign");
        strcpy(layout.description, "Spark Live 13");
        layout.record_count = layout.path_count = 1;
        layout.paths[0].group_tag = 'scen';
        strcpy(layout.paths[0].path, "scenery\\c_storage\\c_storage");
        layout.records[0].kind = _forge_record_object;
        layout.records[0].flags = FORGE_RECORD_PLACE_AT_START | FORGE_RECORD_PHYSICS_FIXED;
        layout.records[0].team = -1;
        layout.records[0].count = 1;
        layout.records[0].position[0] = 29.615856f;
        size = forge_file_encode(&layout, bytes, sizeof(bytes), &status);
        if (size <= 0 || status != _forge_file_ok) { fprintf(stderr, "seed status %d\n", status); return 38; }
        file = fopen(argv[1], "wb");
        return !file || fwrite(bytes, 1, size, file) != (size_t)size || fclose(file);
    }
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
    if (argc == 2) {
        file = fopen("timed.hmv", "rb");
        if (!file) return 28;
        size = (int)fread(bytes,1,sizeof(bytes),file);
        fclose(file);
        if (forge_file_decode(bytes,size,"beavercreek",&layout,why,sizeof(why)) != _forge_file_ok ||
            layout.records[0].respawn_seconds != 30 || forge_hmv_object_record(&layout,&layout.records[0])) return 29;
        base_crc = layout.map_hash;
        if (forge_hmv_placement_error(&layout,placements) != _forge_layout_timer) return 31;
        file = fopen("spawn.hmv","rb");
        if (!file) return 32;
        size = (int)fread(bytes,1,sizeof(bytes),file);
        fclose(file);
        if (forge_file_decode(bytes,size,"beavercreek",&layout,why,sizeof(why)) != _forge_file_ok ||
            forge_hmv_placement_error(&layout,placements) != _forge_layout_rules) return 33;
    }
    file = fopen(argv[1], "rb");
    if (!file) return 3;
    size = (int)fread(bytes, 1, sizeof(bytes), file);
    fclose(file);
    if (forge_file_decode(bytes, size, argc == 3 ? "b30" : "beavercreek", &layout, why, sizeof(why)) != _forge_file_ok)
    {
        puts(why);
        return 4;
    }
    if (argc == 2) {
        base_crc ^= 1;
        if (forge_hmv_placement_error(&layout,placements) != _forge_layout_base) return 34;
        base_crc ^= 1;
        if (forge_hmv_placement_error(&layout,placements) != _forge_layout_physics) return 35;
        physics_ready = 1;
        if (forge_hmv_placement_error(&layout,placements) != _forge_layout_object) return 36;
        allow_tag = 1;
        if (forge_hmv_placement_error(&layout,placements)) return 37;
    }
    for (int i=0;i<layout.record_count;i++) {
        real_euler_angles3d input;
        memcpy(&input,layout.records[i].angles,sizeof(input));
        if (!forge_hmv_object_record(&layout,&layout.records[i])) return 30;
        if (!pose_round_trip(input)) return 23;
    }
    if (argc == 3)
    {
        if (layout.record_count != 1 || layout.path_count != 1 || layout.records[0].flags != 0x11 ||
            strcmp(layout.paths[0].path, "scenery\\c_storage\\c_storage") ||
            strcmp(layout.description, "Spark Live 13") ||
            fabsf(layout.records[0].position[0] - 29.490856f) > .00001f) return 9;
        if (strcmp(argv[2], "campaign")) {
            real_point3d position;
            copy.object.owner_team_index = -1;
            base_crc = strtoul(argv[2], NULL, 10);
            const char *path = "scenery\\c_storage\\c_storage";
            if (!forge_live_campaign_position(&layout, &copy, path, &position) ||
                position.n[0] != layout.records[0].position[0]) return 39;
            base_crc ^= 1;
            if (forge_live_campaign_position(&layout, &copy, path, &position)) return 40;
            base_crc ^= 1;
            layout.records[0].angles[0] = 1.f;
            if (forge_live_campaign_position(&layout, &copy, path, &position)) return 41;
            layout.records[0].angles[0] = 0.f;
        }
    }
    else if (strcmp(layout.author,"Ren\xc3\xa9") || strcmp(layout.description,"Outdoor") ||
        !credit_test(layout.author) || layout.record_count != 2 || layout.path_count != 1 ||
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
