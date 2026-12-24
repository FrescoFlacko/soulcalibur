/* @unit 8c07bb20-8c07c060 -round=zero -speed */
/* Creates the falling leaves. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    float m[4][4];
} Matrix;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos; /* 0x20 */
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
typedef struct {
    int unk_00;
    int texture;
} Skin;
typedef struct {
    int unk_00[4];
    Skin skins[4]; /* 0x10 */
    int least, spread, wait, missed; /* 0x30 */
    int always; /* 0x40 */
    int unk_44;
    float chance, height; /* 0x48 */
    float low[2], high[2]; /* 0x50 */
} Source;
typedef struct {
    float a, b, c;
    short kind;
    char rotation_mode, fade_ease;
    char point_count, own_uvs, own_points, shadow_alpha;
    Source *source; /* 0x14 */
    int color;
    unsigned offset_color;
    int unk_20[4];
    void *shape; /* 0x30 */
    char unk_34[68];
    float x, y, z; /* 0x78 */
    char unk_84[16];
    int texture; /* 0x94 */
} Drop;
typedef struct {
    char unk_000[52];
    float y;
    char unk_038[200];
} Part;
typedef struct {
    Part parts[5];
} Model;
typedef struct {
    char unk_0000[468];
    Matrix *model;
    char unk_01D8[17412];
} Player;
typedef struct {
    char unk_000[252];
    float view_pitch, view_yaw, view_roll;
    char unk_108[52];
    Vec3 at;
} View;
extern Task *g_task_current;
extern Source *g_task_current_work;
extern unsigned g_task_paused;
extern int g_system_paused;
extern Player g_fighter_models[];
extern View g_camera_state;
extern Vec3 g_wind_vector[];
#define g_wind_vector g_wind_vector[0]
extern char g_leaf_quad_points[];
extern char k_task_name_stage_leaf[];
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern void stage_leaf_update(void);
extern int syTmrGenGetCount(void), rand_lfsr(void), rand(void);
extern int syTmrGetCount(void);
extern float rand_lfsr_unit(void), math_sin_turns(float), math_get_last_cos(void);
extern void math_mtx_rot_zyx(Matrix *, float, float, float);

#define LOW_STEP 0.15f
#define HIGH_STEP 0.15f
#define WAIT_STEP_DIVISOR 8
#define DIST_GROWTH 17.0f
#define TURN_STEP_SCALE 0.47f
#define TRIES 3
#define POS_X_RANGE 0.0010986329f
#define POS_X_OFFSET (-18.0f)
#define POS_Z_RANGE 0.0010986329f
#define POS_Z_OFFSET (-18.0f)
#define POS_Y_RANGE 0.00024414063f
#define POINT_COUNT 3
#define COLOR 0xff808080
#define WAIT 7
#define HEIGHT_OFFSET 13.0f

/* Keeps leaves falling around the two players. */
void stage_leaf_spawner_update(void)
{
    Drop *drop;
    Task *task = g_task_current;
    Source *s = g_task_current_work;
    int stop = g_task_paused | g_system_paused;
    int i;
    Vec3 *wind;
    Task *made;

    for (i = 0; i < 2; i++) {
        Matrix *m = g_fighter_models[i].model;
        float high = m[4].m[3][1] + 0.4f;
        float low = m[16].m[3][1];
        if (high > low) {
            if (low > m[19].m[3][1])
                low = m[19].m[3][1];
            low -= LOW_STEP;
        } else {
            float swap = low;
            low = high;
            high = swap;
            if (m[19].m[3][1] > high)
                high = m[19].m[3][1];
            high += HIGH_STEP;
        }
        s->low[i] = low;
        s->high[i] = high;
    }
    i = s->wait;
    if (!stop && (s->wait = i - 1, i <= 0 || s->always)) {
        made = task_create(SC_TASK_KIND_FACE, 1, stage_leaf_update, k_task_name_stage_leaf);
        if (made) {
            drop = (Drop *)(made + 1);
            s->wait = (syTmrGenGetCount() & s->spread) + s->least;
            if (s->least)
                s->wait += task->children / WAIT_STEP_DIVISOR;
            s->missed = 0;
            if (!s->always) {
                Vec4 v;
                Matrix m;
                View *view = &g_camera_state;
                float dist, turn, sine, cosine;
                dist = rand_lfsr_unit();
                if (dist > s->chance) {
                    dist = rand_lfsr_unit();
                    turn = rand_lfsr_unit();
                    dist *= DIST_GROWTH;
                    turn *= 0.22222223f;
                    turn -= 0.111111112f;
                    sine = math_sin_turns(turn);
                    cosine = math_get_last_cos();
                    v.x = dist * sine;
                    v.z = -(dist * cosine);
                    if (0.07777778f > fabsf(turn)) {
                        turn = rand_lfsr_unit() * 2.0f;
                        turn += dist * TURN_STEP_SCALE;
                        v.y = turn;
                    } else
                        v.y = 1.0f + rand_lfsr_unit() * 7.0f;
                } else {
                    dist = rand_lfsr_unit();
                    turn = rand_lfsr_unit();
                    dist *= DIST_GROWTH;
                    turn *= 0.7777778f;
                    turn -= 0.3888889f;
                    turn += 0.5f;
                    sine = math_sin_turns(turn);
                    cosine = math_get_last_cos();
                    v.x = dist * sine;
                    dist *= cosine;
                    v.z = -dist;
                    v.y = 1.0f + rand_lfsr_unit() * 8.0f;
                }
                v.w = 1.0f;
                math_mtx_rot_zyx(&m, view->view_pitch, view->view_yaw, view->view_roll);
                m.m[3][0] = view->at.x;
                m.m[3][1] = view->at.y;
                m.m[3][2] = view->at.z;
                ld_ext((void *)&m);
                ftrv((float *)&v, (float *)&made->pos);
            } else {
                int tries = TRIES;
                do {
                    made->pos.x = rand() * POS_X_RANGE + POS_X_OFFSET;
                    made->pos.z = POS_Z_RANGE * rand() + POS_Z_OFFSET;
                } while (10.0f < fabsf(made->pos.x) || (fabsf(made->pos.z) > 10.0f && tries-- > 0));
                made->pos.y = rand() * POS_Y_RANGE + 1.0f;
                made->pos.w = 1.0f;
            }
            drop->c = rand_lfsr() * SC_RAND_TO_UNIT;
            drop->a = (float)(unsigned)(syTmrGetCount() & 0xffff) * 0.000015259022f;
            drop->b = (float)(unsigned)(syTmrGenGetCount() & 0xffff) * 0.000015259022f;
            wind = &g_wind_vector;
            drop->x = wind->x * 0.00390625f;
            drop->y = (float)(unsigned)(((syTmrGetCount() & 63) + 31) * 16) * 0.001f;
            drop->z = 0.00390625f * wind->z;
            drop->shape = g_leaf_quad_points;
            drop->own_uvs = 0;
            drop->kind = 2;
            drop->rotation_mode = 1;
            drop->point_count = POINT_COUNT;
            drop->own_points = 1;
            drop->color = COLOR;
            drop->offset_color = 0;
            drop->source = s;
            drop->texture = s->skins[rand_lfsr() & SC_ROLL_4].texture;
        } else {
            s->wait = WAIT;
            s->missed += 1;
        }
    }
    s->height = HEIGHT_OFFSET - s->missed * 0.5f;
}
