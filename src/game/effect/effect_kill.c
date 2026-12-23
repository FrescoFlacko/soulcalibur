/* @unit 8c0c24e0-8c0c25c0 -round=zero -speed */
typedef struct {
    char pad_0000[0x5908];
    int trails[6];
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
    EffectList *l = g_effect_pool;
    Effect *e;
    Fighter *p;
    register int *q;
    int i;
    int j;
    register SystemState *st;

    if (l != 0) {
        for (e = l->list; e != 0; e = e->next)
            e->state = -2;
        i = 2;
        p = g_fighters;
        do {
            q = p->trails;
            j = 6;
            do {
                *q++ = 0;
                *q++ = 0;
                *q++ = 0;
                j -= 3;
            } while (j > 0);
            i--;
            p++;
        } while (i > 0);
        g_effect_picture_list = 0;
        st = &g_system;
        st->trail_area = 0;
        st->effects_alternate = 0;
    }
}

void effect_kill_for_fighter(Fighter *p)
{
    EffectList *l;
    Effect *e;
    register EffectOwner *o;
    register int *q;
    register int i;

    if (g_system_effects_on == 1) {
        l = g_effect_pool;
        if (l != 0) {
            for (e = l->list; e != 0; e = e->next) {
                if (e->state == 1) {
                    o = &e->source;
                    if (o->owner == p)
                        e->state = -2;
                }
            }
            q = p->trails;
            for (i = 0; i < 6; i++, q++)
                *q = 0;
            p->trail_mask = 0;
        }
    }
}
