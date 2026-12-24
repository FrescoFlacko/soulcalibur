/* @unit 8c088980-8c089100 -round=zero -speed */
/* Runs the splash at the ring's edge. */
#include "game/stage_task.h"

typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    unsigned x, y, z, w;
} Ivec4;

typedef struct {
    float m00, m01, m02, m03;
    float m10, m11, m12, m13;
    float m20, m21, m22, m23;
    float m30, m31, m32, m33;
} Mat;

typedef struct {
    float x0, z0, x1, z1;
    int pad[6];
} Wall;

typedef struct {
    int tick;
    int unk_04[5];
    int angle;
} Player;

typedef struct {
    unsigned u0, u1, u2, u3;
} UvQuad;

typedef struct {
    void *texture;
    unsigned mode;
    UvQuad *uvs;
} Skin;

typedef struct {
    int unk_00;
    float phase_a;
    float phase_b;
    int unk_0C;
    Skin skin; /* 0x10 */
    float drift_x;
    float drift_y;
    float drift_z;
    int unk_28;
    float frame;
    unsigned char *shape; /* 0x30 */
    float height_slope;
    float side_spread;
    float front_spread;
} Ring;

typedef struct {
    int unk_00[8];
    float scale; /* 0x20 */
    int unk_24[6];
    short count; /* 0x3C */
    short unk_3E;
    int unk_40[3];
    Vec4 *buf0; /* 0x4C */
    Vec4 *buf1; /* 0x50 */
    Mat cam; /* 0x54 */
} Stage;

typedef struct {
    unsigned char b, g, r, a;
} Colour;

typedef struct {
    unsigned cmd;
    unsigned u1, u2, u3;
    unsigned uv;
    unsigned pad;
    unsigned argb;
    unsigned oargb;
} StripVertex;

extern Ring *g_task_current_work;
extern int g_task_paused;
extern StripVertex *g_task_sq_ptr;
extern Stage g_render_state;
extern char g_vec4_origin[];

extern Wall *ring_get_edges(void);
extern float rand_lfsr_unit(void);
extern float math_floor(float);
extern float math_sin_turns(float);
extern float math_cos_turns(float);
extern Player *stage_drift_get_state(void);
extern float math_sin_angle16(int);
extern void math_mtx_rot_zxy_bams(Mat *, int, int, int);
extern void render_project_points(Vec4 *, Vec4 *, int, float);
extern void math_load_matrix_and_translate(Mat *, char *);
extern int rand(void);

#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))

#define RIM_WIDTH 1.03f
#define VERTEX_COMMAND 0xe0000000
#define RISE_STEP_RANGE 0.0233f
#define DRIFT_X_SCALE 0.1f
#define DRIFT_Y 0.05f
#define DRIFT_Z_SCALE 0.1f
#define TILT_X_WAVE_RATE 241
#define TILT_X_SWAY 384.0f
#define TILT_Z_WAVE_RATE 137
#define TILT_Z_SWAY 512.0f
#define PHASE_STEP_RANGE 0.0213f
#define FRAME_STEP_RANGE 0.18f
#define FRAME_END 16
#define FRAME_WRAP 16.0f
#define DPHASE_SCALE 0.75f
#define HEIGHT_LEAST 0.23f
#define HEIGHT_SWAY 0.34f
#define HEIGHT_STEP 0.17320508f
#define HEIGHT_KEEP_MIDDLE 1.2f
#define ALPHA_SCALE 700.0f
#define ALPHA_MOST 255.0f
#define PHASE_STEP 0.75f
#define VERTEX_PVR_PARAMETER 0x8088000b
#define ARGB 0xff40586f

/* Draws the splash of water around the ring, as on a stage that drifts. Along each edge it makes a row of points at
 * the water line and a second row above it, whose height waves and depends on the place on the raft: high and close
 * at the back, wide and low at the front. The two rows become one strip per edge, with a running picture of foam. */
