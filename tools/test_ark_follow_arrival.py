"""Exercise the actual ODST guard choice against short native movement steps."""
import subprocess

from test_ark_firefight import FOLLOW_FIXTURE, compiler, patched_function


def test_short_follow_orders(compiler, tmp_path):
    _, step = patched_function("0015-odst-follow-step.patch", "static long t3_follow_step(")
    text, retry = patched_function("0020-odst-follow-arrival.patch", "static long t3_follow_retry(")
    choice = text[text.index("if (player)"):text.index("/* No closer point:")]
    source, exe = tmp_path / "arrival.c", tmp_path / "arrival.exe"
    source.write_text(FOLLOW_FIXTURE + step + retry + r"""
static struct { struct { struct { real_point3d body_position; } position; } input; } unit, *actor = &unit;
static struct { unsigned long actor_mask[1]; long follow_failed[1]; } t1;
static real radius;
static real actor_destination_tolerance(long id) { assert(id == 42); return radius; }
static long selected;
static void choose(struct encounter_definition *definition, real_point3d const *player) {
    long actor_index = 42, absolute = 0, nearest = NONE;
    real_point3d origin = {0};
    selected = NONE;
""" + choice + r"""
    selected = nearest;
}
int main(void) {
    struct encounter_definition def = {{5, {
        {{1,0,0},10,0}, {{0.1f,0,0},11,0}, {{2,0,0},NONE,0},
        {{2,0,0},12,1}, {{0,0,0.5f},13,0}
    }}};
    real_point3d player = {10,0,0};
    t1.actor_mask[0] = 1;
    t1.follow_failed[0] = NONE;
    radius = 0.5f;
    choose(&def, &player);
    assert(selected == 0); /* One unit is still a useful move. */
    unit.input.position.body_position.x = 0.75f;
    choose(&def, &player);
    assert(selected == NONE); /* Already there by body position. */
    radius = 0.2f;
    choose(&def, &player);
    assert(selected == 0);
    unit.input.position.body_position.x = 0;
    t1.follow_failed[0] = 0;
    radius = 0.5f;
    choose(&def, &player);
    assert(selected == 4); /* At the exact threshold the native path still moves. */
    t1.actor_mask[0] = 0;
    choose(&def, &player);
    assert(selected == NONE);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)
