#if defined(HALO_64BIT) && defined(__clang__)
#pragma clang diagnostic ignored "-Wint-conversion"
#pragma clang diagnostic ignored "-Wint-to-pointer-cast"
#pragma clang diagnostic ignored "-Wpointer-to-int-cast"
#pragma clang diagnostic ignored "-Wpointer-integer-compare"
#pragma clang diagnostic ignored "-Wincompatible-pointer-types"
#endif
/* Independent MCC cache lifetime and I/O. Source files are opened read-only.
 * Conversion uses exclusively MCC-owned memory and a separate tag window. */
#ifndef HALO_MCC
#include "../../../linux/include/halo_port_features.h"
#endif
#if !defined(HALO_MCC) || HALO_MCC /* Halo MCC maps (halo_port_features.h, above): a console builds this to nothing */
#include "cseries.h"
#include "errors.h"
#include "cache/cache_files.h"
#include "game/game.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "structures/structure_bsp_definitions.h"
#include "interface/ui_widget.h"
#include "../../../linux/game/mcc_cache.h"
#include "map_kind.h"
#include "../../../linux/game/mcc_network_messages.h"
#include "../../../linux/game/mcc_identity.h"
#include "../../../linux/game/mcc_maps.h"
#include "../../../linux/game/mcc_runtime.h"
#include "../../../linux/game/mcc_resources.h"
#include "../../../linux/game/mcc_package.h"
#include "../../../linux/game/mcc_tag_validate.h"
#include "../../../linux/game/mcc_checkpoint.h"
#include "../../../linux/game/mcc_script_threads.h"
#include "../../../linux/game/mcc_object_names.h"
#include "../../../linux/game/mcc_grenades.h"
#include "../../../linux/game/mcc_script_parameters.h"
#include "../../../linux/game/mcc_campaign.h"
#include "../../../linux/game/mcc_texture_cache.h"
#include "../../../linux/game/mcc_ui_teams.h"
#include "../../../linux/game/mcc_hud_draw.h"
#include "../../../linux/game/mcc_loading.h"
#include "../../../linux/game/mcc_precache.h"
#include "../../../linux/game/mcc_validation.h"
#include "../../../linux/game/mcc_errors.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>

#if defined(HALO_CONSOLE) || defined(HALO_XBOX_CONSOLE)
/* port: no MCC maps on the consoles: their memory has no room for an MCC
map's 64 MB of tags, and they have no mcc_memory.c */
static void *mcc_memory_reserve(uint32_t address, uint32_t size)
{
    (void)address; (void)size;
    return NULL;
}
static void mcc_memory_release(void *allocation, uint32_t size)
{
    (void)allocation; (void)size;
}
#else
void *mcc_memory_reserve(uint32_t address, uint32_t size);
void mcc_memory_release(void *allocation, uint32_t size);
#endif
void platform_log(char const *format, ...);
int mcc_tags_prepare(struct mcc_runtime *runtime);
int mcc_scripts_prepare(struct mcc_runtime *runtime);
short mcc_geometry_part_palette(struct mcc_runtime *runtime, void const *buffer, byte const **nodes);

static struct mcc_runtime mcc_loaded_cache;
static struct mcc_cache_bsp const *mcc_retained_bsps[2];
static struct mcc_cache_bsp const *mcc_active_bsp;
static uint32_t mcc_preview_bsps;
static uint32_t mcc_failed_bsp_previews;
static uint32_t mcc_bsp_preview_tick;
static uint32_t mcc_bsps_in_use;
static FILE *mcc_stream;
static boolean mcc_loaded;

/* Menu selection, local admission and readiness ask about the same package.
 * Retain only its small validation result, never an open file or converted tags. */
static struct {
    char name[64];
    struct mcc_precache_snapshot files;
    uint32_t checksum;
} mcc_validation;

void mcc_cache_validation_clear(void)
{
    memset(&mcc_validation, 0, sizeof(mcc_validation));
}

static int mcc_cache_probe(char const *name, struct mcc_cache_source const *source, uint32_t *checksum,
    char *reason, size_t reason_size)
{
    struct mcc_precache_snapshot before, after;
    char chosen[2][128];
    int stamped = mcc_precache_snapshot(name, &before);
    if (reason && reason_size) reason[0]=0;
    /* (a joined game's own base resources, picked by the host's SHA-256: never
     * a result kept from the loader's own choice) */
    if (mcc_identity_resources(name, chosen))
        return mcc_resources_probe_explain(name, source, checksum, reason, reason_size);
    if (mcc_validation_lookup(name, checksum, NULL)) return 1;
    if (stamped && mcc_validation.checksum && !strcmp(name, mcc_validation.name) &&
        !memcmp(&before, &mcc_validation.files, sizeof(before))) {
        *checksum = mcc_validation.checksum;
        return 1;
    }
    mcc_cache_validation_clear();
    if (!mcc_resources_probe_explain(name, source, checksum, reason, reason_size)) return 0;
    if (stamped) {
        /* All candidates matter, including absent package/root overrides and
         * both shared sets. Never publish a result from an in-flight install. */
        if (!mcc_precache_snapshot(name, &after) || memcmp(&before, &after, sizeof(before))) {
            if (reason && reason_size) snprintf(reason,reason_size,
                "Its map or resources changed during validation. Finish installing and try again.");
            return 0;
        }
        if (strlen(name) < sizeof(mcc_validation.name)) {
            strcpy(mcc_validation.name, name);
            mcc_validation.files = after;
            mcc_validation.checksum = *checksum;
        }
    }
    return 1;
}

static int mcc_prefix(char const *name)
{
    static char const prefix[] = "mcc_maps";
    size_t i;
    if (!name)
        return FALSE;
    for (i = 0; i < sizeof(prefix) - 1; ++i) {
        unsigned char c = (unsigned char)name[i];
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        if (c != (unsigned char)prefix[i]) return FALSE;
    }
    return name[i] == '\\' || name[i] == '/';
}

boolean mcc_level_name(char const *name)
{
    return mcc_prefix(name);
}

static int mcc_path(char const *name, char path[128])
{
    return mcc_package_map_path(name, path);
}

/* Checkpoints store the scenario tag's name, not the menu's level name.
 * Give this MCC instance its canonical namespace so Continue/reload resolves
 * the same file even when its internal scenario path names a stock level. */
