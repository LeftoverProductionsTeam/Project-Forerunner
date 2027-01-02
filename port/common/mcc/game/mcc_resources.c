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
/* MCC resource cache reader. The on-disk header and twelve-byte entries are
 * decoded explicitly; no CE resource state or readers are shared. */
#ifndef HALO_MCC
#include "../../../linux/include/halo_port_features.h"
#endif
#if !defined(HALO_MCC) || HALO_MCC /* Halo MCC maps (halo_port_features.h, above): a console builds this to nothing */
#include "../../../linux/game/mcc_runtime.h"
#include "../../../linux/game/mcc_loading.h"
#include "../../../linux/game/mcc_resources.h"
#include "../../../linux/game/mcc_identity.h"
#include "../../../linux/game/content_sha256.h"
#include "../../../linux/game/mcc_sha256.h"
static uint32_t mcc_resource_word(unsigned char const *p)
{
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}

#include "../../../linux/game/mcc_package.h"
#include "../../../linux/game/mcc_errors.h"
#include "cseries.h"
#include "errors.h"
#include "../../third_party/zlib/zlib_prefixed.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "../../../linux/game/mcc_host_memory.h"
#include "../../../linux/game/content_resource_map.h"
unsigned long system_milliseconds(void);
void steam_workshop_require_shared(unsigned type); /* steam_workshop.c */

/* Logging includes the game's allocation macros. This reader owns libc
 * allocations (including calloc), so keep their original matching frees. */
#undef malloc
#undef free

#define MCC_RESOURCE_METADATA_LIMIT 0x1000000u
struct mcc_resource_item { uint32_t name, size, offset; };
/* The offset order must remain intact for renamed package members. */
struct mcc_resource_name { char const *name; struct mcc_resource_item const *item; };
struct mcc_resource_file {
    FILE *stream;
    char *names;
    struct mcc_resource_item *items;
    struct mcc_resource_name *by_name;
    uint32_t count,data_bytes;
    int package_owned,shared_sound_bank,inherited;
    struct mcc_resource_item const *sound_definition;
    unsigned char *sound_data;
    char path[128];
};
/* port: each type's file, and (a Workshop item's "InheritSharedFiles":
"FromMCC") MCC's shared sets its file leaves the rest of its references to:
the singleplayer set, then the multiplayer set */
struct mcc_resources { struct mcc_resource_file files[2]; struct mcc_resource_file shared[2][2]; };

static void mcc_resource_close(struct mcc_resource_file *file)
{
    if (file->stream) fclose(file->stream);
    free(file->sound_data);
    free(file->by_name);free(file->names);free(file->items);memset(file,0,sizeof(*file));
}

static int mcc_resource_compare(void const *a,void const *b)
{
    uint32_t x=((struct mcc_resource_item const *)a)->offset;
    uint32_t y=((struct mcc_resource_item const *)b)->offset;
    return x<y ? -1 : x>y;
}

static int mcc_resource_compare_name(void const *a,void const *b)
{
    return strcmp(((struct mcc_resource_name const *)a)->name,((struct mcc_resource_name const *)b)->name);
}

/* A missing name permits group or package fallback. An ambiguous one never
 * does. Keep the same distinction if the optional index could not be built. */
static int mcc_resource_unique(struct mcc_resource_file const *file,char const *name,
    struct mcc_resource_item const **found)
{
    uint32_t lo=0,hi=file->count;
    *found=NULL;
    if (!file->by_name) {
        for (;lo<hi;lo++) if (!strcmp(file->names+file->items[lo].name,name)) {
            if (*found) return 0;
            *found=&file->items[lo];
        }
        return 1;
    }
    while (lo<hi) {
        uint32_t mid=lo+(hi-lo)/2;
        if (strcmp(file->by_name[mid].name,name)<0) lo=mid+1;
        else hi=mid;
    }
    if (lo<file->count && !strcmp(file->by_name[lo].name,name)) {
        if (lo+1<file->count && !strcmp(file->by_name[lo+1].name,name)) return 0;
        *found=file->by_name[lo].item;
    }
    return 1;
}

