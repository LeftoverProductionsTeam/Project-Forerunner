/*
DESKTOP_STREAM_BUFFERS.C

Adapted from OpenCE, chestahh 78e37ab7fa and 04867ef46f (AGPL-3.0).
Track the storage each draw reads while the previous frames are queued.
*/

#include "harness.h"
#include "ring.inc"

#define STREAM_BUFFER_SIZE 64
#define INDEX_BUFFER_SIZE 32
#define GL_ARRAY_BUFFER 0
#define GL_ELEMENT_ARRAY_BUFFER 1
#define GL_STREAM_DRAW 2
#define GL_VENDOR 3
#define GL_BUFFER_SIZE 4
#define platform_log(...) ((void)0)
#define HALO_WINDOWS 1
#undef __APPLE__ /* the production Windows upload path on all test hosts */

typedef unsigned int GLuint;
typedef unsigned int GLenum;
typedef int GLint;
typedef int BOOL;

static const char *vendor;

static const char *glGetString(int name)
{
    CHECK(name == GL_VENDOR, "expected driver vendor");
    return vendor;
}

static struct
{
    unsigned int stream_buffers[DESKTOP_STREAM_PAIRS], index_buffers[DESKTOP_STREAM_PAIRS];
    int stream_buffer_count;
    unsigned int stream_buffer, index_buffer, buffer_ring;
    unsigned long stream_offset, index_offset;
} device;

static unsigned int bound[2], generated, allocations, fail_at, deleted;
static int capacity[1 + 2 * DESKTOP_STREAM_PAIRS], released[1 + 2 * DESKTOP_STREAM_PAIRS];
static byte storage[1 + 2 * DESKTOP_STREAM_PAIRS][STREAM_BUFFER_SIZE];

static void glGenBuffers(int count, unsigned int *names)
{
    while (count--) *names++ = ++generated;
}

static void glBindBuffer(int target, unsigned int name)
{
    CHECK(name && name <= 2 * DESKTOP_STREAM_PAIRS, "invalid buffer name");
    CHECK(!released[name], "bound a deleted buffer");
    bound[target] = name;
}

#define state_array_buffer(name) glBindBuffer(GL_ARRAY_BUFFER, name)
#define state_element_array_buffer(name) glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, name)

static void glBufferData(int target, unsigned long size, const void *data, int usage)
{
    CHECK(size == (target ? INDEX_BUFFER_SIZE : STREAM_BUFFER_SIZE), "wrong capacity");
    if (++allocations == fail_at) return;
    capacity[bound[target]] = (int)size;
    memset(storage[bound[target]], 0, size);
}

static void glGetBufferParameteriv(int target, int parameter, int *value)
{
    CHECK(parameter == GL_BUFFER_SIZE, "expected storage size");
    *value = capacity[bound[target]];
}

static void glDeleteBuffers(int count, const unsigned int *names)
{
    while (count--)
    {
        unsigned int name = *names++;
        CHECK(name && name <= generated && !released[name], "invalid deletion");
        released[name] = TRUE;
        deleted++;
    }
}

static void buffer_upload(int target, unsigned long offset, unsigned long size, const void *data)
{
    CHECK(offset + size <= (unsigned long)capacity[bound[target]], "upload outside storage");
    memcpy(storage[bound[target]] + offset, data, size);
}

#include "under_test.inc"

int main(int argc, char **argv)
{
    unsigned int frame, slot, initial;
    unsigned int vertices[DESKTOP_STREAM_PAIRS], indices[DESKTOP_STREAM_PAIRS];
    byte data[STREAM_BUFFER_SIZE];
    CHECK(argc == 2, "expected case");
    CHECK(DESKTOP_STREAM_PAIRS >= 3, "too few pairs for the default frame queue");
    if (!strcmp(argv[1], "first-vertex")) fail_at = 1;
    if (!strcmp(argv[1], "first-index")) fail_at = 2;
    if (!strcmp(argv[1], "extra-vertex")) fail_at = 3;
    if (!strcmp(argv[1], "last-index")) fail_at = 2 * DESKTOP_STREAM_PAIRS;
    if (fail_at) vendor = "ATI Technologies Inc.";
    if (fail_at && fail_at <= 2)
    {
        CHECK(!stream_buffers_initialize(), "accepted an incomplete first pair");
        CHECK(deleted == generated, "leaked buffers after initialization failed");
        return 0;
    }
    if (fail_at || !strcmp(argv[1], "nvidia") || !strcmp(argv[1], "mesa") || !strcmp(argv[1], "unknown"))
    {
        if (!strcmp(argv[1], "nvidia")) vendor = "NVIDIA Corporation";
        if (!strcmp(argv[1], "mesa")) vendor = "AMD";
        CHECK(stream_buffers_initialize(), "could not use the first pair");
        CHECK(generated - deleted == 2, "expected just one pair");
        if (!fail_at) CHECK(allocations == 2, "allocated extra pairs on another driver");
        initial = allocations;
        memset(data, 1, sizeof(data));
        for (frame = 0; frame < 4; frame++)
        {
            CHECK(stream_upload(data, 13) == 0 && index_upload(data, 6) == 0, "first offsets");
            CHECK(allocations == initial + 2 * frame, "expected fresh storage on first upload");
            stream_buffers_advance();
        }
        return 0;
    }
    vendor = "ATI Technologies Inc.";
    CHECK(stream_buffers_initialize(), "could not allocate the ring");
    initial = allocations;
    CHECK(initial == 2 * DESKTOP_STREAM_PAIRS, "expected one allocation per buffer");
    for (frame = 0; frame < DESKTOP_STREAM_PAIRS * 3; frame++)
    {
        slot = frame % DESKTOP_STREAM_PAIRS;
        memset(data, frame + 1, sizeof(data));
        CHECK(stream_upload(data, 13) == 0 && index_upload(data, 6) == 0, "first offsets");
        CHECK(allocations == initial, "a new frame replaced stream storage");
        CHECK(bound[0] != bound[1], "vertices and indices share storage");
        if (frame >= DESKTOP_STREAM_PAIRS)
            CHECK(vertices[slot] == bound[0] && indices[slot] == bound[1], "did not reuse a pair");
        vertices[slot] = bound[0];
        indices[slot] = bound[1];
        if (!strcmp(argv[1], "overflow"))
        {
            CHECK(stream_upload(data, 48) == 16 && index_upload(data, 16) == 16, "exact fit");
            CHECK(allocations == initial, "replaced storage before full");
            CHECK(stream_upload(data, 4) == 0 && allocations == initial + 1, "vertex wrap");
            CHECK(index_upload(data, 2) == 0, "index wrap");
            CHECK(allocations == initial + 2, "replace only full buffers");
            initial = allocations;
        }
        else CHECK(!strcmp(argv[1], "rotate"), "unknown case");
        for (slot = 0; slot < DESKTOP_STREAM_PAIRS && slot <= frame; slot++)
        {
            unsigned int previous = frame - slot;
            CHECK(storage[vertices[previous % DESKTOP_STREAM_PAIRS]][0] == previous + 1 &&
                  storage[indices[previous % DESKTOP_STREAM_PAIRS]][0] == previous + 1, "queued draw overwritten");
        }
        stream_buffers_advance();
    }
    return 0;
}
