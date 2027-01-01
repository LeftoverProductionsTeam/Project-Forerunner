"""What a map sharing download (map_share.c) keeps of another and leaves behind: the pieces another machine said it
has, a bitmap of the download's file as the offer counted its pieces, forgotten when the download ends and never read
or written beyond; and the files of a download that cannot be played, deleted again (none that was there before)."""

import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, constant, enum_with, function, mutated, port_limits, read, run, structure  # noqa: E402

CASES = ["pending-reply", "revision-change", "restart-forgets", "have-of-another-size", "choose-within", "refuse-within", "finish-playable",
         "finish-unplayable", "finish-refused", "finish-close-error"]

# a fault in map_share.c, the function it is in, and the case that must catch it
NEGATIVE_CONTROLS = {
    "stale-reply": (("game ? (unsigned long)game->map.version : 0", "download->version"),
                    "download_active_current", "pending-reply"),
    "name-only": (("download->version == version && ", ""), "download_keep_current", "revision-change"),
    "kept-across-downloads": (("\t\t\tremote_pieces_forget(connection, file);\n", ""), "download_end",
                              "restart-forgets"),
    "stale-bitmap-written": (("\tif (connection->remote_pieces[index] && connection->remote_piece_count[index] != "
                              "file->piece_count)\n\t\tremote_pieces_forget(connection, index);\n", ""),
                             "frame_have", "have-of-another-size"),
    "bitmap-not-counted": (("\t\tconnection->remote_piece_count[index] = file->piece_count;\n", ""), "frame_have",
                           "have-of-another-size"),
    "read-beyond-bitmap": (("piece < connection->remote_piece_count[index] &&", ""), "remote_piece_had",
                           "choose-within"),
    "state-not-counted": (("\t\t\t\tconnection->remote_piece_count[index] = piece_count;\n", ""), "frame_state",
                          "choose-within"),
    "cleared-beyond-bitmap": (("else if (remote_piece_had(connection, body[0], piece))",
                               "else if (connection->remote_pieces[body[0]])"), "frame_refuse", "refuse-within"),
    "unplayable-left": (("\t\tdownload_unfinish(download->file_count);\n", ""), "download_finish",
                        "finish-unplayable"),
    "ignored-close": (("if (close_result != 0)", "if (0)"), "download_finish", "finish-close-error"),
    "put-there-left": (("\n\t\t\tdownload_unfinish(index);\n", "\n"), "download_finish", "finish-refused"),
    "deleted-what-was-there": (("index < count", "index <= count"), "download_unfinish", "finish-refused"),
}

FUNCTIONS = ("get_long", "remote_piece_had", "remote_pieces_forget", "download_file_close", "request_remove",
             "download_end", "download_keep_current", "download_active_current", "download_unfinish", "download_finish", "piece_choose", "frame_state", "frame_have",
             "frame_refuse")


def test_disconnect_restores_map_selection(tmp_path):
    import shutil
    import subprocess

    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    source = read("port/linux/game/map_families.c")
    table = source[source.index("static struct map_family_alias\n"):
                   source.index("static size_t hashed_name_base_length(")]
    code = tmp_path / "aliases.c"
    exe = tmp_path / "aliases.exe"
    code.write_text(r"""
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <strings.h>
#define _stricmp strcasecmp
#endif
typedef int boolean;
#define MAP_FAMILY_FILE_LENGTH 64
#define MAXIMUM_ALIASES 32
#define TRUE 1
#define FALSE 0
static unsigned long revision = 123;
static void map_family_set_game_version(const char *name, unsigned long value) {revision=value;}
""" + table + "\n".join(function(source, name) for name in
                       ("alias_find", "map_family_alias", "map_family_aliases_forget")) + r"""
static int selected(const char *name, const char *path){
    long i = alias_find(name);
    return i >= 0 && !strcmp(map_family_aliases[i].path,path);
}
int main(void){
    map_family_alias("temp","guest",0);
    map_family_alias("arena","owner",1);
    map_family_alias("Arena","guest",0);
    if(!selected("arena","guest")) return 1;
    map_family_aliases_forget();
    int errors = revision ? 2 : 0;
    if(!selected("arena","owner")) errors |= 4;
    map_family_alias("other","guest",0);
    map_family_aliases_forget();
    if(alias_find("other") >= 0 || alias_find("temp") >= 0) errors |= 8;
    map_family_alias("arena","new owner",1);
    map_family_aliases_forget();
    if(!selected("arena","new owner")) errors |= 16;
    for(int i=1;i<MAXIMUM_ALIASES;i++){
        char name[32];
        snprintf(name,sizeof(name),"level%d",i);
        if(!map_family_alias(name,"local",1))return 32;
    }
    if(map_family_alias("overflow","guest",0)||alias_find("overflow")>=0)return 33;
    if(!map_family_alias("arena","guest",0)||!selected("arena","guest"))return 34;
    char oversized[257];
    memset(oversized,'x',256);oversized[256]=0;
    if(map_family_alias("arena",oversized,1)||!selected("arena","guest"))return 35;
    map_family_aliases_forget();
    if(!selected("arena","new owner")||!selected("level31","local"))return 36;
    return errors;
}
""")
    subprocess.run([cc, "-std=c99", code, "-o", exe], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def generated(fault=None, faulty_function=None):
    header = read("port/linux/game/map_share.h")
    source = read("port/linux/game/map_share.c")
    config = "#define P2P_MAP_SHARE_PORT %d\n" % constant(read("port/linux/src/p2p.h"), "P2P_MAP_SHARE_PORT")
    config += "#define P2P_PLAYER_KEY_HASH_SIZE %d\n" % constant(read("port/linux/src/p2p.h"),
                                                                 "P2P_PLAYER_KEY_HASH_SIZE")
    config += "#define HALO_PORT_MAXIMUM_NETWORK_MACHINES %d\n" % constant(
        port_limits(), "HALO_PORT_MAXIMUM_NETWORK_MACHINES")
    config += enum_with(header, "MAP_SHARE_HASH_BYTES") + "\n"
    for member in ("OFFER_TIMEOUT", "_have_none", "_download_none", "_file_awaiting_hashes",
                   "_connection_connecting"):
        config += enum_with(source, member) + "\n"
    for name in ("distributed_map_share_request", "download_file", "source", "download", "request", "serving",
                 "connection", "host_machine", "map_share_globals"):
        config += structure(source, name) + "\n"
    text = ""
    for name in FUNCTIONS:
        code = function(source, name)
        if fault and name == faulty_function:
            code = mutated(code, *fault)
        text += code + "\n"
    return (("config.inc", config), ("under_test.inc", text))


@pytest.mark.parametrize("case", CASES)
def test_case(case):
    status, output = run(build("map_share_restart", generated()), case)
    assert status == 0, output


@pytest.mark.parametrize("control", NEGATIVE_CONTROLS)
def test_negative_control(control):
    fault, faulty_function, case = NEGATIVE_CONTROLS[control]
    status, output = run(build("map_share_restart", generated(fault, faulty_function)), case)
    assert status == CHECK_FAILED, f"map_share.c with a fault ({control}) passed '{case}': the test cannot see it"
