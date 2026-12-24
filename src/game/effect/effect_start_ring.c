/* @unit 8c0b0140-8c0b1140 @data 8c133d00-8c133d30 @fill NOP -round=zero -speed */
/* Starts the ring of a hit, and builds the tables other effects are drawn from. */
#include <machine.h>
#include "game/sc_ui_defs.h"

#define RING_POINTS 16
#define SPHERE_COLUMNS 32
#define POINT_TURN 0.03125f /* one 32nd of a turn */
#define BOLT_BRANCHES 4 /* limbs, forks and joints of a lightning bolt */
#define COLOR_KINDS 12
#define RING_FRAMES 16
#define RING_GRAY 0xC6000 /* brightness, 12 bits of fraction */
#define RING_GRAY_STEP -0xC600

#define fsca(angle, s, c) _builtin_fsca(angle, s, c)

typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    float m[3][4];
    Vec4 place;
} Mtx;

typedef struct {
    char unk_0000[0x5BA4];
    Vec4 turn[2]; /* 0x5BA4 */
} Fighter;

/* A ring that grows from a hit. */
typedef struct {
    Fighter *fighter; /* 0x00 */
    int time; /* 0x04 */
    int kind; /* 0x08 */
    int unk_0C[4];
    Mtx matrix; /* 0x1C */
    int gray; /* 0x5C */
    int gray_step;
    int back; /* 0x64 */
} Ring;

extern Vec4 g_effect_scratch_vec;
extern Ring *effect_alloc(int kind);
extern void math_mtx_rot_zyx(Mtx *matrix, float x, float y, float z);
extern void math_matrix_scale_axes(Mtx *matrix, Vec4 *scale);

/* The colour converter's work area. */
typedef struct {
    int unk_00[4];
    unsigned int color;
} Hue;

/* One spark's colours. */
typedef struct {
    unsigned int color[36];
} Row;

/* A spark's edge and middle hue. */
typedef struct {
    short edge, middle;
} HuePair;

extern int rand(void);
extern Vec4 g_effect_wave_circle[18];
extern Vec4 g_effect_ring_shapes[17][32];
extern Vec4 g_effect_bolt_table[64];
extern Row g_shape_style_table[12];
extern HuePair g_shape_edge_hue_table[12];
extern Hue g_file_work;
extern void render_set_color_from_hsv(int hue, int a, int b);
extern void math_angles_to_vector(Vec4 *out, float r, int turn, int angle);

