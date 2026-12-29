#ifndef FORERUNNER_WIN32_PATHTRACE_PROVIDER_H
#define FORERUNNER_WIN32_PATHTRACE_PROVIDER_H

#include "win32_shared_frame.h"

struct render_frustum;
struct structure_bsp;

/* Join startup before importing the frame, drawing or closing the provider. */
int pathtrace_provider_open(const char *path, unsigned int width, unsigned int height,
	int indirect_light, const char *fsr, long samples, long hitch_threshold, int temporal,
	struct win32_shared_frame_description *description);
enum pathtrace_provider_result
{
	pathtrace_provider_no_sky = -3,
	pathtrace_provider_error,
	pathtrace_provider_unavailable = -1,
	pathtrace_provider_warming_up,
	pathtrace_provider_traced
};
/* Warming-up, traced and unavailable results follow a successful Present.
 * The consumer must release that frame even if it uses the native view. */
int pathtrace_provider_draw(const struct structure_bsp *structure, short bsp, short sky, const struct render_frustum *frustum);
void pathtrace_provider_close_handles(struct win32_shared_frame_description *description);
void pathtrace_provider_report_composite(unsigned int width, unsigned int height, unsigned int draws);
void pathtrace_provider_invalidate_scene(void);
void pathtrace_provider_close(void);

#endif
