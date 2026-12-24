/* @unit 8c03ac40-8c03b4e0 @fill NOP -round=zero -speed */
/* Draws lit stage triangles and strips that may reach in front of the near plane. */
#include <machine.h>
#include "game/sc_ui_defs.h"

#define NEAR_PLANE 0.25f /* triangles are cut here */
#define ATTRIBUTE_COUNT 5 /* shade, blue, green, red and alpha */
#define INDEX_MASK 0xfff
#define UV_U_BITS 0xffff0000 /* half-precision U in the upper half of a word */
#define TSP_KEEP 0x367f0ff /* texture bits a strip keeps */
#define STRIP_TRANSLUCENT 64 /* strip flag */

#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    float x, y, z;
    int shade;
} Vertex;
typedef struct {
    unsigned char at[8];
} Bytes;
typedef union {
    int all;
    unsigned char at[5];
} Shade;
typedef union {
    int bits;
    float f;
} Coord;
#define BYTE(at, n) (((unsigned char *)&(at))[n])
typedef struct {
    int color, unk_04[3];
} Light;
typedef struct {
    Vertex *at;
    Shade color; /* 0x04 */
    Coord u, v; /* 0x0C */
} Corner;
typedef struct {
    short vertex, light;
    int uv;
} Index;
typedef struct {
    float m[4][4];
} Matrix;
typedef struct {
    signed char flags, shadowed, unk_02, count;
} Strip;
typedef struct {
    Strip *strips;
    Vertex *points;
    unsigned short count;
} Batch;
typedef struct {
    char unk_00[40];
    int word[4];
    int unk_38[2];
} Texture;
typedef struct {
    int unk_00[8];
    float depth; /* 0x0020 */
    int unk_24[10];
    Vertex *vertices; /* 0x004C */
    Light *lights; /* 0x0050 */
    Matrix view, place; /* 0x0054 */
    char unk_00D4[0x140];
    int blend; /* 0x0214 */
    int unk_0218[4];
    int color; /* 0x0228 */
    char unk_022C[0x1B8];
    Matrix place_turn, light_turn; /* 0x03E4 */
    char unk_0464[0x290];
    int *lists; /* 0x06F4 */
    char unk_06F8[0x6C];
    Texture textures[16]; /* 0x0764 */
    char unk_0B64[0x500];
    int word[4]; /* 0x1064 */
    float u, v; /* 0x1074 */
    int unk_107C;
    Matrix body; /* 0x1080 */
} Drawing;
extern Drawing g_render_state;
extern void math_load_mtx_product(Matrix *, Matrix *);
extern Vertex *render_transform_points();
#define QACR0 (*(int *)0xff000038)
#define QACR1 (*(int *)0xff00003c)
/* Points the store queue at a list and gives the address to write to */
#define OPEN(at) ((int *)(((QACR0 = QACR1 = (at) >> 24), (at)&0x3ffffff) | 0xe0000000))
/* Fills the corners of a triangle. With "cut" it also makes the two points where the near plane cuts it. */
void render_setup_clip_corners(Corner *to, Corner *cut, Index *index1, Index *index2, Index *index3)
{
    float first_ratio;
    Vertex *right;
    float second_ratio;
    Vertex *third;
    Vertex *first;
    float v;
    Drawing *draw = &g_render_state;
    Vertex *second;
    Vertex *left;
    float u;
    int i;
    to[0].u.bits = index1->uv & UV_U_BITS;
    to[0].v.bits = index1->uv << 16;
    to[1].u.bits = index2->uv & UV_U_BITS;
    to[1].v.bits = index2->uv << 16;
    to[2].u.bits = index3->uv & UV_U_BITS;
    to[2].v.bits = index3->uv << 16;
    to[0].at = first = &draw->vertices[index1->vertex];
    to[1].at = second = &draw->vertices[index2->vertex];
    to[2].at = third = &draw->vertices[index3->vertex];
    if (0)
        third++; /* SHC regalloc barrier */
    to[0].color.all = draw->lights[index1->light & INDEX_MASK].color;
    to[1].color.all = draw->lights[index2->light & INDEX_MASK].color;
    if (0)
        ; /* SHC regalloc barrier */
    to[2].color.all = draw->lights[index3->light & INDEX_MASK].color;
    to[0].color.at[3] = BYTE(first->shade, 2);
    to[1].color.at[3] = BYTE(second->shade, 2);
    if (77)
        ;
    else
        to[2].at = first; /* SHC regalloc barrier */
    to[2].color.at[3] = BYTE(third->shade, 2);
    to[0].color.at[4] = BYTE(first->shade, 3);
    to[1].color.at[4] = BYTE(second->shade, 3);
    to[2].color.at[4] = BYTE(third->shade, 3);
    if (cut) {
        Corner *next;
        left = cut->at = &draw->vertices[1000];
        next = cut + 1;
        right = cut[1].at = &draw->vertices[1001];
        v = third->z;
        first_ratio = _builtin_fabsf((v - NEAR_PLANE) / (v - first->z));
        v = third->z;
        second_ratio = _builtin_fabsf((v - NEAR_PLANE) / (v - second->z));
        left->x = third->x + (first->x - third->x) * first_ratio;
        left->y = first_ratio * (first->y - third->y) + third->y;
        right->x = (second->x - third->x) * second_ratio + third->x;
        right->y = second_ratio * (second->y - third->y) + third->y;
        left->z = right->z = NEAR_PLANE;
        for (i = 0; i < ATTRIBUTE_COUNT; i++) {
            int base = to[2].color.at[i];
            cut[0].color.at[i] = base + (to[0].color.at[i] - base) * first_ratio;
            (*next).color.at[i] = base + (to[1].color.at[i] - base) * second_ratio;
        }
        if (77)
            ;
        else
            second_ratio = 0.0f; /* SHC regalloc barrier */
        if (0)
            second_ratio++; /* SHC regalloc barrier */
        u = to[2].u.f;
        v = to[2].v.f;
        cut[0].u.f = (to[0].u.f - u) * first_ratio + u;
        cut[0].v.f = (to[0].v.f - v) * first_ratio + v;
        next->u.f = (to[1].u.f - u) * second_ratio + u;
        next->v.f = (to[1].v.f - v) * second_ratio + v;
    }
}
/* Draws single triangles of a batch, cut at the near plane.
 * The "if (0)" and "if (77) ; else" lines in this file are matching aids: they emit no code. */
