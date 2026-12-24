/* @unit 8c0b3ea0-8c0b449e -round=zero -speed */
/* Moves and draws the sparks that leave a joint. */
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
    union {
        float w;
        int life;
    } u;
} Place;

typedef struct {
    unsigned int uv;
} Texel;

typedef struct {
    unsigned char texture, palette, source;
    Texel uv[4]; /* 0x04 */
} Image;

typedef struct Node {
    struct Node *prev;
    struct Node *next;
    Place speed; /* 0x08 */
    Place place; /* 0x18 */
} Node; /* 0x28 bytes */

typedef struct {
    Vec4 axis[4];
} Mtx;

typedef struct {
    char unk_000[0x1D4];
    Mtx *joint;
} Body;

typedef struct {
    char unk_0000[0x5D9C];
    Body *model;
} Fighter;

typedef struct {
    Node *free;
    Node *used;
    Node *tail;
    Node node[64];
    Fighter *fighter; /* 0xA0C */
    Mtx matrix; /* 0xA10 */
    void *scale; /* 0xA50 */
    int count; /* 0xA54 */
    int active; /* 0xA58 */
    int joint; /* 0xA5C */
    int time; /* 0xA60 */
    int flags; /* 0xA64 */
    int side; /* 0xA68 */
    Image *image; /* 0xA6C */
    int palette; /* 0xA70 */
} Sparks;

typedef struct {
    unsigned int parameter;
    float place[12];
    Texel uv[3]; /* 0x34 */
} Quad;

typedef struct {
    Mtx matrix;
    int unk_40[4];
    unsigned short angle; /* 0x50 */
} Work;

typedef struct {
    int unk_000[4];
    float view_scale; /* 0x010 */
    float unk_014, width, screen_scale_y; /* 0x018 */
    char unk_020[0x54 - 0x20];
    float view[4][4]; /* 0x054 */
    char unk_094[0x6F4 - 0x94];
    char *list; /* 0x6F4 */
} Graphics;

extern Graphics g_render_state;
extern int g_system_game_frame, g_system_paused, g_system_effects_alternate, g_system_tick_parity;

typedef struct {
    int unk_000[49];
    int side; /* 0x0C4 */
    int unk_0C8[19];
    int frame, paused; /* 0x114 */
    int unk_11C[209];
    int split, area; /* 0x460 */
} System;

extern System g_system;
extern Work g_effect_scratch_matrix;
extern Vec4 g_effect_scratch_vec;
extern Vec4 g_effect_bolt_table[64];
extern Image g_burst_special_images[];
extern unsigned int g_effect_fade_colors[];
extern float k_float_max;
extern void math_mtx_mul(Mtx *to, Mtx *a, Mtx *b);
extern void math_matrix_scale_axes(Mtx *matrix, void *scale);
extern void math_mtx_rot_x(Mtx *matrix, float index);
extern void math_mtx_mul_rot(Mtx *a, Mtx *b, Mtx *to);
extern int math_project_point(Place *from, Vec4 *to);
extern Quad *render_begin_sprites(Quad *quad, Image *image, int palette, unsigned int color,
                                  unsigned int mode, Fighter *fighter);
extern void render_build_sprite_quad(Quad *quad, float width, float height, Vec4 *place);

/* Throw up to four sparks a frame along one axis of a joint, then move and draw them; -1 when all
 * are gone. The statements that only read (`image->texture;`, `((Node *) still)->prev;`) emit no
 * code: they weight the register allocator and stand in for uses the original had. */
