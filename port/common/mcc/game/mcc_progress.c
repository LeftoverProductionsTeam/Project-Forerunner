/* (port, this fork: the 64-bit builds compile MCC's code, but play no MCC
map, mcc_cache.c's MCC_CACHE_64BIT_REFUSED: its tag addresses are a 32-bit
build's pointers, which this build's Xbox addresses are not) */
#if defined(HALO_64BIT) && defined(__clang__)
#pragma clang diagnostic ignored "-Wint-conversion"
#pragma clang diagnostic ignored "-Wint-to-pointer-cast"
#pragma clang diagnostic ignored "-Wpointer-to-int-cast"
#pragma clang diagnostic ignored "-Wpointer-integer-compare"
#pragma clang diagnostic ignored "-Wincompatible-pointer-types"
#endif
/* Bounded MCC1 completion records. Desktop commits replace the journal atomically.
 * A failed/partial append cannot destroy earlier records. Invalid tails are
 * reported and preserved, rather than overwriting a potentially useful save. */
#ifndef HALO_MCC
#include "../../../linux/include/halo_port_features.h"
#endif
#if !defined(HALO_MCC) || HALO_MCC /* Halo MCC maps (halo_port_features.h, above): a console builds this to nothing */
#include "cseries.h"
#include "errors.h"
#include "main/main.h"
#include "interface/player_ui.h"
#include "saved games/player_profile.h"
#include "../../../linux/game/mcc_progress.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <xtl.h>
#if (defined(_WIN32) || defined(__linux__) || defined(__APPLE__)) && !defined(HALO_CONSOLE) && !defined(HALO_ANDROID) && !defined(HALO_WEB) && !defined(HALO_BROWSER)
#define MCC_ATOMIC_PROGRESS
#include "../src/posix.h"
#include <stdlib.h>
void platform_translate_path(char const *xbox_path, char *host_path, unsigned long host_path_size);
#endif

#define MCC_PROGRESS_RECORD_BYTES 76
#define MCC_PROGRESS_MAX_RECORDS 4096

static uint32_t mcc_progress_checksum(unsigned char const *record)
{
    uint32_t value = 2166136261u;
    unsigned i;
    for (i = 0; i < MCC_PROGRESS_RECORD_BYTES - 4; i++) value = (value ^ record[i]) * 16777619u;
    return value;
}

static int mcc_progress_level(char const *level)
{
    size_t size;
    if (!level) return FALSE;
    size = strlen(level);
    return size > 9 && size < 64 && !strncmp(level, "mcc_maps\\", 9);
}

static int mcc_progress_path(long profile, char path[300])
{
    char directory[257];
    size_t size;
    if (profile == NONE || !player_profile_get_enclosing_directory_path(profile, directory)) return FALSE;
    directory[256] = 0;
    size = strlen(directory);
    if (!size) return FALSE;
    snprintf(path, 300, "%s%smcc_completed.dat", directory,
        directory[size - 1] == '\\' || directory[size - 1] == '/' ? "" : "\\");
    return TRUE;
}

/* one companion file carried from the old profile directory to the new one
 * (TRUE: copied, or there was none to copy) */
static boolean mcc_progress_carry(char const *profile_file, char const *new_directory, char const *name)
{
    char old_path[300], new_path[300];
    char *leaf, *slash;
    DWORD attributes, failure;
    size_t size;
    if (!profile_file || !new_directory || strlen(profile_file) >= 257 || strlen(new_directory) >= 257) return FALSE;
    strcpy(old_path, profile_file);
    leaf = strrchr(old_path, '\\');
    slash = strrchr(old_path, '/');
    if (!leaf || (slash && slash > leaf)) leaf = slash;
    if (!leaf) return FALSE;
    snprintf(leaf + 1, sizeof(old_path) - (size_t)(leaf + 1 - old_path), "%s", name);
    attributes = GetFileAttributesA(old_path);
    if (attributes == (DWORD)-1)
    {
        failure = GetLastError();
        return failure == ERROR_FILE_NOT_FOUND || failure == ERROR_PATH_NOT_FOUND;
    }
    if (attributes & FILE_ATTRIBUTE_DIRECTORY) return FALSE;
    size = strlen(new_directory);
    if (!size) return FALSE;
    snprintf(new_path, sizeof(new_path), "%s%s%s", new_directory,
        new_directory[size - 1] == '\\' || new_directory[size - 1] == '/' ? "" : "\\", name);
    return CopyFileA(old_path, new_path, TRUE) ? TRUE : FALSE;
}

/* Profile renaming copies the native save before deleting its old directory.
 * Carry the MCC companion across that boundary, or leave the old profile intact.
 * The port's other files kept beside the profile go with it too: each game's
 * profile (titles.txt: Halo 2's name and look, Halo 3's look), Halo 3's
 * settings (halo3_profile.txt), Halo 2's campaign, Halo 2's, Halo 3's and
 * ODST's saved games (savegame_h2.bin, savegame_h3.bin, savegame_odst.bin), the Delta
 * account choice and the service record. Before, renaming a profile (Halo's
 * Settings, Halo 3's PROFILE) left them in the deleted directory: the profile
 * came back with the new name and every other game's choices gone. One that
 * cannot be copied is reported and the rename goes on (the native save is
 * whole). */