static int mcc_scenario_identity(struct mcc_runtime *runtime, char const *name)
{
    char checked_path[128], canonical[64];
    char *identity;
    uint32_t address, index;
    size_t length;
    if (!runtime || !runtime->tag_index || !mcc_path(name, checked_path) ||
        !mcc_package_name(name, canonical)) return FALSE;
    index = runtime->report.scenario_handle & 0xFFFFu;
    if (index >= runtime->report.tag_count) return FALSE;
    name = canonical;
    length = strlen(name + sizeof(MCC_MAPS_LEVEL_PREFIX) - 1);
    identity = mcc_runtime_allocate(runtime, (uint32_t)(sizeof(MCC_MAPS_LEVEL_PREFIX) + length));
    if (!identity) return FALSE;
    memcpy(identity, MCC_MAPS_LEVEL_PREFIX, sizeof(MCC_MAPS_LEVEL_PREFIX) - 1);
    memcpy(identity + sizeof(MCC_MAPS_LEVEL_PREFIX) - 1,
        name + sizeof(MCC_MAPS_LEVEL_PREFIX) - 1, length + 1);
    address = MCC_ADDRESS(identity);
    memcpy(runtime->tag_index + index * 32 + 16, &address, sizeof(address));
    return TRUE;
}

static int mcc_file_read(void *context, uint32_t offset, uint32_t bytes, void *out)
{
    FILE *stream = context;
    return stream && offset <= 0x7FFFFFFFu &&
        !fseek(stream, (long)offset, SEEK_SET) && fread(out, 1, bytes, stream) == bytes;
}

static FILE *mcc_open_explain(char const *name, struct mcc_cache_source *source,
    struct mcc_cache_identity *identity, char *reason, size_t reason_size)
{
    char path[128];
    unsigned char header[MCC_CACHE_HEADER_BYTES];
    FILE *stream;
    long size;
    enum mcc_cache_status status=MCC_CACHE_READ_FAILED;
    if (reason && reason_size) snprintf(reason,reason_size,"The MCC package or level name is invalid.");
    if (!mcc_path(name, path)) return NULL;
    stream = fopen(path, "rb");
    if (!stream) {
        if (reason && reason_size) snprintf(reason,reason_size, "%s", errno==ENOENT ?
            "It is not installed. Install the complete level, then try again." :
            "Its .map file could not be opened. Check that the file is accessible.");
        return NULL;
    }
    if (fseek(stream, 0, SEEK_END) || (size = ftell(stream)) < 0 ||
        !mcc_file_read(stream, 0, sizeof(header), header) ||
        (status=mcc_cache_identify(header, sizeof(header), (uint64_t)size, identity)) != MCC_CACHE_OK) {
        char const *game = NULL;
        if (size > 0 && (status == MCC_CACHE_BAD_HEADER || status == MCC_CACHE_OTHER_GAME)) {
            /* (another game's map: say which, from as much of its header as
             * tells, mcc_cache_other_game_read) */
            struct mcc_cache_source whole;
            whole.context = stream;
            whole.read = mcc_file_read;
            whole.size = (uint64_t)size;
            game = mcc_cache_other_game_read(&whole);
        }
        if (reason && reason_size) {
            if (game) snprintf(reason,reason_size,"It is a %s map, not a Halo 1 MCC map.",game);
            else snprintf(reason,reason_size,"%s",mcc_status_explanation(status));
        }
        fclose(stream);
        return NULL;
    }
    if (reason && reason_size) reason[0]=0;
    source->context = stream;
    source->read = mcc_file_read;
    source->size = (uint64_t)size;
    return stream;
}

static FILE *mcc_open(char const *name, struct mcc_cache_source *source,
    struct mcc_cache_identity *identity)
{
    return mcc_open_explain(name,source,identity,NULL,0);
}

#include "../../../linux/game/mcc_validation.inl"
#include "../../../linux/game/mcc_host_memory.h"

boolean mcc_cache_available(char const *name)
{
    struct mcc_cache_identity identity;
    struct mcc_cache_source source;
    FILE *stream = mcc_open(mcc_identity_local_name(name), &source, &identity);
    if (!stream) return FALSE;
    fclose(stream);
    return TRUE;
}

unsigned long mcc_cache_checksum(char const *name)
{
    uint32_t checksum=0;
    name=mcc_identity_local_name(name);
    if (mcc_validation_request(name,&checksum,NULL)!=1) return 0;
    /* Initial host setup asks for the version before opening the lobby.
     * Prepare the identity with it, before the first settings send. Early
     * lobby map changes are deferred by mcc_ui_network until local admission.
     * Keep the existing checksum value. */
    if (checksum && !mcc_identity_prepare_host(name)) checksum=0;
    return checksum;
}

int mcc_content_match(char const *name,unsigned char const digest[32],char paths[2][128],
    char *reason,unsigned long reason_size)
{
    struct mcc_cache_identity identity;
    struct mcc_cache_source source;
    FILE *stream=mcc_open(name,&source,&identity);
    int result;
    if (reason && reason_size) reason[0]=0;
    if (!stream) return 0;
    result=mcc_resources_fingerprint_match(name,&source,digest,paths,reason,(size_t)reason_size);
    fclose(stream);
    return result;
}

boolean mcc_cache_present(char const *name, unsigned long checksum, char *message, long size)
{
    struct mcc_cache_identity identity;
    struct mcc_cache_source source;
    FILE *stream;
    uint32_t actual;
    char reason[320];
    if (!mcc_identity_check(name)) {
        snprintf(message,(size_t)size,"The MCC map or its resources changed after joining. Rejoin with the host's matching package.");
        return FALSE;
    }
    name=mcc_identity_local_name(name);
    stream=mcc_open_explain(name,&source,&identity,reason,sizeof(reason));
    if (!stream) {
        mcc_error_message(name,reason,message,size>0 ? (size_t)size : 0);
        return FALSE;
    }
    if (!mcc_cache_probe(name,&source,&actual,reason,sizeof(reason))) {
        fclose(stream);
        mcc_error_message(name,reason,message,size>0 ? (size_t)size : 0);
        return FALSE;
    }
    fclose(stream);
    if (checksum && actual != checksum) {
        snprintf(message, (size_t)size, "The MCC map %.63s or its package resources differ from the host. Install the same complete package.", name);
        return FALSE;
    }
    return TRUE;
}

/* debug.txt's line for a level that can't be played (#1149): its package
 * (a Workshop item's number, or a maps_mcc folder), its level, and the whole
 * reason, which the menus' text may shorten; for a file that isn't there,
 * where it was looked for */
