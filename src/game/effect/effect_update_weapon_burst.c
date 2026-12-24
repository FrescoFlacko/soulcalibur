/* @unit 8c0b2f60-8c0b36a0 -round=zero -speed */
/* Moves and draws the sparks a weapon sheds. */
#include <machine.h>
#include "game/sc_ui_defs.h"

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

#define sqrtf(x) _builtin_sqrtf(x)
#define fsca(a, s, c) _builtin_fsca(a, s, c)

typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    float m[4][4];
} Mtx;

/* A strip vertex as the graphics chip reads it. */
typedef struct {
    unsigned int parameter;
    float x, y, z;
    float u, v;
    unsigned int color;
    unsigned int offset;
} Vertex;

/* A rectangle. */
typedef struct {
    unsigned int parameter;
    float ax, ay, az;
    float bx, by, bz;
    float cx, cy;
    float cz; /* 0x24 */
    float dx, dy;
    int unk_30;
    int auv, buv, cuv; /* 0x34 */
} Quad;

typedef struct {
    unsigned int parameter, mode, unk_08, texture;
    unsigned int color, offset;
    int unk_18[2];
} Header;

typedef struct {
    unsigned char texture, palette, source;
    int auv, buv; /* 0x04 */
    int unk_0C;
    int cuv; /* 0x10 */
} Image;

typedef struct {
    int unk_00[2];
    unsigned int format;
    int unk_0C[4];
    unsigned int address; /* 0x1C */
    int unk_20[2];
} Texture;

typedef struct {
    Texture texture;
    int unk_28[6];
} Page;

typedef struct {
    Mtx matrix;
} Joint;

typedef struct {
    int unk_00[6];
    Page page[6];
    char unk_198[0x1D4 - 0x198];
    Joint *joint; /* 0x1D4 */
} Book;

typedef struct {
    char unk_0000[23964];
    Book *model; /* 0x5D9C */
    int hidden[2]; /* 0x5DA0 */
    char unk_5DA8[0x7AC8 - 0x5DA8];
    int tick; /* 0x7AC8 */
    char unk_7ACC[0x7E98 - 0x7ACC];
    int ringout_phase;
} Player;

typedef struct {
    float x, y, z;
    int count;
} Source;

/* One drifting picture. */
typedef struct Node {
    struct Node *prev, *next;
    Source *source; /* 0x08 */
    float x, y, z; /* 0x0C */
    union {
        int life;
        float w;
    } u;
    Player *player; /* 0x1C */
    int kind; /* 0x20 */
    short angle, spin;
    float size, growth; /* 0x28 */
    Image *image; /* 0x30 */
    int palette;
} Node; /* 0x38 bytes */

typedef struct {
    float x, y, z;
    union {
        int life;
        float w;
    } u;
} Point;

typedef struct {
    Node *free;
    Node *used;
    Node *tail;
    Node node[64];
    int count; /* 0xE0C */
} Effect;

typedef struct {
    int unk_000[65];
    unsigned int even[128]; /* 0x104 */
    unsigned int slow[15]; /* 0x304 */
    unsigned int still; /* 0x340 */
    unsigned int slower[16]; /* 0x344 */
} Colors;

typedef struct {
    char unk_000[0x1AC];
    int stage; /* 0x1AC */
} Game;

extern Mtx g_view_matrix;
extern unsigned int *g_vertex_buffer_desc;
extern float k_float_max;
extern int g_system_paused;
extern int g_system_effects_alternate;
extern int g_system_tick_parity;
extern int math_project_point(Vec4 *from, Vec4 *to);
typedef struct {
    float x, y, z;
    union {
        float w;
        int life;
    } u;
} Place;

/* One spark of a burst. */
typedef struct Spark {
    struct Spark *prev, *next;
    Place speed; /* 0x08 */
    Place place; /* 0x18 */
} Spark; /* 0x28 bytes */