void ring_edge_splash_update(void)
{
    Ring *work = g_task_current_work;
    Mat mat;
    Mat *mat_ptr = &mat;
    Wall *wall = ring_get_edges();
    Stage *stage = &g_render_state;
    int count = stage->count;
    Vec4 *dst = stage->buf1;
    Player *player;
    Vec4 *src, *low_row, *high_row;
    Colour *cols;
    unsigned char *shape;
    float sin_a, cos_a;
    float rise, phase, wave, dphase;
    float step_x, step_y, step_z;
    int i, j, nverts;

    rise = work->phase_a;
    if (!g_task_paused) {
        rise += rand_lfsr_unit() * RISE_STEP_RANGE;
        rise -= math_floor(rise);
        work->phase_a = rise;
    }

    /* Copy the ends of every edge. */
    for (i = 0; i < count; i++, wall++) {
        dst->x = wall->x0;
        dst->z = wall->z0;
        dst->y = -1.0f;
        dst->w = RIM_WIDTH;
        dst++;
        dst->x = wall->x1;
        dst->z = wall->z1;
        dst->y = -1.0f;
        dst->w = RIM_WIDTH;
        dst++;
    }

    /* Tilt the water with the drift of the stage. */
    player = stage_drift_get_state();
    fsca(0x8000 - player->angle, &sin_a, &cos_a);
    work->drift_x = sin_a * DRIFT_X_SCALE;
    work->drift_y = DRIFT_Y;
    work->drift_z = sin_a * DRIFT_Z_SCALE;

    src = stage->buf1;
    low_row = stage->buf0;
    high_row = low_row + 100;
    cols = (Colour *)(high_row + 100);

    {
        int tilt_x =
            (int)(math_sin_angle16((unsigned short)player->tick * TILT_X_WAVE_RATE) * TILT_X_SWAY);
        int tilt_z =
            (int)(math_sin_angle16((unsigned short)player->tick * TILT_Z_WAVE_RATE) * TILT_Z_SWAY);
        math_mtx_rot_zxy_bams(mat_ptr, tilt_x, 0, tilt_z);
    }
    mat_ptr->m30 = 0.0f;
    mat_ptr->m31 = 0.0f;
    mat_ptr->m32 = 0.0f;
    ld_ext((float(*)[4])mat_ptr);

    phase = work->phase_b;
    if (!g_task_paused) {
        phase += RANDOM(PHASE_STEP_RANGE);
        phase -= math_floor(phase);
        work->phase_b = phase;
        work->frame += 0.5f + RANDOM(FRAME_STEP_RANGE);
        if ((int)work->frame >= FRAME_END) {
            work->frame -= FRAME_WRAP;
        }
    }

    /* Build the two rows of points. */
    nverts = 0;
    for (i = 0, shape = work->shape; i < count; i++, src += 2, shape = shape + 1) {
        Vec4 high_point, low_point;
        Vec4 *high = &high_point;
        Vec4 *low = &low_point;
        int segments = *shape;
        float segments_f = (float)segments;
        step_x = (src[1].x - src[0].x) / segments_f;
        step_y = (src[1].y - src[0].y) / segments_f;
        step_z = (src[1].z - src[0].z) / segments_f;
        *high = src[0];
        *low = src[0];
        wave = phase;
        dphase = segments_f * DPHASE_SCALE;
        for (j = segments; j >= 0; j--) {
            float base_y, height, spread, alpha;
            height = HEIGHT_LEAST + _builtin_fabsf(math_sin_turns(wave)) * HEIGHT_SWAY;
            if (low->z > 0.0f) {
                float z = low->z;
                height -= z * work->height_slope;
                spread =
                    (z * work->front_spread + (8.0f - _builtin_fabsf(low->x)) * 0.04f) + 1.025f;
            } else {
                height += low->z * 0.023f;
                height += HEIGHT_STEP;
                height *= HEIGHT_KEEP_MIDDLE - math_cos_turns(low->x / 7.65f) * 0.5f;
                height += _builtin_fabsf(low->x) * 0.017f;
                spread = (low->z * 0.003f + _builtin_fabsf(low->x) * work->side_spread) + 1.045f;
            }
            base_y = low->y;
            low->y += -(height * 0.17320508f);
            ftrv((float *)low, (float *)low_row);
            low->x += step_x;
            low->y = base_y + step_y;
            low->z += step_z;
            *(unsigned *)cols = 0x00ffffff;
            alpha = height * ALPHA_SCALE;
            if (alpha < 0.0f)
                alpha = 0.0f;
            if (alpha > ALPHA_MOST)
                alpha = ALPHA_MOST;
            cols->a = (unsigned char)alpha;
            high->x *= spread;
            high->z *= spread;
            high->y = height + base_y;
            ftrv((float *)high, (float *)high_row);
            high->x = low->x;
            high->z = low->z;
            low_row++;
            high_row++;
            cols++;
            wave -= dphase;
            nverts++;
        }
        phase += PHASE_STEP;
    }
    /* SHC regalloc barrier */
    if (0U) {
        work->phase_a = 1.03f;
        work->phase_a = 1.03f;
        work->phase_a = 1.03f;
        work->phase_a = 0.17320508f;
        work->phase_a = 0.17320508f;
        work->phase_a = 255.0f;
    } /* SHC regalloc barrier */

    {
        Vec4 *low_points = stage->buf0;
        Vec4 *high_points = low_points + 100;
        unsigned *colour = (unsigned *)(high_points + 100);
        StripVertex *vertex;
        UvQuad *uv_quad;
        unsigned char *lengths;
        int frame, rem, idx;

        *mat_ptr = stage->cam;
        mat_ptr->m30 = stage->cam.m30;
        mat_ptr->m31 = stage->cam.m31;
        mat_ptr->m32 = stage->cam.m32;
        ld_ext((float(*)[4])mat_ptr);

        /* To the screen, then into the strips. The top edge fades by height; the bottom has one colour. */
        render_project_points(low_points, low_points, nverts, stage->scale * RIM_WIDTH);
        render_project_points(high_points, high_points, nverts, stage->scale * RIM_WIDTH);

        frame = (int)work->frame;
        vertex = g_task_sq_ptr;
        vertex->cmd = VERTEX_PVR_PARAMETER;
        vertex->u1 = 0xcac00000;
        vertex->u2 = 0x8411a0ed;
        vertex->u3 = work->skin.mode;
        prefetch(vertex);
        vertex++;

        {
            Ivec4 *high_out = (Ivec4 *)high_points;
            Ivec4 *low_out = (Ivec4 *)low_points;
            vertex[0].cmd = VERTEX_COMMAND;
            vertex[0].oargb = vertex[1].oargb = 0;
            uv_quad = work->skin.uvs + frame;
            idx = 0;
            lengths = work->shape;
            rem = *lengths++;
            while (idx < nverts - 1) {
                int step;
                vertex->u1 = high_out->x;
                vertex->u2 = high_out->y;
                vertex->u3 = high_out->z;
                vertex->uv = uv_quad->u3;
                vertex->argb = *colour++;
                prefetch(vertex);
                high_out++;
                vertex++;

                vertex->cmd = VERTEX_COMMAND;
                vertex->u1 = high_out->x;
                vertex->u2 = high_out->y;
                vertex->u3 = high_out->z;
                vertex->uv = uv_quad->u1;
                vertex->argb = *colour;
                prefetch(vertex);
                vertex++;

                vertex->u1 = low_out->x;
                vertex->u2 = low_out->y;
                vertex->u3 = low_out->z;
                vertex->uv = uv_quad->u2;
                vertex->argb = ARGB;
                prefetch(vertex);
                vertex++;
                low_out++;

                vertex->cmd = 0xf0000000;
                vertex->u1 = low_out->x;
                vertex->u2 = low_out->y;
                vertex->u3 = low_out->z;
                vertex->uv = uv_quad->u0;
                vertex->argb = ARGB;
                prefetch(vertex);
                vertex++;

                step = (idx & 1) + 3;
                frame -= step;
                if (frame < 0) {
                    frame += 16;
                    uv_quad = work->skin.uvs + frame;
                } else {
                    uv_quad -= step;
                }
                rem -= 1;
                if (rem <= 0) {
                    high_out++;
                    low_out++;
                    rem = *lengths++;
                    colour = colour + 1;
                    idx++;
                }
                idx++;
            }
        }
        g_task_sq_ptr = vertex;
        math_load_matrix_and_translate(&stage->cam, g_vec4_origin);
    }
}
