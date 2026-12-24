/* @unit 8c0af880-8c0afc60 -round=zero -speed */
/* Moves and draws the sparks of metal on metal. */
#include <machine.h>
#include "game/sc_ui_defs.h"

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    float x, y, z, w;
} Vec4;

typedef struct {
    float x, y, z;
    int landed;
} Speed;

typedef struct Node {
    struct Node *prev;
    struct Node *next;
    Speed speed; /* 0x08 */
    Vec4 place[2]; /* 0x18 */
} Node;

typedef struct {
    float m[4][4];
} Mtx;

typedef struct {
    Node *free;
    Node *used;
    Node *tail;
    Node node[64];
    void *owner; /* 0xE0C */
    Mtx turn; /* 0xE10 */
    Mtx place; /* 0xE50 */
    int count; /* 0xE90 */
    int active;
} Trail;

typedef struct {
    unsigned int color[2];
} Shade;

typedef struct {
    float x, y, unk_08, z;
} Place;

extern int g_system_game_frame, g_system_paused, g_system_effects_alternate, g_system_tick_parity;
extern Vec4 g_metal_spark_velocities[2][64];
extern Mtx g_effect_scratch_matrix;
extern Vec4 g_effect_points[2];
extern Shade g_effect_hue_colors[];

typedef struct {
    int unk_000[4];
    float unk_010; /* 0x010 */
    float unk_014, width, height; /* 0x018 */
    char unk_020[0x54 - 0x20];
    float view[4][4]; /* 0x054 */
    char unk_094[0x6F4 - 0x94];
    char *list; /* 0x6F4 */
} Graphics;

extern Graphics g_render_state;
extern void math_mtx_mul(Mtx *out, float a[4][4], Mtx *b);
extern int math_project_point(Vec4 *from, Vec4 *to);
extern void *render_begin_color_strips(void *quad);
extern void *render_draw_arrow_head(void *quad, Place *a, Place *b, Shade *shade);

/* Move and draw a trail; -1 when it is over. */
int effect_update_metal_sparks(Trail *list)
{
    register Node *node;
    Node *spare;
    Node **hold; /* keeps `spare` in memory */
    register Node *next;
    register Node *prev;
    register Node *other;
    register Vec4 *table;
    Speed *speed;
    register Speed *motion;
    register Vec4 *place;
    register Vec4 *last;
    register Vec4 *spot;
    register Vec4 *point;
    register unsigned int *start;
    register void *quad;
    register int side;
    register int i;
    float rise;
    Shade *shade;
    register Mtx *matrix;
    register Mtx *view;
    register Vec4 *points;
    register unsigned int word;

    hold = &spare;
    side = g_system_game_frame & 1;
    if (!g_system_paused) {
        table = g_metal_spark_velocities[side];
        matrix = &list->turn;
        rise = matrix->m[3][1];
        ld_ext((float *)matrix);
        for (i = 0; i < 16; i++) {
            if (!list->count || (spare = list->free) == list->used) {
                list->count = 0;
                break;
            }
            other = spare->next;
            list->free = other;
            other->prev = 0;
            other = list->tail;
            spare->prev = other;
            spare->next = 0;
            if (!list->used)
                list->used = spare;
            other->next = list->tail = spare;
            point = &table[((int)spare - (int)list->node) / sizeof(Node)];
            list->active++;
            list->count--;
            motion = &spare->speed;
            spot = (Vec4 *)(motion + 1);
            ftrv((float *)point, (float *)motion);
            spot[0] = *(Vec4 *)motion;
            spot[1] = *(Vec4 *)motion;
            motion->y -= rise;
            motion->landed = 0;
        }
    }
    points = g_effect_points;
    view = &g_effect_scratch_matrix;
    math_mtx_mul(view, g_render_state.view, &list->place);
    ld_ext((float *)view);
    start = (unsigned int *)(g_render_state.list + 8);
    QACR0 = (QACR1 = *start >> 24);
    quad = (void *)((*start & QUEUE_OFFSET) | STORE_QUEUE);
    node = list->used;
    while (node) {
        place = &node->place[side];
        last = &node->place[1 - side];
        speed = &node->speed;
        if (!g_system_paused) {
            place->x = last->x + speed->x;
            place->y = last->y + speed->y;
            place->z = last->z + speed->z;
            speed->y -= 0.008f;
            if (place->y < 0.0f) {
                if (speed->landed) {
                    prev = node->prev;
                    next = node->next;
                    if (prev) {
                        if (node == list->used)
                            list->used = next;
                        prev->next = next;
                        if (!next)
                            list->tail = prev;
                        else
                            next->prev = prev;
                        prev = list->free;
                        list->free = node;
                        node->next = prev;
                        node->prev = 0;
                        prev->prev = node;
                    } else
                        list->used = next;
                    list->active--;
                    node = next;
                    continue;
                } else {
                    speed->landed = 1;
                    speed->y = -(speed->y * 1600.0f) / SC_FIXED_ONE;
                    last->y = 0.0f;
                    place->y = 0.0f;
                }
            }
        }
        math_project_point(place, points);
        math_project_point(last, (Vec4 *)((Place *)points + 1));
        shade = &g_effect_hue_colors[(*(int *)place & 1) + 1];
        quad = render_begin_color_strips(quad);
        quad = render_draw_arrow_head(quad, (Place *)points, (Place *)&points[1], shade);
        node = node->next;
    }
    if (!g_system_effects_alternate || (((int *)list)[-2] & 1) == g_system_tick_parity) {
        word = QUEUE_AREA;
        *start = (word & *start) | ((unsigned int)quad & QUEUE_OFFSET);
    }
    if (!list->active && !list->count)
        return -1;
    return 0;
}