static int mcc_resource_open(struct mcc_resource_file *file,unsigned type,char const *level,char const *explicit_path,
    char *reason,size_t reason_size)
{
    unsigned char header[CONTENT_RESOURCE_HEADER_SIZE],entry[CONTENT_RESOURCE_ENTRY_SIZE];
    struct content_resource_header map;
    uint32_t names,index,count,names_bytes,i;
    long length;
    char path[128],companion[128],root[128];
    if (explicit_path) {
        snprintf(path,sizeof(path),"%s",explicit_path);errno=0;file->stream=fopen(path,"rb");
    } else file->stream=mcc_package_resource_open(level,type,path);
    if (!file->stream) {
        if (errno==ENOENT) return -1;
        error(_error_silent,"mcc resources: cannot open %s (required by %s)",path,level);
        if (reason && reason_size) snprintf(reason,reason_size,
            "Cannot read %s. Check access to this MCC resource.",type==1 ? "bitmaps.map" : "sounds.map");
        return 0;
    }
    if (fseek(file->stream,0,SEEK_END) || (length=ftell(file->stream))<16 ||
        fseek(file->stream,0,SEEK_SET) || fread(header,1,16,file->stream)!=16) goto failed;
    content_resource_header_read(header,&map);
    names=map.paths_offset;index=map.table_offset;count=map.count;
    if (map.type!=type || names<CONTENT_RESOURCE_HEADER_SIZE || !count ||
        count>MCC_RESOURCE_METADATA_LIMIT/sizeof(*file->items) ||
        !content_resource_header_within(&map,(uint32_t)length)) goto failed;
    names_bytes=index-names;
    if (!names_bytes || names_bytes>MCC_RESOURCE_METADATA_LIMIT) goto failed;
    file->names=malloc(names_bytes+1);file->items=malloc(count*sizeof(*file->items));
    if (!file->names || !file->items) {
        if (reason && reason_size) snprintf(reason,reason_size,"Not enough memory to inspect MCC resources. Close other applications.");
        goto failed;
    }
    if (fseek(file->stream,(long)names,SEEK_SET) ||
        fread(file->names,1,names_bytes,file->stream)!=names_bytes) goto failed;
    file->names[names_bytes]=0;

    for (i=0;i<count;i++) {
        struct content_resource_entry decoded;
        struct mcc_resource_item *item=&file->items[i];
        if (fread(entry,1,sizeof(entry),file->stream)!=sizeof(entry)) goto failed;
        content_resource_entry_read(entry,&decoded);
        item->name=decoded.path_offset;item->size=decoded.size;item->offset=decoded.offset;
        if (item->name>=names_bytes || !memchr(file->names+item->name,0,
            names_bytes-item->name<320 ? names_bytes-item->name : 320) ||
            item->offset<16 || item->offset>names || item->size>names-item->offset) goto failed;
    }
    file->count=count;
    file->data_bytes=names;
    file->package_owned=mcc_package_resource_path(level,type,companion) &&
        mcc_package_resource_path("mcc_maps/root",type,root) &&
        strcmp(companion,root) && !strcmp(path,companion);
    qsort(file->items,count,sizeof(*file->items),mcc_resource_compare);
    /* Build after sorting: item addresses stay stable until close. */
    if (count<=MCC_RESOURCE_METADATA_LIMIT/sizeof(*file->by_name))
        file->by_name=malloc(count*sizeof(*file->by_name));
    if (file->by_name) {
        for (i=0;i<count;i++) {
            file->by_name[i].name=file->names+file->items[i].name;
            file->by_name[i].item=&file->items[i];
        }
        qsort(file->by_name,count,sizeof(*file->by_name),mcc_resource_compare_name);
    }
    if (type==2) {
        char shared[128];
        for (i=1;i<MCC_PACKAGE_BASE_SETS;i++)
            if (mcc_package_base_resource_path(type,i,shared) && !strcmp(shared,path)) file->shared_sound_bank=1;
    }
    strcpy(file->path,path);
    return 1;
failed:
    error(_error_silent,"mcc resources: invalid resource file %s (required by %s)",path,level);
    if (reason && reason_size && !reason[0]) snprintf(reason,reason_size,
        "MCC %s is invalid or unreadable. Reinstall the matching resource.",type==1 ? "bitmaps.map" : "sounds.map");
    mcc_resource_close(file);return 0;
}

static struct mcc_resource_file *mcc_resource_get(struct mcc_runtime *runtime,unsigned type)
{
    struct mcc_resources *resources;
    struct mcc_resource_file *file;
    if (!runtime || type<1 || type>2) return NULL;
    resources=runtime->resources;
    if (!resources) {
        resources=calloc(1,sizeof(*resources));
        if (!resources) return NULL;
        runtime->resources=resources;
    }
    file=&resources->files[type-1];
    if (!file->stream && mcc_resource_open(file,type,runtime->level_name,NULL,NULL,0)!=1) return NULL;
    return file;
}

static int mcc_resource_read_from(struct mcc_resource_file *file,char const *name,
    uint32_t offset,uint32_t bytes,void *out,char const *group_name,int shared);

static int mcc_resource_read(struct mcc_resource_file *file,char const *name,
    uint32_t offset,uint32_t bytes,void *out,char const *group_name)
{
    return mcc_resource_read_from(file,name,offset,bytes,out,group_name,0);
}

