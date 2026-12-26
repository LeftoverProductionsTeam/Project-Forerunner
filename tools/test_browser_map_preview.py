"""Online Games preview selection and source texels, without network or game assets."""
from harness import constant, enum_with, function, read
from test_mcc_progress import run_c


def test_local_picture_identity_and_lazy_cache(tmp_path):
    maps = read("port/linux/game/ui_map_list.c")
    families = read("port/linux/game/map_families.c")
    header = read("port/linux/include/halo_map_families.h")
    table = families.index("} const map_families[")
    parser = "\n".join((
        enum_with(header, "NUMBER_OF_MAP_FAMILIES"),
        f"#define MAP_PACK_ID_LENGTH {constant(header, 'MAP_PACK_ID_LENGTH')}",
        families[families.rindex("static struct", 0, table):families.index("};", table) + 2],
        families[families.index("static char const *const reserved_pack_ids"):families.index("boolean map_pack_id_valid(")],
        function(families, "map_pack_id_valid"),
        function(families, "map_family_parse"),
        families[families.index("static char const *const xbox_map_files"):families.index("short map_family_parse_listed(")],
        function(families, "map_family_parse_listed"),
        function(families, "map_family_suffix"),
        function(families, "map_family_folder"),
        function(maps, "beside_path"),
    ))
    lookup = "\n".join(function(maps, name) for name in (
        "beside_picture_present", "entry_picture", "entries_forget", "ui_map_list_find",
        "ui_map_list_campaign_find", "ui_map_list_preview_clear", "ui_map_list_local_picture",
    ))
    run_c(tmp_path, r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <strings.h>
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
#endif
typedef int boolean;
typedef unsigned char byte;
#define TRUE 1
#define FALSE 0
#define NONE -1
#define HALO_CUSTOM_EDITION 1
#define HALO_GAME_BROWSER 1
#define NUMBEROF(a) (sizeof(a) / sizeof((a)[0]))
#define mcc_level_name(map) (!strncmp(map, "mcc_maps\\", 9))
enum { MAP_NAME_LENGTH = 64, MAP_PATH_LENGTH = 256, MAXIMUM_PICTURE_FILE_SIZE = 0x4000000,
       UI_MAP_LIST_ROW_PICTURE_BASE = 0x4100, UI_MAP_LIST_LEVEL_PICTURE_BASE = 0x6000 };
""" + parser + r"""
struct bitmap_data { int unused; };
static struct bitmap_data bmp, stock;
static struct ui_map_entry {
    char map_name[MAP_NAME_LENGTH], path[MAP_PATH_LENGTH];
    short picture_index, stock_picture_index;
    boolean picture_read;
    struct bitmap_data *picture;
} browser_preview, *browser_selected, ui_map_list[3], ui_campaign_list[1];
static struct { struct bitmap_data *bitmap; } lobby_cards[2];
static int ui_map_list_count_value, ui_campaign_list_count, finds, probes, reads, deletes;
static char last[MAP_PATH_LENGTH + 8];
#define ROW(row) (&ui_map_list[row])
#define stock_picture(index) (&stock)
static void bitmap_delete(struct bitmap_data *p) { assert(p == &bmp); deletes++; }
static int map_family_find(short family, const char *file, char *path, long size) {
    finds++;
    snprintf(path, size, "%s/%s.map", map_family_folder(family), file);
    return strcmp(file, "absent") != 0;
}
static int beside_file_read(const char *path, byte *bytes, long size, unsigned long *file_size) {
    probes++;
    assert(size == 2 && strstr(path, ".bmp"));
    *file_size = 96;
    memcpy(bytes, "BM", 2);
    return strstr(path, "no_image") ? 0 : 2;
}
static struct bitmap_data *beside_picture_read(const char *map) {
    reads++;
    assert(beside_path(map, ".bmp", last, sizeof(last)));
    return strstr(last, "broken") ? NULL : &bmp;
}
""" + lookup + r"""
int main(void) {
    int frame;
    assert(!ui_map_list_local_picture(NULL) && !ui_map_list_local_picture(""));
    assert(!ui_map_list_local_picture("wizard") && !ui_map_list_local_picture("wizard@cex"));
    assert(!ui_map_list_local_picture("mcc_maps\\123\\wizard") && !finds);
    for (frame = 0; frame < 12; frame++) {
        assert(ui_map_list_local_picture("desert_warthog") == &bmp);
        assert(ui_map_list_local_picture("Desert_Warthog@ce") == &bmp);
    }
    assert(finds == 1 && probes == 1 && reads == 1 && !strcmp(last, "maps_ce/desert_warthog.bmp"));
    assert(ui_map_list_local_picture("desert_warthog@md") == &bmp && deletes == 1);
    assert(!strcmp(last, "maps_md/desert_warthog.bmp"));
    assert(ui_map_list_local_picture("wizard@pc") == &bmp && deletes == 2);
    assert(!strcmp(last, "maps_pc/wizard.bmp"));
    for (frame = 0; frame < 12; frame++) assert(!ui_map_list_local_picture("absent"));
    for (frame = 0; frame < 12; frame++) assert(!ui_map_list_local_picture("no_image"));
    for (frame = 0; frame < 12; frame++) assert(!ui_map_list_local_picture("broken"));
    assert(finds == 6 && probes == 5 && reads == 4 && deletes == 3);

    /* Once the list is populated, reuse its decoded entries even after a row change. */
    ui_map_list_preview_clear();
    assert(!browser_selected && !browser_preview.map_name[0]);
    ui_map_list_count_value = 3;
    ui_campaign_list_count = 1;
    strcpy(ui_map_list[0].map_name, "broken@ce");
    strcpy(ui_map_list[0].path, "maps_ce/broken.map");
    ui_map_list[0].picture_index = UI_MAP_LIST_ROW_PICTURE_BASE;
    ui_map_list[0].stock_picture_index = 9;
    strcpy(ui_map_list[1].map_name, "arena@md");
    strcpy(ui_map_list[1].path, "maps_md/arena.map");
    ui_map_list[1].picture_index = UI_MAP_LIST_ROW_PICTURE_BASE + 1;
    strcpy(ui_map_list[2].map_name, "arena@ce");
    ui_map_list[2].picture_index = 9;
    strcpy(ui_campaign_list[0].map_name, "mission@ce");
    strcpy(ui_campaign_list[0].path, "maps_ce/mission.map");
    ui_campaign_list[0].picture_index = 0x4b00;
    for (frame = 0; frame < 12; frame++) {
        assert(!ui_map_list_local_picture("broken"));
        assert(ui_map_list[0].picture_index == 9 && entry_picture(&ui_map_list[0]) == &stock);
        assert(ui_map_list_local_picture("arena@md") == &bmp);
        assert(!ui_map_list_local_picture("arena"));
        assert(ui_map_list_local_picture("mission") == &bmp);
    }
    assert(finds == 6 && probes == 5 && reads == 7 && deletes == 3);
    ui_map_list_preview_clear();
    assert(!browser_selected && !browser_preview.map_name[0] && deletes == 3);
    return 0;
}
""")


def test_selected_map_preview(tmp_path):
    screen = read("port/linux/game/browser_screen.c")
    art = read("port/linux/src/map_art.c")
    functions = "\n".join((
        enum_with(screen, "MAP_PICTURE_WIDTH"),
        enum_with(read("port/linux/include/halo_map_families.h"), "NUMBER_OF_MAP_FAMILIES"),
        f"#define CUSTOM_FILE_LENGTH {constant(art, 'CUSTOM_FILE_LENGTH')}",
        function(art, "map_art_site_path"),
        function(art, "map_art_custom_site_path"),
        function(screen, "mcc_map_item"),
        function(screen, "draw_bitmap_picture"),
        function(screen, "draw_map_preview"),
    ))
    run_c(tmp_path, r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef int boolean;
#define TRUE 1
#define FALSE 0
#define HALO_CUSTOM_EDITION 1
#define NUMBEROF(a) (sizeof(a) / sizeof((a)[0]))
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#define MAP_ART_READY 1
static const struct { const char *file; int on_xbox; } stock_maps[] = {{"wizard", 1}};
static const char *map_picture_order[] = {"wizard"}, *campaign_level_files[] = {"a10"};
#define campaign_level_index(file) (strcmp(file, "a10") ? -1 : 0)
#define mcc_level_name(map) (!strncmp(map, "mcc_maps\\", 9))
struct bitmap_data { short width, height; };
static struct bitmap_data bmp = {256, 256}, native = {256, 128};
typedef struct { short x0, y0, x1, y1; } rectangle2d;
static rectangle2d source, target;
static int covered, local, stock, draws, attempts, workshop, ready;
static const char *expected;
static char requested[64];
static struct bitmap_data *ui_map_list_local_picture(const char *map) {
    assert(!strcmp(map, expected));
    return local ? &bmp : NULL;
}
#define ui_map_list_family_picture(family,file) (stock ? &native : NULL)
#define browser_screen_covered() covered
#define ui_overlay_cutout(...) ((void)0)
#define draw_quad(...) ((void)0)
#define draw_bitmap_in_rect(b,t,s,...) (target = *(t), source = *(s), ++draws)
#define draw_picture(...) (++stock, TRUE)
#define map_art_get(path,...) (++attempts, strcpy(requested, path), ready)
#define workshop_browser_picture_of(id,...) (++workshop, (const unsigned char *)"pixels")
#define draw_art_picture(...) (++draws)
""" + functions + r"""
static int preview(const char *map, short family) {
    expected = map;
    return draw_map_preview(map, family, "wizard");
}
int main(void) {
    local = 1;
    expected = "desert_warthog";
    assert(draw_map_preview(expected, _map_family_custom_edition, expected));
    assert(preview("wizard@ce", _map_family_custom_edition));
    assert(preview("wizard@md", _map_family_halomd));
    assert(preview("wizard@cex", _map_family_pack));
    assert(draws == 4 && !attempts && !stock && !workshop);
    assert(source.x0 == 0 && source.y0 == 0 && source.x1 == 256 && source.y1 == 256);
    assert(target.x1 - target.x0 == MAP_PICTURE_WIDTH && target.y1 - target.y0 == PICTURE_HEIGHT);
    covered = 1;
    assert(preview("wizard@ce", _map_family_custom_edition) && draws == 4);
    covered = local = 0;
    assert(!preview("wizard@cex", _map_family_pack));
    assert(!preview("mcc_maps\\wizard", _map_family_xbox));
    assert(!stock && !attempts);
    assert(preview("mcc_maps\\123\\wizard", _map_family_xbox));
    assert(workshop == 1 && !stock && !strcmp(requested, "maps/mcc/123"));
    assert(!preview("wizard@md", _map_family_halomd));
    assert(!strcmp(requested, "maps/md/wizard"));
    ready = 1;
    assert(preview("wizard@ce", _map_family_custom_edition));
    assert(!strcmp(requested, "maps/ce/wizard"));
    assert(preview("wizard", _map_family_xbox) && stock == 1);
    assert(preview("wizard@ce", _map_family_custom_edition));
    assert(source.x1 == 140 && source.y1 == 116 && attempts == 3);
    return 0;
}
""")


