/* CE Infection presentation adapted from Sergio Villanueva, see CONTRIBUTORS.md. */
#ifndef HALO_FLOODFECTION_FORMS_H
#define HALO_FLOODFECTION_FORMS_H

struct real_orientation;
struct real_matrix4x3;

boolean floodfection_forms_active(void);
void floodfection_forms_reset(void);
void floodfection_forms_update(long player_index, boolean zombie);
boolean floodfection_forms_render(long object_index, long player_index, long *model_index,
	struct real_matrix4x3 const **node_matrices, byte const **region_permutations);
void floodfection_forms_blend(short node_count, struct real_orientation *original,
	struct real_orientation *target, real fraction);

#endif