void render_draw_clipped_batch(Drawing *draw, Batch *batch)
{
    Corner *corner;
    int color;
    int *to;
    int list;
    float v;
    int corner_count;
    float u;
    Strip *strip;
    int *lists;
    int *word;
    Corner corners[4];
    math_load_mtx_product(&draw->place, &draw->body);
    render_transform_points(draw->vertices, batch->points, batch->count, draw->depth);
    color = draw->color;
    if (77)
        ;
    else
        draw->depth = v; /* SHC regalloc barrier */
    u = draw->u;
    v = draw->v;
    lists = draw->lists;
    strip = batch->strips;
    word = draw->word;
    list = strip->flags & STRIP_TRANSLUCENT ? 2 : 0;
    to = OPEN(lists[list]);
    to[0] = word[0] & ~1;
    to[1] = word[1];
    to[2] = word[2] | draw->blend;
    to[3] = word[3];
    _builtin_prefetch(to);
    to += 8;
    while (strip->count) {
        Index *index1, *index2, *index3, *next;
        Vertex *first, *second, *third;
        next = (Index *)(strip + 1);
        index1 = &next[0];
        index2 = &next[1];
        index3 = &next[2];
        next += strip->count;
        strip = (Strip *)next;
        first = &draw->vertices[index1->vertex];
        second = &draw->vertices[index2->vertex];
        third = &draw->vertices[index3->vertex];
        switch ((third->z < NEAR_PLANE) << 2 | (second->z < NEAR_PLANE) << 1 |
                (first->z < NEAR_PLANE)) {
        case 0:
            render_setup_clip_corners(corners, 0, index1, index2, index3);
            corner_count = 3;
            break;
        case 3:
            render_setup_clip_corners(corners, corners, index1, index2, index3);
            corner_count = 3;
            break;
        case 5:
            render_setup_clip_corners(corners, corners, index3, index1, index2);
            corner_count = 3;
            break;
        case 6:
            render_setup_clip_corners(corners, corners, index2, index3, index1);
            corner_count = 3;
            break;
        case 1:
            render_setup_clip_corners(corners, corners + 2, index2, index3, index1);
            corner_count = 4;
            break;
        case 2:
            render_setup_clip_corners(corners, corners + 2, index3, index1, index2);
            corner_count = 4;
            break;
        case 4:
            render_setup_clip_corners(corners, corners + 2, index1, index2, index3);
            corner_count = 4;
            break;
        default:
            continue;
        }
        corner = corners;
        for (;;) {
            float near;
            Vertex *at = corner->at;
            near = 1.0f / at->z;
            ((float *)to)[1] = SC_SCREEN_CENTER_X + near * at->x;
            ((float *)to)[2] = SC_SCREEN_CENTER_Y + at->y * near;
            ((float *)to)[3] = near * draw->depth;
            ((float *)to)[4] = corner->u.f + u;
            ((float *)to)[5] = corner->v.f + v;
            to[6] = color | corner->color.at[3] << 24;
            to[7] = *(int *)&corner->color.at[4] << 24;
            corner++;
            if (--corner_count <= 0)
                break;
            to[0] = SC_TA_VERTEX;
            _builtin_prefetch(to);
            to += 8;
        }
        to[0] = SC_TA_VERTEX_END;
        _builtin_prefetch(to);
        to += 8;
    }
    lists[list] = (lists[list] & QUEUE_AREA) + ((int)to & QUEUE_OFFSET);
}

