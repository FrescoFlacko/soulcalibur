/* @unit 8c01eee0-8c01f080 -round=zero -speed */
/* Sets the stage's light. */
#include "game/combat.h"

extern GameState g_match;
extern System g_system;
extern int g_stage_light_doubled;
extern Copy g_scratch_work;
extern void color_hsv_to_rgb(int a, int b, int c);

#define MIN(a, b) ((a) < (b) ? (a) : (b))

void noop_stub_stage_light(void)
{
}

void stage_light_check_double_key(void)
{
    Key *p = &g_match.set[1].key[0];
    Key *q = &g_match.set[1].key[1];

    if (p->unk_0000 == q->unk_0000 && p->unk_0002 == q->unk_0002)
        g_stage_light_doubled = 568;
    else
        g_stage_light_doubled = 0;
}

void stage_light_set(KeySet *set)
{
    Key *p;
    register System *sys;
    Copy *copy;
    register Key *q;
    register GameState *game = &g_match;
    register Key *k;
    register KeySet *cur;
    register KeySet *next;

    game->set[0] = set[0];
    next = &set[1];
    cur = &game->set[1];
    if (next->key[0].unk_0004 != 1)
        *cur = set[0];
    else
        *cur = *next;
    game->set[2] = game->set[1];
    stage_light_check_double_key();
    k = &((Key(*)[2]) & game->set[1].key[5])[2][0];
    if (k->unk_0004 == 0) {
        k->unk_0000 = 96;
        k->unk_0002 = 256;
        k->unk_0004 = 4095;
    }
    color_hsv_to_rgb(k->unk_0000, MIN(k->unk_0002 >> 4, 255), MIN(k->unk_0004 >> 4, 255));
    copy = &g_scratch_work;
    sys = &g_system;
    sys->model_red = copy->red;
    sys->model_green = copy->green;
    sys->model_blue = copy->blue;
    if (game->set[1].key[4].unk_0000 == -1) {
        game->set[1].key[4] = game->set[1].key[0];
        game->set[1].key[4].unk_0006 = -1;
    }
    sys->stage_light_on = 1;
}
