/* @unit 8c0b28c0-8c0b2f60 -round=zero -speed */
/* Moves and draws flames on a body; also starts the burst of a weapon. */
#include <machine.h>
#include "game/sc_ui_defs.h"

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    unsigned int v;
} Uv;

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
    unsigned char texture, palette, source;
    Uv uv[4]; /* 0x04 */
} Image;

typedef struct Node {
    struct Node *prev;
    struct Node *next;
    Place place; /* 0x08 */
    Image *image; /* 0x18 */
    int bone;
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
    char unk_0000[0x5D9C];
    Model *model; /* 0x5D9C */
} Player;

typedef struct {
    Node *free;
    Node *used;
    Node *tail;
    Node node[64];
    Player *player; /* 0x80C */
    int count; /* 0x810 */
    int active;
    int parts; /* 0x818 */
    int part;
    int style; /* 0x820 */
    int palette;
    int steady; /* 0x828 */
} Flames;

typedef struct {
    unsigned int parameter;
    float place[12];
    Uv uv[3]; /* 0x34 */
} Quad;

typedef struct {
    int unk_00[5];
    Vec4 point; /* 0x14 */
    float matrix[4][4];
    int unk_64[4];
    int random; /* 0x74 */
} Work;

extern int g_system_paused, g_system_effects_alternate, g_system_tick_parity;
typedef struct {
    int unk_000[49];
    int side; /* 0x0C4 */
    int unk_0C8[19];
    int frame, paused; /* 0x114 */
    int unk_11C[209];
    int split, area; /* 0x460 */
} System;

extern System g_system;
extern Work g_file_work;
extern int g_effect_bone_table[];
extern Image *g_flame_image_table[];
extern unsigned int g_body_flame_fade_colors[];
extern float k_float_max;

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

/* Set light to one more bone each frame and draw the flames; -1 when they are out.
 * The statements that only read (`work->random;`, `((Node *)i)->prev;`) emit no code:
 * they weight the register allocator and stand in for uses the original had. */