extern int g_strip_list_tsp_bits[];
extern void render_calc_light_levels(Light *, Vertex *, int);
extern void render_shade_lights(Light *, int, Matrix *);
typedef struct {
    Strip *strips;
    Vertex *points;
    unsigned short count, lit;
} Group;
/* Draws the strips of a group, cut at the near plane. */
void render_draw_clipped_group(Drawing *draw, Group *group)
{
    Corner corners[4];
    Corner *corner;
    Strip *strip;
    int *lists, *to, *word;
    int list, side, corner_count;
    Vertex *points;
    Index *index1, *index2, *index3, *next;
    _builtin_ld_ext(&draw->view);
    points = render_transform_points(draw->vertices, group->points, group->count);
    _builtin_ld_ext(&draw->place_turn);
    render_calc_light_levels(draw->lights + 1, points, group->lit);
    render_shade_lights(draw->lights + 1, group->lit, &draw->light_turn);
    lists = draw->lists;
    strip = group->strips;
    while (strip->count) {
        list = strip->flags & STRIP_TRANSLUCENT ? 2 : 0;
        word = draw->textures[strip->flags & 15].word;
        to = OPEN(lists[list]);
        to[0] = word[0] & ~1 | (strip->shadowed ? 128 : 0);
        to[1] = word[1];
        if (77)
            ;
        else
            QACR0++; /* SHC regalloc barrier */
        to[2] = word[2] & TSP_KEEP | g_strip_list_tsp_bits[strip->flags >> 6 & 3] | draw->blend;
        to[3] = word[3] + 0x8000000;
        _builtin_prefetch(to);
        to += 8;
        while (strip->count) {
            side = 0;
            next = (Index *)(strip + 1);
            index1 = next;
            index2 = next + 1;
            index3 = next + 2;
            strip = (Strip *)(next + strip->count);
            do {
                Vertex *first, *second, *third;
                first = &draw->vertices[index1->vertex];
                second = &draw->vertices[index2->vertex];
                third = &draw->vertices[index3->vertex];
                switch ((third->z < NEAR_PLANE) << 2 | (second->z < NEAR_PLANE) << 1 |
                        (first->z < NEAR_PLANE)) {
                case 0:
                    render_setup_clip_corners(corners, 0, index1, index2, index3);
                    corner_count = 3;
                    break;
                case 3:
                    render_setup_clip_corners(corners, corners, index1, index2, index3);
                    corner_count = 3;
                    break;
                case 5:
                    render_setup_clip_corners(corners, corners, index3, index1, index2);
                    corner_count = 3;
                    break;
                case 6:
                    render_setup_clip_corners(corners, corners, index2, index3, index1);
                    corner_count = 3;
                    break;
                case 1:
                    render_setup_clip_corners(corners, corners + 2, index2, index3, index1);
                    corner_count = 4;
                    break;
                case 2:
                    render_setup_clip_corners(corners, corners + 2, index3, index1, index2);
                    corner_count = 4;
                    break;
                case 4:
                    render_setup_clip_corners(corners, corners + 2, index1, index2, index3);
                    corner_count = 4;
                    break;
                default:
                    goto skip;
                }
                corner = corners;
                for (;;) {
                    float near;
                    Vertex *at = corner->at;
                    near = 1.0f / at->z;
                    ((float *)to)[1] = SC_SCREEN_CENTER_X + near * at->x;
                    ((float *)to)[2] = SC_SCREEN_CENTER_Y + near * at->y;
                    ((float *)to)[3] = near * draw->depth;
                    ((float *)to)[4] = corner->u.f;
                    ((float *)to)[5] = corner->v.f;
                    corner_count--;
                    to[6] = corner->color.all;
                    to[7] = *(int *)&corner->color.at[4] << 24;
                    corner++;
                    if (0)
                        at = corner->at; /* SHC regalloc barrier */
                    if (corner_count <= 0)
                        break;
                    to[0] = SC_TA_VERTEX;
                    _builtin_prefetch(to);
                    to += 8;
                }
                to[0] = SC_TA_VERTEX_END;
                _builtin_prefetch(to);
                to += 8;
            skip:
                if (side++ & 1)
                    index2 = index3;
                else
                    index1 = index3;
            } while ((index3++)->light >= 0);
        }
        lists[list] = (lists[list] & QUEUE_AREA) + ((int)to & QUEUE_OFFSET);
        strip++;
    }
}