static boolean mcc_cache_require_log(char const *name, char const *message)
{
    char canonical[64], path[128], reason[320];
    char const *package = "?", *level = "?";
    char *separator;
    struct mcc_cache_identity identity;
    struct mcc_cache_source source;
    FILE *stream;
    boolean missing;
    name = mcc_identity_local_name(name);
    if (mcc_package_name(name, canonical) && (separator = strrchr(canonical, '\\')) != NULL &&
        separator > canonical + 9) {
        *separator = 0;
        package = canonical + 9;
        level = separator + 1;
    }
    errno = 0;
    stream = mcc_open_explain(name, &source, &identity, reason, sizeof(reason));
    missing = !stream && errno == ENOENT;
    if (stream) {
        fclose(stream);
        error(_error_silent, "mcc: can't play %s (%s %s, level %s): %s", name ? name : "(unnamed)",
            strspn(package, "0123456789") == strlen(package) ? "Workshop item" : "package", package, level, message);
        return FALSE;
    }
    if (!mcc_path(name, path)) {
        missing = FALSE;
        snprintf(path, sizeof(path), "(no path: the name is invalid)");
    }
    error(_error_silent, "mcc: can't play %s (%s %s, level %s): %s (looked for %s)", name ? name : "(unnamed)",
        strspn(package, "0123456789") == strlen(package) ? "Workshop item" : "package", package, level, reason, path);
    return missing;
}

static boolean mcc_require_level(char const *name, unsigned long checksum, boolean joining)
{
    char message[512];
    wchar_t text[512];
    size_t i;
    if (mcc_cache_present(name, checksum, message, sizeof(message))) return TRUE;
    if (mcc_cache_require_log(name, message) && joining) {
#if defined(HALO_GAME_BROWSER) && !defined(HALO_SERVER)
        /* Legacy hosts can send a Workshop level without the digest refusal
         * in mcc_identity.c. Only offer an absent file on a network join. */
        boolean browser_screen_offer_missing_mcc(char const *level);
        if (mcc_identity_check(name) && browser_screen_offer_missing_mcc(name)) return FALSE;
#endif
    }
    for (i = 0; message[i] && i < NUMBEROF(text) - 1; ++i) text[i] = (unsigned char)message[i];
    text[i] = 0;
    display_error_text_when_main_menu_loaded(text);
    return FALSE;
}

boolean mcc_cache_require(char const *name, unsigned long checksum)
{
    return mcc_require_level(name, checksum, FALSE);
}

boolean mcc_cache_require_join(char const *name, unsigned long checksum)
{
    return mcc_require_level(name, checksum, TRUE);
}

void *mcc_runtime_pointer(struct mcc_runtime *runtime, uint32_t address, uint32_t bytes)
{
    uint32_t offset = address - runtime->report.tag_base;
    if (address < runtime->report.tag_base || offset > runtime->used || bytes > runtime->used - offset)
        return NULL;
    return runtime->tags + offset;
}

int mcc_runtime_read(struct mcc_runtime *runtime, uint32_t offset, uint32_t bytes, void *out)
{
    return (uint64_t)offset <= runtime->source.size &&
        bytes <= runtime->source.size - offset &&
        runtime->source.read(runtime->source.context, offset, bytes, out);
}

static uint32_t mcc_runtime_linked_bsp_limit(struct mcc_runtime const *runtime)
{
    uint32_t limit = runtime->capacity, index;
    for (index = 0; index < runtime->report.bsp_count; ++index) {
        uint32_t bsp_offset = runtime->report.bsps[index].address - runtime->report.tag_base;
        if (bsp_offset < limit) limit = bsp_offset;
    }
    return limit;
}

void *mcc_runtime_allocate(struct mcc_runtime *runtime, uint32_t bytes)
{
    uint32_t limit = mcc_runtime_linked_bsp_limit(runtime), index;
    uint32_t start = (runtime->used + 15u) & ~15u;
    void *result;
    for (index = 0; index < runtime->report.bsp_count; ++index) {
        uint32_t bsp_offset = runtime->bsp_addresses[index] - runtime->report.tag_base;
        if (runtime->bsp_addresses[index] && bsp_offset < limit) limit = bsp_offset;
    }
    if (start < runtime->used || start > limit || bytes > limit - start) return NULL;
    result = runtime->tags + start;
    memset(result, 0, bytes);
    runtime->used = start + bytes;
    return result;
}

boolean mcc_cache_tags_loaded(void) { return map_kind_is(MAP_KIND_MCC); }

char const *mcc_cache_loaded_level(void)
{
    return mcc_loaded ? mcc_loaded_cache.level_name : NULL;
}

boolean mcc_cache_recording_hash(unsigned char digest[32])
{
    if (!mcc_loaded || !mcc_loaded_cache.recording_hash_ready) return FALSE;
    memcpy(digest, mcc_loaded_cache.recording_hash, 32);
    return TRUE;
}

short mcc_cache_scenario_type(void)
{
    return mcc_loaded ? (short)mcc_loaded_cache.report.identity.scenario_type : NONE;
}

boolean mcc_cache_contains(void const *address, long bytes)
{
    uintptr_t offset = (uintptr_t)address - (uintptr_t)mcc_loaded_cache.tags;
    return mcc_loaded && bytes > 0 && offset <= mcc_loaded_cache.capacity &&
        (uint32_t)bytes <= mcc_loaded_cache.capacity - offset;
}

void mcc_cache_tags_unload(void)
{
    memset(mcc_retained_bsps, 0, sizeof(mcc_retained_bsps));
    mcc_active_bsp = NULL;
    mcc_preview_bsps = 0;
    mcc_failed_bsp_previews = 0;
    mcc_bsp_preview_tick = 0;
    mcc_bsps_in_use = 0;
    mcc_validation_cancel();
    mcc_cache_validation_clear();
    mcc_cache_precache_clear();
    mcc_hud_glyphs_dispose();
    mcc_campaign_dispose();
    mcc_ui_teams_reset();
    mcc_script_threads_dispose();
    mcc_checkpoint_dispose();
    mcc_grenades_reset();
    mcc_object_names_clear();
    mcc_parameters_dispose();
    mcc_loaded = FALSE;
    map_kind_mcc_unloaded();
    mcc_texture_cache_dispose();
    mcc_geometry_dispose(&mcc_loaded_cache);
    mcc_audio_dispose(&mcc_loaded_cache);
    mcc_bitmaps_dispose(&mcc_loaded_cache);
    mcc_resources_dispose(&mcc_loaded_cache);
    mcc_validation_dispose(&mcc_loaded_cache);
    mcc_memory_release(mcc_loaded_cache.tags, mcc_loaded_cache.capacity);
    if (mcc_stream) fclose(mcc_stream);
    mcc_stream = NULL;
    memset(&mcc_loaded_cache, 0, sizeof(mcc_loaded_cache));
}

