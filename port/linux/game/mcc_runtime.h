/* MCC-only runtime state. Nothing in this interface aliases a Custom Edition
 * cache, allocator, conversion flag, resource offset or map identity. */
#ifndef MCC_RUNTIME_H
#define MCC_RUNTIME_H

#include "mcc_cache_format.h"
struct bitmap_data;

/* port: a pointer into the MCC tags as the 32-bit address their data holds,
and back: the Xbox address in a 64-bit build (cseries/xbox_address.h), the
pointer itself in a 32-bit one */
#define MCC_ADDRESS(pointer) ((uint32_t)(uintptr_t)xbox_address(pointer))
#define MCC_POINTER(address) xbox_pointer(address)

struct mcc_runtime {
    /* Independent of the framed network identity. HREC uses the raw map only. */
    unsigned char recording_hash[32];
    int want_recording_hash, recording_hash_ready;
    char level_name[64]; /* Canonical MCC package/map, retained through conversion. */
    /* First terminal conversion/resource failure; probes own a separate runtime.
     * The UI copies its explanation before this runtime is disposed. */
    char failure[320];
    unsigned char *tags;
    unsigned char *tag_index;
    uint32_t used;
    uint32_t capacity;
    struct mcc_cache_source source;
    struct mcc_cache_report report;
    /* Actual tag-arena addresses. On-disk BSP references stay unchanged. */
    uint32_t bsp_addresses[MCC_CACHE_MAX_BSPS];
    /* Owned by the corresponding MCC adapter, released even on failed loads. */
    void *geometry;
    void *audio;
    void *bitmaps;
    void *resources;
};

/* Only ranges actually loaded into tags are accessible here. BSP data is
 * checked against its own region by the geometry adapter. */
void *mcc_runtime_pointer(struct mcc_runtime *runtime, uint32_t address, uint32_t bytes);
int mcc_runtime_read(struct mcc_runtime *runtime, uint32_t offset, uint32_t bytes, void *out);
/* Check playable BSP headers before performing resource or gameplay work. */
int mcc_cache_runtime_bsps_checked(struct mcc_runtime *runtime);

/* Appends aligned runtime data below the lowest BSP, never overwriting tags. */
void *mcc_runtime_allocate(struct mcc_runtime *runtime, uint32_t bytes);

int mcc_geometry_prepare(struct mcc_runtime *runtime);
int mcc_geometry_part_valid(struct mcc_runtime *runtime, void const *part);
void mcc_geometry_dispose(struct mcc_runtime *runtime);
int mcc_geometry_bsp_load(struct mcc_runtime *runtime, uint32_t handle,
    uint32_t offset, uint32_t size, void *address, void **structure);
void mcc_geometry_bsp_unload(struct mcc_runtime *runtime, uint32_t handle);
/* Shared model allocations use the sentinel, while each BSP has its own handle. */
#define MCC_GEOMETRY_NO_BSP UINT32_MAX
void *mcc_geometry_buffer_data(struct mcc_runtime *runtime, void const *hardware,
    int index_buffer, unsigned long *bytes, uint32_t bsp_handle);
int mcc_geometry_contains(struct mcc_runtime *runtime, void const *address, unsigned long bytes,
    uint32_t bsp_handle);
short mcc_geometry_part_palette(struct mcc_runtime *runtime, void const *vertex_buffer,
    unsigned char const **nodes);

int mcc_audio_prepare(struct mcc_runtime *runtime);
int mcc_audio_read(struct mcc_runtime *runtime, long tag, uint32_t offset, uint32_t bytes, void *out);
int mcc_audio_contains(struct mcc_runtime *runtime, long tag, uint32_t offset, uint32_t bytes);
void mcc_audio_dispose(struct mcc_runtime *runtime);
int mcc_bitmaps_prepare(struct mcc_runtime *runtime);
void mcc_bitmaps_prepare_gpu(struct mcc_runtime *runtime);
int mcc_hud_bitmaps_prepare(struct mcc_runtime *runtime);
int mcc_bitmaps_read(struct mcc_runtime *runtime, long tag, uint32_t offset,
    uint32_t bytes, void *out);
int mcc_bitmaps_contains(struct mcc_runtime *runtime, uint32_t offset, uint32_t bytes);
int mcc_bitmaps_valid(struct mcc_runtime *runtime, struct bitmap_data *bitmap);
int mcc_bitmaps_group_valid(struct mcc_runtime *runtime, void *group);
void const *mcc_bitmaps_pixels(struct mcc_runtime *runtime,
    struct bitmap_data const *bitmap, uint32_t *bytes, int *coverage);
void mcc_bitmaps_dispose(struct mcc_runtime *runtime);

/* Returns the maximum exclusive virtual stream offset after conversion. */
uint32_t mcc_audio_stream_end(struct mcc_runtime *runtime);
uint32_t mcc_bitmaps_stream_end(struct mcc_runtime *runtime);

#endif
