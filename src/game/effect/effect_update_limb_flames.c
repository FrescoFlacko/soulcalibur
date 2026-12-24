/* @unit 8c0b2000-8c0b26e0 -round=zero -speed */
/* Moves and draws the flames along the limbs. */
#include <machine.h>
#include <umachine.h>
#include <private.h>
#include "game/sc_ui_defs.h"

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    char zz;
} Zz;
typedef struct {
    unsigned int v;
} Uv;

typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    float m[3][4];
    Vec4 place;
} Mtx;

typedef struct {
    unsigned char texture, palette, source;
    Uv uv[4]; /* 0x04 */
} Image;

typedef struct Node {
    struct Node *prev;
    struct Node *next;
    int life; /* 0x08 */
    Image *image;
    int bone; /* 0x10 */
    Vec4 *line;
} Node;

typedef struct {
    char unk_000[0x1D4];
    Mtx *bone;
} Model;

typedef struct {
    char unk_0000[0x5D40];
    int style; /* 0x5D40 */
    char unk_5D44[0x5D9C - 0x5D44];
    Model *model; /* 0x5D9C */
    int hidden, unk_5DA4;
} Fighter;

typedef struct {
    Node *free;
    Node *used;
    Node *tail;
    Node node[64];
    Fighter *fighter; /* 0x60C */
    int count; /* 0x610 */
    int active;
    int parts; /* 0x618 */
    int part;
    int style; /* 0x620 */
    int palette;
    int steady; /* 0x628 */
} Flames;

typedef struct {
    unsigned int parameter;
    float ax, ay, az, bx, by, bz, cx, cy, cz, dx, dy, dz;
    Uv uv[3]; /* 0x34 */
} Quad;

typedef struct {
    int unk_000[4];
    float view_scale; /* 0x010 */
    float unk_014, width, screen_scale_y; /* 0x018 */
    char unk_020[0x54 - 0x20];
    float view[4][4]; /* 0x054 */
    char unk_094[0x6F4 - 0x94];
    char *list; /* 0x6F4 */
} Graphics;

extern int g_system_paused, g_system_effects_alternate, g_system_tick_parity;
typedef struct {
    int unk_00[5];
    Vec4 point; /* 0x14 */
    float matrix[4][4];
    int unk_64[4];
    int random; /* 0x74 */
} Work;

typedef struct {
    int v;
} Rnd;
extern volatile int g_effect_frame_count;
extern int g_effect_bone_table[];
extern Image *g_flame_image_table[];
extern Image g_limb_flame_images[];
extern Vec4 *g_weapon_glow_points[], *g_limb_flame_offsets[];
extern unsigned int g_effect_fade_colors[];
extern Vec4 g_effect_points[];
extern Mtx g_effect_scratch_matrix, g_view_matrix;
extern Graphics g_render_state;
typedef struct {
    char unk_000[0x460];
    int split, area; /* 0x460 */
} System;

extern System g_system;
extern char *g_vertex_buffer_desc;

extern void math_mtx_mul(Mtx *out, Mtx *a, Mtx *b);
extern int math_project_points(Vec4 *from, Vec4 *to, int count);
extern Quad *render_begin_sprites(Quad *quad, Image *image, int palette, unsigned int color,
                                  unsigned int mode, Fighter *fighter);
extern float atan2f(float y, float x);

void effect_build_streak_quad(Quad *out, Vec4 *p, float x, float y);