struct cache_file_tag_header *mcc_cache_tags_load(char const *name, void *header)
{
    struct mcc_runtime *runtime = &mcc_loaded_cache;
    struct mcc_cache_identity identity;
    struct scenario *scenario;
    void *thread_storage;
    unsigned char *raw = NULL;
    enum mcc_cache_status status;
    uint32_t package_checksum, tag_index_address, scenario_address;
    struct scenario const *scenario;
    unsigned long system_milliseconds(void);
    unsigned long started = system_milliseconds(), times[9];
    char memory_problem[192],resource_paths[2][128];
    char const *problem = "the map could not be opened";
    mcc_cache_tags_unload();
    /* port: in a network game, only one whose layout carries MCC's messages
     * (43's: mcc_network_messages.h) */
    if ((game_connection() == _game_connection_network_client ||
        game_connection() == _game_connection_network_server) && !network_distributed_mcc_layout()) {
        error(_error_silent, "mcc: refused %s: this network game's version has no MCC messages (43 or later "
            "plays MCC maps)", name ? name : "(unnamed)");
        return NULL;
    }
    mcc_stream = mcc_open_explain(mcc_identity_local_name(name), &runtime->source, &identity,
        runtime->failure,sizeof(runtime->failure));
    if (!mcc_stream) goto failed;
    if (!mcc_package_name(mcc_identity_local_name(name), runtime->level_name)) goto failed;
    if (identity.flags & ~0x7u)
        error(_error_silent, "mcc: %s: header flags %08lx have bits this game doesn't know",
            name ? name : "(unnamed)", (unsigned long)identity.flags);
    /* The virtual streams are disjoint from the on-disk file. */
    problem = "Its file is larger than the MCC loader supports.";
    if (identity.file_length >= 0x50000000u) goto failed;
    raw = malloc(identity.tag_data_size);
    problem = "Not enough memory to inspect its map data. Close other applications and try again.";
    if (!raw) goto failed;
    status = mcc_cache_load(&runtime->source, raw, identity.tag_data_size, &runtime->report);
    problem = mcc_status_explanation(status);
    if (status != MCC_CACHE_OK) error(_error_silent,"mcc: %s (tag %lu, location %08lx)",
        mcc_cache_status_string(status),(unsigned long)runtime->report.problem_tag,
        (unsigned long)runtime->report.problem_location);
    if (status != MCC_CACHE_OK) goto failed;
    problem = "Its playable structure BSPs failed native preflight. See debug.txt for the failing slot.";
    if (!mcc_cache_runtime_bsps_checked(runtime)) goto failed;
    times[0] = system_milliseconds();
    problem = "Its MCC resources could not be selected. See debug.txt for the failing check.";
    if (!mcc_resources_select_paths(runtime,raw,
        mcc_validation_resources(runtime->level_name,resource_paths) ? resource_paths : NULL)) goto failed;
    mcc_loading_update(MCC_LOADING_RESOURCES, 1, 3);
    problem = "Its map resources could not be read completely. Check that the files are accessible.";
    if (!mcc_resources_checksum(runtime,
        (runtime->report.external_bitmap_count ? 1u : 0u)|(runtime->report.external_sound_count ? 2u : 0u),
        &package_checksum)) goto failed;
    mcc_loading_update(MCC_LOADING_RESOURCES, 2, 3);
    problem = "Its map or resources changed after joining. Rejoin with the host's matching complete package.";
#if defined(_WIN64) && defined(HALO_GAME_BROWSER)
    {
        int config_boolean(char const *name);
        runtime->want_recording_hash = config_boolean("network.record_my_games") ||
            config_boolean("network.record_games");
    }
#endif
    if (!mcc_identity_loaded(name,runtime)) goto failed;
    times[1] = system_milliseconds();
    runtime->capacity = MCC_CACHE_TAG_CAPACITY;
    runtime->tags = mcc_memory_reserve(runtime->report.tag_base, runtime->capacity);
    if (!runtime->tags) {
        snprintf(memory_problem, sizeof(memory_problem),
            "the MCC tag address window at %08lx (%lu MiB) is unavailable: %s",
            (unsigned long)runtime->report.tag_base,
            (unsigned long)(runtime->capacity >> 20), strerror(errno));
        problem = memory_problem;
        snprintf(runtime->failure,sizeof(runtime->failure),
            "The memory address range needed by this MCC map is unavailable. Restart OpenCE and try again.");
        goto failed;
    }
    memcpy(runtime->tags, raw, identity.tag_data_size);
    runtime->used = identity.tag_data_size;
    runtime->tag_index = runtime->tags + 40;
    free(raw);
    raw = NULL;
    problem = "Its saved-game identity could not be prepared.";
    if (!mcc_scenario_identity(runtime, name)) goto failed;
    mcc_loading_stage(MCC_LOADING_TAGS);
    problem = "Its HUD could not be converted. See debug.txt for the failing check.";
    if (!mcc_hud_bitmaps_prepare(runtime)) goto failed;
    problem = "Its tags could not be converted. See debug.txt for the failing check.";
    if (!mcc_tags_prepare(runtime)) goto failed;
    times[2] = system_milliseconds();
    mcc_loading_stage(MCC_LOADING_SCRIPTS);
    problem = "Its scripts could not be prepared. Check for an updated map.";
    if (!mcc_scripts_prepare(runtime)) goto failed;
    times[3] = system_milliseconds();
    mcc_loading_stage(MCC_LOADING_GEOMETRY);
    problem = "Its level geometry could not be prepared.";
    if (!mcc_geometry_prepare(runtime)) goto failed;
    times[4] = system_milliseconds();
    mcc_loading_stage(MCC_LOADING_AUDIO);
    problem = "Its sounds could not be converted.";
    if (!mcc_audio_prepare(runtime)) goto failed;
    times[5] = system_milliseconds();
    mcc_loading_stage(MCC_LOADING_BITMAPS);
    problem = "Its textures could not be converted.";
    if (!mcc_bitmaps_prepare(runtime)) goto failed;
    /* The runtime tag table is stock-shaped. The independent wire reader's
     * report retains model offsets; no other loader sees an MCC header. */
    memset(runtime->tags + 16, 0, 20);
    tag_index_address = MCC_ADDRESS(runtime->tag_index);
    memcpy(runtime->tags, &tag_index_address, sizeof(tag_index_address));
    memcpy(runtime->tags + 12, &runtime->report.tag_count, 4);
    memcpy(runtime->tags + 32, "sgat", 4);
    problem = "Its converted map data failed validation. Check for an updated map; debug.txt has the failing check.";
    times[6] = system_milliseconds();
    mcc_loading_stage(MCC_LOADING_VALIDATION);
    if (!mcc_tags_validate(runtime)) goto failed;
    if (!mcc_runtime_read(runtime, 0, MCC_CACHE_HEADER_BYTES, header)) {
        problem = "Its map header could not be read. Check that the complete file is accessible.";
        goto failed;
    }
    /* The cache header checksum feeds native save validation as well as the lobby. */
    memcpy((unsigned char *)header + 0x64, &package_checksum, 4);
    memcpy(&scenario_address, runtime->tag_index + (runtime->report.scenario_handle & 0xFFFFu) * 32 + 20,
        sizeof(scenario_address));
    scenario = mcc_runtime_pointer(runtime, scenario_address, sizeof(*scenario));
    if (!scenario) goto failed;
    problem = "Its HaloScript threads could not be prepared. See debug.txt for the reason.";
    if (!mcc_script_threads_prepare(!scenario->hs_scripts.count && !scenario->hs_globals.count)) goto failed;
    mcc_loaded = TRUE;
    times[7] = system_milliseconds();
    mcc_loading_stage(MCC_LOADING_SCENARIO);
    mcc_bitmaps_prepare_gpu(runtime);
    mcc_campaign_begin();
    /* Keep the map boundary in the same stream as regional transfers. */
    {
        static char const loaded[] = "mcc: loaded %s (%lu tags, %lu bytes of runtime tags)";
        unsigned long tags = (unsigned long)runtime->report.tag_count;
        unsigned long bytes = (unsigned long)runtime->used;
        error(_error_silent, loaded, name, tags, bytes);
        platform_log(loaded, name, tags, bytes);
        times[8] = system_milliseconds();
        platform_log("mcc load ms: open/check %lu, resources/identity %lu, tags %lu, scripts %lu, "
            "geometry %lu, audio %lu, bitmaps %lu, validation %lu, GPU preparation %lu",
            times[0]-started,times[1]-times[0],times[2]-times[1],times[3]-times[2],
            times[4]-times[3],times[5]-times[4],times[6]-times[5],times[7]-times[6],times[8]-times[7]);
    }
    return (struct cache_file_tag_header *)runtime->tags;
failed:
    error(_error_silent, "mcc: refused %s: %s", name ? name : "(unnamed)", problem);
    if (runtime->failure[0]) error(_error_silent,"mcc: %s",runtime->failure);
    {
        wchar_t text[512];
        mcc_error_text(mcc_identity_local_name(name),runtime->failure[0] ? runtime->failure : problem,text,NUMBEROF(text));
        display_error_text_when_main_menu_loaded(text);
    }
    if (raw) free(raw);
    mcc_cache_tags_unload();
    return NULL;
}