/* Build the tables the flames, sparks and lightning are drawn from. */
void effect_build_shape_tables(void)
{
    Vec4 turn = {0.0f, 0.0f, 0.0f, 1.0f};
    Vec4 arm = {1.0f, 0.0f, 0.0f, 1.0f};
    Vec4 edge = {1.0f, 0.0f, 0.0f, 1.0f};
    register int i;
    register Vec4 *last;
    register int j;
    Mtx matrix;
    register int fork;
    register Vec4 *out;
    register unsigned int *color;
    register Vec4 *from;
    register Vec4 *bolt;
    register int limb;
    register int kind;
    register Vec4 *spin = &turn;
    register int bearing;
    int angle;
    register HuePair *hue;
    float radius;
    register int joint;
    register Row *row;
    register Mtx *build_matrix = &matrix;

    build_matrix->place.x = build_matrix->place.y = build_matrix->place.z = 0.0f;
    build_matrix->place.w = 1.0f;
    out = g_effect_wave_circle;
    for (i = 0; i <= RING_POINTS; i++) {
        math_mtx_rot_zyx(build_matrix, spin->x, spin->y, spin->z);
        ld_ext((void *)build_matrix);
        ftrv((float *)&arm, (float *)out);
        out++;
        spin->y += POINT_TURN;
    }
    spin->y = 0.0f;
    from = g_effect_wave_circle;
    out = g_effect_ring_shapes[0];
    for (i = 0; i <= RING_POINTS; i++) {
        if (0) /* SHC regalloc barrier */
            spin->y = POINT_TURN;
        for (j = 0; j < SPHERE_COLUMNS; j++) {
            math_mtx_rot_zyx(build_matrix, spin->x, spin->y, spin->z);
            ld_ext((void *)build_matrix);
            ftrv((float *)from, (float *)out);
            spin->x += POINT_TURN;
            out->x -= 1.0f;
            out++;
        }
        from++;
    }
    spin->x = 0.0f;
    spin->y = -0.125f;
    out = g_effect_wave_circle;
    for (angle = 0; angle <= 0x8000; angle += 4096) {
        fsca(angle, &edge.y, &radius);
        edge.y *= 0.078125f;
        math_mtx_rot_zyx(build_matrix, spin->x, spin->y, spin->z);
        ld_ext((void *)build_matrix);
        ftrv((float *)&arm, (float *)out);
        out++;
        ftrv((float *)&edge, (float *)out);
        out++;
        spin->y += POINT_TURN;
        edge.x -= 0.125f;
    }
    bolt = &g_effect_bolt_table[63];
    bearing = rand() * 2;
    for (limb = BOLT_BRANCHES - 1; limb >= 0; limb--) {
        radius = 1.0f;
        last = &turn;
        math_angles_to_vector(last, radius, 0, bearing);
        last->x = (rand() & 511) / SC_FIXED_ONE;
        bearing += 4096;
        for (fork = BOLT_BRANCHES - 1; fork >= 0; fork--) {
            for (joint = BOLT_BRANCHES - 1; joint >= 0; joint--) {
                bearing += ((rand() & 127) - 64) * 64;
                radius -= ((rand() & 63) + 32) / SC_FIXED_ONE;
                if (joint == BOLT_BRANCHES - 1) {
                    bolt->x = last->x;
                    bolt->y = last->y;
                    bolt->z = last->z;
                } else {
                    math_angles_to_vector(bolt, radius, 0, bearing);
                    bolt->x = ((rand() & 255) + 192) / SC_FIXED_ONE + last->x;
                }
                bolt->w = 1.0f;
                last = bolt;
                bolt--;
            }
            if (fork == BOLT_BRANCHES - 1)
                last = g_effect_bolt_table + (limb * BOLT_BRANCHES + fork) * 4 + (rand() & 1);
            else
                last = g_effect_bolt_table + (limb * BOLT_BRANCHES + fork + (rand() & 1)) * 4 +
                       (rand() & 1);
        }
        bearing += 12288;
    }
    row = g_shape_style_table;
    hue = g_shape_edge_hue_table;
    for (kind = 0; kind < COLOR_KINDS; kind++, row++, hue++) {
        color = row->color;
        render_set_color_from_hsv(hue->edge, 4, 112);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 0, 96);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 0, 32);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 12, 128);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 4, 96);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 0, 32);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 16, 144);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 8, 96);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 4, 32);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 20, 160);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 12, 96);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 8, 32);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 24, 176);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 16, 96);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 12, 32);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 28, 192);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->middle, 20, 96);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 16, 32);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 31, 208);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->middle, 24, 96);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 20, 32);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 31, 224);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->middle, 28, 96);
        *color++ = g_file_work.color;
        render_set_color_from_hsv(hue->edge, 24, 32);
        *color++ = g_file_work.color;
    }
}

/* Start a ring at a point; a negative kind runs it backwards. */
void effect_start_ring(Fighter *fighter, Vec4 *place, int kind, register float size)
{
    register Ring *ring;
    register Mtx *matrix;
    register Vec4 *turn;
    register Vec4 *scale;

    ring = effect_alloc(6);
    if (ring) {
        ring->fighter = fighter;
        ring->time = RING_FRAMES;
        if (kind < 0) {
            ring->back = 1;
            ring->kind = -kind;
        } else {
            ring->back = 0;
            ring->kind = kind;
        }
        matrix = &ring->matrix;
        scale = &g_effect_scratch_vec;
        if (kind == 0) {
            math_mtx_rot_zyx(matrix, 0.0f, 0.0f, 0.25f);
            scale->x = 0.0f;
        } else {
            if (ring->back == 0)
                turn = &fighter->turn[1];
            else
                turn = &fighter->turn[0];
            math_mtx_rot_zyx(matrix, turn->x, turn->y, turn->z);
            scale->x = size;
        }
        scale->y = scale->z = size;
        math_matrix_scale_axes(matrix, scale);
        matrix->place.x = place->x;
        matrix->place.y = place->y;
        matrix->place.z = place->z;
        matrix->place.w = 1.0f;
        ring->gray = RING_GRAY;
        ring->gray_step = RING_GRAY_STEP;
    }
}
