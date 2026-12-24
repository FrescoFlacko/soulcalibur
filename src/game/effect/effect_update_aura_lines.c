/* @unit 8c0b3810-8c0b3ce0 -round=zero -speed */
/* Moves and draws the lines of an aura. */
#include <machine.h>

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    float x, y, z;
    union {
        float w;
        int time;
    } u;
} Place;

typedef struct Node {
    struct Node *prev;
    struct Node *next;
    Place *key; /* 0x08 */
    Place place[2]; /* 0x0C */
} Node; /* 0x2C bytes */

typedef struct {
    float x, y, z;
    int count;
} Source;

typedef struct {
    float m[3][4];
    float x, y, z, w;
} Mtx;

typedef struct {
    unsigned int v[2];
} Look;

typedef struct Quad Quad;

typedef struct {
    Node *free;
    Node *used;
    Node *tail;
    Node node[64];
    char *player; /* 0xB0C */
    Source *source; /* 0xB10 */
    Mtx matrix; /* 0xB14 */
    int still; /* 0xB54 */
    int look; /* 0xB58 */
    int count; /* 0xB5C */
    int time; /* 0xB60 */
    int active; /* 0xB64 */
} Trails;

extern int g_system_game_frame, g_system_paused, g_system_effects_alternate, g_system_tick_parity;
extern Place g_aura_start_points[2][64], g_aura_velocities[2][64];
extern Look g_effect_hue_colors[];
extern Mtx g_effect_scratch_matrix, g_view_matrix;
extern Place g_effect_points[2];
extern char *g_vertex_buffer_desc;
extern void math_mtx_mul(Mtx *to, Mtx *a, Mtx *b);
extern int math_project_point(Place *from, Place *to);
extern Quad *render_begin_color_strips(Quad *quad);
extern Quad *render_draw_arrow_head(Quad *quad, Place *from, Place *to, Look *look);
extern void effect_spawn_drift_picture(char *player, Source *source, int packed);

/* Release up to 16 trail points a frame, move them and draw each as a line; -1 when it is over.
 * The statements that only read (`list->free;`, `last->x;`, `keys->x;`) and the empty loops emit no
 * code: they weight the register allocator and stand in for uses the original had. */
int effect_update_aura_lines(Trails *list)
{
    register Node *node;
    Node *spare;
    Node **hold;
    register Node *other;
    register Node *next;
    register Source *source;
    register Mtx *matrix;
    Mtx *work;
    register Place *now;
    register Place *last;
    register Place *key;
    int frame;
    register Place *keys;
    register Place *rates;
    register Place *point;
    unsigned int *start;
    Quad *quad;
    register int look;
    int index;
    register unsigned int slot;
    register int side;
    register int half;
    register int i;

    hold = &spare;
    list->free;
    side = g_system_game_frame & 1;
    if (!g_system_paused) {
        keys = g_aura_start_points[side];
        rates = g_aura_velocities[side];
        for (i = 0; i < 16; i++) {
            if (!list->count || (spare = list->free) == list->used)
                break;
            other = spare->next;
            list->free = other;
            other->prev = 0;
            next = list->tail;
            spare->prev = next;
            spare->next = 0;
            if (!list->used)
                list->used = spare;
            next->next = list->tail = spare;
            list->active++;
            list->count--;
            slot = ((unsigned int)spare - (unsigned int)list->node) / sizeof(Node);
            spare->key = &keys[slot];
            if (list->still) {
                spare->place[0] = spare->place[1] = keys[slot];
                spare->place[0].u.time = rates[slot].u.time;
            } else
                spare->place[0] = spare->place[1] = rates[slot];
        }
    }
    rates = g_aura_velocities[side];
    keys = g_aura_start_points[side];
    matrix = &list->matrix;
    source = list->source;
    matrix->x = source->x;
    matrix->y = source->y;
    matrix->z = source->z;
    work = &g_effect_scratch_matrix;
    math_mtx_mul(work, &g_view_matrix, matrix);
    point = g_effect_points;
    ld_ext((float *)work);
    start = (unsigned int *)(g_vertex_buffer_desc + 8);
    QACR0 = (QACR1 = *start >> 24);
    quad = (Quad *)((*start & QUEUE_OFFSET) | STORE_QUEUE);
    node = list->used;
    while (node) {
        frame = g_system_game_frame;
        half = (2 & frame) >> 1;
        now = &node->place[half];
        last = &node->place[1 - half];
        key = node->key;
        half = 1 & frame;
        if (!g_system_paused && !half) {
            if (list->still) {
                if (!--node->place[0].u.time) {
                    half = key->u.time;
                    key = &keys[half];
                    node->key = key;
                    *last = *key;
                    *now = *key;
                    node->place[0].u.time = rates[half].u.time;
                }
                now->x = key->x * 2.0f + last->x;
                now->y = key->y * 2.0f + last->y;
                now->z = key->z * 2.0f + last->z;
            } else {
                if (!--node->place[0].u.time) {
                    index = key->u.time;
                    key = &keys[index];
                    node->key = key;
                    *now = *last = rates[index];
                }
                now->x = last->x - key->x;
                now->y = last->y - key->y;
                now->z = last->z - key->z;
            }
        }
        look = now->u.time;
        now->u.w = 1.0f;
        math_project_point(now, point);
        now->u.time = look;
        look = last->u.time;
        last->u.w = 1.0f;
        math_project_point(last, (Place *)((int)point + 16));
        last->u.time = look;
        if (!list->look)
            look = key->u.time & 15;
        else
            look = list->look + (key->u.time & 1);
        look <<= 3;
        look += (int)g_effect_hue_colors;
        while (0) {
        } /* SHC regalloc barrier */
        quad = render_begin_color_strips(quad);
        quad = render_draw_arrow_head(quad, point, point + 1, (Look *)look);
        node = node->next;
    }
    if (!g_system_effects_alternate || (((int *)list)[-2] & 1) == g_system_tick_parity) {
        unsigned int word = QUEUE_AREA;

        *start = (word & *start) | ((unsigned int)quad & QUEUE_OFFSET);
    }
    if (!g_system_paused) {
        list->time--;
        if (list->time == 12)
            effect_spawn_drift_picture(list->player, list->source, 0x8081);
    }
    if (list->time <= 0) {
        last->x;
        keys->x;
        list->source->count--;
        return -1;
    }
    return 0;
}