boolean mcc_cache_read(long tag, long offset, long bytes, void *out)
{
    int result;
    if (!mcc_loaded || offset < 0 || bytes < 0 || !out) return FALSE;
    result = mcc_bitmaps_read(&mcc_loaded_cache, tag, (uint32_t)offset, (uint32_t)bytes, out);
    if (result < 0) result = mcc_audio_read(&mcc_loaded_cache, tag, (uint32_t)offset, (uint32_t)bytes, out);
    if (result < 0) result = mcc_runtime_read(&mcc_loaded_cache, (uint32_t)offset, (uint32_t)bytes, out);
    if (!result) {
        memset(out, 0, (size_t)bytes);
        error(_error_silent, "mcc: I/O failed at %08lx (%ld bytes)", (unsigned long)offset, bytes);
    }
    return result ? TRUE : FALSE;
}

static struct mcc_cache_bsp const *mcc_cache_bsp_reference(
    struct scenario_structure_bsp_reference const *reference)
{
    uint32_t i;
    if (!mcc_loaded || !reference) return NULL;
    for (i = 0; i < mcc_loaded_cache.report.bsp_count; ++i) {
        struct mcc_cache_bsp const *bsp = &mcc_loaded_cache.report.bsps[i];
        if (bsp->tag_handle != (uint32_t)reference->structure_bsp.index) continue;
        if (bsp->address == reference->base_address &&
            bsp->file_offset == (uint32_t)reference->file_offset && bsp->size == (uint32_t)reference->file_size)
            return bsp;
        break;
    }
    return NULL;
}

static boolean mcc_cache_bsp_header_fits(struct mcc_runtime *runtime,
    struct mcc_cache_bsp const *bsp)
{
    struct structure_bsp structure;
    uint32_t offset;

    if (bsp->structure_address < bsp->address) return FALSE;
    offset = bsp->structure_address - bsp->address;
    /* Read only the fixed header. The normal loader still checks the converted
     * geometry and pointers when this BSP becomes active. */
    return offset <= bsp->size && sizeof(structure) <= bsp->size - offset &&
        offset <= UINT32_MAX - bsp->file_offset &&
        mcc_runtime_read(runtime, bsp->file_offset + offset, sizeof(structure), &structure) &&
        structure_bsp_port_verify(&structure) &&
        structure.cluster_data.size <= MAXIMUM_CLUSTER_DATA_SIZE &&
        structure.sound_cluster_data.size <= MAXIMUM_SOUND_CLUSTER_DATA_SIZE;
}

int mcc_cache_runtime_bsps_checked(struct mcc_runtime *runtime)
{
    uint32_t count = runtime->report.bsp_count, index;

    if (!count) {
        snprintf(runtime->failure, sizeof(runtime->failure), "The initial MCC structure BSP is missing.");
        return FALSE;
    }
    if (runtime->report.identity.scenario_type == _scenario_type_multiplayer) {
        if (count > MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO) {
            snprintf(runtime->failure, sizeof(runtime->failure),
                "This multiplayer cache has %lu physical BSPs. Native placement masks support %d.",
                (unsigned long)count, MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO);
            return FALSE;
        }
    } else {
        /* Legacy campaign transitions validate their destination when it loads. */
        count = 1;
    }
    for (index = 0; index < count; ++index) {
        if (!mcc_cache_bsp_header_fits(runtime, &runtime->report.bsps[index])) {
            snprintf(runtime->failure, sizeof(runtime->failure),
                "MCC structure BSP slot %lu is unreadable or exceeds native collision, surface or visibility limits.",
                (unsigned long)index);
            return FALSE;
        }
    }
    return TRUE;
}

boolean mcc_cache_bsp_reference_checked(struct scenario_structure_bsp_reference const *reference)
{
    struct mcc_cache_bsp const *bsp = mcc_cache_bsp_reference(reference);
    if (!bsp) return FALSE;
    if (mcc_cache_bsp_header_fits(&mcc_loaded_cache, bsp)) return TRUE;
    error(_error_silent, "mcc: structure BSP %08lx failed geometry budget preflight",
        (unsigned long)bsp->tag_handle);
    return FALSE;
}

static uint32_t mcc_cache_bsp_resident_address(struct mcc_cache_bsp const *bsp)
{
    return mcc_loaded_cache.bsp_addresses[bsp - mcc_loaded_cache.report.bsps];
}

static uint32_t mcc_cache_bsp_bit(struct mcc_cache_bsp const *bsp)
{
    return bsp ? UINT32_C(1) << (bsp - mcc_loaded_cache.report.bsps) : 0;
}

static boolean mcc_cache_bsp_pinned(struct mcc_cache_bsp const *bsp)
{
    return bsp && (mcc_bsps_in_use & (UINT32_C(1) << (bsp - mcc_loaded_cache.report.bsps)));
}