boolean mcc_progress_copy(char const *profile_file, char const *new_directory)
{
    static char const *const companions[] =
    {
        "titles.txt", "halo3_profile.txt", "campaign_h2.txt", "savegame_h2.bin", "savegame_h3.bin", "savegame_odst.bin",
        "delta_account.txt", "service_record.txt",
    };
    size_t k;
    if (!mcc_progress_carry(profile_file, new_directory, "mcc_completed.dat"))
    {
        error(_error_silent, "mcc progress: could not preserve completion records while renaming a profile");
        return FALSE;
    }
    for (k = 0; k < sizeof(companions) / sizeof(companions[0]); k++)
    {
        if (!mcc_progress_carry(profile_file, new_directory, companions[k]))
            error(_error_silent, "profile rename: %s was not carried to the renamed profile", companions[k]);
    }
    return TRUE;
}

static int mcc_progress_valid(unsigned char const *record)
{
    uint32_t checksum = 0;
    unsigned i;
    for (i = 0; i < 4; i++) checksum |= (uint32_t)record[72 + i] << (8 * i);
    return !memcmp(record, "MCC1", 4) && memchr(record + 4, 0, 64) &&
        mcc_progress_level((char const *)record + 4) &&
        record[68] && !(record[68] & ~15u) && !record[69] && !record[70] && !record[71] &&
        checksum == mcc_progress_checksum(record);
}

/* Return valid-prefix flags even after a damaged tail, but refuse to append
 * to that file. Checksums detect torn writes; this is not an authenticity claim. */
static unsigned mcc_progress_read(FILE *file, char const *level, int *count, int *valid)
{
    unsigned char record[MCC_PROGRESS_RECORD_BYTES];
    unsigned flags = 0;
    size_t bytes;
    *count = 0;
    *valid = TRUE;
    while ((bytes = fread(record, 1, sizeof(record), file)) != 0)
    {
        if (bytes != sizeof(record)) { *valid = FALSE; break; }
        if (++*count > MCC_PROGRESS_MAX_RECORDS || !mcc_progress_valid(record))
        {
            *valid = FALSE;
            break;
        }
        if (!csstrcasecmp((char const *)record + 4, level)) flags |= record[68];
    }
    if (ferror(file)) *valid = FALSE;
    return flags;
}

unsigned mcc_progress_flags(long profile, char const *level)
{
    char path[300];
    FILE *file;
    unsigned flags;
    int count, valid;
    if (!mcc_progress_level(level) || !mcc_progress_path(profile, path) || !(file = fopen(path, "rb"))) return 0;
    flags = mcc_progress_read(file, level, &count, &valid);
    fclose(file);
    return flags;
}

static unsigned mcc_progress_revision;

/* The stock selector updates every frame. Cache one selected mission for a
 * second, keyed by the full profile and level identity, including failed reads.
 * No widget or catalog pointer survives a selection or map change. */
unsigned mcc_progress_menu_flags(long profile, char const *level, unsigned long now)
{
    static char selected[64];
    static long selected_profile = NONE;
    static unsigned long read_time;
    static unsigned flags, revision;
    if (profile == NONE || !mcc_progress_level(level)) return 0;
    if (revision != mcc_progress_revision || profile != selected_profile || strcmp(level, selected) || now - read_time >= 1000)
    {
        flags = mcc_progress_flags(profile, level);
        strcpy(selected, level);
        selected_profile = profile;
        revision = mcc_progress_revision;
        read_time = now;
    }
    return flags;
}

#ifdef MCC_ATOMIC_PROGRESS
static void mcc_progress_merge(unsigned char *mission, unsigned char flags)
{
    uint32_t checksum;
    unsigned i;
    mission[68] |= flags;
    checksum = mcc_progress_checksum(mission);
    for (i = 0; i < 4; i++) mission[72 + i] = (unsigned char)(checksum >> (8 * i));
}

static int mcc_progress_order(void const *a, void const *b)
{
    return csstrcasecmp((char const *)*(unsigned char *const *)a + 4,
                        (char const *)*(unsigned char *const *)b + 4);
}

/* Old journals used a separate slot for each difficulty. Only at capacity,
 * and only after full validation, reclaim one redundant slot. Sort pointers
 * so unrelated records remain byte-for-byte in their original positions. */
