"""A dedicated server's health sample starts over with each game
(port/linux/game/game_events.c, begin_game).

update_health measures frames only while a game is recorded. Without the
reset, a new game's first frame was measured from the last frame of the game
before, so after hours empty the slowest frame went past an int as
hundredths of a millisecond, and Delta Stats refused the whole game
(game issue #4390).

    python3 -m pytest tools/test_stats_health_new_game.py
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE = (ROOT / "port" / "linux" / "game" / "game_events.c").read_text(encoding="utf-8")


def function_body(name):
	start = SOURCE.index("static void %s(" % name)
	open_brace = SOURCE.index("\n{", start)
	end = SOURCE.index("\n}\n", open_brace)
	return SOURCE[open_brace:end]


def test_begin_game_resets_the_health_sample_before_recording():
	body = function_body("begin_game")
	recording = body.index("game_events.recording = TRUE;")
	for field, value in (("health_time", "0"), ("frame_time", "0"), ("frames", "0"),
			("frame_sum", "0.0"), ("frame_most", "0.0")):
		match = re.search(r"game_events\.%s = %s;" % (field, re.escape(value)), body)
		assert match, "begin_game does not reset game_events.%s" % field
		assert match.start() < recording, "game_events.%s is reset after recording starts" % field


def test_update_health_measures_from_the_last_frame():
	# (the reset matters because the first frame is measured from frame_time
	# whenever it is set)
	body = function_body("update_health")
	assert "if (game_events.frame_time)" in body
	assert "now - game_events.frame_time" in body


def test_two_server_sessions(tmp_path):
    """An overnight wait cannot count as a frame or a sample from the previous game."""
    import shutil
    import subprocess
    import pytest
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    begin = function_body("begin_game")
    reset = begin[begin.index("game_events.health_time = 0;"):begin.index("game_events.recording = TRUE;")]
    source = tmp_path / "sample.c"
    source.write_text(r"""
#include <assert.h>
#include <string.h>
#define HEALTH_MILLISECONDS 60000
#define EVENT_LOG_HEALTH 1
#define EVENT_LOG_NONE -1
#define csmemset memset
struct event_log_record { int tick, type, player, other, tag[3], value[4]; unsigned int bits; float position[2]; };
static struct {
    unsigned long frame_time, health_time, frames;
    double frame_sum, frame_most;
    unsigned long long traffic_received, traffic_sent;
} game_events;
static unsigned long now_ms;
static unsigned long long traffic;
static unsigned int reports;
struct data_iterator { int n; };
#define player_data 0
#define data_iterator_new(it, data) ((it)->n = 1)
#define data_iterator_next(it) ((it)->n-- > 0)
#define system_milliseconds() now_ms
#define browser_dedicated() 1
#define posix_socket_traffic(tx, rx) (*(tx) = traffic, *(rx) = traffic)
#define event_upload_system_sample(cpu, rss) (*(cpu) = 10, *(rss) = 20)
static void event_log_add(struct event_log_record *rec) {
    assert(rec->value[1] == 2000 && rec->value[2] == 2000);
    assert(rec->position[0] == 8 && rec->position[1] == 8);
    ++reports;
}
static void begin(void) {
""" + reset + "\n}\nstatic void update_health(long tick)" + function_body("update_health") + r"""
}
int main(void) {
    begin();
    now_ms = 50; update_health(0);
    now_ms += 700; update_health(1);
    now_ms += 12*60*60*1000;
    traffic = 123456;
    begin();
    update_health(0);
    assert(!reports && !game_events.frames && !game_events.frame_most);
    for (int i = 1; i <= 3000; ++i) {
        now_ms += 20;
        traffic += 20;
        update_health(i);
    }
    assert(reports == 1);
    return 0;
}
""", encoding="utf-8")
    exe = tmp_path / "health.exe"
    subprocess.run([cc, "-std=c99", "-Werror", str(source), "-o", str(exe)], check=True, timeout=15)
    subprocess.run([str(exe)], check=True, timeout=5)
