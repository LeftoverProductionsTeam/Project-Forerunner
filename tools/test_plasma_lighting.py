"""Exercise CE's per-view light submissions and unit copies without a GPU."""
from pathlib import Path

from harness import function
from test_hud_button_style import run_c


def test_unit_light_color_reach_and_occlusion(tmp_path):
    game = Path(__file__).resolve().parents[1] / 'port/linux/game'
    source = (game / 'plasma_lighting.c').read_text()
    profiles = (game / 'authored_emitter_lighting.c').read_text()
    ambient = (game / 'ambient_emitter_lighting.c').read_text()
    covenant = (game / 'covenant_emitter_lighting.c').read_text()
    state = source[source.index('enum { PLASMA_LIGHTING_MAXIMUM'):source.index('void plasma_model_lighting_reset(void)')]
    code = '\n'.join(function(source, name) for name in (
        'plasma_lighting_glow_selected', 'plasma_lighting_selected',
        'plasma_model_lighting_reset', 'plasma_model_lighting_slot', 'plasma_model_lighting_on',
        'plasma_model_lighting_mask',
        'plasma_lighting_reset', 'plasma_lighting_window_begin', 'plasma_lighting_radius',
        'plasma_lighting_submitted', 'unit_light_submit', 'plasma_lighting_unit_light',
    ))
    run_c(tmp_path, r'''
#include <assert.h>
#include <string.h>
#define TRUE 1
#define FALSE 0
#define NONE (-1)
#define FLAG(bit) 0
typedef struct {float x,y,z;} real_point3d;
typedef struct {float i,j,k;} real_vector3d;
struct rasterizer_light_submit_parameters {
    real_point3d position;
    real_vector3d forward, up;
    struct {float red,green,blue;} color;
    float radius;
    long source_index;
};
static struct {struct rasterizer_light_submit_parameters lights[16]; long light_count;} rasterizer_lights;
static long rasterizer_light_submit(struct rasterizer_light_submit_parameters *light) {
    assert(rasterizer_lights.light_count < 16);
    rasterizer_lights.lights[rasterizer_lights.light_count] = *light;
    return rasterizer_lights.light_count++;
}
static int plasma = 1, prong = 1, occlusion_submits, ambient_ready, flame_definition;
static const char *single_effect;
static int lighting_config_boolean(const char *key) {
    if (single_effect) return !strcmp(key,single_effect);
    if (!strcmp(key,"display.plasma_lighting")) return plasma;
    if (!strcmp(key,"display.plasma_prong_lighting")) return prong;
    return 0;
}
#define plasma_occlusion_submit(l,r) (++occlusion_submits)
#define plasma_occlusion_window() ((void)0)
#define plasma_occlusion_model_slot(r,s) ((void)0)
#define muzzle_lighting_window_begin() ((void)0)
#define covenant_emitter_lighting_window_begin() ((void)0)
#define covenant_lighting_window_begin() ((void)0)
#define rocket_lighting_window_begin() (rocket = NONE)
#define muzzle_lighting_submitted(l,r) ((void)0)
#define covenant_emitter_lighting_submitted(l,r) ((void)0)
#define covenant_lighting_submitted(l,r) ((void)0)
#define muzzle_lighting_selected(r) 0
#define covenant_emitter_lighting_selected(r) 0
#define covenant_lighting_selected(r) 0
static long rocket;
#define rocket_lighting_submitted(l,r) do {if ((l)==33) rocket=(r);} while (0)
#define rocket_lighting_selected(r) (plasma && rocket==(r))
struct collision_result {float t;};
static float hit = 1.0f;
#define collision_test_vector(flags,pos,vec,ignore,out) ((out)->t=hit, hit<1.0f)
''' + function(ambient, 'ambient_emitter_lighting_enabled') + '\n'
        + function(covenant, 'covenant_emitter_lighting_enabled') + '\n'
        + function(profiles, 'authored_emitter_lighting_category_enabled') + '\n'
        + function(profiles, 'authored_emitter_lighting_enabled') + '\n' + state + code + r'''
int main(void) {
    real_point3d center = {5,2,1};
    struct rasterizer_light_submit_parameters light = {{1,2,3},{1,0,0},{0,0,1},{1,.5f,.25f},0,11};
    struct rasterizer_light_submit_parameters *copy;
    long original, unit;
    plasma_lighting_count = 2;
    plasma_lighting_attachments[0].light_index = 11;
    plasma_lighting_attachments[0].object_index = 7;
    plasma_lighting_attachments[0].radius_scale = 2.25f;
    plasma_lighting_attachments[0].saved_radius = 7.0f;
    plasma_lighting_attachments[1].light_index = 22;
    plasma_lighting_attachments[1].object_index = 8;
    plasma_lighting_attachments[1].category = 4;
    plasma_lighting_attachments[1].radius_scale = 0.2f;
    plasma_lighting_window_begin();

    /* Animated bolt, current tagged radius 2.0. Keep the enlarged world copy intact. */
    light.radius = plasma_lighting_radius(11,7,2.0f);
    original = rasterizer_light_submit(&light);
    plasma_lighting_submitted(11,original);
    unit = plasma_lighting_unit_light(original,&center);
    assert(original == 0 && unit == 1 && rasterizer_lights.light_count == 2);
    assert(rasterizer_lights.lights[original].radius == 4.5f && rasterizer_lights.lights[original].source_index == 11);
    copy = &rasterizer_lights.lights[unit];
    assert(copy->color.red == 1 && copy->color.green == .5f && copy->color.blue == .25f);
    assert(copy->radius == 2.0f && copy->source_index == NONE);
    assert(copy->forward.i == 1 && copy->up.k == 1 && copy->position.z == 3);
    plasma_model_lighting_slot(original,0);
    plasma_model_lighting_slot(unit,1);
    assert(plasma_model_lighting_mask() == 1);
    hit = .5f;
    assert(plasma_lighting_unit_light(original,&center) == NONE);
    hit = 1.0f;

    /* A generated rocket glow has no authored light. Only its unit copy dims. */
    light.source_index = 33;
    light.radius = 1.75f;
    original = rasterizer_light_submit(&light);
    plasma_lighting_submitted(33,original);
    unit = plasma_lighting_unit_light(original,&center);
    assert(unit == 3 && rasterizer_lights.lights[original].color.red == 1);
    copy = &rasterizer_lights.lights[unit];
    assert(copy->radius == 1.75f && copy->source_index == NONE);
    assert(copy->color.red == .35f && copy->color.green == .175f && copy->color.blue == .0875f);
    hit = .2f;
    assert(plasma_lighting_unit_light(original,&center) == NONE);
    hit = 1.0f;

    /* The independently enabled prong light has a shortened world radius. */
    plasma = 0;
    light.source_index = 22;
    light.radius = plasma_lighting_radius(22,8,1.5f);
    original = rasterizer_light_submit(&light);
    plasma_lighting_submitted(22,original);
    unit = plasma_lighting_unit_light(original,&center);
    assert(unit == 5 && occlusion_submits == 2);
    copy = &rasterizer_lights.lights[unit];
    assert(copy->color.green == .5f && copy->radius == 1.5f && light.radius == .3f);

    /* Reused view indices must not retain a copy, a mask or a disabled option. */
    plasma_lighting_window_begin();
    assert(plasma_model_lighting_mask() == 0);
    prong = 0;
    rasterizer_lights.light_count = 0;
    light.radius = plasma_lighting_radius(22,8,1.5f);
    original = rasterizer_light_submit(&light);
    plasma_lighting_submitted(22,original);
    assert(original == 0 && light.radius == 1.5f && rasterizer_lights.light_count == 1);
    assert(plasma_lighting_unit_light(original,&center) == original);
    plasma_lighting_reset();
    /* During loading there are no selected slots yet. Independent emitters
       still need the variant, but occlusion alone cannot light a model. */
    assert(!plasma_model_lighting_on());
    {
        const char *lights[] = {
            "display.plasma_lighting", "display.muzzle_lighting", "display.weapon_glow",
            "display.plasma_prong_lighting", "display.vehicle_lighting", "display.world_lighting",
            "display.ammo_counter_lighting", "display.needler_lighting", "display.covenant_shield_lighting",
            "display.jackal_shield_lighting", "display.fuel_rod_lighting", NULL
        };
        int i;
        for (i=0; lights[i]; ++i) {
            single_effect = lights[i];
            assert(plasma_model_lighting_on() && !plasma_model_lighting_mask());
        }
        single_effect = "display.plasma_occlusion";
        assert(!plasma_model_lighting_on());
    }
    return 0;
}
''')
