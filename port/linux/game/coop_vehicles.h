/* The host's optional campaign vehicle copies (coop_vehicles.c). */
#ifndef __COOP_VEHICLES_H
#define __COOP_VEHICLES_H

struct scenario_object_datum;
void coop_vehicles_new_game(void);
void coop_vehicles_register(long object_index, struct scenario_object_datum const *source);
void coop_vehicles_update(void);
void coop_vehicles_checkpoint_saved(void);
void coop_vehicles_after_load(void);
/* The host's Continue image, with global_scenario_get() as the base.
 * Export returns zero for an empty section or NONE on failure.
 * Validate against the outer tick before replacing the game image.
 * Pass NULL, 0 to discard a missing table before the normal after-load callback. */
long coop_vehicles_saved_homes(void *buffer, long size, void const *base);
boolean coop_vehicles_saved_homes_valid(void const *buffer, long size, void const *base, long tick);
void coop_vehicles_saved_homes_load(void const *buffer, long size, void const *base);

#endif
