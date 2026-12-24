/* @unit 8c0fb7a0-8c0fb800 -round=zero -speed */
/* Opening: sets how strongly the light beam of the scene shines. */
#include "game/raw_access.h"

typedef struct {
    char unk_00[0x34];
    short power;
    char unk_36[0x58 - 0x36];
} SpriteDef;

typedef struct {
    char unk_000[0x29C];
    SpriteDef light_beam;
} SpriteTable;

extern SpriteTable g_opening_scene_light_beams[];
extern char g_stage_light_sets[];
extern void stage_light_set(SpriteDef *d);
extern void stage_light_update(void *p);

void opening_set_light_power(int unused, int power)
{
    SpriteDef sprite_def;

    sprite_def = g_opening_scene_light_beams->light_beam;
    sprite_def.power = power;
    stage_light_set(&sprite_def);
    stage_light_update(g_stage_light_sets);
}