/* port: (shared) a read from one of MCC's shared sets for a Workshop item's
map: a group of the size read is taken whole wherever the set has it (the
item's offsets are of its own file's layout, not the set's) */
static int mcc_resource_read_from(struct mcc_resource_file *file,char const *name,
    uint32_t offset,uint32_t bytes,void *out,char const *group_name,int shared)
{
    long index;
    uint32_t i;
    struct content_resource_entry const *found=NULL;
    if (!name || !bytes || offset<16 || offset>file->data_bytes || bytes>file->data_bytes-offset) return 0;
    if (!mcc_resource_unique(file,name,&found)) return 0;
    if (found) {
        /* Only whole, uniquely named members may be relocated. */
        if (bytes>found->size || (offset!=found->offset && bytes!=found->size)) return 0;
        offset=found->offset;
    } else {
        /* Grouped MCC resources require the original, bounded slice. */
        if (group_name && !mcc_resource_unique(file,group_name,&found)) return 0;
        if (found) {
            if (shared && bytes==found->size) offset=found->offset;
            else if (offset<found->offset || offset-found->offset>found->size ||
                bytes>found->size-(offset-found->offset)) return 0;
        } else {
            uint32_t lo=0,hi=file->count;
            /* OpenCE's renamed-member fallback applies only to the level's
             * companion file. Admission checks a whole indexed member;
             * decoders may read a prefix of that validated member. */
            if (shared || !file->package_owned) return 0;
            while (lo<hi) {
                uint32_t middle=lo+(hi-lo)/2;
                if (file->items[middle].offset<offset) lo=middle+1;
                else hi=middle;
            }
            for (i=lo;i<file->count && file->items[i].offset==offset;i++) {
                uint32_t size=file->items[i].size;
                if (bytes==size || (out && bytes<size)) {
                    found=&file->items[i];
                    break;
                }
            }
            if (!found) return 0;
        }
    }
    return !out || (!fseek(file->stream,(long)offset,SEEK_SET) && fread(out,1,bytes,file->stream)==bytes);
}

int mcc_resources_read(struct mcc_runtime *runtime,unsigned type,char const *name,
    uint32_t offset,uint32_t bytes,void *out,char const *group_name)
{
    struct mcc_resource_file *file=mcc_resource_get(runtime,type);
    struct mcc_resources *resources=runtime ? runtime->resources : NULL;
    int set;
    if (file && out && mcc_resource_read(file,name,offset,bytes,out,group_name)) return 1;
    /* port: (a reference the item's file leaves to MCC's shared sets) */
    for (set=0;resources && out && set<2;set++) if (resources->shared[type-1][set].stream &&
        mcc_resource_read_from(&resources->shared[type-1][set],name,offset,bytes,out,group_name,1)) return 1;
    return 0;
}

/* Stock MCC PC multiplayer maps can reference a larger build of the shared
 * sounds bank. In the installed CE layout a tag has both an unsuffixed
 * definition and a __permutations payload. The old offset may even point
 * INSIDE the right group at a different sample. Use the CE bank layout from
 * ce_resources.c (Milenko, 338f629133), without changing tags or identity.
 * Keep only the current definition while visiting its permutations. */
static int mcc_shared_sample(struct mcc_resource_file *file,
    struct mcc_resource_reference const *ref,struct mcc_resource_item const *definition,
    struct mcc_resource_item const *group,uint32_t *offset)
{
    unsigned char const *sound,*range,*permutation;
    uint32_t ranges,count,at,position;
    if (!ref->sound || !ref->range || !ref->permutation || ref->offset<16 ||
        !ref->bytes || ref->bytes>UINT32_MAX-ref->offset ||
        definition->size<0xA4 || definition->size>MCC_RESOURCE_METADATA_LIMIT) return 0;
    if (file->sound_definition!=definition) {
        uint32_t i,cursor;
        unsigned char *data=malloc(definition->size);
        if (!data) return 0;
        if (fseek(file->stream,(long)definition->offset,SEEK_SET) ||
            fread(data,1,definition->size,file->stream)!=definition->size) {free(data);return 0;}
        /* As in ce_relocate_sound, discard builder pointers. Reconstruct
         * each permutation block once in this private scratch copy. */
        ranges=mcc_resource_word(data+0x98);
        if (ranges>(definition->size-0xA4)/0x48) {free(data);return 0;}
        cursor=0xA4+ranges*0x48;
        for (i=0;i<ranges;i++) {
            unsigned char *block=data+0xA4+i*0x48;
            count=mcc_resource_word(block+0x3C);
            if (count>(definition->size-cursor)/0x7C) {free(data);return 0;}
            memcpy(block+0x40,&cursor,sizeof(cursor));
            cursor+=count*0x7C;
        }
        free(file->sound_data);file->sound_data=data;file->sound_definition=definition;
    }
    sound=file->sound_data;
    ranges=mcc_resource_word(sound+0x98);
    if (ref->first>=ranges || ranges!=mcc_resource_word(ref->sound+0x98) ||
        memcmp(sound+6,ref->sound+6,2) || memcmp(sound+0x6C,ref->sound+0x6C,4)) return 0;
    range=sound+0xA4+ref->first*0x48;
    count=mcc_resource_word(range+0x3C);
    if (ref->second>=count || count!=mcc_resource_word(ref->range+0x3C) ||
        memcmp(range,ref->range,32)) return 0;
    memcpy(&at,range+0x40,sizeof(at));
    permutation=sound+at+ref->second*0x7C;
    position=mcc_resource_word(permutation+0x48);
    if (memcmp(permutation,ref->permutation,32) || memcmp(permutation+0x28,ref->permutation+0x28,4) ||
        !(mcc_resource_word(permutation+0x44)&1) || mcc_resource_word(permutation+0x40)!=ref->bytes ||
        position<group->offset || position-group->offset>group->size ||
        ref->bytes>group->size-(position-group->offset)) return 0;
    *offset=position;
    return 1;
}