def test_lobby_and_ballot_art_never_cross_slots(tmp_path):
    maps = read("port/linux/game/ui_map_list.c")
    art = read("port/linux/src/map_art.c")
    menu = read("port/linux/game/menu_functions.c")
    header = read("port/linux/include/halo_map_families.h")
    functions = "\n".join((
        enum_with(header, "NUMBER_OF_MAP_FAMILIES"),
        f"#define CUSTOM_FILE_LENGTH {constant(art, 'CUSTOM_FILE_LENGTH')}",
        function(art, "map_art_custom_site_path"),
        function(maps, "lobby_picture"),
        function(maps, "ui_map_list_lobby_card"),
        function(menu, "lobby_map_key"),
    ))
    run_c(tmp_path, r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <wchar.h>
#ifndef _WIN32
#include <strings.h>
#define _stricmp strcasecmp
#endif
typedef int boolean;
enum { MAP_NAME_LENGTH=64, DISPLAY_NAME_LENGTH=48, PICTURE_SHAPE_WIDTH=140, PICTURE_SHAPE_HEIGHT=114,
       PICTURE_TEXTURE_SIZE=4, PICTURE_BITMAP_FORMAT=11, XBOX_UNKNOWN_LEVEL_PICTURE=13,
       UI_MAP_LIST_PICTURE_BASE=0x4000, CE_UNKNOWN_LEVEL=19, LOBBY_ART_BASE=0x3ffe, UI_MAP_LIST_STRING_BASE=0x4000, MAP_ART_READY=2, NONE=-1 };
struct bitmap_data { uint32_t base_address[16]; int hardware_format; };
static struct bitmap_data textures[4];
static int uploads, reads, freed;
static struct { wchar_t label[48]; int serial; struct bitmap_data *bitmap; } lobby_cards[2];
#define HALO_CUSTOM_EDITION 1
#define MAX(a,b) ((a) > (b) ? (a) : (b))
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#define XBOX_POINTER(t,p) (p)
#define bitmap_2d_new(...) (&textures[uploads++])
#define bitmap_rebuild(b) ((b)->hardware_format=1)
#define bitmap_delete(b) (++freed)
#define map_family_parse_listed(name,file,n) mock_family(name,file,n)
#define map_family_from_wire_name(name,file,n) mock_family(name,file,n)
#define mcc_level_name(name) (!strncmp(name,"mcc_maps\\",9))
#define map_art_site_path(...) 0
#define ui_map_list_family_name(kind,file,label,n) ((label)[0] = (file)[0])
#define wide_from_text(label,n,file) ((label)[0] = (file)[0])
static int mock_family(const char *name, char *file, long n);
static int map_art_get_cached(char *path, const unsigned char **pixels, int *w, int *h, int *serial) {
    static const unsigned char rgba[16]={1,2,3,255, 10,20,30,255, 40,50,60,255, 4,5,6,255};
    ++reads;
    if (strstr(path, "missing")) return 0;
    *pixels=rgba; *w=4; *h=1; *serial=strstr(path, "other") ? 2 : 1;
    return MAP_ART_READY;
}
""" + functions + r"""
static int mock_family(const char *name, char *file, long n) {
    if (!strcmp(name,"desert") && file) return _map_family_xbox;
    if (!strcmp(name,"wizard@cex")) return _map_family_pack;
    if (file) snprintf(file,n,"%.*s",(int)strcspn(name,"@"),name);
    return !strcmp(name,"wizard") ? _map_family_xbox : _map_family_custom_edition;
}
int main(void) {
    char key[64];
    short label=NONE, picture=NONE;
    assert(!strcmp(lobby_map_key("desert",key,sizeof(key)), "desert@ce"));
    assert(!strcmp(lobby_map_key("wizard",key,sizeof(key)), "wizard"));
    assert(!strcmp(lobby_map_key("mcc_maps\\wizard",key,sizeof(key)), "mcc_maps\\wizard"));
    ui_map_list_lobby_card("desert@ce",0,&label,&picture);
    assert(label==LOBBY_ART_BASE && picture==label && uploads==1 && !freed);
    assert(lobby_cards[0].bitmap->base_address[0]==0xff0a141e);
    assert(lobby_cards[0].bitmap->base_address[15]==0xff0a141e);
    label=NONE;
    ui_map_list_lobby_card("desert@ce",0,&label,&picture);
    assert(uploads==1 && !freed);
    label=NONE;
    ui_map_list_lobby_card("other@ce",1,&label,&picture);
    assert(label==LOBBY_ART_BASE+1 && label==picture && uploads==2 && !freed);
    assert(lobby_cards[1].label[0]=='o' && lobby_cards[0].label[0]=='d');
    label=NONE;
    ui_map_list_lobby_card("missing@ce",1,&label,&picture);
    assert(picture==13 && lobby_cards[1].label[0]=='m' && reads==4);
    label=42; picture=0x4102;
    ui_map_list_lobby_card("other@ce",1,&label,&picture);
    assert(picture==0x4102 && label==42 && reads==4);
    label=NONE;
    ui_map_list_lobby_card("mcc_maps\\wizard",1,&label,&picture);
    assert(picture==13 && reads==4 && lobby_cards[1].label[0]=='w');
    label=NONE;
    ui_map_list_lobby_card("desert@ce",1,&label,&picture);
    assert(uploads==3 && freed==1 && lobby_cards[0].bitmap==&textures[0]);
    label=0x400c; picture=9;
    ui_map_list_lobby_card("wizard@cex",1,&label,&picture);
    assert(picture==13 && label==0x400c && reads==5);
    label=4; picture=4;
    ui_map_list_lobby_card("wizard@cex",1,&label,&picture);
    assert(picture==4 && label==4 && reads==5);
    return 0;
}
""")


def test_empty_filtered_view_keeps_loaded_catalog_and_previews(tmp_path):
    handlers = read("source/interface/ui_widget_event_handler_functions.c")
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
#include <stdio.h>
enum { NONE=-1 };
static char missing_map_name[64];
static int scans, loaded=1;
#define ui_map_list_count() 0
#define ui_map_list_count_all() loaded
#define ui_map_list_refresh(x) (++scans,loaded=1)
#define ui_map_list_find(name) (strcmp(name,"found@ce") ? NONE : 1)
""" + function(handlers, "ui_map_list_lookup") + r"""
int main(void) {
    for (int i=0;i<90;i++) {
        assert(ui_map_list_lookup("found@ce")==1);
        assert(ui_map_list_lookup("missing@ce")==NONE);
    }
    assert(scans==1);
    loaded=0;
    assert(ui_map_list_lookup("found@ce")==1 && scans==2);
    return 0;
}
""")
    assert "if (!ui_map_list_count_all())" in function(handlers, "ui_widget_port_multiplayer_maps")


