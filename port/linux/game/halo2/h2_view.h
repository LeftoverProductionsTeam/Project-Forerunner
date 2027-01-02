/* Native Halo 2 view. All buffers are borrowed until the callback returns. */
#ifndef FORERUNNER_H2_VIEW_H
#define FORERUNNER_H2_VIEW_H
struct h2_view_sink
{
	int (*texture)(long bitmap, unsigned width, unsigned height, const unsigned char *bgra);
	int (*triangles)(long bitmap, unsigned count, const unsigned char *indices,
		const unsigned char *xyz, const unsigned char *uv);
};
struct h2_cache;
int h2_view_spawn(struct h2_cache *cache, unsigned long bsp, float eye_yaw[4]);
int h2_view_step(float eye_yaw[4], float forward, float strafe, int jump);
void h2_view_leave(void);
int h2_view_load(const char *name, float eye_yaw[4], const struct h2_view_sink *sink);
#endif
