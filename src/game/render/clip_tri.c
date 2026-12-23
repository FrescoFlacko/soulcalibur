/* @unit 8c03ac40-8c03b4e0 @fill NOP -round=zero -speed */
#include <machine.h>
typedef struct { float x, y, z; int shade; } Vertex;
typedef struct { unsigned char at[8]; } Bytes;
typedef union { int all; unsigned char at[5]; } Shade;
typedef union { int bits; float f; } Coord;
#define BYTE(at, n) (((unsigned char *)&(at))[n])
typedef struct { int color, unk_04[3]; } Light;
typedef struct {
    Vertex *at;
    Shade color;                        /* 0x04 */
    Coord u, v;                         /* 0x0C */
} Corner;
typedef struct { short vertex, light; int uv; } Index;
typedef struct { float m[4][4]; } Matrix;
typedef struct { signed char flags, shadowed, unk_02, count; } Strip;
typedef struct { Strip *strips; Vertex *points; unsigned short count; } Batch;
typedef struct { char unk_00[40]; int word[4]; int unk_38[2]; } Texture;
typedef struct {
    int unk_00[8];
    float depth;                        /* 0x0020 */
    int unk_24[10];
    Vertex *vertices;                   /* 0x004C */
    Light *lights;                      /* 0x0050 */
    Matrix view, place;                 /* 0x0054 */
    char unk_00D4[0x140];
    int blend;                          /* 0x0214 */
    int unk_0218[4];
    int color;                          /* 0x0228 */
    char unk_022C[0x1B8];
    Matrix place_turn, light_turn;      /* 0x03E4 */
    char unk_0464[0x290];
    int *lists;                         /* 0x06F4 */
    char unk_06F8[0x6C];
    Texture textures[16];               /* 0x0764 */
    char unk_0B64[0x500];
    int word[4];                        /* 0x1064 */
    float u, v;                         /* 0x1074 */
    int unk_107C;
    Matrix body;                        /* 0x1080 */
} Drawing;
extern Drawing g_render_state;
extern void math_load_mtx_product(Matrix *, Matrix *);
extern Vertex *render_transform_points();
#define QACR0 (*(int *)0xff000038)
#define QACR1 (*(int *)0xff00003c)
/* Points the store queue at a list and gives the address to write to */
#define OPEN(at) ((int *)(((QACR0 = QACR1 = (at) >> 24), (at) & 0x3ffffff) | 0xe0000000))
/* Fills the corners of a triangle. With "cut" it also makes the two points where the near plane cuts it. */
void render_setup_clip_corners(Corner *to, Corner *cut, Index *a, Index *b, Index *c) {
    float s;
    Vertex *right;
    float t;
    Vertex *third;
    Vertex *first;
    float v;
    Drawing *draw = &g_render_state;
    Vertex *second;
    Vertex *left;
    float u;
    int i;
    to[0].u.bits = a->uv & 0xffff0000;
    to[0].v.bits = a->uv << 16;
    to[1].u.bits = b->uv & 0xffff0000;
    to[1].v.bits = b->uv << 16;
    to[2].u.bits = c->uv & 0xffff0000;
    to[2].v.bits = c->uv << 16;
    to[0].at = first = &draw->vertices[a->vertex];
    to[1].at = second = &draw->vertices[b->vertex];
    to[2].at = third = &draw->vertices[c->vertex];
    if (0) third++; /* SHC regalloc barrier */
    to[0].color.all = draw->lights[a->light & 0xfff].color;
    to[1].color.all = draw->lights[b->light & 0xfff].color;
    if (0) ; /* SHC regalloc barrier */
    to[2].color.all = draw->lights[c->light & 0xfff].color;
    to[0].color.at[3] = BYTE(first->shade, 2);
    to[1].color.at[3] = BYTE(second->shade, 2);
    if (77) ; else to[2].at = first; /* SHC regalloc barrier */
    to[2].color.at[3] = BYTE(third->shade, 2);
    to[0].color.at[4] = BYTE(first->shade, 3);
    to[1].color.at[4] = BYTE(second->shade, 3);
    to[2].color.at[4] = BYTE(third->shade, 3);
    if (cut) {
        Corner *next;
        left = cut->at = &draw->vertices[1000];
        next = cut + 1;
        right = cut[1].at = &draw->vertices[1001];
        v = third->z; s = _builtin_fabsf((v - 0.25f) / (v - first->z));
        v = third->z; t = _builtin_fabsf((v - 0.25f) / (v - second->z));
        left->x = third->x + (first->x - third->x) * s;
        left->y = s * (first->y - third->y) + third->y;
        right->x = (second->x - third->x) * t + third->x;
        right->y = t * (second->y - third->y) + third->y;
        left->z = right->z = 0.25f;
        for (i = 0; i < 5; i++) {
            int base = to[2].color.at[i];
            cut[0].color.at[i] = base + (to[0].color.at[i] - base) * s;
            (*next).color.at[i] = base + (to[1].color.at[i] - base) * t;
        }
    if (77) ; else t = 0.0f; /* SHC regalloc barrier */
    if (0) t++;
        u = to[2].u.f;
        v = to[2].v.f;
        cut[0].u.f = (to[0].u.f - u) * s + u;
        cut[0].v.f = (to[0].v.f - v) * s + v;
        next->u.f = (to[1].u.f - u) * t + u;
        next->v.f = (to[1].v.f - v) * t + v;
    }
}
/* Draws single triangles of a batch, cut at the near plane.
 * The "if (0)" and "if (77) ; else" lines in this file are matching aids: they emit no code. */
