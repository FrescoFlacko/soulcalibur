/* @unit 8c0b4f20-8c0b6860 @fill NOP:00 -round=zero -speed */
/* Bursts from the ground, drifting pictures, the glow of a weapon, and the sprite helpers of
   all effects. */
#include <machine.h>
#include "game/sc_ui_defs.h"

#define STRIP_PCW 0x80800002
#define STRIP_ISP 0x8C800000
#define STRIP_TSP 0x8491A0ED
#define SPRITE_TSP 0x91A0ED
#define ADD_BLEND_TSP 0x0C000000
#define PALETTE_SNOW 45
#define PALETTE_DUST 53
#define POOL_NODES 63

#define FROM_EFFECTS 0 /* image->source: the table an image's texture is in */
#define FROM_FIGHTER 1
#define FROM_TEXTURE_SLOTS 2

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
    unsigned int parameter, mode, tsp, texture;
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
    char unk_000[0x100];
    Mtx matrix;
} Joint;

typedef struct {
    int unk_00[6];
    Page page[6];
    char unk_198[0x1D4 - 0x198];
    Joint *joint; /* 0x1D4 */
} Book;

typedef struct {
    float x, y, z;
    int count;
} Source;

typedef struct {
    char unk_0000[0x5920];
    int turn; /* 0x5920 */
    Source source[2]; /* 0x5924 */
    char unk_5944[0x5BFC - 0x5944];
    int mask; /* 0x5BFC */
    char unk_5C00[0x5D40 - 0x5C00];
    int style; /* 0x5D40 */
    char unk_5D44[0x5D9C - 0x5D44];
    Book *model; /* 0x5D9C */
} Player;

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

extern Texture g_effect_textures[];
extern Page g_texture_table[];
extern Effect *g_effect_picture_list;
extern Game g_match;
extern Image *g_drift_image_table;
extern Image g_smoke_puff_images[], g_drift_images[], g_dust_images[];
extern Image g_drift_picture_images[], g_drift_flash_images[], g_drift_shrink_images[],
    g_drift_picture_still_images[];
extern Image *g_drift_smoke_images[];
extern unsigned short g_effect_palette_table[];
extern unsigned int *g_vertex_buffer_desc;
extern Vec4 g_drift_source_offset, g_effect_drift_point;
extern float k_float_max;
extern Colors g_effect_work;
extern int g_system_paused;
extern int g_system_effects_alternate;
extern int g_system_tick_parity;
extern Effect *effect_alloc(int kind);
extern int math_project_point(Vec4 *from, Vec4 *to);
Header *render_begin_sprites(Header *header, Image *image, int palette, unsigned int color,
                             unsigned int mode, Player *player);
void render_build_rotated_quad(Quad *quad, Vec4 *place, float width, float height, int angle);
void render_build_rotated_quad_clamped(Quad *quad, Vec4 *place, float width, float height,
                                       int angle);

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
    Mtx second; /* 0xA50 */
    Vec4 scale; /* 0xA90 */
    int count; /* 0xAA0 */
    int active;
    int time; /* 0xAA8 */
    int rising;
    int unk_AB0;
    Image *image; /* 0xAB4 */
    int palette;
} Burst;

typedef struct {
    Mtx matrix;
    int unk_40[4];
    unsigned short angle; /* 0x50 */
} Work;

typedef struct {
    int unk_000[49];
    int side; /* 0x0C4 */
    int unk_0C8[19];
    int frame, paused; /* 0x114 */
    int unk_11C[209];
    int split, area; /* 0x460 */
} System;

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
extern System g_system;
extern Work g_effect_scratch_matrix;
extern Vec4 g_effect_scratch_vec;
extern Vec4 g_effect_bolt_table[64];
extern Image g_burst_special_images[];
extern unsigned int g_ground_burst_fade_colors[];
extern void math_mtx_mul(Mtx *to, Mtx *a, Mtx *b);
extern void math_matrix_scale_axes(Mtx *matrix, Vec4 *scale);
extern void math_mtx_rot_x(Mtx *matrix, float turn);
extern void math_mtx_mul_rot(Mtx *a, Mtx *b, Mtx *to);
extern void effect_start_ring(Player *player, float *place, int kind, float size);
void render_build_sprite_quad(Quad *quad, Vec4 *place, float width, float height);

