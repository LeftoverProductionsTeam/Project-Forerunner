/* Adapted from OpenCE #900, chestahh b626e9910b (AGPL-3.0). */
#include "harness.h"

#define GAME_STATE_SIZE 65536
#define GAME_STATE_FILE_SIZE GAME_STATE_SIZE
#define HANDLE int
#define INVALID_HANDLE_VALUE (-1)
#define INVALID_SET_FILE_POINTER (-1L)
#define GENERIC_READ 1
#define GENERIC_WRITE 2
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define FILE_BEGIN 0
#define MIN(a,b) ((a)<(b)?(a):(b))
#define match_vassert(file,line,condition,text) ((void)0)
#define game_state_get_persistent_storage_path(path) (strcpy(path,"profile/") != NULL)
#define game_state_header_terminate(header,size) ((void)0)
#define sound_idle() ((void)0)
#define error(...) ((void)0)
#define crc_new(sum) (*(sum)=0)
#define crc_checksum_buffer(sum,buffer,size) ((void)0)
#define game_state_image_accept(image,size) (++accepted && !reject_image)
#define delete_persistent_storage() (++changes)
#define CloseHandle(file) (--handles)
#define SetFilePointer(file,offset,high,origin) (position=(offset))
#define SetEndOfFile(file) (++changes,length=position,1)
#define WriteFile(file,buffer,count,written,overlap) (++changes,*(written)=(count),1)

static unsigned long length, high_word, position;
static int changes, handles, accepted, fail_read, short_read, reject_image, opens;

static HANDLE CreateFileA(const char *path, int access, int share, void *security, int mode, int flags, void *template)
{
	CHECK(!strcmp(path, "profile/savegame.bin"), "wrong save path");
	if (mode != OPEN_EXISTING || access != GENERIC_READ)
		changes++;
	if (mode == OPEN_EXISTING && !length)
		return INVALID_HANDLE_VALUE;
	opens++;
	return ++handles;
}

static unsigned long GetFileSize(HANDLE file, unsigned long *high)
{
	if (high)
		*high = high_word;
	return length;
}

static int ReadFile(HANDLE file, void *buffer, unsigned long count, unsigned long *bytes, void *overlap)
{
	memset(buffer, 0, count);
	*bytes = count - (short_read && count > sizeof(unsigned long));
	return !fail_read;
}

struct game_state_header { unsigned long checksum; short difficulty; };
static struct game_state_header live;
static struct { void *base_address; struct game_state_header *header; boolean saved_game_valid; }
 game_state_globals={&live,&live,TRUE};
static int player_spawn_count=1,recover_saved_games_hack;
static int before,after,saves,resets,published,wrong_level,selected;
#define game_state_header_valid(h,halt) (!wrong_level)
#define game_state_note_event(name) ((void)0)
#define main_get_difficulty() selected
#define game_difficulty_level_set(d) CHECK((d)==selected,"wrong difficulty")
#define game_state_call_before_load_procs() (++before)
#define game_state_call_after_load_procs() (++after)
#define game_state_save() (++saves)
#define main_reset_map() (++resets)
#define game_state_image_validate(p,n) ((p)&&(n)==GAME_STATE_SIZE&&!reject_image)
#define game_state_image_publish(p,n) (++published && before==after+1)
static boolean game_state_restore_checkpoint(void *,long,boolean);
static boolean game_state_read_from_file(void){
 return game_state_restore_checkpoint(&live,GAME_STATE_SIZE,FALSE);
}
#ifdef _WIN32
#define platform_translate_path(src,dst,size) strcpy(dst,src)
#define posix_cache_publish(path,data,n) (++changes,length=(n),1)
#endif
#include "storage.inc"

static void check_read(unsigned long size, unsigned long high, int expected)
{
	unsigned long checksum;
	boolean corrupted;

	length = size;
	high_word = high;
	accepted = 0;
	CHECK(game_state_read_header_from_persistent_storage(&checksum, &checksum, sizeof(checksum),
		GAME_STATE_SIZE, &corrupted) == expected, "unexpected header result for %lu:%lu", high, size);
	CHECK(!corrupted, "an incompatible or inaccessible checkpoint was reported as corrupt");
	game_state_read_from_persistent_storage(NULL, GAME_STATE_SIZE);
	CHECK(!changes && length == size && !handles, "reading changed a save or left it open");
	CHECK(accepted == expected, "unexpected image submission");
}

int main(void)
{
	static byte image[GAME_STATE_SIZE];
	unsigned long checksum=0;

	check_read(GAME_STATE_SIZE-1, 0, FALSE);
	check_read(GAME_STATE_SIZE+1, 0, FALSE);
	check_read(GAME_STATE_SIZE, 1, FALSE);
	check_read(0, 0, FALSE);
	check_read(GAME_STATE_SIZE, 0, TRUE);
	fail_read = TRUE;
	check_read(GAME_STATE_SIZE, 0, FALSE);
	fail_read = FALSE;
	short_read = TRUE;
	check_read(GAME_STATE_SIZE, 0, FALSE);
	short_read = FALSE;
	reject_image = TRUE;
	check_read(GAME_STATE_SIZE, 0, TRUE);
	game_state_try_and_load_from_persistent_storage();
	game_state_save_to_persistent_storage();
	game_state_revert();
	CHECK(resets==1&&!game_state_globals.saved_game_valid&&!changes,"rejected checkpoint overwrote save");
	reject_image=FALSE;
	game_state_save_to_persistent_storage();
	CHECK(!changes,"missing checkpoint wrote a save");
	wrong_level=1;game_state_try_and_load_from_persistent_storage();wrong_level=0;
	selected=1;game_state_try_and_load_from_persistent_storage();selected=0;
	short_read=1;game_state_try_and_load_from_persistent_storage();short_read=0;
	CHECK(!before&&!after&&!published&&!saves&&!handles,"rejected continue ran callbacks");
	opens=0;
	game_state_try_and_load_from_persistent_storage();
	CHECK(opens==1&&!handles&&before==1&&after==1&&published==1&&saves==1,"continue was not atomic");
	game_state_globals.saved_game_valid=TRUE;
	CHECK(game_state_save_to_persistent_storage(),"save result lost");
	CHECK(before==2&&after==2&&published==2&&changes&&!handles,"valid save and quit failed");
	changes=0;
	length = GAME_STATE_SIZE-1;
	game_state_write_to_persistent_storage(image, &checksum, sizeof(checksum), sizeof(image));
	CHECK(changes && length == GAME_STATE_SIZE && !handles, "save did not replace the old file");
	length = 0;
	game_state_create_persistent_storage("profile/");
	CHECK(length == GAME_STATE_SIZE && !handles, "profile did not create a save");
	return 0;
}