typedef struct {
    Spark *free;
    Spark *used;
    Spark *tail;
    Spark node[64];
    Player *player; /* 0xA0C */
    Mtx matrix; /* 0xA10 */
    Vec4 *scale; /* 0xA50 */
    float size;
    int unk_A58;
    int count; /* 0xA5C */
    int active;
    int part; /* 0xA64 */
    int life;
    int kind; /* 0xA6C */
    int tick;
    Image *image; /* 0xA74 */
    int palette;
    int mask; /* 0xA7C */
} Shower;

typedef struct {
    Mtx matrix;
    int unk_40[4];
    unsigned short angle; /* 0x50 */
} Work;

typedef struct {
    int unk_000[280];
    int split, area; /* 0x460 */
} System;

extern System g_system;
typedef struct {
    int unk_000[4];
    float view_scale; /* 0x010 */
    float unk_014, width, screen_scale_y; /* 0x018 */
    char unk_020[0x54 - 0x20];
    Mtx view; /* 0x054 */
    char unk_094[0x6F4 - 0x94];
    char *list; /* 0x6F4 */
} Graphics;

extern Graphics g_render_state;
extern Work g_effect_scratch_matrix;
extern int g_effect_frame_count;
extern Vec4 g_effect_scratch_vec;
extern Vec4 g_effect_bolt_table[64];
extern Image g_burst_special_images[];
extern unsigned int g_effect_fade_colors[];
extern void math_mtx_mul(Mtx *to, Mtx *a, Mtx *b);
extern void math_matrix_scale_axes(Mtx *matrix, Vec4 *scale);
extern void math_mtx_rot_x(Mtx *matrix, float turn);
extern void math_mtx_mul_rot(Mtx *a, Mtx *b, Mtx *to);
extern void render_build_sprite_quad(Quad *quad, Vec4 *place, float width, float height);
extern Header *render_begin_sprites(Header *header, Image *image, int palette, unsigned int color,
                                    unsigned int mode, Player *player);