void render_draw_clipped_batch(Drawing *draw, Batch *batch) {
    Corner *corner;
    int color;
    int *to;
    int list;
    float v;
    int n;
    float u;
    Strip *strip;
    int *lists;
    int *word;
    Corner corners[4];
    math_load_mtx_product(&draw->place, &draw->body);
    render_transform_points(draw->vertices, batch->points, batch->count, draw->depth);
    color = draw->color;
    if (77) ; else draw->depth = v; /* SHC regalloc barrier */
    u = draw->u;
    v = draw->v;
    lists = draw->lists;
    strip = batch->strips;
    word = draw->word;
    list = strip->flags & 64 ? 2 : 0;
    to = OPEN(lists[list]);
    to[0] = word[0] & ~1;
    to[1] = word[1];
    to[2] = word[2] | draw->blend;
    to[3] = word[3];
    _builtin_prefetch(to);
    to += 8;
    while (strip->count) {
        Index *a, *b, *c, *next;
        Vertex *first, *second, *third;
        next = (Index *)(strip + 1); a = &next[0]; b = &next[1]; c = &next[2]; next += strip->count; strip = (Strip *)next;
        first = &draw->vertices[a->vertex];
        second = &draw->vertices[b->vertex];
        third = &draw->vertices[c->vertex];
        switch ((third->z < 0.25f) << 2 | (second->z < 0.25f) << 1 | (first->z < 0.25f)) {
        case 0: render_setup_clip_corners(corners, 0, a, b, c); n = 3; break;
        case 3: render_setup_clip_corners(corners, corners, a, b, c); n = 3; break;
        case 5: render_setup_clip_corners(corners, corners, c, a, b); n = 3; break;
        case 6: render_setup_clip_corners(corners, corners, b, c, a); n = 3; break;
        case 1: render_setup_clip_corners(corners, corners + 2, b, c, a); n = 4; break;
        case 2: render_setup_clip_corners(corners, corners + 2, c, a, b); n = 4; break;
        case 4: render_setup_clip_corners(corners, corners + 2, a, b, c); n = 4; break;
        default: continue;
        }
        corner = corners;
        for (;;) {
            float near; Vertex *at = corner->at;
            near = 1.0f / at->z;
            ((float *)to)[1] = 320.0f + near * at->x;
            ((float *)to)[2] = 240.0f + at->y * near;
            ((float *)to)[3] = near * draw->depth;
            ((float *)to)[4] = corner->u.f + u;
            ((float *)to)[5] = corner->v.f + v;
            to[6] = color | corner->color.at[3] << 24;
            to[7] = *(int *)&corner->color.at[4] << 24;
            corner++;
            if (--n <= 0) break;
            to[0] = 0xe0000000;
            _builtin_prefetch(to);
            to += 8;
        }
        to[0] = 0xf0000000;
        _builtin_prefetch(to);
        to += 8;
    }
    lists[list] = (lists[list] & 0xfc000000) + ((int)to & 0x3ffffff);
}