def test_generated_thumbnail_uses_whole_texture_only_for_decoded_art(tmp_path):
    maps = read("port/linux/game/ui_map_list.c")
    run_c(tmp_path, r"""
#include <assert.h>
#include <stddef.h>
#define HALO_CUSTOM_EDITION 1
#define HALO_GAME_BROWSER 1
#define NUMBEROF(x) (sizeof(x)/sizeof(x[0]))
typedef int boolean;
enum {NONE=-1, FALSE=0, LOBBY_ART_BASE=0x3ffe, UI_MAP_LIST_STRING_BASE=0x4000,
      UI_MAP_LIST_PICTURE_BASE=0x4000, UI_MAP_LIST_CAMPAIGN_PICTURE_BASE=0x5100,
      UI_MAP_LIST_ROW_PICTURE_BASE=0x4100, UI_MAP_LIST_LEVEL_PICTURE_BASE=0x6000};
struct bitmap_data { int x; };
static struct bitmap_data generated, padded;
struct ui_map_entry { struct bitmap_data *picture; };
static struct ui_map_entry ui_campaign_list[1],ui_map_list[2];
static struct {struct bitmap_data *bitmap;} lobby_cards[2];
static int ui_campaign_list_count=1,ui_map_list_count_value=2,campaign_level_names[10];
static struct {int picture_count;struct bitmap_data pictures[1];} ce_ui;
#define tag_loaded(...) NONE
#define bitmap_group_get_bitmap_from_sequence(...) NULL
#define entry_picture(row) ((row)->picture ? (row)->picture : &padded)
""" + function(maps,"ui_map_list_picture") + r"""
int main(void) {
    int fitted=0;
    ce_ui.picture_count=1;
    ui_campaign_list[0].picture=ui_map_list[0].picture=lobby_cards[1].bitmap=&generated;
    assert(ui_map_list_picture(0x4100,&fitted)==&generated && fitted);
    assert(ui_map_list_picture(0x4101,&fitted)==&padded && !fitted);
    assert(ui_map_list_picture(0x5100,&fitted)==&generated && fitted);
    assert(ui_map_list_picture(0x4000,&fitted)==ce_ui.pictures && !fitted);
    assert(ui_map_list_picture(0x3fff,&fitted)==&generated && fitted);
    assert(!ui_map_list_picture(0x3ffe,&fitted) && !fitted);
    return 0;
}
""")