static boolean mcc_cache_bsp_in_use(struct mcc_cache_bsp const *bsp)
{
    return bsp && (bsp == mcc_active_bsp || mcc_cache_bsp_pinned(bsp));
}

void mcc_cache_log_bsp_pressure(long tick)
{
    uint32_t index, resident_mask = 0, held_mask = 0;
    uint64_t resident = 0, held = 0, speculative = 0;

    if (!mcc_loaded || mcc_loaded_cache.report.identity.scenario_type != _scenario_type_multiplayer ||
        mcc_loaded_cache.report.bsp_count < 2)
        return;
    for (index = 0; index < mcc_loaded_cache.report.bsp_count; ++index) {
        struct mcc_cache_bsp const *bsp = &mcc_loaded_cache.report.bsps[index];
        uint32_t bit = mcc_cache_bsp_bit(bsp);

        if (!mcc_cache_bsp_resident_address(bsp))
            continue;
        resident_mask |= bit;
        resident += bsp->size;
        if (mcc_cache_bsp_in_use(bsp)) {
            held_mask |= bit;
            held += bsp->size;
        }
        if (mcc_preview_bsps & bit)
            speculative += bsp->size;
    }
    platform_log("network test: BSP residency %ld resident %08lx %llu bytes held %08lx %llu bytes previews %llu bytes window %lu bytes",
        tick, (unsigned long)resident_mask, (unsigned long long)resident, (unsigned long)held_mask,
        (unsigned long long)held, (unsigned long long)speculative,
        (unsigned long)(mcc_loaded_cache.capacity - mcc_loaded_cache.used));
}

/* Tag activation owns its own hold. Unbinding a foreground BSP must
 * leave any simulation hold on the same geometry intact. */
void mcc_cache_bsp_set_active(struct scenario_structure_bsp_reference const *reference, boolean active)
{
    struct mcc_cache_bsp const *bsp = mcc_cache_bsp_reference(reference);
    if (!bsp || mcc_loaded_cache.report.identity.scenario_type != _scenario_type_multiplayer ||
        mcc_loaded_cache.report.bsp_count < 2)
        return;
    if (active && mcc_cache_bsp_resident_address(bsp))
        mcc_active_bsp = bsp;
    else if (!active && mcc_active_bsp == bsp)
        mcc_active_bsp = NULL;
}

boolean mcc_cache_has_simulation_bsp_holds(void)
{
    return mcc_bsps_in_use != 0;
}

static boolean mcc_cache_bsp_keep_two_neighbors(void)
{
    return mcc_loaded_cache.report.identity.scenario_type == _scenario_type_multiplayer &&
        mcc_loaded_cache.report.bsp_count > 2;
}

static int mcc_cache_bsp_retained_slot(struct mcc_cache_bsp const *bsp)
{
    int slot;
    for (slot = 0; slot < NUMBEROF(mcc_retained_bsps); ++slot)
        if (mcc_retained_bsps[slot] == bsp) return slot;
    return NONE;
}

static uint64_t mcc_cache_bsp_overlap_end(struct mcc_cache_bsp const *bsp, uint64_t start, uint32_t size)
{
    uint64_t address;
    if (!bsp || !(address = mcc_cache_bsp_resident_address(bsp))) return 0;
    if (start >= address + bsp->size || address >= start + size) return 0;
    return address + bsp->size;
}

static uint64_t mcc_cache_bsp_overlap_held_end(uint64_t start, uint32_t size)
{
    uint32_t index;
    uint64_t end = 0;
    if (!mcc_bsps_in_use) return 0;
    for (index = 0; index < mcc_loaded_cache.report.bsp_count; ++index) {
        struct mcc_cache_bsp const *bsp = &mcc_loaded_cache.report.bsps[index];
        if (mcc_cache_bsp_pinned(bsp)) {
            uint64_t overlap_end = mcc_cache_bsp_overlap_end(bsp, start, size);
            if (overlap_end > end) end = overlap_end;
        }
    }
    return end;
}

static uint32_t mcc_cache_bsp_address_with_neighbors(struct mcc_cache_bsp const *active,
    struct mcc_cache_bsp const *destination, struct mcc_cache_bsp const *newer,
    struct mcc_cache_bsp const *older)
{
    uint64_t start = destination->address;
    uint64_t tag_base = mcc_loaded_cache.report.tag_base;
    uint64_t limit = tag_base + mcc_loaded_cache.capacity;

    if (!mcc_cache_bsp_overlap_end(active, start, destination->size) &&
        !mcc_cache_bsp_overlap_end(newer, start, destination->size) &&
        !mcc_cache_bsp_overlap_end(older, start, destination->size) &&
        !mcc_cache_bsp_overlap_held_end(start, destination->size))
        return destination->address;

    /* Walk past the windows this candidate must leave resident. */
    start = (tag_base + mcc_loaded_cache.used + 15) & ~(uint64_t)15;
    while (start <= UINT32_MAX && start + destination->size <= limit) {
        uint64_t end = mcc_cache_bsp_overlap_end(active, start, destination->size);
        if (!end) end = mcc_cache_bsp_overlap_end(newer, start, destination->size);
        if (!end) end = mcc_cache_bsp_overlap_end(older, start, destination->size);
        if (!end) end = mcc_cache_bsp_overlap_held_end(start, destination->size);
        if (!end && start != destination->address &&
            start < (uint64_t)destination->address + destination->size &&
            destination->address < start + destination->size)
            end = (uint64_t)destination->address + destination->size;
        if (!end) return (uint32_t)start;
        start = (end + 15) & ~(uint64_t)15;
    }
    return 0;
}

unsigned long mcc_cache_bsp_prepare_address(struct scenario_structure_bsp_reference const *active,
    struct scenario_structure_bsp_reference const *destination)
{
    struct mcc_cache_bsp const *from = mcc_cache_bsp_reference(active);
    struct mcc_cache_bsp const *to = mcc_cache_bsp_reference(destination);
    uint32_t current;
    uint64_t lower, upper, start;
    uint64_t tag_base = mcc_loaded_cache.report.tag_base;
    if (!from || !to || from == to || !(current = mcc_cache_bsp_resident_address(from)))
        return 0;
    if (mcc_cache_bsp_pinned(to) || mcc_cache_bsp_retained_slot(to) != NONE)
        return mcc_cache_bsp_resident_address(to);
    if (mcc_cache_bsp_keep_two_neighbors() && mcc_retained_bsps[0]) {
        uint32_t free_address = mcc_cache_bsp_address_with_neighbors(from, to,
            mcc_retained_bsps[0], mcc_retained_bsps[1]);
        if (free_address) return free_address;
        if (mcc_retained_bsps[1]) {
            free_address = mcc_cache_bsp_address_with_neighbors(from, to, mcc_retained_bsps[0], NULL);
            if (free_address) return free_address;
        }
    }
    if (mcc_bsps_in_use)
        return mcc_cache_bsp_address_with_neighbors(from, to, NULL, NULL);
    if ((uint64_t)current + from->size <= to->address ||
        (uint64_t)to->address + to->size <= current)
        return to->address;