static int mcc_progress_reclaim(unsigned char *data, unsigned char const *record)
{
    unsigned char **index = malloc(MCC_PROGRESS_MAX_RECORDS * sizeof(*index));
    unsigned i;
    if (!index) return FALSE;
    for (i = 0; i < MCC_PROGRESS_MAX_RECORDS; ++i)
        index[i] = data + i * MCC_PROGRESS_RECORD_BYTES;
    qsort(index, MCC_PROGRESS_MAX_RECORDS, sizeof(*index), mcc_progress_order);
    for (i = 1; i < MCC_PROGRESS_MAX_RECORDS; ++i)
        if (!mcc_progress_order(index + i - 1, index + i))
        {
            mcc_progress_merge(index[i - 1], index[i][68]);
            memcpy(index[i], record, MCC_PROGRESS_RECORD_BYTES);
            break;
        }
    free(index);
    return i < MCC_PROGRESS_MAX_RECORDS;
}

/* Keep the MCC1 format. Hold the profile companion lock through validation
 * and replacement so concurrent completions cannot erase one another. */
static boolean mcc_progress_commit(char const *path, unsigned char const *record)
{
    char host[1024], lock_path[1032];
    posix_ulong capacity = MCC_PROGRESS_MAX_RECORDS * MCC_PROGRESS_RECORD_BYTES;
    posix_ulong size = 0, offset = 0;
    unsigned char *data, *mission = NULL;
    int lock, success = FALSE;

    platform_translate_path(path, host, sizeof(host));
    if (!host[0] || strlen(host) >= sizeof(host) - 1) return FALSE;
    snprintf(lock_path, sizeof(lock_path), "%s.lock", host);
    lock = posix_gear_lock(lock_path);
    if (lock < 0) return FALSE;
    data = malloc(capacity);
    if (!data || posix_gear_read(host, data, capacity, &size) < 0) goto done;
    while (size - offset >= MCC_PROGRESS_RECORD_BYTES)
    {
        unsigned char *entry = data + offset;
        if (!mcc_progress_valid(entry)) goto done;
        if (!csstrcasecmp((char const *)entry + 4, (char const *)record + 4))
        {
            if (!mission || (entry[68] & record[68])) mission = entry;
        }
        offset += MCC_PROGRESS_RECORD_BYTES;
    }
    /* MCC1 already stores a difficulty mask. Only merge after validating
     * the entire journal. Leave legacy duplicate entries and torn tails
     * to the existing read and recovery rules. */
    if (mission && offset == size)
    {
        /* Only skip a replay after checking for an interrupted append. */
        if (mission[68] & record[68])
        {
            success = TRUE;
            goto done;
        }
        mcc_progress_merge(mission, record[68]);
        success = posix_gear_replace(host, data, size);
        goto done;
    }
    if (offset == capacity)
    {
        if (mcc_progress_reclaim(data, record))
            success = posix_gear_replace(host, data, size);
        goto done;
    }
    /* A torn append can only be completed by an earned record
     * matching every surviving byte. Never discard a different tail. */
    if (memcmp(data + offset, record, size - offset)) goto done;
    memcpy(data + offset, record, MCC_PROGRESS_RECORD_BYTES);
    success = posix_gear_replace(host, data, offset + MCC_PROGRESS_RECORD_BYTES);
done:
    free(data);
    posix_gear_unlock(lock);
    return success;
}
#endif

static boolean mcc_progress_save(long profile, char const *level, short difficulty)
{
    char path[300];
    unsigned char record[MCC_PROGRESS_RECORD_BYTES];
    unsigned i;
#ifndef MCC_ATOMIC_PROGRESS
    FILE *file;
    unsigned flags;
    int count, valid, success;
#endif
    uint32_t checksum;
    if (!mcc_progress_level(level) || difficulty < 0 || difficulty > 3 || !mcc_progress_path(profile, path)) return FALSE;
    memset(record, 0, sizeof(record));
    memcpy(record, "MCC1", 4);
    strcpy((char *)record + 4, level);
    record[68] = (unsigned char)(1u << difficulty);
    checksum = mcc_progress_checksum(record);
    for (i = 0; i < 4; i++) record[72 + i] = (unsigned char)(checksum >> (8 * i));
#ifdef MCC_ATOMIC_PROGRESS
    return mcc_progress_commit(path, record);
#else
    file = fopen(path, "a+b");
    if (!file) return FALSE;
    rewind(file);
    flags = mcc_progress_read(file, level, &count, &valid);
    if (flags & (1u << difficulty)) { fclose(file); return TRUE; }
    if (!valid || count >= MCC_PROGRESS_MAX_RECORDS || fseek(file, 0, SEEK_END)) { fclose(file); return FALSE; }
    success = fwrite(record, 1, sizeof(record), file) == sizeof(record);
    if (fclose(file)) success = FALSE;
    return success;
#endif
}

void mcc_progress_complete(char const *level, short difficulty)
{
    short player;
    long profile;
    ++mcc_progress_revision; /* Refresh badges even on an immediate return to the selector. */
    for (player = 0; player < player_spawn_count && player < 4; player++)
    {
        profile = player_ui_get_active_player_profile_index(player);
        if (profile != NONE && !mcc_progress_save(profile, level, difficulty))
            error(_error_silent, "mcc progress: could not record completion of %s for local player %d", level, player);
    }
}
#endif /* HALO_MCC */