/* Resolve both at admission and during audio preparation, only in a selected,
 * fingerprinted shared bank. Package companions retain their original rules. */
static int mcc_sound_offset(struct mcc_resource_file *file,struct mcc_resource_reference const *ref,
    char const *name,char const *group_name,uint32_t *offset)
{
    struct mcc_resource_item const *member,*group,*definition;
    *offset=ref->offset;
    if (!file->shared_sound_bank) return 1;
    if (!mcc_resource_unique(file,name,&member)) return 0;
    if (member) return 1;
    if (!mcc_resource_unique(file,group_name,&group)) return 0;
    if (!group) return 1;
    if (!mcc_resource_unique(file,ref->tag_name,&definition)) return 0;
    if (!definition || mcc_shared_sample(file,ref,definition,group,offset)) return 1;
    error(_error_silent,"mcc resources: %s rejected grouped sound '%s', range %lu, permutation %lu (%lu bytes)",
        file->path,ref->tag_name,(unsigned long)ref->first,(unsigned long)ref->second,(unsigned long)ref->bytes);
    return 0;
}

static int mcc_sound_names(struct mcc_resource_reference const *ref,char name[288],char group[288])
{
    if (!ref || ref->type!=2 || !ref->tag_name || strlen(ref->tag_name)>255) return 0;
    snprintf(name,288,"%s__%lu__%lu",ref->tag_name,(unsigned long)ref->first,(unsigned long)ref->second);
    snprintf(group,288,"%s__permutations",ref->tag_name);
    return 1;
}

/* Probe and decode a given sound through the same member selection. Only
 * banks which supplied a reference are kept and included in the identity. */
static int mcc_read_reference(struct mcc_resource_file *file,struct mcc_resource_file *shared,
    struct mcc_resource_reference const *ref,void *out)
{
    char name[288],group[288];
    uint32_t offset=ref->offset;
    unsigned set;
    if (ref->type==1) {
        if (strlen(ref->tag_name)>255) return 0;
        snprintf(name,sizeof(name),"%s_%lu",ref->tag_name,(unsigned long)ref->first);
        snprintf(group,sizeof(group),"%s__pixels",ref->tag_name);
    } else if (!mcc_sound_names(ref,name,group) ||
        !mcc_sound_offset(file,ref,name,group,&offset)) return 0;
    if (mcc_resource_read(file,name,offset,ref->bytes,out,group)) return 1;
    if (shared && file->package_owned) {
        struct mcc_resource_item const *item;
        /* Inheritance fills omissions, not conflicting local definitions. */
        if (!mcc_resource_unique(file,name,&item) || item ||
            !mcc_resource_unique(file,group,&item) || item) return 0;
    }
    for (set=0;shared && set<2;set++) {
        struct mcc_resource_file *base=&shared[set];
        if (!base->stream) continue;
        if (ref->type==2 && !mcc_sound_offset(base,ref,name,group,&offset)) continue;
        if (mcc_resource_read_from(base,name,offset,ref->bytes,out,group,1)) {
            if (!out) base->inherited=1;
            return 1;
        }
    }
    return 0;
}

int mcc_resources_read_sound(struct mcc_runtime *runtime,struct mcc_resource_reference const *ref,void *out)
{
    struct mcc_resource_file *file;
    struct mcc_resources *resources;
    if (!out || !ref || ref->type!=2) return 0;
    file=mcc_resource_get(runtime,2);
    if (!file) return 0;
    resources=runtime->resources;
    return mcc_read_reference(file,resources->shared[1],ref,out);
}

struct mcc_resource_probe {struct mcc_resource_file *file;unsigned type;struct mcc_resource_file *shared;};
static int mcc_resource_check(void *context,struct mcc_resource_reference const *ref)
{
    struct mcc_resource_probe *probe=context;
    return ref->type!=probe->type || mcc_read_reference(probe->file,probe->shared,ref,NULL);
}

