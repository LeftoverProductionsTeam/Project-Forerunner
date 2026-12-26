"""Drive the native map-art worker deterministically, without files, HTTP or threads."""
from harness import enum_with, function, read, structure
from test_hud_button_style import run_c


def test_cached_preview_is_private_and_does_not_suppress_browser_retry(tmp_path):
    source = read("port/linux/src/map_art.c")
    state = source[source.index("static pthread_mutex_t art_lock"):source.index("} art;") + len("} art;")]
    native = "\n".join((
        enum_with(read("port/linux/src/map_art.h"), "MAP_ART_NONE"),
        enum_with(source, "KEPT ="), structure(source, "entry"), state,
        *(function(source, name) for name in ("load_thread", "entry_for", "request_art",
                                             "map_art_get", "map_art_get_cached")),
    ))
    run_c(tmp_path, r"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* The callback stays pending until the test advances the worker. */
static int active, reads, online, downloads, saved, detached;
static void *(*job)(void *);
static void *argument;
#define pthread_t int
#define pthread_mutex_t int
#define PTHREAD_MUTEX_INITIALIZER 0
#define pthread_mutex_lock(m) do { assert(!*(m)); *(m) = 1; } while (0)
#define pthread_mutex_unlock(m) do { assert(*(m)); *(m) = 0; } while (0)
#define pthread_create enqueue
#define pthread_detach(t) do { assert((t) == 7 && job); detached++; } while (0)
#define time(p) ((time_t)1000)
static int enqueue(int *thread, void *attr, void *(*callback)(void *), void *arg) {
    assert(!active && !job && !attr);
    *thread = 7; job = callback; argument = arg;
    return 0;
}
static void finish(void) {
    assert(job && !active);
    active = 1;
    assert(job(argument) == NULL);
    active = 0;
    job = NULL;
}
static void cache_file(const char *path, char *file, int size, int folder_only) {
    assert(active && !folder_only);
    snprintf(file, size, "%s", path);
}
static unsigned char *image(int *size, int marker) {
    unsigned char *p = malloc(1);
    assert(p); *size = 1; *p = marker;
    return p;
}
static unsigned char *read_file(const char *path, int *size) {
    assert(active); reads++;
    if (!strcmp(path, "maps/wizard")) return image(size, 1);
    if (!strcmp(path, "maps/corrupt")) return image(size, 0);
    return NULL;
}
static int p2p_native_online(void) { assert(active); online++; return 1; }
static unsigned char *download(const char *path, int *size, int *missing) {
    assert(active && !strcmp(path, "maps/ce/private"));
    downloads++; *missing = 0;
    return image(size, 2);
}
static unsigned char *posix_ui_image_decode(unsigned char *data, int size, int *w, int *h) {
    assert(active && size == 1);
    if (!*data) return NULL;
    *w = 16; *h = 9;
    return image(&size, *data);
}
static void keep(const char *path, unsigned char *data, int size) {
    assert(active && !strcmp(path, "maps/ce/private") && size == 1 && *data == 2);
    saved++;
}
#define posix_ui_image_free free
""" + native + r"""
static const unsigned char *pixels;
static int width, height, serial;
static void request(const char *path, int cached, int expected) {
    int state;
    pixels = (const unsigned char *)"old";
    width = height = serial = -1;
    state = (cached ? map_art_get_cached : map_art_get)(path, &pixels, &width, &height, &serial);
    assert(!art_lock && state == expected);
    if (expected == MAP_ART_READY)
        assert(pixels && width == 16 && height == 9 && serial > 0);
    else
        assert(!pixels && !width && !height && !serial);
}
int main(void) {
    const char *private_map = "maps/ce/private";
    const unsigned char *first;
    int id;

    request(private_map, 1, MAP_ART_LOADING);
    request(private_map, 0, MAP_ART_LOADING); /* no escalation of a pending private read */
    request("maps/wizard", 1, MAP_ART_LOADING);
    assert(detached == 1 && !reads && !online);
    finish();
    request(private_map, 1, MAP_ART_NONE);
    assert(reads == 1 && !job && !online && !downloads && !saved);

    /* Same clock tick. The private miss is not a failed browser download. */
    request(private_map, 0, MAP_ART_LOADING);
    assert(job && reads == 1 && !online);
    finish();
    request(private_map, 0, MAP_ART_READY);
    assert(*pixels == 2 && reads == 2 && online == 1 && downloads == 1 && saved == 1);
    first = pixels; id = serial;
    request(private_map, 1, MAP_ART_READY);
    assert(pixels == first && serial == id && !job);

    request("maps/wizard", 1, MAP_ART_LOADING);
    finish();
    request("maps/wizard", 0, MAP_ART_READY);
    assert(*pixels == 1 && pixels != first && serial != id);
    request("maps/corrupt", 1, MAP_ART_LOADING);
    finish();
    request("maps/corrupt", 1, MAP_ART_NONE);
    request(NULL, 1, MAP_ART_NONE);
    request(private_map, 1, MAP_ART_READY);
    assert(pixels == first && serial == id && reads == 4 && detached == 4);
    assert(!job && !art.busy && online == 1 && downloads == 1 && saved == 1);
    return 0;
}
""")
