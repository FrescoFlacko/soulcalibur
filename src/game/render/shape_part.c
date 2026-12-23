/* @unit 8c03b4e0-8c03b700 -round=zero -speed */
#include "game/model_draw.h"

/* The whole drawing work */
typedef struct {
    int unk_00[8];
    float depth;                        /* 0x20 */
    int unk_24[3];
    Point *place;                       /* 0x30 */
    int unk_34[6];
    int scale;                          /* 0x4C */
    Light *lit;                         /* 0x50 */
    Matrix view;                        /* 0x54 */
    char unk_0094[0x180];
    int blend;                          /* 0x214 */
    char unk_0218[0x1CC];
    Matrix place_turn, light_turn;      /* 0x3E4 */
    char unk_0464[0x290];
    int *lists;                         /* 0x6F4 */
    char unk_06F8[0x6C];
    Texture textures[16];               /* 0x764 */
} Draw;

extern int g_strip_list_tsp_bits[];
/* Points the store queue at a list and gives the address to write to */
#define OPEN(at) ((int *)(((QACR0 = QACR1 = (at) >> 24), (at) & 0x3ffffff) | 0xe0000000))

extern int render_project_points_test_view(int, Point *, int, float);
extern void render_calc_light_levels(Light *, Point *, int);
extern void render_shade_lights(Light *, int, Matrix *);
extern int render_emit_strips(int *, Strip **, int *);

/* Draws one group of points with the drawing's own lights. */
void render_draw_lit_group(Draw *draw, Group *group)
{
    Strip *strip;
    int *lists;

    ld_ext(&draw->view);
    if (!render_project_points_test_view(draw->scale, group->points, group->first, draw->depth)) return;
    ld_ext(&draw->place_turn);
    render_calc_light_levels(draw->lit + 1, group->points + group->first, group->count);
    render_shade_lights(draw->lit + 1, group->count, &draw->light_turn);
    strip = group->strips;
    lists = draw->lists;
    while (strip->count) {
        int *word = draw->textures[strip->flags & 15].word;
        int list = strip->flags & 64 ? 2 : 0;
        int *to, end;

        to = OPEN(lists[list]);
        to[0] = (strip->unk_01 ? 128 : 0) | word[0] | 1;
        to[1] = word[1];
        to[2] = word[2] & 0x367f0ff | g_strip_list_tsp_bits[strip->flags >> 6 & 3] | draw->blend;
        to[3] = word[3] + 0x8000000;
        prefetch(to);
        to += 8;
        end = render_emit_strips(to, &strip, &draw->scale); lists[list] = (lists[list] & 0xfc000000) + (end & 0x3ffffff);
    }
}