static int mcc_resource_equal(FILE *a,FILE *b)
{
    unsigned char left[16384],right[16384];
    size_t n,m;
    if (fseek(a,0,SEEK_SET) || fseek(b,0,SEEK_SET)) return 0;
    do {
        n=fread(left,1,sizeof(left),a);m=fread(right,1,sizeof(right),b);
        mcc_loading_pulse();
        if (n!=m || memcmp(left,right,n)) return 0;
    } while (n);
    return !ferror(a) && !ferror(b);
}

int mcc_resources_select_paths(struct mcc_runtime *runtime,void *raw,char const paths[2][128])
{
    struct mcc_resources *resources;
    unsigned type;
    if (!runtime || runtime->resources) return 0;
    if (!runtime->report.external_bitmap_count && !runtime->report.external_sound_count) return 1;
    resources=calloc(1,sizeof(*resources));
    if (!resources) {
        snprintf(runtime->failure,sizeof(runtime->failure),"Not enough memory to check the required MCC resources.");
        return 0;
    }
    runtime->resources=resources;
    for (type=1;type<=2;type++) {
        struct mcc_resource_file *selected=&resources->files[type-1];
        struct mcc_resource_probe probe;
        int status,set;
        if (!(type==1 ? runtime->report.external_bitmap_count : runtime->report.external_sound_count)) continue;
        probe.type=type;probe.file=selected;probe.shared=NULL;
        /* Explicit package and legacy root files are authoritative. */
        status=mcc_resource_open(selected,type,runtime->level_name,paths ? paths[type-1] : NULL,
            runtime->failure,sizeof(runtime->failure));
        if (!status || (paths && status<0)) return 0;
        if (status==1) {
            /* port: a Workshop item's own file, with the rest of its references
             * in MCC's shared sets ("InheritSharedFiles": "FromMCC": Aerial's
             * h1_spillway's flag base is the singleplayer set's) */
            if (!mcc_cache_visit_resources(raw,&runtime->report,mcc_resource_check,&probe)) {
                struct mcc_resource_file *shared=resources->shared[type-1];
                int folder;
                /* A pinned shared bank cannot complete itself via the unchecked
                 * supplemental offset path after failing metadata validation. */
                if (selected->shared_sound_bank) {
                    snprintf(runtime->failure,sizeof(runtime->failure),
                        "Shared sounds.map does not match this level. Install its matching sound bank.");
                    return 0;
                }
                for (set=0;set<2;set++) for (folder=0;folder<2 && !shared[set].stream;folder++) {
                    char path[128];
                    if (!(folder ? mcc_package_base_resource_path(type,set+1,path) :
                        mcc_package_alternate_shared_path(type,set+1,path))) return 0;
                    if (mcc_resource_open(&shared[set],type,runtime->level_name,path,NULL,0)!=1) mcc_resource_close(&shared[set]);
                    else if (type==2) shared[set].shared_sound_bank=1;
                }
                probe.shared=shared;
                if ((shared[0].stream || shared[1].stream) &&
                    mcc_cache_visit_resources(raw,&runtime->report,mcc_resource_check,&probe)) {
                    for (set=0;set<2;set++) if (!shared[set].inherited) mcc_resource_close(&shared[set]);
                    error(_error_silent,"mcc resources: %s completed by MCC's shared %s%s%s (required by %s)",selected->path,
                        shared[0].stream ? shared[0].path : "",shared[0].stream && shared[1].stream ? " and " : "",
                        shared[1].stream ? shared[1].path : "",runtime->level_name);
                } else {
                    steam_workshop_require_shared(type);
                    mcc_resource_close(&shared[0]);mcc_resource_close(&shared[1]);
                    error(_error_silent,"mcc resources: %s does not satisfy every external reference in %s",selected->path,runtime->level_name);
                    snprintf(runtime->failure,sizeof(runtime->failure),
                        "%s does not match. Install the matching MCC package resource.",type==1 ? "bitmaps.map" : "sounds.map");
                    return 0;
                }
            }
        } else for (set=1;set<MCC_PACKAGE_BASE_SETS;set++) {
            struct mcc_resource_file candidate;
            char path[128];
            memset(&candidate,0,sizeof(candidate));
            if (!mcc_package_base_resource_path(type,(unsigned)set,path)) return 0;
            status=mcc_resource_open(&candidate,type,runtime->level_name,path,runtime->failure,sizeof(runtime->failure));
            if (!status) return 0;
            if (status<0) continue;
            probe.file=&candidate;
            if (mcc_cache_visit_resources(raw,&runtime->report,mcc_resource_check,&probe)) {
                if (selected->stream && !mcc_resource_equal(selected->stream,candidate.stream)) {
                    error(_error_silent,"mcc resources: ambiguous shared %s for %s; put the intended file beside the level",
                        type==1 ? "bitmaps.map" : "sounds.map",runtime->level_name);
                    snprintf(runtime->failure,sizeof(runtime->failure),
                        "Shared %s is ambiguous. Put the intended file beside the level.",
                        type==1 ? "bitmaps.map" : "sounds.map");
                    mcc_resource_close(&candidate);return 0;
                }
                if (!selected->stream) {*selected=candidate;memset(&candidate,0,sizeof(candidate));}
            }
            mcc_resource_close(&candidate);
        }
        if (!selected->stream) {
            steam_workshop_require_shared(type);
            error(_error_silent,"mcc resources: no complete matching %s for %s; check the package and MCC shared folders",
                type==1 ? "bitmaps.map" : "sounds.map",runtime->level_name);
            snprintf(runtime->failure,sizeof(runtime->failure),
                "No matching %s. Install its MCC package resources beside the level.",
                type==1 ? "bitmaps.map" : "sounds.map");
            return 0;
        }
        error(_error_silent,"mcc resources: using %s (required by %s)",selected->path,runtime->level_name);
    }
    return 1;
}

