#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mcc_package.h"
#include "mcc_validation.h"
#include "mcc_resources.h"
#include "mcc_runtime.h"
#include "mcc_sha256.h"
int denied;
static int fingerprints;
static void counted_sha256_end(struct mcc_sha256 *hash,unsigned char digest[32]) {
    fingerprints++;mcc_sha256_end(hash,digest);
}
#define mcc_sha256_end counted_sha256_end
static struct mcc_precache_snapshot stamps;
static int unused,both,reads,stamp_reads,change_at;
static int sample_count, inherited;
static unsigned char sound_tag[0xA4+2*0x48+3*0x7C];
static void sound_ref(struct mcc_resource_reference *ref,unsigned index)
{
    memset(ref,0,sizeof(*ref));
    ref->type=2;ref->tag_name="sound\\test";ref->first=index==2;ref->second=index%2;
    if(inherited) {ref->offset=16+4*index;ref->bytes=4;return;}
    ref->sound=sound_tag;ref->range=sound_tag+0xA4+ref->first*0x48;
    ref->permutation=sound_tag+0xA4+2*0x48+index*0x7C;
    memcpy(&ref->offset,ref->permutation+0x48,4);
    memcpy(&ref->bytes,ref->permutation+0x40,4);
}
static int bad_bsp_budget;
int mcc_cache_runtime_bsps_checked(struct mcc_runtime *runtime)
{
    if (!bad_bsp_budget) return 1;
    snprintf(runtime->failure, sizeof(runtime->failure), "fixture BSP budget refused");
    return 0;
}
static size_t counted_read(void *p,size_t n,size_t count,FILE *f) {reads++;return fread(p,n,count,f);}
#define fread counted_read
unsigned long system_milliseconds(void) {return 0;}
void mcc_loading_pulse(void) {}
static int read_map(void *p,uint32_t at,uint32_t bytes,void *out) {
    return !fseek(p,(long)at,SEEK_SET) && fread(out,1,bytes,p)==bytes;
}
int mcc_precache_snapshot(char const *name,struct mcc_precache_snapshot *out) {
    (void)name;if(++stamp_reads==change_at)stamps.files[0].written_low++;
    *out=stamps;return 1;
}
enum mcc_cache_status mcc_cache_identify(void const *p,size_t n,uint64_t size,struct mcc_cache_identity *out) {
    (void)p;(void)n;memset(out,0,sizeof(*out));out->file_length=(uint32_t)size;out->tag_data_size=16;return MCC_CACHE_OK;
}
enum mcc_cache_status mcc_cache_load(struct mcc_cache_source const *s,void *p,size_t n,struct mcc_cache_report *out) {
    (void)s;(void)p;(void)n;memset(out,0,sizeof(*out));out->external_sound_count=sample_count ? sample_count : !unused;out->external_bitmap_count=both;return MCC_CACHE_OK;
}
static int visits;
int mcc_cache_visit_resources(void *raw,struct mcc_cache_report const *r,
    int (*visit)(void *,struct mcc_resource_reference const *),void *p) {
    struct mcc_resource_reference ref;
    visits++;
    if(sample_count) {
        int i;
        for(i=0;i<sample_count;i++) {sound_ref(&ref,i);if(!visit(p,&ref))return 0;}
        return 1;
    }
    (void)raw;(void)r;memset(&ref,0,sizeof(ref));ref.type=2;ref.tag_name="sound\\test";ref.offset=16;ref.bytes=4;
    if(!visit(p,&ref))return 0;
    ref.type=1;return !both || visit(p,&ref);
}
char const *mcc_status_explanation(enum mcc_cache_status s) {(void)s;return "fixture read failure";}
char const *mcc_cache_status_string(enum mcc_cache_status s) {(void)s;return "fixture read failure";}
static unsigned shared_needed;
void steam_workshop_require_shared(unsigned type) {
    assert(type==1 || type==2);
    shared_needed |= 1u << type;
}
/* RESOURCES */
static FILE *mcc_open_explain(char const *name,struct mcc_cache_source *source,
    struct mcc_cache_identity *identity,char *reason,size_t size) {
    char path[128];FILE *f;unsigned i;
    (void)identity;(void)reason;(void)size;
    assert(mcc_package_map_path(name,path));
    for(i=3;path[i];i++)if(path[i]=='\\')path[i]='/';
    f=fopen(path+3,"rb");
    source->context=f;source->read=read_map;source->size=2048;return f;
}
#include "mcc_validation.inl"
/* PLANNER */
static void write_bytes(char const *path,char const *bytes) {
    FILE *f=fopen(path,"wb");assert(f);assert(fwrite(bytes,1,strlen(bytes),f)==strlen(bytes));assert(!fclose(f));
}
int main(int argc,char **argv) {
    char const *name="mcc_maps/p/a";char paths[2][128],reason[320];
    unsigned char digest[32],actual[32];unsigned mask;uint32_t checksum;
    struct mcc_cache_source source;struct mcc_cache_identity identity;
    struct mcc_resource_check *check;struct mcc_validation_check *job;struct mcc_validation_proof proof;
    struct mcc_runtime runtime;FILE *f;int status,i,before,mismatch,owned,all;
    struct mcc_resource_candidates candidates;
    assert(argc==2);
    inherited=!strncmp(argv[1],"inherit-",8);
    if(inherited || !strncmp(argv[1],"group-",6)) {
        int shared=!strcmp(argv[1],"group-valid"),pinned;
        char const *expected=!strcmp(argv[1],"inherit-changed") ? "one!new!" : "one!two!tri!";
        char const *bank=!strcmp(argv[1],"group-legacy") ? "mcc_maps/sounds.map" :
            !strcmp(argv[1],"group-companion") ? "mcc_maps/p/sounds.map" : NULL;
        int valid=shared || bank!=NULL;
        if(inherited) {
            bank="mcc_maps/p/sounds.map";
            valid=strcmp(argv[1],"inherit-reject")!=0;
        }
        if(!bank)bank="mcc_maps/_shared/multiplayer/sounds.map";
        sample_count=inherited ? 2 : 3;
        f=mcc_open_explain(name,&source,&identity,reason,sizeof(reason));assert(f);
        if(!inherited)assert(read_map(f,0,sizeof(sound_tag),sound_tag));
        memset(&candidates,0,sizeof(candidates));
        check=mcc_resources_check_begin_candidate(name,&source,&candidates,reason,sizeof(reason));
        assert((check!=NULL)==valid);
        memset(paths,0,sizeof(paths));
        strcpy(paths[1],bank);
        if(valid) {
            do {status=mcc_resources_check_step(check,&checksum,digest);} while(!status);
            assert(status==1 && mcc_resources_check_paths(check,paths));
            assert(!strcmp(paths[1],bank));
            mcc_resources_check_end(check);
        }
        /* Test both ordinary discovery and a path already pinned by a lobby.
         * Retrying a bad primary as a supplemental bank must not admit it. */
        for(pinned=0;pinned<=1;pinned++) {
            memset(&runtime,0,sizeof(runtime));strcpy(runtime.level_name,name);
            runtime.report.external_sound_count=sample_count;runtime.source=source;
            assert(mcc_resources_select_paths(&runtime,NULL,pinned ? paths : NULL)==valid);
            if(valid) {
                struct mcc_resource_reference ref;
                unsigned char data[4];
                uint32_t sync_crc;
                assert(mcc_resources_checksum(&runtime,2,&sync_crc) && sync_crc==checksum);
                assert(mcc_resources_fingerprint(&runtime,actual) && !memcmp(actual,digest,32));
                for(i=0;i<sample_count;i++) {
                    sound_ref(&ref,i);
                    assert(mcc_resources_read_sound(&runtime,&ref,data));
                    assert(!memcmp(data,expected+4*i,4));
                }
                if(shared) {
                    sound_ref(&ref,0);
                    ref.permutation+=0x7C;
                    assert(!mcc_resources_read_sound(&runtime,&ref,data));
                }
            }
            mcc_resources_dispose(&runtime);
        }
        if(inherited && valid) {
            printf("%08lx ",(unsigned long)checksum);
            for(i=0;i<32;i++)printf("%02x",digest[i]);
            puts("");
        }
        fclose(f);
        return 0;
    }
    if (!strcmp(argv[1],"indexed")) {
        struct mcc_resource_file file={0};
        unsigned char data[4];
        assert(mcc_resource_open(&file,1,name,"bank.map",NULL,0)==1);
        assert(file.by_name);
        file.package_owned=1;
        for (i=0;i<2;i++) {
            assert(mcc_resource_read_from(&file,"z",24,4,data,NULL,0) && !memcmp(data,"zzzz",4));
            assert(mcc_resource_read_from(&file,"a",16,4,data,NULL,0) && !memcmp(data,"aaaa",4));
            assert(mcc_resource_read_from(&file,"missing",21,2,data,"a",0) && !memcmp(data,"aa",2));
            assert(!mcc_resource_read_from(&file,"duplicate",24,4,data,"z",0));
            assert(!mcc_resource_read_from(&file,"missing",28,4,data,"duplicate",0));
            assert(!mcc_resource_read_from(&file,"missing",23,2,data,"a",0));
            assert(mcc_resource_read_from(&file,"missing",28,4,data,NULL,0) && !memcmp(data,"2222",4));
            assert(!mcc_resource_read_from(&file,"missing",28,4,data,NULL,1));
            free(file.by_name);
            file.by_name=NULL;
        }
        mcc_resource_close(&file);
        return 0;
    }
    if(!strcmp(argv[1],"position") || !strcmp(argv[1],"partial_position") ||
        !strcmp(argv[1],"shared_position")) {
        unsigned char data[4];
        int positional=!strcmp(argv[1],"position");
        memset(&runtime,0,sizeof(runtime));
        strcpy(runtime.level_name,name);
        runtime.report.external_sound_count=1;
        assert(mcc_resources_select(&runtime,NULL)==positional);
        assert(shared_needed==(positional ? 0u : 1u<<2));
        if(positional) {
            assert(mcc_resources_read(&runtime,2,"sound\\test__0__0",16,4,data,
                "sound\\test__permutations") && !memcmp(data,"new!",4));
            assert(mcc_resources_read(&runtime,2,"sound\\test__0__0",16,2,data,
                "sound\\test__permutations") && !memcmp(data,"ne",2));
            assert(!mcc_resources_read(&runtime,2,"sound\\test__0__0",17,2,data,
                "sound\\test__permutations"));
        }
        mcc_resources_dispose(&runtime);
        return 0;
    }
    if(!strcmp(argv[1],"geometry")) {
        f=mcc_open_explain(name,&source,&identity,reason,sizeof(reason));assert(f);
        bad_bsp_budget=1;
        assert(!mcc_resources_probe_explain(name,&source,&checksum,reason,sizeof(reason)));
        assert(!strcmp(reason,"fixture BSP budget refused"));
        assert(!mcc_resources_check_begin(name,&source,reason,sizeof(reason)));
        assert(!strcmp(reason,"fixture BSP budget refused"));
        assert(!fingerprints);
        fclose(f);
        return 0;
    }
    if(!strcmp(argv[1],"cache")) {
        memset(paths,0,sizeof(paths));strcpy(paths[1],"mcc_maps/p/sounds.map");
        write_bytes(paths[1],"base");write_bytes("mcc_maps/sounds.map","base");
        assert(base_resources(name,paths,&mask) && mask==2);before=reads;
        assert(base_resources(name,paths,&mask) && mask==2 && before==reads);
        for(i=0;i<MCC_PRECACHE_FILES;i++) {
            stamps.files[i].written_low++;before=reads;
            assert(base_resources(name,paths,&mask) && mask==2 && reads>before);
        }
        write_bytes(paths[1],"mod!");stamps.files[1].written_low++;
        assert(base_resources(name,paths,&mask) && !mask);
        before=reads;assert(base_resources(name,paths,&mask) && !mask && reads==before);
        stamps.files[0].written_low++;change_at=stamp_reads+2;
        assert(!base_resources(name,paths,&mask));change_at=0;
        assert(base_resources(name,paths,&mask));
        remove(paths[1]);stamps.files[1].written_low++;
        assert(!base_resources(name,paths,&mask));
        assert(!mcc_package_base_resource_path(0,0,paths[0]));
        assert(!mcc_package_base_resource_path(2,MCC_PACKAGE_BASE_SETS,paths[0]));
        return 0;
    }
    owned=!strcmp(argv[1],"owned_mismatch");all=!strcmp(argv[1],"all_mismatch");
    mismatch=strstr(argv[1],"mismatch")!=NULL;
    both=!strcmp(argv[1],"both") || owned || all;
    unused=!strncmp(argv[1],"unused",6);
    memset(&candidates,0,sizeof(candidates));
    candidates.index=unused || owned || !strcmp(argv[1],"denied") ? 0 : all ? 8 : both ? 3 : 1;
    f=mcc_open_explain(name,&source,&identity,reason,sizeof(reason));assert(f);
    check=mcc_resources_check_begin_candidate(name,&source,&candidates,reason,sizeof(reason));assert(check);
    do {status=mcc_resources_check_step(check,&checksum,digest);} while(!status);
    assert(status==1);mcc_resources_check_end(check);fclose(f);
    if(!strcmp(argv[1],"override") || unused) write_bytes("mcc_maps/p/sounds.map","invalid override");
    denied=!strcmp(argv[1],"denied");
    /* A one-byte difference anywhere in the 32-byte SHA must reject admission. */
    for(i=0;i<(!strcmp(argv[1],"mismatch")?32:1);i++) {
        if(mismatch)digest[i]^=1;
        job=mcc_validation_check_begin(name,!strcmp(argv[1],"stage") ? "mcc_staging/p" : NULL);assert(job);mcc_validation_check_expect(job,digest);
        if(!strcmp(argv[1],"changed"))change_at=stamp_reads+2;
        before=0;fingerprints=0;
        do {status=mcc_validation_check_step(job,&proof,reason,sizeof(reason));assert(++before<40);} while(!status);
        mcc_validation_check_end(job);
        if(mismatch || denied || !strcmp(argv[1],"override") || !strcmp(argv[1],"changed")) {
            assert(status==-1);
            if(mismatch) {
                assert(fingerprints==(unused || owned ? 1 : all ? 9 : 2));
                assert(strstr(reason,"SHA-256"));
            }
            if(denied || !strcmp(argv[1],"override")) {
                assert(fingerprints==0 && strstr(reason,"sounds.map") && !strstr(reason,"SHA-256"));
                if(denied) assert(strstr(reason,"Cannot read"));
            }
        }
        else {
            assert(status==1 && !memcmp(proof.digest,digest,32));
            assert(unused || !strcmp(proof.resources[1],"mcc_maps/_shared/multiplayer/sounds.map"));
            assert(mcc_validation_publish(name,&proof));
            assert(mcc_validation_resources(name,paths));
            memset(&runtime,0,sizeof(runtime));strcpy(runtime.level_name,name);
            f=mcc_open_explain(name,&runtime.source,&identity,reason,sizeof(reason));assert(f);
            runtime.report.external_sound_count=!unused;runtime.report.external_bitmap_count=both;
            visits=0;
            assert(mcc_resources_select_paths(&runtime,NULL,paths));
            assert(visits==(!unused)+both);
            assert(mcc_resources_fingerprint(&runtime,actual) && !memcmp(actual,digest,32));
            mcc_resources_dispose(&runtime);fclose(f);
            for(before=0;before<MCC_PRECACHE_FILES;before++) {
                stamps.files[before].written_low++;
                assert(!mcc_validation_resources(name,paths));stamps.files[before].written_low--;
                assert(mcc_validation_publish(name,&proof));
            }
        }
        if(mismatch)digest[i]^=1;
    }
    return 0;
}
