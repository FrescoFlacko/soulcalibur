/* @unit 8c0aece0-8c0af180 -round=zero -speed */
/* Moves and draws the dust under a fighter. */
#include <machine.h>
#include "game/sc_ui_defs.h"

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    float v;
} Coord;

typedef struct {
    Coord x, y, z;
    float w;
} Vec4;

typedef struct {
    Coord x, y, z;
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
    Place place; /* 0x08 */
    Image *image; /* 0x18 */
} Node;

typedef struct {
    float m[3][4];
    Vec4 place;
} Bone;

typedef struct {
    char unk_000[0x1D4];
    Bone *bone;
} Model;

typedef struct {
    char unk_0000[0x5C30];
    int character; /* 0x5C30 */
    char unk_5C34[0x5D9C - 0x5C34];
    Model *model; /* 0x5D9C */
    char unk_5DA0[0x7E98 - 0x5DA0];
    int ringout_phase;
} Player;

typedef struct {
    Node *free;
    Node *used;
    Node *tail;
    Node node[64];
    Player *player; /* 0x70C */
    int count; /* 0x710 */
    int active;
    int parts; /* 0x718 */
    int part;
    int style; /* 0x720 */
    float scale;
} Dust;

typedef struct {
    unsigned int parameter;
    float place[12];
    Texel uv[3]; /* 0x34 */
} Quad;

extern int g_system_game_frame, g_system_paused, g_system_effects_alternate, g_system_tick_parity;
extern Vec4 g_effect_scratch_vec;
extern int g_effect_bone_table[];
extern int g_stage_id;
extern Image g_dust_images[], g_smoke_puff_images[], g_smoke_images_b[];
extern unsigned int g_effect_fade_colors[];
extern float k_float_max;

typedef struct {
    int unk_000[49];
    int side; /* 0x0C4 */
    int unk_0C8[19];
    int frame, paused; /* 0x114 */
    int unk_11C[209];
    int split, area; /* 0x460 */
} System;

extern System g_system;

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
extern int math_project_point(Vec4 *from, Vec4 *to);
extern Quad *render_begin_sprites(Quad *quad, Image *image, int palette, unsigned int color,
                                  unsigned int mode, Player *player);
extern void render_build_sprite_quad(Quad *quad, float width, float height, Vec4 *place);

/* Raise dust from one more bone after another and draw it; -1 when it has settled.
 * The statements that only read (`gold->texture;`, `((Node *)still)->prev;`) emit no code:
 * they weight the register allocator and stand in for uses the original had. */
int effect_update_dust(Dust *list)
{
    register Node *node;
    Node *spare;
    Node **hold; /* keeps `spare` in memory */
    register Node *next;
    register Node *prev;
    register Node *other;
    register Player *player;
    register Place *place;
    register Vec4 *bone;
    register Bone *bones;
    register Vec4 *point;
    unsigned int *start;
    register Quad *quad;
    register Image *image;
    register int side;
    int area;
    register int life;
    register int i;
    Image *small;
    Image *large;
    Image *gold;
    Image *blue;
    int base;
    int index;
    Image *first;
    int still;
    register float w;
    float scale;
    float height;
    register float size;

    hold = &spare;
    side = g_system_game_frame & 1;
    player = list->player;
    if (!g_system_paused) {
        bones = player->model->bone;
        gold = g_smoke_puff_images;
        i = 0;
        gold->texture;
        blue = g_smoke_images_b;
        base = (int)g_dust_images;
        large = (Image *)base + 10;
        small = (Image *)base;
        first = (Image *)base;
        first->texture;
        for (; i < 4; i++) {
            if (!list->count || (spare = list->free) == list->used)
                break;
            if (list->parts & 1) {
                other = spare->next;
                list->free = other;
                other->prev = 0;
                prev = list->tail;
                spare->prev = prev;
                spare->next = 0;
                if (!list->used)
                    list->used = spare;
                prev->next = list->tail = spare;
                list->active++;
                index = g_effect_bone_table[list->part];
                place = &spare->place;
                bone = &bones[index].place;
                place->x = bone->x;
                if (player->ringout_phase <= SC_RINGOUT_TEETERING)
                    place->y.v = 0.128f;
                else
                    place->y = bone->y;
                place->z = bone->z;
                if (list->style < 0)
                    place->u.life = 16;
                else
                    place->u.life = 10;
                if (list->style < 0) {
                    if (g_stage_id == SC_STAGE_HARBOR_OF_SOULS)
                        spare->image = gold;
                    else
                        spare->image = blue;
                } else if (list->style)
                    spare->image = large;
                else
                    spare->image = small;
            }
            gold->palette;
            small->texture;
            list->parts >>= 1;
            list->part++;
            list->count--;
        }
    }
    area = 0;
    ld_ext(g_render_state.view);
    start = (unsigned int *)(g_render_state.list + 8);
    QACR0 = (QACR1 = *start >> 24);
    quad = (Quad *)((*start & QUEUE_OFFSET) | STORE_QUEUE);
    point = &g_effect_scratch_vec;
    node = list->used;
    still = !side;
    while (node) {
        place = &node->place;
        ((Node *)still)->prev;
        life = place->u.life - 1;
        place->u.w = 1.0f;
        math_project_point((Vec4 *)place, point);
        image = &node->image[life];
        quad =
            render_begin_sprites(quad, image, -1, g_effect_fade_colors[life], SC_BLEND_ADD, player);
        w = point->w;
        if (w != k_float_max) {
            point->z.v = w * 1.2f;
            scale = g_render_state.view_scale * list->scale * w;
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
            if (list->player->character != SC_CHAR_INFERNO)
                place->y.v += 0.004f;
            if (!life || !(place->y.v > 0.0f)) {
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
        } else
            life++;
        place->u.life = life;
        node = node->next;
    }
    if (!g_system_effects_alternate || (((int *)list)[-2] & 1) == g_system_tick_parity) {
        register unsigned int word = QUEUE_AREA;

        *start = (word & *start) | ((unsigned int)quad & QUEUE_OFFSET);
    }
    ((Node *)area)->prev;
    g_system.area += area;
    if (!list->active && !list->count)
        return -1;
    return 0;
}