int mcc_resources_select(struct mcc_runtime *runtime,void *raw)
{
    return mcc_resources_select_paths(runtime,raw,NULL);
}

void mcc_resources_dispose(struct mcc_runtime *runtime)
{
    struct mcc_resources *resources=runtime->resources;
    if (!resources) return;
    mcc_resource_close(&resources->files[0]);mcc_resource_close(&resources->files[1]);
    mcc_resource_close(&resources->shared[0][0]);mcc_resource_close(&resources->shared[0][1]);
    mcc_resource_close(&resources->shared[1][0]);mcc_resource_close(&resources->shared[1][1]);
    free(resources);runtime->resources=NULL;
}

/* Content v1 keeps map=0 and primary bitmap/sound=1/2 byte-identical.
 * Append only used inherited files: singleplayer 3/4, multiplayer 5/6.
 * Paths stay local. Both lobby and gameplay stream this same sequence. */
static struct mcc_resource_file *mcc_identity_resource(struct mcc_runtime *runtime,unsigned frame)
{
    struct mcc_resources *resources=runtime->resources;
    if (frame<=2) return mcc_resource_get(runtime,frame);
    return &resources->shared[(frame-3)%2][(frame-3)/2];
}

static unsigned mcc_next_resource(struct mcc_runtime *runtime,unsigned mask,unsigned frame)
{
    while (++frame<=6) {
        if (!(mask&(1u<<((frame-1)%2)))) continue;
        if (frame<=2 || (runtime->resources && mcc_identity_resource(runtime,frame)->inherited)) return frame;
    }
    return 0;
}

int mcc_resources_checksum(struct mcc_runtime *runtime,unsigned resources,uint32_t *checksum)
{
    unsigned char buffer[32768],marker;
    uint32_t crc;
    unsigned type;
    size_t bytes;
    FILE *file;
    struct mcc_resource_file *selected;
    if (!runtime || !checksum || (resources&~3u)) return 0;
    /* zlib chains finalized CRC values; framing and the published value stay
     * identical to the former complemented accumulator. */
    crc=runtime->report.identity.checksum;
    /* Self-contained maps neither open nor fingerprint unrelated resources. */
    if (!resources) { *checksum=runtime->report.identity.checksum ? runtime->report.identity.checksum : 1;return 1; }
    for (type=0;(type=mcc_next_resource(runtime,resources,type))!=0;) {
        selected=mcc_identity_resource(runtime,type);
        if (!selected) return 0;
        file=selected->stream;
        if (fseek(file,0,SEEK_SET)) return 0;
        /* Fingerprint the selected contents, not their installation location. */
        marker=(unsigned char)type;
        crc=(uint32_t)crc32(crc,&marker,1);
        while ((bytes=fread(buffer,1,sizeof(buffer),file))!=0) {
            crc=(uint32_t)crc32(crc,buffer,(uInt)bytes);
            mcc_loading_pulse();
        }
        if (ferror(file)) return 0;
        marker=0xff;
        crc=(uint32_t)crc32(crc,&marker,1);
    }
    *checksum=crc;
    if (!*checksum) *checksum=1; /* Zero means no comparison in native admission. */
    return 1;
}

/* Reuse the Win64 catalog reader's streaming provider for both incremental
 * and synchronous identity checks. The portable implementation remains the
 * fallback at initialization only. Never resume a partial digest on error. */
struct mcc_content_hash {
    struct mcc_sha256 portable;
#if defined(_WIN64) && defined(HALO_GAME_BROWSER)
    void *provider, *native;
#endif
};

#if defined(_WIN64) && defined(HALO_GAME_BROWSER)
extern void *posix_mcc_hash_begin(void **provider);
extern int posix_mcc_hash_add(void *hash, unsigned char *bytes, int length);
extern int posix_mcc_hash_end(void *provider, void *hash, unsigned char *digest);
#endif

static int mcc_content_add(struct mcc_content_hash *hash,unsigned char *data,int bytes)
{
#if defined(_WIN64) && defined(HALO_GAME_BROWSER)
    if (hash->native) return posix_mcc_hash_add(hash->native,data,bytes);
#endif
    mcc_sha256_add(&hash->portable,data,bytes);
    return 1;
}