int effect_update_body_flames(Flames *list)
{
    register Node *node;
    Node *spare;
    Node **hold;
    register Node *next;
    register Node *prev;
    Node *other;
    Work *work;
    register Place *place;
    register Vec4 *bone;
    register Bone *bones;
    register Vec4 *point;
    unsigned int *start;
    Quad *quad;
    register Image *image;
    unsigned int color;
    register int area;
    register int life;
    int i;
    int index;
    float w;
    float scale;
    float height;
    float size;

    hold = &spare;
    work = &g_file_work;
    work->random;
    if (!g_system_paused) {
        for (i = 0; i < 1; i++) {
            ((Node *)i)->prev;
            if (!list->count || (spare = list->free) == list->used)
                break;
            if (list->parts & 1) {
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
                place = &spare->place;
                if (!list->steady)
                    place->u.life = (work->random & 15) + 17;
                else
                    place->u.life = -1;
                spare->bone = g_effect_bone_table[list->part];
                spare->image = g_flame_image_table[list->style];
                if (!list->style && (g_file_work.random & 1))
                    spare->image += 16;
            }
            list->parts >>= 1;
            list->part++;
            ((Image *)i)->texture;
            list->count--;
        }
    }
    area = 0;
    point = &work->point;
    bones = list->player->model->bone;
    ld_ext(g_render_state.view);
    start = (unsigned int *)(g_render_state.list + 8);
    QACR0 = (QACR1 = *start >> 24);
    quad = (Quad *)((*start & QUEUE_OFFSET) | STORE_QUEUE);
    node = list->used;
    while (node) {
        place = &node->place;
        bone = &bones[node->bone].place;
        life = place->u.life - 1;
        place->x = bone->x;
        place->y = bone->y;
        place->z = bone->z;
        place->u.w = 1.0f;
        math_project_point((Vec4 *)place, point);
        index = life & 31;
        color = g_body_flame_fade_colors[index];
        image = &node->image[index / 2];
        w = point->w;
        if (w != k_float_max) {
            point->z = 1.2f * w;
            scale = g_render_state.view_scale * w * (200 * 0.001f);
            size = scale * scale;
            area += (size < 0.0f ? -size : size) * 2.0f;
            height = scale;
            height *= g_render_state.screen_scale_y;
            scale *= g_render_state.width;
            quad =
                render_begin_sprites(quad, image, list->palette, color, SC_BLEND_ADD, list->player);
            render_build_sprite_quad(quad, scale, height, point);
            quad->uv[0] = image->uv[0];
            quad->uv[1] = image->uv[1];
            quad->uv[2] = image->uv[3];
            prefetch((char *)quad + SC_CACHE_LINE);
            quad++;
        }
        if (!g_system_paused) {
            if (!life) {
                prev = node->prev;
                next = node->next;
                if (prev) {
                    if (node == list->used)
                        list->used = next;
                    prev->next = next;
                    ((Node *)life)->prev;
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
            place->u.life = life;
            while (0) {
            } /* SHC regalloc barrier */
        } else {
            life++;
            place->u.life = life;
        }
        node = node->next;
    }
    if (!g_system_effects_alternate || (((int *)list)[-2] & 1) == g_system_tick_parity) {
        unsigned int word = QUEUE_AREA;

        *start = (word & *start) | ((unsigned int)quad & QUEUE_OFFSET);
        node->prev;
    }
    g_system.area += area;
    if (!list->active && !list->count)
        return -1;
    return 0;
}

typedef struct {
    float m[3][4];
    float x, y, z, w;
} Mtx;
typedef struct {
    int unk_00[4];
} Look;
typedef struct {
    int unk_00, unk_04;
} Pair;

typedef struct Spark {
    struct Spark *prev, *next;
    int unk_08[8];
} Spark; /* 0x28 bytes */

typedef struct {
    char unk_0000[0x5BF8];
    short state, unk_5BFA;
    char unk_5BFC[0x5D40 - 0x5BFC];
    int style;
    char unk_5D44[0x7AC8 - 0x5D44];
    int frame;
    int end_frame;
} Fighter;

typedef struct {
    Spark *free;
    Spark *used;
    Spark *tail;
    Spark node[64];
    Fighter *fighter; /* 0xA0C */
    Mtx matrix;
    Look *style; /* 0xA50 */
    Pair size;
    int count; /* 0xA5C */
    int active;
    int kind; /* 0xA64 */
    int time;
    int spark_kind;
    int tick;
    int image;
    int palette;
    int mask;
} Effect;

extern Effect *effect_alloc(int kind);
typedef struct {
    short now, next;
} State;
extern int rand(void);
extern void math_mtx_rot_zyx_bams(Mtx *matrix, int x, int y, int z);
extern int g_effect_image_table[], g_weapon_burst_mode_table[];
extern Look *g_weapon_burst_styles_by_weapon[], *g_weapon_burst_styles[];
extern Pair g_effect_size_table[];
extern unsigned short *g_effect_palette_tables[];
extern int g_effect_quiet_start, g_effect_frame_count;

/* Start a burst (kind, count, time and look packed in `packed`) and link its free list. */
Effect *effect_start_weapon_burst(Fighter *fighter, int packed)
{
    register Effect *effect;
    register Mtx *matrix;
    int flags;
    register int kind;
    register State *state;
    Look *style;
    register int index;
    register unsigned short *table;
    register Spark *node;
    register Spark *last;
    register int i;

    effect = effect_alloc(10);
    if (!effect)
        return 0;
    flags = (unsigned short)packed;
    effect->fighter = fighter;
    matrix = &effect->matrix;
    math_mtx_rot_zyx_bams(matrix, rand() * 2, 0, 0);
    matrix->x = (matrix->y = (matrix->z = 0.0f));
    effect->count = ((3 & (flags >> 10)) + 1) * 8;
    kind = flags & 31;
    effect->kind = g_effect_bone_table[kind + 2];
    if (kind >= 28) {
        kind -= 28;
        kind ^= 1;
        style = g_weapon_burst_styles_by_weapon[fighter->style];
        effect->style = kind + style;
    } else
        effect->style = g_weapon_burst_styles[kind];
    if (!g_effect_quiet_start) {
        kind = 3 & (flags >> 8);
        if (kind == 3) {
            effect->time = fighter->end_frame - fighter->frame;
            if (effect->time <= 0)
                effect->time = 1;
        } else
            effect->time = (kind + 1) * 16;
        effect->mask = 0;
    } else {
        effect->time = -1;
        if (effect->kind == 96)
            effect->mask = g_weapon_burst_mode_table[fighter->style];
        else
            effect->mask = 0;
    }
    effect->tick = fighter->frame;
    effect->spark_kind = (flags >> 5) & 7;
    state = (State *)(&fighter->state);
    effect->image = g_effect_image_table[kind = flags >> 12];
    effect->size = g_effect_size_table[kind];
    if (state->next & 0x4000)
        effect->palette = -1;
    else {
        table = g_effect_palette_tables[1 & (state->next >> 15)];
        index = state->next & 15;
        if (index == 15)
            index = g_effect_frame_count & 15;
        effect->palette = table[index];
        state->next = state->now;
    }
    effect->active = 0;
    node = effect->node;
    effect->free = node;
    effect->used = 0;
    last = 0;
    for (i = 0; i < 63; i++) {
        node->prev = last;
        node->next = node + 1;
        last = node;
        node++;
    }
    effect->tail = node;
    node->prev = last;
    node->next = 0;
    return effect;
}