extern int g_strip_list_tsp_bits[];
extern void render_calc_light_levels(Light *, Vertex *, int);
extern void render_shade_lights(Light *, int, Matrix *);
typedef struct { Strip *strips; Vertex *points; unsigned short count, lit; } Group;
/* Draws the strips of a group, cut at the near plane. */
void render_draw_clipped_group(Drawing *draw, Group *group) {
    Corner corners[4];
    Corner *corner;
    Strip *strip;
    int *lists, *to, *word;
    int list, side, n;
    Vertex *points;
    Index *a, *b, *c, *next;
    _builtin_ld_ext(&draw->view);
    points = render_transform_points(draw->vertices, group->points, group->count);
    _builtin_ld_ext(&draw->place_turn);
    render_calc_light_levels(draw->lights + 1, points, group->lit);
    render_shade_lights(draw->lights + 1, group->lit, &draw->light_turn);
    lists = draw->lists;
    strip = group->strips;
    while (strip->count) {
        list = strip->flags & 64 ? 2 : 0;
        word = draw->textures[strip->flags & 15].word;
        to = OPEN(lists[list]);
        to[0] = word[0] & ~1 | (strip->shadowed ? 128 : 0);
        to[1] = word[1];
        if (77) ; else QACR0++; /* SHC regalloc barrier */
        to[2] = word[2] & 0x367f0ff | g_strip_list_tsp_bits[strip->flags >> 6 & 3] | draw->blend;
        to[3] = word[3] + 0x8000000;
        _builtin_prefetch(to);
        to += 8;
        while (strip->count) {
            side = 0;
            next = (Index *)(strip + 1);
            a = next;
            b = next + 1;
            c = next + 2;
            strip = (Strip *)(next + strip->count);
            do {
                Vertex *first, *second, *third;
                first = &draw->vertices[a->vertex];
                second = &draw->vertices[b->vertex];
                third = &draw->vertices[c->vertex];
                switch ((third->z < 0.25f) << 2 | (second->z < 0.25f) << 1 | (first->z < 0.25f)) {
                case 0: render_setup_clip_corners(corners, 0, a, b, c); n = 3; break;
                case 3: render_setup_clip_corners(corners, corners, a, b, c); n = 3; break;
                case 5: render_setup_clip_corners(corners, corners, c, a, b); n = 3; break;
                case 6: render_setup_clip_corners(corners, corners, b, c, a); n = 3; break;
                case 1: render_setup_clip_corners(corners, corners + 2, b, c, a); n = 4; break;
                case 2: render_setup_clip_corners(corners, corners + 2, c, a, b); n = 4; break;
                case 4: render_setup_clip_corners(corners, corners + 2, a, b, c); n = 4; break;
                default: goto skip;
                }
                corner = corners;
                for (;;) {
                    float near; Vertex *at = corner->at;
                    near = 1.0f / at->z;
                    ((float *)to)[1] = 320.0f + near * at->x;
                    ((float *)to)[2] = 240.0f + near * at->y;
                    ((float *)to)[3] = near * draw->depth;
                    ((float *)to)[4] = corner->u.f;
                    ((float *)to)[5] = corner->v.f;
                    n--;
                    to[6] = corner->color.all;
                    to[7] = *(int *)&corner->color.at[4] << 24;
                    corner++;
                    if (0) at = corner->at; /* SHC regalloc barrier */
                    if (n <= 0) break;
                    to[0] = 0xe0000000;
                    _builtin_prefetch(to);
                    to += 8;
                }
                to[0] = 0xf0000000;
                _builtin_prefetch(to);
                to += 8;
            skip:
                if (side++ & 1) b = c; else a = c;
            } while ((c++)->light >= 0);
        }
        lists[list] = (lists[list] & 0xfc000000) + ((int)to & 0x3ffffff);
        strip++;
    }
}