static void mcc_hash_begin_raw(struct mcc_content_hash *hash)
{
#if defined(_WIN64) && defined(HALO_GAME_BROWSER)
    hash->provider=NULL;
    hash->native=posix_mcc_hash_begin(&hash->provider);
    if (!hash->native)
#endif
        mcc_sha256_begin(&hash->portable);
}

static int mcc_content_begin(struct mcc_content_hash *hash)
{
    unsigned char prefix[]="GulchCE MCC content v1";
    mcc_hash_begin_raw(hash);
    return mcc_content_add(hash,prefix,sizeof(prefix)-1);
}

static int mcc_content_finish(struct mcc_content_hash *hash,unsigned char digest[32])
{
#if defined(_WIN64) && defined(HALO_GAME_BROWSER)
    if (hash->native) {
        void *native=hash->native;
        hash->native=NULL;
        return posix_mcc_hash_end(hash->provider,native,digest);
    }
#endif
    mcc_sha256_end(&hash->portable,digest);
    return 1;
}

static void mcc_content_cancel(struct mcc_content_hash *hash)
{
#if defined(_WIN64) && defined(HALO_GAME_BROWSER)
    unsigned char discard[32];
    if (hash->native) mcc_content_finish(hash,discard);
#else
    (void)hash;
#endif
}

/* Length/type framing keeps file boundaries distinct without including paths. */
static int mcc_fingerprint_file_header(struct mcc_content_hash *hash, unsigned type, uint64_t size)
{
    unsigned char header[9];
    unsigned i;
    header[0]=(unsigned char)type;
    for (i=0;i<8;i++) header[i+1]=(unsigned char)(size>>(i*8));
    return mcc_content_add(hash,header,sizeof(header));
}

int mcc_resources_fingerprint(struct mcc_runtime *runtime,unsigned char digest[32])
{
    struct mcc_content_hash hash;
    unsigned char buffer[32768];
    uint32_t offset,bytes;
    unsigned type;
    struct mcc_resource_file *resource;
    long size;
    if (!runtime || !runtime->source.read || runtime->source.size>0x7fffffffu) return 0;
    struct mcc_content_hash film;
    unsigned mask=(runtime->report.external_bitmap_count ? 1u : 0u)|(runtime->report.external_sound_count ? 2u : 0u);
    int recording=runtime->want_recording_hash;
    runtime->recording_hash_ready=0;
    if (recording) mcc_hash_begin_raw(&film);
    if (!mcc_content_begin(&hash)) goto failed;
    if (!mcc_fingerprint_file_header(&hash,0,runtime->source.size)) goto failed;
    for (offset=0;offset<runtime->source.size;offset+=bytes) {
        bytes=(uint32_t)(runtime->source.size-offset);
        if (bytes>sizeof(buffer)) bytes=sizeof(buffer);
        if (!runtime->source.read(runtime->source.context,offset,bytes,buffer)) goto failed;
        /* Reuse this read without changing network admission or including
           external banks in the recording. On failure the writer rehashes. */
        if (recording && !mcc_content_add(&film,buffer,(int)bytes)) {
            mcc_content_cancel(&film);
            recording=0;
        }
        if (!mcc_content_add(&hash,buffer,(int)bytes)) goto failed;
        mcc_loading_pulse();
    }
    for (type=0;(type=mcc_next_resource(runtime,mask,type))!=0;) {
        resource=mcc_identity_resource(runtime,type);
        if (!resource || fseek(resource->stream,0,SEEK_END) ||
            (size=ftell(resource->stream))<0 || fseek(resource->stream,0,SEEK_SET)) goto failed;
        if (!mcc_fingerprint_file_header(&hash,type,(uint32_t)size)) goto failed;
        for (offset=0;offset<(uint32_t)size;offset+=bytes) {
            bytes=(uint32_t)size-offset;
            if (bytes>sizeof(buffer)) bytes=sizeof(buffer);
            if (fread(buffer,1,bytes,resource->stream)!=bytes) goto failed;
            if (!mcc_content_add(&hash,buffer,(int)bytes)) goto failed;
            mcc_loading_pulse();
        }
    }
    if (!mcc_content_finish(&hash,digest)) goto failed;
    if (recording) runtime->recording_hash_ready=mcc_content_finish(&film,runtime->recording_hash);
    return 1;
failed:
    if (recording) mcc_content_cancel(&film);
    mcc_content_cancel(&hash);
    return 0;
}

static int mcc_resources_candidates(struct mcc_runtime *runtime,void *raw,
    struct mcc_resource_candidates *choices);