    /* The active and destination-linked windows overlap. Try either side
     * of their union. Unloaded linked windows hold no geometry, and the
     * loader can evict the retained neighbor before conversion. */
    lower = MIN((uint64_t)current, (uint64_t)to->address);
    upper = MAX((uint64_t)current + from->size, (uint64_t)to->address + to->size);
    if (to->size <= lower) {
        start = (lower - to->size) & ~(uint64_t)15;
        if (start >= tag_base + mcc_loaded_cache.used)
            return (unsigned long)start;
    }
    start = (upper + 15) & ~(uint64_t)15;
    if (start <= UINT32_MAX && start + to->size <= tag_base + mcc_loaded_cache.capacity)
        return (unsigned long)start;
    return 0;
}

static void mcc_cache_bsp_release(struct mcc_cache_bsp const *bsp)
{
    uint32_t address = bsp ? mcc_cache_bsp_resident_address(bsp) : 0;
    if (!address || mcc_cache_bsp_in_use(bsp)) return;
    mcc_preview_bsps &= ~mcc_cache_bsp_bit(bsp);
    mcc_geometry_bsp_unload(&mcc_loaded_cache, bsp->tag_handle);
    mcc_bsp_release_claims(&mcc_loaded_cache, xbox_pointer(address), bsp->size);
}

static void mcc_cache_remove_retained_slot(int slot)
{
    if (slot == 0) mcc_retained_bsps[0] = mcc_retained_bsps[1];
    mcc_retained_bsps[1] = NULL;
}

/* Simulation holds use the resident addresses directly. The warm list
 * remains available for unoccupied neighbors, even with several live scenes. */
void mcc_cache_bsp_set_in_use(struct scenario_structure_bsp_reference const *reference, boolean in_use)
{
    struct mcc_cache_bsp const *bsp = mcc_cache_bsp_reference(reference);
    uint32_t bit;
    if (!bsp || mcc_loaded_cache.report.identity.scenario_type != _scenario_type_multiplayer ||
        mcc_loaded_cache.report.bsp_count < 2 || !mcc_cache_bsp_resident_address(bsp))
        return;
    bit = UINT32_C(1) << (bsp - mcc_loaded_cache.report.bsps);
    if (in_use) {
        int slot = mcc_cache_bsp_retained_slot(bsp);
        mcc_bsps_in_use |= bit;
        mcc_preview_bsps &= ~bit;
        if (slot != NONE) mcc_cache_remove_retained_slot(slot);
    } else if (mcc_bsps_in_use & bit) {
        mcc_bsps_in_use &= ~bit;
        /* A quick return can reuse the checked geometry. The caller has
         * already parked its simulation objects. Keep the BSP preview-only
         * in a spare slot so it cannot displace a prepared neighbor. */
        if (mcc_active_bsp && bsp != mcc_active_bsp && mcc_cache_bsp_keep_two_neighbors() &&
            mcc_cache_bsp_retain(reference, FALSE))
            mcc_preview_bsps |= bit;
        else
            mcc_cache_bsp_release(bsp);
    }
}

static struct structure_bsp *mcc_cache_bsp_resident_structure(struct mcc_cache_bsp const *bsp)
{
    uint32_t address;
    if (!bsp || (!mcc_cache_bsp_pinned(bsp) && mcc_cache_bsp_retained_slot(bsp) == NONE) ||
        !(address = mcc_cache_bsp_resident_address(bsp)))
        return NULL;
    return xbox_pointer(address + (bsp->structure_address - bsp->address));
}

struct structure_bsp *mcc_cache_bsp_retained_structure(struct scenario_structure_bsp_reference const *reference)
{
    struct mcc_cache_bsp const *bsp = mcc_cache_bsp_reference(reference);
    return (mcc_preview_bsps & mcc_cache_bsp_bit(bsp)) ? NULL : mcc_cache_bsp_resident_structure(bsp);
}

boolean mcc_cache_bsp_load(struct scenario_structure_bsp_reference const *reference,
    unsigned long address, void **header, void **structure)
{
    struct mcc_cache_bsp const *bsp = mcc_cache_bsp_reference(reference);
    int slot;
    uint32_t index;
    boolean warm = address && mcc_cache_bsp_keep_two_neighbors();
    if (!bsp) return FALSE;
    slot = mcc_cache_bsp_retained_slot(bsp);
    if (mcc_cache_bsp_pinned(bsp) || slot != NONE) {
        uint32_t resident = mcc_cache_bsp_resident_address(bsp);
        *header = xbox_pointer(resident);
        *structure = mcc_cache_bsp_resident_structure(bsp);
        mcc_preview_bsps &= ~mcc_cache_bsp_bit(bsp);
        if (slot != NONE) mcc_cache_remove_retained_slot(slot);
        return TRUE;
    }

    if (!address) address = bsp->address;
    /* Check every live hold before releasing a neighbor or touching memory. */
    if (mcc_active_bsp || mcc_bsps_in_use) {
        for (index = 0; index < mcc_loaded_cache.report.bsp_count; ++index) {
            struct mcc_cache_bsp const *resident = &mcc_loaded_cache.report.bsps[index];
            if (mcc_cache_bsp_in_use(resident) && mcc_cache_bsp_overlap_end(resident, address, bsp->size))
                return FALSE;
        }
    }
    for (slot = NUMBEROF(mcc_retained_bsps) - 1; slot >= 0; --slot) {
        struct mcc_cache_bsp const *neighbor = mcc_retained_bsps[slot];
        if (neighbor && !mcc_cache_bsp_in_use(neighbor) &&
            (!warm || mcc_cache_bsp_overlap_end(neighbor, address, bsp->size))) {
            mcc_cache_bsp_release(neighbor);
            mcc_cache_remove_retained_slot(slot);
        }
    }
    *header = xbox_pointer(address);
    if (!mcc_geometry_bsp_load(&mcc_loaded_cache, bsp->tag_handle, bsp->file_offset,
        bsp->size, *header, structure)) return FALSE;
    if (!mcc_bsp_validate(&mcc_loaded_cache, (long)bsp->tag_handle, *header,
        (long)bsp->size, bsp->address)) {
        mcc_geometry_bsp_unload(&mcc_loaded_cache, bsp->tag_handle);
        return FALSE;
    }
    return TRUE;
}

