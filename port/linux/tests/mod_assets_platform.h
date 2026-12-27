/* Adapted from Milenko, ChupathingyCE PR #4256, GPL-3.0-or-later
https://github.com/ChupathingyCE/chupathingyce/commit/2aa1448ee0bebf367a691b92e0aa0ff20a3d4e51
https://github.com/ChupathingyCE/chupathingyce/pull/4256 */
/* platform.h's few calls port_mods.c and port_assets.c make, without its
XDK side, for mod_assets_test.c (tools/test_mod_assets.py) */
#ifndef MOD_ASSETS_PLATFORM_H
#define MOD_ASSETS_PLATFORM_H

void platform_log(const char *format, ...) __attribute__((format(printf, 1, 2)));
const char *platform_data_root(void);
int platform_ask(const char *title, const char *text, const char *const *labels, int count, int default_index);
int platform_is_contiguous(const void *address);
void memory_watch_prepare_write(void *address, unsigned long size);

#endif
