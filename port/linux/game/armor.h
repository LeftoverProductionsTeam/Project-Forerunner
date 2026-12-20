/* Local cosmetic progression. No network or simulation state. */
#ifndef FORERUNNER_ARMOR_H
#define FORERUNNER_ARMOR_H
#if defined(_WIN64) && defined(HALO_GAME_BROWSER) && !defined(HALO_SERVER)
#define FORERUNNER_ARMOR
struct model;
struct shader;
boolean armor_stock_model(long model_index);
void armor_geometry_reset(void);
void armor_helmet_draw(long object_index, long model_index, struct model const *model, short nodes,
	short style, struct shader *shader, short permutation);
void armor_bind(short local, long player);
void armor_leave(void);
void armor_covenant_kill(long player);
short armor_choice(short rank, short slot);
short armor_rank(short local, long player);
#endif
#endif
