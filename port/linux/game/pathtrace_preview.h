#ifndef FORERUNNER_PATHTRACE_PREVIEW_H
#define FORERUNNER_PATHTRACE_PREVIEW_H

struct render_frustum;
struct structure_bsp;

#if defined(_WIN32) && defined(HALO_64BIT) && !defined(HALO_SERVER)
/* Private Win64 preview. The raster view stays available until a traced frame
 * for this camera is ready. */
int halo_pathtrace_prepare(const struct structure_bsp *structure, short bsp, short sky,
	const struct render_frustum *frustum, short x0, short y0, short x1, short y1);
extern int halo_traced_models;
extern int halo_traced_armor;
void halo_pathtrace_bsp_coverage(int enabled);
/* Returns true once the traced world has been submitted. */
int halo_pathtrace_composite(void);
void pathtrace_provider_invalidate_scene(void);
#endif

#endif