def test_dedicated_guest_returns_to_vote_capable_lobby(tmp_path):
    tags = read("port/linux/game/menu_tags.c")
    menus = read("port/linux/game/menu_functions.c")
    reset = read("source/networking/network_game_manager.c")
    dispatch = function(read("port/linux/game/network_distributed.c"), "network_distributed_handle_message")
    gates = dispatch[dispatch.index("if (size <"):dispatch.index("layout = distributed_wire_layout();")]
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
typedef int boolean;
typedef unsigned short word;
#define HOST_LOBBY "ui\\shell\\main_menu\\multiplayer_type_select\\connected\\pregame\\connected_pregame_screen"
#define PC_LOBBY "pc\\main_menu\\multiplayer_type_select\\lobby\\lobby_screen"
#define HALO_GAME_BROWSER
#define NUMBEROF(x) (sizeof(x)/sizeof(x[0]))
enum { NONE=-1 };
static struct {int loaded, chupathingy;} menu_tags;
static int client, host, lobby_joined_dedicated, lobby_tag;
#define global_network_game_server_get() host
#define global_network_game_client_get() client
#define tag_loaded(t,n) lobby_tag
struct network_game {struct {int game_objects_loaded;} local_data;};
static int scene,stopped;
#define match_assert(...)
#define main_load_ui_scenario(x) (scene=1)
#define csmemset memset
#define game_connection_set(x) ((void)0)
#define halo_server_mode() host
#define game_time_menu_scene() scene
#define game_time_end() (++stopped)
struct distributed_message_header {word fields[6];};
static int reliable, votes, simulation, playing;
typedef unsigned char byte;
enum { _distributed_message_map_vote=94 };
#define network_connection_last_read_was_unreliable() (!reliable)
#define network_map_vote_handle_message(i,m,n,ok) (votes+=(ok))
#define game_in_progress() playing
""" + function(menus,"pc_menu_dedicated_guest") + function(tags,"pc_menus_screen")
          + function(reset,"network_game_reset_for_next_round") + """