/* Set light to one more limb each frame and draw the streaks of flame along them; -1 when they are out. */
#define LT tLT
#define BT tBT
#define ET tET
#define IT tIT
/* The statements marked d make no code: they only weigh on the register allocator. */
int effect_update_limb_flames(Flames *list)
{
    unsigned int color;
    int hue;
    register int ink;
    int limit;
    register Node *prev;
    register Vec4 *line;
    Mtx *view;
    Image *base;
    register Vec4 *segment;
    float height;
    Node *spare;
    int area;
    Vec4 *lines;
    Quad *quad;
    register Image *image;
    register Node **hold;
    int *tBT;
    Node *other;
    register int hidden;
    Vec4 **tLT;
    register Node *node;
    register int i;
    unsigned int *start;
    register Mtx *bones;
    Image **tIT;
    register int part;
    register float size;
    register Node *next;
    register int visible;
    Vec4 *end;
    register float depth;
    int index;
    register int frame;
    register Vec4 *points;
    float w;
    int one;
    register float scale;
    register Fighter *fighter;
    Vec4 **tET;


    fighter = list->fighter;
    hold = &spare;
    if (!g_system_paused) {

        one = 1;
        tET = g_limb_flame_offsets;
        tBT = g_effect_bone_table;
        tIT = g_flame_image_table;
        i = 0;
        limit = 30;
        tLT = g_weapon_glow_points;
        for (; i < one; i++) {
            if (!list->count || (spare = list->free) == list->used)
                break;
            if (list->parts & one) {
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
                if (!list->steady)
                    spare->life = (g_effect_frame_count & 15) + 17;
                else
                    spare->life = -1;
                part = list->part;
                spare->bone = BT[part];
                if (part >= limit) {
                    part -= limit;
                    part ^= one;
                    lines = LT[fighter->style];
                    spare->line = part * 2 + lines;
                } else
                    spare->line = ET[part - 2];
                spare->image = IT[list->style];
                if (!list->style && (g_effect_frame_count & 1))
                    spare->image += 16;
            }
            list->parts >>= 1;
            list->part++;
            list->count--;
        }
    }
    area = 0;
    bones = fighter->model->bone;
    if (!fighter->hidden && fighter->unk_5DA4)
        visible = 0;
    else
        visible = 1;
    start = (unsigned int *)(g_vertex_buffer_desc + 8);
    ((Zz *)visible)->zz;
    QACR0 = (QACR1 = *start >> 24);
    quad = (Quad *)((*start & QUEUE_OFFSET) | STORE_QUEUE);
    node = list->used;
    points = g_effect_points;
    end = points + 1;
    node->prev;
    while (node) {
        if (visible) {
            view = &g_effect_scratch_matrix;
            math_mtx_mul(view, &g_view_matrix, &bones[node->bone]);
            ld_ext((void *)view);
            if (node->bone >= 96)
                depth = 1.08f;
            else
                depth = 1.1f;
            line = node->line;
            w = line->w;
            line->w = 1.0f;
            hidden = math_project_points(line, points, 2);
            line->w = w;
            if (!hidden) {
                if (node->image == g_limb_flame_images)
                    index = (node->life - 1) & 63;
                else
                    index = ((node->life - 1) & 127) / 2;
                frame = 15 & index;
                color = g_effect_fade_colors[frame];
                index >>= 4;
                image = base = node->image;
                image += frame;
                if (base == g_limb_flame_images)
                    image->texture = index + 140;
                size = (points->z + end->z) / 2.0f;
                if (0)
                    size = 0; /* SHC regalloc barrier */
                size = 1.0f / size;
                depth *= size;
                points->z = depth;
                scale = g_render_state.view_scale * line->w * size;
                size = scale * scale;
                area += (size < 0.0f ? -size : size) * 2.0f;
                height = scale;
                height *= g_render_state.screen_scale_y;
                scale *= g_render_state.width;
                quad =
                    render_begin_sprites(quad, image, list->palette, color, SC_BLEND_ADD, fighter);
                segment = points;
                points = segment;
                effect_build_streak_quad(quad, segment, scale, height);
                quad->uv[0] = image->uv[0];
                quad->uv[1] = image->uv[1];
                quad->uv[2] = image->uv[3];
                prefetch((char *)quad + SC_CACHE_LINE);
                quad++;
            }
        }
        if (!g_system_paused) {
            if (node->life == -256)
                node->life = -1;
            else
                node->life--;
            if (!node->life) {
                next = node->next;
                prev = node->prev;
                if (prev) {
                    if (node == list->used)
                        list->used = next;
                    prev->next = next;
                    if (!next)
                        list->tail = prev;
                    else
                        next->prev = prev;
                    if (0) {
                        hue = g_system_paused;
                        g_system_paused = hue;
                    } /* SHC regalloc barrier */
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
        unsigned int word = QUEUE_AREA;

        *start = (word & *start) | ((unsigned int)quad & QUEUE_OFFSET);
        fighter->style;
    }
    g_system.area += area;
    node->prev;
    points->x;
    if (!list->active && !list->count)
        return -1;
    return 0;
}

/* The two triangles of a streak as wide as (x, y) around the line p. */
void effect_build_streak_quad(register Quad *out, Vec4 *start, float x, float y)
{
    register float start_x;
    register float end_x;
    register float start_y;
    register float end_y;
    register float dx;
    register float dy;
    float sine;
    float cosine;
    float turn;
    Vec4 *end = start + 1;

    out->parameter = SC_TA_VERTEX_END;
    out->az = out->bz = out->cz = start->z;
    start_x = start->x;
    start_y = start->y;
    end_y = end->y;
    end_x = end->x;
    dx = end_x - start_x;
    dy = end_y - start_y;
    if (dx * dx + dy * dy <= x * x + y * y) {
        start_x = dx / 2.0f + start_x;
        start_y = dy / 2.0f + start_y;
        out->ax = start_x - x;
        out->ay = start_y - y;
        out->bx = start_x + x;
        out->by = start_y - y;
        out->cx = start_x + x;
        prefetch(out);
        out->cy = start_y + y;
        out->dx = start_x - x;
        out->dy = start_y + y;
    } else {
        turn = atan2f(dy, dx);
        turn *= 0.159154937f;
        fsca((int)(turn * SC_ANGLE_UNITS), &sine, &cosine);
        x *= sine;
        y *= cosine;
        out->ax = start_x - x;
        out->ay = start_y + y;
        out->bx = start_x + x;
        out->by = start_y - y;
        out->cx = end_x + x;
        prefetch(out);
        out->cy = end_y - y;
        out->dx = end_x - x;
        out->dy = end_y + y;
    }
}