/* Shed sparks from a moving joint, then move and draw them; -1 when all are gone. */
int effect_update_weapon_burst(Shower *list)
{
    register Mtx *work;
    register Spark *spare;
    register Image *image;
    register Spark *other;
    register float height;
    register Spark *node;
    register int life;
    register Spark *prev;
    Quad *quad;
    register float scale;
    register Place *speed;
    register Spark *next;
    int i;
    Image *special;
    int total;
    Vec4 *table;
    unsigned int mode;
    register Vec4 *point;
    register Mtx *matrix;
    int palette;
    register int index;
    register int turn;
    register int count;
    register int shown;
    register float *axis;
    float x;
    float y;
    float z;
    register float force;
    register float w;
    register Place *place;
    register float size;
    unsigned int *start;
    Player *player;
    int tick;

    player = list->player;
    if (!g_system_paused) {
        /* Place the emitter on the weapon joint. */
        turn = g_effect_frame_count & list->mask;
        matrix = &player->model->joint->matrix + (list->part + turn);
        if (turn >= 2)
            turn = 1;
        if (0) {
            matrix = 0;
        } /* SHC regalloc barrier */
        axis = (float *)matrix;
        axis = &axis[(list->kind & 3) * 4];
        x = *axis++;
        y = *axis++;
        z = *axis;
        work = &g_effect_scratch_matrix.matrix;
        math_mtx_mul(work, matrix, &list->matrix);
        math_matrix_scale_axes(work, &list->scale[turn]);
        ld_ext((float *)work);
        table = g_effect_bolt_table;
        /* New sparks: 1 or 2 per frame, then one every fourth frame near the end. */
        if ((unsigned int)list->life >= 32)
            count = (g_effect_frame_count & 1) + 1;
        else
            count = (g_effect_frame_count & 3) == 3;
        for (i = 0; i < count; i++) {
            if (list->active >= list->count || (spare = list->free) == list->used)
                break;
            other = spare->next;
            list->free = other;
            other->prev = 0;
            prev = list->tail;
            spare->prev = prev;
            spare->next = 0;
            if (!list->used)
                list->used = spare;
            prev->next = list->tail = spare;
            index = ((unsigned int)spare - (unsigned int)list->node) / sizeof(Spark);
            list->active++;
            /* Start speed along the chosen axis; the position follows it in memory. */
            place = &spare->speed;
            ftrv((float *)&table[index], (float *)(place + 1));
            place->u.life = life = (index & 7) + 9;
            if (list->kind & 4)
                life = -life;
            force *= life * 0.001f;
            if ((list->kind & 3) != 3) {
                place->x = x * force;
                place->y = y * force;
                place->z = z * force;
                place++;
                if (i & 1) {
                    force *= 16.0f;
                    place->x += x * force;
                    place->y += y * force;
                    place->z += z * force;
                }
            } else {
                place->x = place->y = place->z = 0.0f;
                place++;
            }
            if (player->ringout_phase <= SC_RINGOUT_TEETERING)
                place->y = place->y < 0.0f ? -place->y : place->y;
        }
    }
    total = 0;
    /* Nothing is drawn while that weapon is hidden. */
    if (list->part >= 96)
        shown = player->hidden[1] ? 0 : 1;
    else
        shown = player->hidden[0] ? 0 : 1;
    ld_ext(&g_view_matrix);
    start = g_vertex_buffer_desc + SC_LIST_TRANSLUCENT;
    QACR0 = (QACR1 = *start >> 24);
    quad = (Quad *)((*start & QUEUE_OFFSET) | STORE_QUEUE);
    node = list->used;
    point = &g_effect_scratch_vec;
    special = g_burst_special_images;
    /* Draw each spark, then move it. */
    while (node) {
        speed = &node->speed;
        place = &node->place;
        life = speed->u.life - 1;
        if (shown && !math_project_point((Vec4 *)place, point)) {
            image = list->image;
            if (image == special && life < 4) {
                palette = 52;
                mode = 0x0C000000;
            } else {
                palette = list->palette;
                mode = SC_BLEND_ADD;
            }
            image += life;
            image->texture;
            image->palette;
            quad = (Quad *)render_begin_sprites((Header *)quad, image, palette,
                                                g_effect_fade_colors[life], mode, player);
            w = point->w;
            if (w != k_float_max) {
                point->z = w;
                scale = g_render_state.view_scale * (life * 4 * 0.001f + list->size) * w;
                size = scale * scale;
                total += (size < 0.0f ? -size : size) * 2.0f;
                height = scale * g_render_state.screen_scale_y;
                scale *= g_render_state.width;
                render_build_sprite_quad(quad, point, scale, height);
                quad->auv = image->auv;
                while (0) {
                } /* SHC regalloc barrier */
                quad->buv = image->buv;
                quad->cuv = image->cuv;
                while (0) {
                } /* SHC regalloc barrier */
                prefetch((char *)quad + SC_CACHE_LINE);
                quad++;
            }
        }
        if (!g_system_paused) {
            if (list->kind != 3)
                speed->y += life / 4 * 0.001f;
            place->x += speed->x;
            place->y += speed->y;
            place->z += speed->z;
            speed->x -= speed->x / 8.0f;
            speed->y -= speed->y / 8.0f;
            speed->z -= speed->z / 8.0f;
            speed->u.life = life;
            /* Spark burnt out or below the ground: back to the free list. */
            if (!life || !(place->y > 0.0f)) {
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
            }
        }
        node = node->next;
    }
    /* Keep the vertices, except on the skipped frames of alternating effects. */
    if (!g_system_effects_alternate || (((int *)list)[-2] & 1) == g_system_tick_parity) {
        register unsigned int word = QUEUE_AREA;

        *start = (word & *start) | ((unsigned int)quad & QUEUE_OFFSET);
    }
    g_system.area += total;
    if (!g_system_paused) {
        /* Age the effect and turn the emitter. */
        tick = player->tick;
        if (tick != list->tick) {
            if (list->life == -256)
                list->life = -1;
            else
                list->life--;
        }
        if (!list->life)
            list->count = 0;
        list->tick = tick;
        work = &g_effect_scratch_matrix.matrix;
        math_mtx_rot_x(work, (float)(unsigned int)g_effect_scratch_matrix.angle / SC_ANGLE_UNITS);
        matrix = &list->matrix;
        math_mtx_mul_rot(matrix, work, matrix);
    }
    if (!list->count && !list->active)
        return -1;
    return 0;
}