static void receive(long machine_index,word *message,word size) {
    byte type;
""" + gates + r"""
    ++simulation;
}
int main(void) {
    struct network_game game={{1}};
    word message[6]={0,94};
    client=1; menu_tags.loaded=1; menu_tags.chupathingy=1;
    assert(!strcmp(pc_menus_screen(HOST_LOBBY),HOST_LOBBY));
    lobby_joined_dedicated=1;
    assert(!strcmp(pc_menus_screen(HOST_LOBBY),PC_LOBBY));
    lobby_tag=NONE;
    assert(!strcmp(pc_menus_screen(HOST_LOBBY),HOST_LOBBY));
    lobby_tag=0;
    network_game_reset_for_next_round(&game,1);
    assert(scene && !stopped);
    host=1;
    assert(!strcmp(pc_menus_screen(HOST_LOBBY),HOST_LOBBY));
    network_game_reset_for_next_round(&game,0);
    assert(stopped==1);
    host=0;scene=0;menu_tags.loaded=0;
    assert(!strcmp(pc_menus_screen(HOST_LOBBY),HOST_LOBBY));
    network_game_reset_for_next_round(&game,0);
    assert(stopped==2);
    receive(NONE,message,12);
    reliable=1;
    receive(1,message,12);
    receive(NONE,message,11);
    assert(!votes && !simulation);
    receive(NONE,message,12);
    assert(votes==1 && !simulation);
    message[1]=1;
    receive(NONE,message,12);
    assert(votes==1 && !simulation);
    playing=1;
    receive(NONE,message,12);
    assert(simulation==1);
    return 0;
}
""")