/* Throw up to eight sparks of a burst a frame, then move and draw them; -1 when all are gone. */
int effect_update_ground_burst(Burst *list)
{
    register Mtx *work;
    Spark *spare;
    register Image *image;
    register Spark *other;
    register float height;
    register Spark *node;
    register int life;
    register Spark *prev;
    register Quad *quad;
    register float scale;
    unsigned int mode;
    register Spark *next;
    register int i;
    Image *special;
    int area;
    register int index;
    register Place *speed;
    register Vec4 *point;
    register Mtx *matrix;
    register int palette;
    register Vec4 *table;
    float w;
    register Place *place;
    register float size;
    unsigned int *start;

    if (!g_system_paused) {
        work = &g_effect_scratch_matrix.matrix;
        *work = list->matrix;
        math_matrix_scale_axes(work, &list->scale);
        ld_ext((float *)work);
        table = g_effect_bolt_table;
        for (i = 0; i < 8; i++) {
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
            speed = &spare->speed;
            place = &spare->place;
            ftrv((float *)&table[index], (float *)place);
            speed->u.life = (index & 7) + 9;
            place->y = 0.0f;
            if (!list->rising) {
                speed->x = place->x / 16.0f;
                speed->y = 0.0f;
                speed->z = place->z / 16.0f;
            } else {
                speed->x = place->x / 8.0f;
                speed->y = 0.128f;
                speed->z = place->z / 8.0f;
            }
        }
    }
    area = 0;
    work = &g_effect_scratch_matrix.matrix;
    math_mtx_mul(work, &g_render_state.view, &list->second);
    ld_ext((float *)work);
    start = (unsigned int *)(g_render_state.list + 8);
    QACR0 = (QACR1 = *start >> 24);
    quad = (Quad *)((*start & QUEUE_OFFSET) | STORE_QUEUE);
    node = list->used;
    point = &g_effect_scratch_vec;
    special = g_burst_special_images;
    while (node) {
        speed = &node->speed;
        place = &node->place;
        life = speed->u.life - 1;
        math_project_point((Vec4 *)place, point);
        image = list->image;
        if (image == special && life < 4) {
            palette = 52;
            mode = ADD_BLEND_TSP;
        } else {
            palette = list->palette;
            mode = SC_BLEND_ADD;
        }
        image += life;
        quad = (Quad *)render_begin_sprites((Header *)quad, image, palette,
                                            g_ground_burst_fade_colors[life], mode, list->player);
        w = point->w;
        if (w != k_float_max) {
            point->z = w;
            scale = g_render_state.view_scale * (life * 4 * 0.001f + 0.096f) * w;
            size = scale * scale;
            area += (size < 0.0f ? -size : size) * 2.0f;
            height = scale * g_render_state.screen_scale_y;
            scale *= g_render_state.width;
            render_build_sprite_quad(quad, point, scale, height);
            quad->auv = image->auv;
            quad->buv = image->buv;
            quad->cuv = image->cuv;
            prefetch((char *)quad + SC_CACHE_LINE);
            quad++;
        }
        if (!g_system_paused) {
            if (!list->rising)
                speed->y += life / 2 * 0.001f;
            else
                speed->y -= life * 0.001f;
            place->x += speed->x;
            place->y += speed->y;
            place->z += speed->z;
            speed->u.life = life;
            if (!life || !(place->y > 0.0f)) {
                prev = node->prev;
                next = node->next;
                if (0) {
                    list->time = 5;
                } /* SHC regalloc barrier */
                if (prev) {
                    if (0) {
                        life = 0;
                    } /* SHC regalloc barrier */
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
                    if (0) {
                        list->time = 5;
                    } /* SHC regalloc barrier */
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
        list->time--;
        if (list->time <= 0)
            list->count = 0;
        work = &g_effect_scratch_matrix.matrix;
        if (0) {
            list->scale.x = 2.0f;
        } /* SHC regalloc barrier */
        math_mtx_rot_x(work, (float)(unsigned int)g_effect_scratch_matrix.angle / SC_ANGLE_UNITS);
        matrix = &list->matrix;
        math_mtx_mul_rot(matrix, work, matrix);
        list->scale.y += 0.064f;
        list->scale.z += 0.064f;
        if (list->rising && list->time == 24)
            effect_start_ring(list->player, &list->second.m[3][0], 0, 1.5999998f);
    }
    if (!list->count && !list->active)
        return -1;
    return 0;
}

Effect *effect_drift_pool_create(void)
{
    register Effect *effect;
    register Node *node;
    register Node *last;
    register int i;
    register Image *image;
    Image *first;
    Image *second;

    effect = effect_alloc(14);
    g_effect_picture_list = effect;
    if (effect) {
        effect->count = 0;
        node = effect->node;
        effect->free = node;
        effect->used = 0;
        last = 0;
        for (i = 0; i < POOL_NODES; i++) {
            node->prev = last;
            node->next = node + 1;
            last = node;
            node++;
        }
        effect->tail = node;
        node->prev = last;
        node->next = 0;
        if (g_match.stage == SC_STAGE_HARBOR_OF_SOULS)
            g_drift_image_table = g_smoke_puff_images;
        else {
            g_drift_image_table = &g_drift_images[0];
        }
        image = g_drift_images;
        for (i = 0; i < 16; i++) {
            if (g_match.stage == SC_STAGE_TAKAMATSU_CASTLE_WINTER)
                image->palette = PALETTE_SNOW;
            else
                image->palette = PALETTE_DUST;
            image++;
        }
        image = g_dust_images;
        for (i = 0; i < 10; i++) {
            if (g_match.stage == SC_STAGE_TAKAMATSU_CASTLE_WINTER)
                image->palette = PALETTE_SNOW;
            else
                image->palette = PALETTE_DUST;
            image++;
        }
        image = g_dust_images + 10;
        for (i = 0; i < 10; i++) {
            if (g_match.stage == SC_STAGE_TAKAMATSU_CASTLE_WINTER)
                image->palette = PALETTE_SNOW;
            else
                image->palette = PALETTE_DUST;
            image++;
        }
    }
    return effect;
}

/* Moves and draws the drifting pictures, each a turned quad that faces the camera. A node follows its source while
 * that has a position. kind chooses the colour and how the picture changes with life, the frames that are left. */
int effect_drift_update(Effect *effect)
{
    int half;
    int last;
    register Player *player;
    float divisor;
    unsigned int mode;
    register Node *old;
    register unsigned int *list;
    unsigned int color;
    register float depth;
    float height;
    register Quad *quad;
    register Source *source;
    register int index;
    register Colors *colors;
    register float width;
    Node *next;
    register int life;
    register Node *prev;
    register Point *point;
    int total;
    register Node *node;
    register unsigned int code;
    register Vec4 *screen;
    register Image *image;
    unsigned int *even;
    register float area;

    total = 0;
    ld_ext(&g_render_state.view);
    list = g_vertex_buffer_desc + SC_LIST_TRANSLUCENT;
    QACR0 = QACR1 = *list >> 24;
    quad = (Quad *)((*list & QUEUE_OFFSET) | STORE_QUEUE);
    node = (Node *)effect;
    goto step;
    while (node) {
        point = (Point *)&node->x;
        player = node->player;
        life = point->u.life;
        if (node->kind == 6) {
            while (0) {
            } /* SHC regalloc barrier */
            source = (Source *)&g_effect_drift_point;
            ld_ext((float *)player->model->joint + 64);
            ftrv(&g_drift_source_offset, (Vec4 *)source);
            ld_ext(&g_render_state.view);
        } else
            source = node->source;
        if (source) {
            point->x = source->x;
            point->y = source->y;
            point->z = source->z;
        }
        screen = &g_effect_drift_point;
        point->u.w = 1.0f;
        if (math_project_point((Vec4 *)point, screen))
            goto age;
        /* The size on the screen. */
        depth = screen->w;
        if (depth != k_float_max) {
            width = g_render_state.view_scale * node->size * depth;
            area = width * width;
            total += (area < 0 ? -area : area) * 2.0f;
            screen->z = depth * 1.19999993f;
            height = width;
            height *= g_render_state.screen_scale_y;
            width *= g_render_state.width;
            colors = &g_effect_work;
            even = &colors->even[life * 2 - 1];
            mode = SC_BLEND_ADD;
            half = life;
            half = half / 2 * 4;
            last = life - 1;
            /* Colour, picture and blending of the kind. */
            switch (node->kind) {
            case 0:
                color = even[0];
                image = node->image;
                if (0) {
                    node = 0;
                } /* SHC regalloc barrier */
                goto turned;
            case 1:
                color = ((unsigned int *)((char *)colors->slower + half))[3];
                image = node->image;
                if (0) {
                    image = 0;
                } /* SHC regalloc barrier */
                goto turned;
            case 2:
                color = colors->slow[life + 3];
                image = node->image;
                if (0) {
                    total = 0;
                } /* SHC regalloc barrier */
                while (0) {
                } /* SHC regalloc barrier */
                goto turned;
            case 3:
                color = ((unsigned int *)((char *)colors->slow + half))[3];
                image = node->image + last / 2;
            turned:
                if (0) {
                    image = 0;
                } /* SHC regalloc barrier */
                code = mode;
                quad = (Quad *)render_begin_sprites((Header *)quad, image, node->palette, color,
                                                    code, player);
                render_build_rotated_quad(quad, screen, width, height, node->angle);
                break;
            case 4:
                color = *even;
                image = node->image + (life & 3);
                width /= 64.0f;
                goto kept;
            case 5:
                color = *even;
                image = node->image + last;
                width /= 8.0f;
            kept:
                code = mode;
                quad = (Quad *)render_begin_sprites((Header *)quad, image, node->palette, color,
                                                    code, player);
                render_build_rotated_quad_clamped(quad, screen, width, height, node->angle);
                break;
            case 6:
                color = colors->still;
                image = node->image + (life & 7);
                goto turned;
            case 7:
                screen->z = height * 1.19999993f;
                mode = SC_BLEND_ALPHA;
                image = node->image;
                color = -1;
                colors->still;
                goto turned;
            default:
                break;
            }
            /* Where the picture is in its texture. */
            quad->auv = image->auv;
            quad->buv = image->buv;
            quad->cuv = image->cuv;
            prefetch((char *)quad + SC_CACHE_LINE);
            quad++;
        }
    age:
        if (!g_system.paused) {
            /* Move on, and put the node on the free list when its life is over. */
            node->size += node->growth;
            node->angle += node->spin;
            if (life == -256)
                life = -1;
            else
                life--;
            if (!life) {
                source = node->source;
                if (source)
                    source->count--;
                prev = node->prev;
                next = node->next;
                if (prev) {
                    if (node == effect->used)
                        effect->used = next;
                    prev->next = next;
                    if (!next)
                        effect->tail = prev;
                    else
                        next->prev = prev;
                    old = effect->free;
                    effect->free = node;
                    node->next = old;
                    node->prev = 0;
                    old->prev = node;
                } else
                    effect->used = next;
                effect->count--;
                node = next;
                continue;
            }
        }
        point->u.life = life;
    step:
        node = node->next;
    }
    /* Keep the quads, unless effects alternate and this one is off in this frame. */
    if (!g_system_effects_alternate || (((int *)effect)[-2] & 1) == g_system_tick_parity) {
        register unsigned int word = QUEUE_AREA;
        word &= *list;
        word |= (unsigned int)quad & QUEUE_OFFSET;
        *list = word;
    }
    g_system.area += total;
    return 0;
}

/* Start a run of plain rectangles. */
Header *render_begin_color_strips(Header *header)
{
    header->parameter = STRIP_PCW;
    header->mode = STRIP_ISP;
    header->tsp = STRIP_TSP;
    header->texture = 0;
    prefetch(header);
    header++;
    return header;
}

/* An arrow head: a triangle from a point with its base across the way to another. */
Vertex *render_draw_arrow_head(Vertex *vertex, Vec4 *from, Vec4 *to, unsigned int *color)
{
    float dx;
    float dy;
    register float scale;
    register float x;
    float y;

    dx = to->x - from->x;
    dy = from->y - to->y;
    vertex->parameter = SC_TA_VERTEX;
    scale = 1.0f / sqrtf(dy * dy + dx * dx);
    dx *= scale;
    dy *= scale;
    x = from->x;
    y = from->y;
    vertex->x = x - dy;
    vertex->y = y - dx;
    vertex->z = from->w;
    vertex->color = color[0];
    prefetch(vertex);
    vertex++;
    vertex->parameter = SC_TA_VERTEX;
    vertex->x = dy + x;
    vertex->y = dx + y;
    vertex->z = from->w;
    vertex->color = color[0];
    prefetch(vertex);
    vertex++;
    vertex->parameter = SC_TA_VERTEX_END;
    vertex->x = to->x;
    vertex->y = to->y;
    vertex->z = to->w;
    vertex->color = color[1];
    prefetch(vertex);
    vertex++;
    return vertex;
}

/* Start a run of textured rectangles. */
Header *render_begin_sprites(Header *header, Image *image, int palette, unsigned int color,
                             unsigned int mode, Player *player)
{
    Texture *texture;
    unsigned int format;
    int index = image->texture;
    int source = image->source;

    switch (source) {
    case FROM_EFFECTS:
        texture = &g_effect_textures[index];
        if (palette == -1)
            palette = image->palette;
        format = texture->format;
        break;
    case FROM_FIGHTER:
        texture = &player->model->page[index].texture;
        palette = 0;
        format = 0x18000000;
        break;
    case FROM_TEXTURE_SLOTS:
        texture = &g_texture_table[index].texture;
        if (palette == -1)
            palette = image->palette;
        format = texture->format;
        break;
    default:
        break;
    }
    header->parameter = SC_PCW_SPRITE;
    header->mode = SC_ISP_SPRITE_NO_DEPTH_WRITE;
    header->tsp = mode | SPRITE_TSP;
    header->texture = ((texture->address >> 3) & SC_TCW_ADDRESS) | (palette << 21) | format;
    header->color = color;
    header->offset = 0;
    prefetch(header);
    header++;
    return header;
}

/* A rectangle about a point. */
void render_build_sprite_quad(Quad *quad, Vec4 *place, float width, float height)
{
    register float x;
    float y;

    quad->parameter = SC_TA_VERTEX_END;
    quad->az = quad->bz = quad->cz = place->z;
    x = place->x;
    y = place->y;
    quad->ax = x - width;
    quad->ay = y - height;
    quad->bx = x + width;
    quad->by = y - height;
    quad->cx = x + width;
    prefetch(quad);
    quad->cy = y + height;
    quad->dx = x - width;
    quad->dy = y + height;
}

#define CLAMP(x) ((x) < -500.0f ? -500.0f : (x) > 500.0f ? 500.0f : (x))

/* A turned rectangle about a point. */
void render_build_rotated_quad(Quad *quad, Vec4 *place, float width, float height, int angle)
{
    float sine_out, cosine_out;
    register float x;
    float y;
    float sine;
    register float cosine;

    quad->parameter = SC_TA_VERTEX_END;
    quad->az = quad->bz = quad->cz = place->z;
    fsca(angle, &sine_out, &cosine_out);
    sine = sine_out;
    cosine = cosine_out;
    x = place->x;
    y = place->y;
    quad->ax = (height * sine) - (width * cosine) + x;
    quad->ay = y - (width * sine) - (height * cosine);
    quad->bx = (width * cosine) + (height * sine) + x;
    quad->by = (width * sine) - (height * cosine) + y;
    quad->cx = (width * cosine) - (height * sine) + x;
    prefetch(quad);
    quad->cy = (height * cosine) + (width * sine) + y;
    quad->dx = x - (width * cosine) - (height * sine);
    quad->dy = (height * cosine) - (width * sine) + y;
}

/* The same, kept within reach of the screen. */
void render_build_rotated_quad_clamped(Quad *quad, Vec4 *place, float width, float height,
                                       int angle)
{
    float sine_out, cosine_out;
    register float offset_x;
    register float offset_y;
    register float x;
    register float y;
    register float sine;
    register float cosine;

    quad->parameter = SC_TA_VERTEX_END;
    quad->az = quad->bz = quad->cz = place->z;
    fsca(angle, &sine_out, &cosine_out);
    sine = sine_out;
    cosine = cosine_out;
    x = place->x;
    y = place->y;
    offset_x = (height * sine) - (width * cosine);
    offset_y = -(width * sine) - (height * cosine);
    quad->ax = CLAMP(offset_x) + x;
    quad->ay = CLAMP(offset_y) + y;
    offset_x = (width * cosine) + (height * sine);
    offset_y = (width * sine) - (height * cosine);
    quad->bx = CLAMP(offset_x) + x;
    quad->by = CLAMP(offset_y) + y;
    offset_x = width * cosine;
    offset_y = width * sine;
    quad->cx = CLAMP(offset_x) + x;
    prefetch(quad);
    quad->cy = CLAMP(offset_y) + y;
    offset_x = -(width * cosine);
    offset_y = -(width * sine);
    quad->dx = CLAMP(offset_x) + x;
    quad->dy = CLAMP(offset_y) + y;
}

/* Release a drifting picture, at a place or following one. */
void effect_spawn_drift_picture(Player *player, Source *source, int choice)
{
    register Effect *effect;
    register Node *node;
    register Node *next;
    register Node *last;
    register Point *point;
    register int options;
    register int kind;
    register int color;

    effect = g_effect_picture_list;
    if (!effect)
        effect = effect_drift_pool_create();
    node = effect->free;
    if (node == effect->used)
        return;
    options = choice;
    next = node->next;
    options = (unsigned short)options;
    effect->free = next;
    next->prev = 0;
    last = effect->tail;
    node->prev = last;
    node->next = 0;
    if (!effect->used)
        effect->used = node;
    effect->tail = node;
    last->next = node;
    node->player = player;
    kind = options & 15;
    node->kind = kind;
    if (options & 0x8000) {
        if (!source)
            node->source = &player->source[player->turn];
        else
            node->source = source;
        node->source->count++;
    } else {
        node->source = 0;
        point = (Point *)&node->x;
        point->x = source->x;
        point->y = source->y;
        point->z = source->z;
    }
    color = options >> 7 & 15;
    node->palette = -1;
    switch (kind) {
    case 7:
        node->u.life = 32;
        node->angle = 0;
        node->spin = 0;
        node->size = 0.23999999f;
        node->growth = 0.008f;
        node->image = g_drift_picture_images + color;
        break;
    case 0:
        node->u.life = 16;
        node->angle = 0;
        node->spin = 0x800;
        node->size = 0.89599991f - (options >> 4 & 7) * 0.064f;
        node->growth = -node->size / 16.0f;
        node->image = g_drift_picture_images + color;
        node->palette = g_effect_palette_table[options >> 11 & 15];
        break;
    case 1:
        node->u.life = 12;
        node->angle = 0;
        node->spin = 0x400;
        node->size = 0.0f;
        node->growth = 0.064f;
        node->image = g_drift_picture_images + color;
        break;
    case 2:
        node->u.life = 12;
        node->angle = 0;
        node->spin = -0x400;
        node->size = 0.768f;
        node->growth = -0.064f;
        node->image = g_drift_picture_images + color;
        break;
    case 3:
        node->u.life = 24;
        node->angle = 0;
        node->spin = 0;
        node->size = 0.29999996f;
        node->growth = 0.008f;
        node->image = g_drift_smoke_images[color];
        break;
    case 4:
        node->u.life = 16;
        node->angle = 0;
        node->spin = 0;
        node->size = 12.286999f;
        node->growth = 0.0f;
        node->image = g_drift_flash_images;
        break;
    case 5:
        node->u.life = 16;
        node->angle = 0;
        node->spin = 0;
        node->size = 1.9999998f;
        node->growth = -0.09999999f;
        node->image = g_drift_shrink_images;
        break;
    case 6:
        node->u.life = -1;
        node->angle = 0;
        node->spin = 0;
        node->size = 0.47999997f;
        node->growth = 0.0f;
        node->image = g_drift_picture_still_images;
        break;
    }
}

extern Vec4 *g_weapon_glow_points[];
extern Vec4 g_effect_points[], g_effect_points_next[];
extern Image g_smoke_images_a[], g_smoke_images_b[];
extern unsigned int g_effect_fade_colors[];
extern int math_project_points_reversed(Vec4 *from, Vec4 *to, int count);
extern int effect_build_streak_quad(Quad *quad, Vec4 *place, float width, float height);

/* Follow the edge of a weapon and draw a glow along each part that is lit. */
void effect_draw_weapon_glow(Player *player)
{
    int count;
    register unsigned int *list;
    register int style;
    register float size;
    Vec4 *table;
    register float height;
    register Image *image;
    register Vec4 *place;
    register Quad *quad;
    float area;
    register int frame;
    register Mtx *joint;
    register float w;
    register Mtx *work;
    register Vec4 *tip;
    register int i;
    register int total;
    int index;
    register float depth;
    register float lift;
    register Vec4 *point;
    register int mask;
    Vec4 *next;

    style = player->style;
    mask = player->mask;
    if (!mask)
        return;
    ((Node *)work)->prev;
    lift = 1.08f;
    work = &g_effect_scratch_matrix.matrix;
    joint = (Mtx *)player->model->joint + 96;
    tip = g_weapon_glow_points[style];
    table = g_effect_points;
    if (style == SC_CHAR_IVY)
        point = table;
    else
        point = table + 2;
    ((Node *)work)->prev;
    if (style == SC_CHAR_IVY)
        count = 9;
    else
        count = 2;
    ((Node *)work)->prev;
    for (index = 0; index < count; index++) {
        math_mtx_mul(work, &g_render_state.view, joint);
        ld_ext((float *)work);
        ((Node *)work)->prev;
        w = tip->w;
        tip->w = 1.0f;
        if (math_project_points_reversed(tip, point, 2))
            point[0].w = point[1].w = k_float_max;
        else
            point[0].w = point[1].w = w;
        tip->w = w;
        if (!index)
            tip += 2;
        joint++;
        point += 2;
    }
    list = g_vertex_buffer_desc + SC_LIST_TRANSLUCENT;
    QACR0 = QACR1 = *list >> 24;
    quad = (Quad *)((*list & QUEUE_OFFSET) | STORE_QUEUE);
    place = g_effect_points_next;
    frame = g_system.frame;
    i = 16;
    for (; i > 0;) {
        if (mask & 1) {
            frame &= 31;
            if (i & 1)
                image = g_smoke_images_a + frame / 2;
            else
                image = g_smoke_images_b + frame / 2;
            w = place[1].w;
            if (w != k_float_max) {
                depth = (place->z + place[1].z) / 2.0f;
                place->z = lift * (depth = 1.0f / depth);
                size = g_render_state.view_scale * w * depth;
                area = size * size;
                if (area < 0.0f)
                    area = -area;
                height = size * g_render_state.screen_scale_y;
                size *= g_render_state.width;
                ((Node *)frame)->prev;
                ((Node *)frame)->prev;
                quad = (Quad *)render_begin_sprites((Header *)quad, image, -1,
                                                    g_effect_fade_colors[frame / 2], SC_BLEND_ADD,
                                                    player);
                if (0) {
                    quad->auv = 0;
                } /* SHC regalloc barrier */
                next = place;
                effect_build_streak_quad(quad, next, size, height);
                quad->auv = image->auv;
                quad->buv = image->buv;
                quad->cuv = image->cuv;
                prefetch((char *)quad + SC_CACHE_LINE);
                quad++;
            }
        }
        place++;
        i--;
        mask >>= 1;
        frame++;
    }
    {
        unsigned int word;

        word = QUEUE_AREA;
        word &= *list;
        word |= (unsigned int)quad & QUEUE_OFFSET;
        *list = word;
    }
}