static int mcc_resources_inspect(char const *name,struct mcc_cache_source const *source,
    uint32_t *checksum,unsigned char *digest,char *reason,size_t reason_size)
{
    struct mcc_runtime runtime;
    unsigned char header[MCC_CACHE_HEADER_BYTES];
    struct mcc_cache_identity identity;
    void *raw=NULL;
    int ok=0;
    enum mcc_cache_status status=MCC_CACHE_READ_FAILED;
    char const *problem="The map could not be inspected. Check that its complete file is accessible.";
    if (reason && reason_size) reason[0]=0;
    memset(&runtime,0,sizeof(runtime));
    if (!source || !source->read || !mcc_package_name(name,runtime.level_name) ||
        !source->read(source->context,0,sizeof(header),header)) goto done;
    status=mcc_cache_identify(header,sizeof(header),source->size,&identity);
    problem=mcc_status_explanation(status);
    if (status!=MCC_CACHE_OK) goto done;
    raw=malloc(identity.tag_data_size);
    problem=mcc_status_explanation(MCC_CACHE_NO_MEMORY);
    if (!raw) goto done;
    runtime.source=*source;
    status=mcc_cache_load(source,raw,identity.tag_data_size,&runtime.report);
    problem=mcc_status_explanation(status);
    if (status!=MCC_CACHE_OK || !mcc_cache_runtime_bsps_checked(&runtime)) goto done;
    ok=mcc_resources_select(&runtime,raw);
    problem="The required MCC resources could not be checked. See debug.txt for the failing check.";
    if (ok && digest) ok=mcc_resources_fingerprint(&runtime,digest);
    if (ok && checksum) ok=mcc_resources_checksum(&runtime,
        (runtime.report.external_bitmap_count ? 1u : 0u)|(runtime.report.external_sound_count ? 2u : 0u),checksum);
done:
    if (!ok && reason && reason_size) snprintf(reason,reason_size,"%s",runtime.failure[0] ? runtime.failure : problem);
    mcc_resources_dispose(&runtime);free(raw);
    return ok;
}

int mcc_resources_probe_explain(char const *name,struct mcc_cache_source const *source,
    uint32_t *checksum,char *reason,size_t size)
{
    return mcc_resources_inspect(name,source,checksum,NULL,reason,size);
}

/* chester (GulchCE): the host's SHA-256 decides between this machine's base
resource sets. Every distinct usable combination is fingerprinted, the
loader's own order first; paths gets the one that matches. 1 for a match,
0 for none, -1 when the map or a resource can't be read (reason says why). */
int mcc_resources_fingerprint_match(char const *name,struct mcc_cache_source const *source,
    unsigned char const expected[32],char paths[2][128],char *reason,size_t reason_size)
{
    struct mcc_runtime runtime;
    struct mcc_resource_candidates choices={0};
    unsigned char header[MCC_CACHE_HEADER_BYTES],actual[32];
    struct mcc_cache_identity identity;
    void *raw=NULL;
    unsigned index,combinations;
    int result=-1;
    enum mcc_cache_status status=MCC_CACHE_READ_FAILED;
    if (reason && reason_size) reason[0]=0;
    memset(&runtime,0,sizeof(runtime));
    if (!source || !source->read || !mcc_package_name(name,runtime.level_name) ||
        !source->read(source->context,0,sizeof(header),header)) goto done;
    status=mcc_cache_identify(header,sizeof(header),source->size,&identity);
    if (status!=MCC_CACHE_OK) goto done;
    raw=malloc(identity.tag_data_size);
    status=MCC_CACHE_NO_MEMORY;
    if (!raw) goto done;
    runtime.source=*source;
    status=mcc_cache_load(source,raw,identity.tag_data_size,&runtime.report);
    if (status!=MCC_CACHE_OK || !mcc_resources_candidates(&runtime,raw,&choices)) goto done;
    combinations=choices.count[0]*choices.count[1];
    result=0;
    for (index=0;index<combinations;index++) {
        char selection[2][128];
        int ok;
        strcpy(selection[0],choices.paths[0][index%choices.count[0]]);
        strcpy(selection[1],choices.paths[1][index/choices.count[0]]);
        mcc_resources_dispose(&runtime);
        runtime.failure[0]=0;
        ok=mcc_resources_select_paths(&runtime,raw,(char const (*)[128])selection) &&
            mcc_resources_fingerprint(&runtime,actual);
        if (ok && !memcmp(actual,expected,32)) {
            if (combinations>1) error(_error_silent,"mcc resources: %s matched the host with %s and %s",
                runtime.level_name,selection[0][0] ? selection[0] : "(no bitmaps)",
                selection[1][0] ? selection[1] : "(no sounds)");
            if (paths) memcpy(paths,selection,sizeof(selection));
            result=1;
            break;
        }
    }
done:
    if (result<0 && reason && reason_size) snprintf(reason,reason_size,"%s",
        runtime.failure[0] ? runtime.failure : mcc_status_explanation(status));
    mcc_resources_dispose(&runtime);free(raw);
    return result;
}


#include "../../../linux/game/mcc_resource_check.inl"
#endif /* HALO_MCC */
