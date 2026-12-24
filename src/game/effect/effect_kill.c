/* @unit 8c0c24e0-8c0c25c0 -round=zero -speed */
/* Ends all effects, or those of one fighter. */
typedef struct {
    char pad_0000[0x5908];
    int trail[6];
    char pad_5920[0x5BFC - 0x5920];
    int trail_mask;
    char pad_5C00[0x86DC - 0x5C00];
} Fighter;

typedef struct {
    int unk_00;
    Fighter *owner;
} EffectOwner;

typedef struct Effect {
    int unk_00;
    struct Effect *next;
    int state;
    int unk_0C;
    EffectOwner source;
} Effect;

typedef struct {
    int unk_00;
    int unk_04;
    Effect *list;
} EffectList;

typedef struct {
    char pad_000[0x460];
    int effects_alternate;
    int trail_area;
} SystemState;

extern EffectList *g_effect_pool;
extern Fighter g_fighters[];
extern SystemState g_system;
extern int g_effect_picture_list;
extern int g_system_effects_on;

void effect_kill_all(void)
{
    EffectList *effect_list = g_effect_pool;
    Effect *effect;
    Fighter *fighter;
    register int *slot;
    int i;
    int j;
    register SystemState *system_state;

    if (effect_list != 0) {
        for (effect = effect_list->list; effect != 0; effect = effect->next)
            effect->state = -2;
        i = 2;
        fighter = g_fighters;
        do {
            slot = fighter->trail;
            j = 6;
            do {
                *slot++ = 0;
                *slot++ = 0;
                *slot++ = 0;
                j -= 3;
            } while (j > 0);
            i--;
            fighter++;
        } while (i > 0);
        g_effect_picture_list = 0;
        system_state = &g_system;
        system_state->trail_area = 0;
        system_state->effects_alternate = 0;
    }
}

void effect_kill_for_fighter(Fighter *fighter)
{
    EffectList *effect_list;
    Effect *effect;
    register EffectOwner *effect_owner;
    register int *slot;
    register int i;

    if (g_system_effects_on == 1) {
        effect_list = g_effect_pool;
        if (effect_list != 0) {
            for (effect = effect_list->list; effect != 0; effect = effect->next) {
                if (effect->state == 1) {
                    effect_owner = &effect->source;
                    if (effect_owner->owner == fighter)
                        effect->state = -2;
                }
            }
            slot = fighter->trail;
            for (i = 0; i < 6; i++, slot++)
                *slot = 0;
            fighter->trail_mask = 0;
        }
    }
}
