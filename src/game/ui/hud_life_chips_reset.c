/* @unit 8c0aa320-8c0aa4c0 -round=zero -speed */
/* Life gauges: puts the gauge and its chips back to full. */
#include "game/sc_ui_defs.h"

typedef struct {
    float x, y, z, w;
} Vec4;

typedef struct Node {
    struct Node *next, *prev;
    int active, timer;
    char unk_10[0x24 - 0x10];
    Vec4 place;
    Vec4 speed;
    Vec4 corners[16];
    int alpha;
} Node; /* 0x148 bytes */

typedef struct {
    float height;
    char unk_04[0x48 - 0x04];
    Node *first, *last, *free; /* 0x48 */
    Node origin; /* 0x54, copied into each new node */
    Node node[7];
} Trail;

typedef struct {
    char unk_0000[0x5C0C];
    int side; /* 0x5C0C */
    char unk_5C10[0x7D54 - 0x5C10];
    float life; /* 0x7D54 */
    char unk_7D58[0x86DC - 0x7D58];
} Fighter;

extern Fighter g_fighters[];
extern Trail g_hud_life_chips[];
extern int rand(void);
void hud_life_chips_reset(Fighter *player);

void hud_life_chips_reset_all(void)
{
    Fighter *player = g_fighters;
    int i;

    for (i = 0; i < 2; i++, player++)
        hud_life_chips_reset(player);
}

void hud_life_chips_reset(Fighter *player)
{
    register int i;
    register Trail *trail = &g_hud_life_chips[player->side];
    register Node *node;
    register Vec4 *v;

    trail->height = player->life;
    node = &trail->origin;
    node->active = 0;
    node->timer = 0;
    node->alpha = 254;
    v = &node->place;
    v->x = 0.39999997f;
    v->y = -1.5999998f;
    v->z = 0.0f;
    v = &node->speed;
    v->x = 0.0f;
    v->y = (-(rand() & 15) - 15) * 0.001f;
    v->z = 0.0f;
    v = node->corners;
    v[8].x = v[9].x = v[10].x = v[11].x = v[5].x = v[7].x = v[12].x = v[13].x = v[14].x = v[15].x =
        player->life * 1.9999998f / SC_MAX_LIFE;
    trail->last = 0;
    trail->first = 0;
    trail->free = ++node;
    node->prev = 0;
    for (i = 0; i < 6; i++) {
        node->next = node + 1;
        node->next->prev = node;
        node = node->next;
    }
    node->next = 0;
}