boolean mcc_cache_bsp_retain(struct scenario_structure_bsp_reference const *reference,
    boolean replace_oldest)
{
    struct mcc_cache_bsp const *bsp = mcc_cache_bsp_reference(reference);
    int slot;
    if (!bsp || !mcc_cache_bsp_resident_address(bsp) || mcc_cache_bsp_retained_slot(bsp) != NONE)
        return FALSE;
    if (mcc_cache_bsp_pinned(bsp)) return TRUE;
    slot = mcc_cache_bsp_keep_two_neighbors() ? NUMBEROF(mcc_retained_bsps) - 1 : 0;
    if (mcc_retained_bsps[slot]) {
        if (!replace_oldest) return FALSE;
        if (slot == 1 && !(mcc_preview_bsps & mcc_cache_bsp_bit(mcc_retained_bsps[1])) &&
            (mcc_preview_bsps & mcc_cache_bsp_bit(mcc_retained_bsps[0])))
            slot = 0;
        if (!mcc_cache_bsp_keep_two_neighbors() && !(mcc_preview_bsps & mcc_cache_bsp_bit(mcc_retained_bsps[slot])))
            return FALSE;
        mcc_cache_bsp_release(mcc_retained_bsps[slot]);
        mcc_cache_remove_retained_slot(slot);
    }
    mcc_retained_bsps[1] = mcc_retained_bsps[0];
    mcc_retained_bsps[0] = bsp;
    return TRUE;
}

static boolean mcc_cache_bsp_visible(struct mcc_cache_bsp const *bsp, unsigned long visible)
{
    struct scenario const *scenario = global_scenario_get();
    short index;

    if (!visible || !scenario)
        return FALSE;
    for (index = 0; index < scenario->structure_bsp_references.count && index < 32; ++index) {
        if ((visible & (1UL << index)) &&
            (uint32_t)TAG_BLOCK_GET_ELEMENT(&scenario->structure_bsp_references,
                index, struct scenario_structure_bsp_reference)->structure_bsp.index == bsp->tag_handle)
            return TRUE;
    }
    return FALSE;
}

/* Views share the existing warm slots. Preview geometry stays out of
 * simulation until the native regional transfer promotes its hold. */
struct structure_bsp const *mcc_cache_bsp_preview(struct scenario_structure_bsp_reference const *reference,
    boolean prefetch, unsigned long visible)
{
    struct mcc_cache_bsp const *bsp = mcc_cache_bsp_reference(reference);
    struct structure_bsp const *resident = mcc_cache_bsp_resident_structure(bsp);
    int slot, replace = NONE;
    int limit = mcc_cache_bsp_keep_two_neighbors() ? NUMBEROF(mcc_retained_bsps) : 1;
    uint32_t bit, address = 0, now;
    void *header, *structure;

    if (resident || !prefetch || !mcc_active_bsp || !bsp || bsp == mcc_active_bsp)
        return resident;
    bit = mcc_cache_bsp_bit(bsp);
    if (mcc_failed_bsp_previews & bit)
        return NULL;
    now = (uint32_t)game_time_get();
    if (!mcc_retained_bsps[limit - 1])
        address = mcc_cache_bsp_address_with_neighbors(mcc_active_bsp, bsp, mcc_retained_bsps[0], mcc_retained_bsps[1]);

    if (!address && now - mcc_bsp_preview_tick >= TICKS_PER_SECOND) {
        for (slot = limit - 1; slot >= 0; --slot) {
            struct mcc_cache_bsp const *old = mcc_retained_bsps[slot];
            if (!old || !(mcc_preview_bsps & mcc_cache_bsp_bit(old)) || mcc_cache_bsp_visible(old, visible))
                continue;
            address = mcc_cache_bsp_address_with_neighbors(mcc_active_bsp, bsp, mcc_retained_bsps[1 - slot], NULL);
            if (address) {
                replace = slot;
                break;
            }
        }
    }
    if (!address)
        return NULL;

    /* This runs before the first viewport borrows the warm geometry. */
    if (replace != NONE) {
        mcc_cache_bsp_release(mcc_retained_bsps[replace]);
        mcc_cache_remove_retained_slot(replace);
    }
    if (!mcc_cache_bsp_load(reference, address, &header, &structure) ||
        !structure_bsp_port_verify(structure) || !mcc_cache_bsp_retain(reference, FALSE)) {
        mcc_cache_bsp_discard_prepared(reference);
        mcc_failed_bsp_previews |= bit;
        return NULL;
    }
    mcc_preview_bsps |= bit;
    mcc_bsp_preview_tick = now;
    return structure;
}

/* A rejected warm candidate was never bound to the native tag table. */
void mcc_cache_bsp_discard_prepared(struct scenario_structure_bsp_reference const *reference)
{
    struct mcc_cache_bsp const *bsp = mcc_cache_bsp_reference(reference);
    if (bsp && mcc_cache_bsp_retained_slot(bsp) == NONE) mcc_cache_bsp_release(bsp);
}

void mcc_cache_bsp_unload(struct scenario_structure_bsp_reference const *reference)
{
    struct mcc_cache_bsp const *bsp = mcc_cache_bsp_reference(reference);

    int slot;
    /* A cold switch or checkpoint may reclaim warm neighbors. Other scenes
     * retain their geometry until their simulation releases the hold. */
    if (bsp && mcc_cache_bsp_retained_slot(bsp) == NONE) mcc_cache_bsp_release(bsp);
    for (slot = NUMBEROF(mcc_retained_bsps) - 1; slot >= 0; --slot) {
        struct mcc_cache_bsp const *neighbor = mcc_retained_bsps[slot];
        if (neighbor && !mcc_cache_bsp_in_use(neighbor)) {
            mcc_cache_bsp_release(neighbor);
            mcc_cache_remove_retained_slot(slot);
        }
    }
}

boolean mcc_cache_bitmap_valid(struct bitmap_data *bitmap)
{
    extern int mcc_bitmaps_valid(struct mcc_runtime *runtime, struct bitmap_data *bitmap);
    return mcc_loaded && mcc_bitmaps_valid(&mcc_loaded_cache, bitmap);
}

boolean mcc_cache_bitmap_source_crc(struct bitmap_data const *bitmap,unsigned long *crc)
{
    uint32_t value;
    if (!mcc_loaded || !mcc_bitmaps_source_crc(&mcc_loaded_cache,bitmap,&value)) return FALSE;
    *crc=value;
    return TRUE;
}

void const *mcc_cache_bitmap_pixels(struct bitmap_data const *bitmap,unsigned long *bytes,int *coverage)
{
    uint32_t size=0;
    void const *pixels;
    if (coverage) *coverage=0;
    pixels=mcc_loaded ? mcc_bitmaps_pixels(&mcc_loaded_cache,bitmap,&size,coverage) : NULL;
    if (bytes) *bytes=size;
    return pixels;
}
#endif /* HALO_MCC */