int effect_update_joint_sparks(Sparks *list)
{
    register Node *node;
    Node *spare;
    register Node *next;
    register Node *prev;
    register Node *other;
    Fighter *fighter;
    register Mtx *joint;
    register float *axis;
    register Mtx *work;
    register Place *speed;
    register Place *place;
    register Vec4 *point;
    unsigned int *start;
    register Quad *quad;
    register Image *image;
    int side;
    int area;
    register int palette;
    register unsigned int mode;
    int index;
    register int turn;
    register int life;
    Image *special;
    int still;
    register Mtx *matrix;
    register int i;
    register Vec4 *table;
    register float x;
    register float y;
    register float z;
    register float w;
    register float scale;
    register float height;
    register float size;

    side = g_system_game_frame & 1;
    fighter = list->fighter;
    if (!g_system_paused) {
        joint = fighter->model->joint;
        joint = &joint[list->joint];
        axis = (float *)joint->axis;
        axis += (list->flags & 3) * 4;
        x = *axis++;
        y = *axis++;
        z = *axis;
        work = &g_effect_scratch_matrix.matrix;
        math_mtx_mul(work, joint, &list->matrix);
        math_matrix_scale_axes(work, list->scale);
        ld_ext((float *)work);
        table = g_effect_bolt_table;
        for (i = 0; i < 4; i++) {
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
            index = ((unsigned int)spare - (unsigned int)list->node) / sizeof(Node);
            list->active++;
            life = (index & 7) + 9;
            place = &spare->speed;
            ftrv((float *)&table[index], (float *)(place + 1));
            ((Node *)index)->prev;
            turn = life * 2;
            place->u.life = life;
            if (list->flags & 4)
                turn = -turn;
            scale = turn * 0.001f;
            place->x = x * scale;
            place->y = y * scale;
            place->z = z * scale;
            place++;
            if (i & 1) {
                scale *= 16.0f;
                place->x += scale * x;
                place->z += scale * z;
            }
            place->y = 0.09999999f;
        }
    }
    area = 0;
    ld_ext(g_render_state.view);
    start = (unsigned int *)(g_render_state.list + 8);
    QACR0 = (QACR1 = *start >> 24);
    quad = (Quad *)((*start & QUEUE_OFFSET) | STORE_QUEUE);
    ((Node *)i)->prev;
    node = list->used;
    point = &g_effect_scratch_vec;
    special = g_burst_special_images;
    still = !side;
    ((Node *)still)->prev;
    while (node) {
        speed = &node->speed;
        place = &node->place;
        life = speed->u.life - 1;
        math_project_point(place, point);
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
        quad =
            render_begin_sprites(quad, image, palette, g_effect_fade_colors[life], mode, fighter);
        w = point->w;
        if (w != k_float_max) {
            point->z = w;
            scale = g_render_state.view_scale * (life * 4 * 0.001f + 0.096f) * w;
            size = scale * scale;
            area += (size < 0.0f ? -size : size) * 2.0f;
            height = scale * g_render_state.screen_scale_y;
            scale *= g_render_state.width;
            render_build_sprite_quad(quad, scale, height, point);
            quad->uv[0] = image->uv[0];
            quad->uv[1] = image->uv[1];
            quad->uv[2] = image->uv[3];
            prefetch((char *)quad + SC_CACHE_LINE);
            quad++;
        }
        if (!g_system_paused && still) {
            speed->y += speed->u.life / 8 * 0.001f;
            place->x += speed->x;
            place->y += speed->y;
            place->z += speed->z;
            speed->u.life = life;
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
    if (!g_system_effects_alternate || (((int *)list)[-2] & 1) == g_system_tick_parity) {
        register unsigned int word = QUEUE_AREA;

        *start = (word & *start) | ((unsigned int)quad & QUEUE_OFFSET);
    }
    g_system.area += area;
    if (!g_system_paused) {
        if (side != list->side)
            list->time--;
        if (!list->time)
            list->count = 0;
        list->side = side;
        work = &g_effect_scratch_matrix.matrix;
        math_mtx_rot_x(work, (float)(unsigned int)g_effect_scratch_matrix.angle / SC_ANGLE_UNITS);
        matrix = &list->matrix;
        math_mtx_mul_rot(matrix, work, matrix);
    }
    if (!list->count && !list->active)
        return -1;
    return 0;
}
