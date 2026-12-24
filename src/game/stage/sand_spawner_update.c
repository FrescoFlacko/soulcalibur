/* @unit 8c07cdc0-8c07d520 -round=zero -speed */
/* Creates the dust and the sand waves of the Silk Road. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    float m[4][4];
} Matrix;
typedef struct {
    int unk_00[12];
    int format;
} Image;
typedef struct {
    Image *image;
    int second;
} Pair;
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
    Pair skin;
    int points; /* 0x08 */
    short unk_0C, first, last, unk_12; /* 0x0C */
    int count; /* 0x14 */
    int unk_18[4];
    int wait; /* 0x28 */
    int unk_2C[2];
    int look[8]; /* 0x34 */
    int second; /* 0x54 */
} Source;
typedef struct {
    float x0, z0, x1, z1;
    float unk_10[6];
} Edge;
typedef struct {
    int unk_00[8];
    float width, height, sx, sy, sz; /* 0x20 */
    char mode, reload_view, on_ground, turn; /* 0x34 */
    short wide_uvs, frame;
    int *look; /* 0x3C */
    int points; /* 0x40 */
    int ta0, ta1, ta2, ta3, color, over; /* 0x44 */
    int unk_5C[2];
    float dx, dy, dz; /* 0x64 */
    int unk_70;
    float rate, time, swing; /* 0x74 */
    float red, green, blue; /* 0x80 */
} Leaf;
typedef struct {
    float rot_x, rot_y, rot_z;
    short kind;
    char rotation_mode, fade_ease;
    char point_count, own_uvs, own_points, shadow_alpha;
    int *look; /* 0x14 */
    int color; /* 0x18 */
    int unk_1C[5];
    Vec4 corner[4]; /* 0x30 */
    int second; /* 0x70 */
    int unk_74;
    Vec4 speed; /* 0x78 */
    int unk_88[2];
    float rate; /* 0x90 */
} Sheet;
extern Source *g_task_current_work;
extern Vec3 g_wind_vector;
extern Vec4 g_sand_quad_points[];
extern char k_task_name_sand_dust[], k_task_name_sand_wave[];
extern int g_view_matrix[];
extern unsigned char g_vec4_origin[];
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern void sand_dust_update(void), sand_wave_update(void);
extern int ring_get_edges(void);
extern int ring_is_outside(float x, float z);
extern int syTmrGenGetCount(void), rand_lfsr(void), rand(void);
extern float rand_lfsr_unit(void);
extern void math_mtx_rot_zyx(Matrix *, float, float, float);
extern void math_load_matrix_and_translate(int *, unsigned char *);

#define SPAWN_CHANCE 0.7f
#define WIND_SHARE 0.001f
#define WIND_SHARE_STRONG 0.002f
#define WIND_X 0.0063f
#define WIND_Z 0.0098999991f
#define SINK_RANGE 3.051851e-8f
#define TRIES 3
#define X_GROWTH 18.6f
#define Z_GROWTH 18.6f
#define POS_Y_RANGE 0.1f
#define POS_Y_OFFSET (-0.08f)
#define DUST_WIDTH_LEAST 150
#define WIDTH_SCALE 0.615f
#define DUST_HEIGHT_LEAST 150
#define HEIGHT_SCALE 0.615f
#define DUST_SWING_RANGE 0.35f
#define DUST_SWING_LEAST 0.23f
#define SAND_SPAWNER_DUST_WIDTH_LEAST 160
#define SAND_SPAWNER_DUST_HEIGHT_LEAST 160
#define SAND_SPAWNER_DUST_SWING_RANGE 0.3f
#define SAND_SPAWNER_DUST_SWING_LEAST 0.21f
#define RED 135.0f
#define GREEN 119.0f
#define BLUE 83.0f
#define POS_Y_LEAST 0.03f
#define OFFSET_X_RANGE 1.64331f
#define OFFSET_X_OFFSET (-0.5724555f)
#define DIR_X_RANGE 0.019f
#define DIR_X_LEAST 0.033f
#define DIR_Y_RANGE 9.1555521e-8f
#define POINT_COUNT 4
#define COLOR 0xffa79733

/* Lets dust and waves of sand blow in, along the edge of the ring or over it. */
void sand_spawner_update(void)
{
    Source *source = g_task_current_work;
    Edge *edge = (Edge *)ring_get_edges();
    Task *task;
    int i;
    float share, one, zero;

    if (source->wait-- <= 0) {
        one = 1.0f;
        share = SC_RAND_TO_UNIT;
        zero = 0.0f;
        if (rand_lfsr() & SC_ROLL_4) {
            Leaf *dust;
            task =
                task_create(SC_TASK_KIND_SPRITE_FACING, 1, sand_dust_update, k_task_name_sand_dust);
            if (task) {
                source->wait = rand() & SC_ROLL_4;
                dust = (Leaf *)(task + 1);
                if (rand_lfsr_unit() < SPAWN_CHANCE) {
                    float x, z, strength;
                    int tries = TRIES;
                    do {
                        x = rand_lfsr_unit() + -0.5f;
                        z = rand_lfsr_unit() + -0.5f;
                        x *= X_GROWTH;
                        z *= Z_GROWTH;
                    } while (ring_is_outside(x, z) && tries-- > 0);
                    task->pos.x = x;
                    task->pos.z = z;
                    task->pos.y = rand_lfsr_unit() * POS_Y_RANGE + POS_Y_OFFSET;
                    strength = (rand() & SC_RAND_MAX) * 0.000026551101f + 0.55f;
                    dust->dx = (g_wind_vector.x * WIND_SHARE + WIND_X) * strength;
                    dust->dz = (g_wind_vector.z * WIND_SHARE + WIND_Z) * strength;
                    dust->dy = -((rand() & SC_RAND_MAX) * SINK_RANGE);
                    dust->width = ((rand_lfsr() & SC_ROLL_128) + DUST_WIDTH_LEAST) * WIDTH_SCALE;
                    dust->height = ((rand_lfsr() & SC_ROLL_128) + DUST_HEIGHT_LEAST) * HEIGHT_SCALE;
                    dust->sx = one;
                    dust->sy = one;
                    dust->sz = one;
                    dust->rate = rand_lfsr_unit() * 0.5f + 0.5f;
                    dust->swing = rand_lfsr_unit() * DUST_SWING_RANGE + DUST_SWING_LEAST;
                } else {
                    float along, offset_x, offset_z, strength;
                    Edge *chosen;
                    i = source->first + rand_lfsr() % (source->last - source->first - 1) + 1;
                    if (i < 0)
                        i += source->count;
                    chosen = edge;
                    chosen += i;
                    along = (rand() & SC_RAND_MAX) * share;
                    offset_x = (rand_lfsr_unit() + -0.5f) * 0.7f;
                    offset_z = rand_lfsr_unit() * 1.5f;
                    task->pos.x = chosen->x0 + along * (chosen->x1 - chosen->x0) + offset_x;
                    task->pos.z = chosen->z0 + along * (chosen->z1 - chosen->z0) + offset_z;
                    task->pos.y = rand_lfsr_unit() * POS_Y_RANGE + POS_Y_OFFSET;
                    strength = (rand() & SC_RAND_MAX) * 0.0000326548f + 0.95f;
                    dust->dx = (g_wind_vector.x * WIND_SHARE_STRONG + WIND_X) * strength;
                    dust->dz = (g_wind_vector.z * WIND_SHARE_STRONG + WIND_Z) * strength;
                    dust->dy = -((rand() & SC_RAND_MAX) * SINK_RANGE);
                    dust->width =
                        ((rand_lfsr() & SC_ROLL_256) + SAND_SPAWNER_DUST_WIDTH_LEAST) * WIDTH_SCALE;
                    dust->height = ((rand_lfsr() & SC_ROLL_256) + SAND_SPAWNER_DUST_HEIGHT_LEAST) *
                                   HEIGHT_SCALE;
                    dust->sy = dust->sx = one;
                    dust->sz = 1.05f;
                    dust->rate = rand_lfsr_unit() * 0.5f + 0.5f;
                    dust->swing = rand_lfsr_unit() * SAND_SPAWNER_DUST_SWING_RANGE +
                                  SAND_SPAWNER_DUST_SWING_LEAST;
                }
                task->pos.w = one;
                dust->mode = 2;
                dust->reload_view = 0;
                dust->on_ground = 1;
                dust->turn = (syTmrGenGetCount() & SC_ROLL_4) == 0;
                dust->frame = 0;
                dust->time = zero;
                dust->look = &dust->ta0;
                dust->points = source->points;
                dust->ta0 = SC_PVR_TA_SPRITE;
                dust->ta1 = SC_PVR_ISP_NO_DEPTH_WRITE;
                dust->ta2 = source->skin.image->format | SC_PVR_TSP_ADD;
                dust->ta3 = source->skin.second;
                dust->red = RED;
                dust->green = GREEN;
                dust->blue = BLUE;
                dust->over = 0;
            }
        } else {
            Sheet *wave;
            task = task_create(SC_TASK_KIND_FACE, 1, sand_wave_update, k_task_name_sand_wave);
            if (task) {
                Matrix tilt;
                Vec4 dir;
                Vec4 *from;
                unsigned corner;
                float along, offset_x, offset_z, start_z;
                prefetch(g_sand_quad_points);
                source->wait = rand() & SC_ROLL_4;
                wave = (Sheet *)(task + 1);
                i = source->first + rand_lfsr() % (source->last - source->first - 1) + 1;
                if (i < 0)
                    i += source->count;
                edge += i;
                along = (rand() & SC_RAND_MAX) * share;
                offset_x = (rand_lfsr_unit() + -0.5f) * 0.7f;
                offset_z = rand_lfsr_unit() * 7.5f;
                task->pos.x = edge->x0 + along * (edge->x1 - edge->x0) + offset_x;
                start_z = edge->z0;
                task->pos.z = start_z + along * (edge->z1 - start_z) + offset_z;
                task->pos.y = rand_lfsr_unit() * POS_Y_RANGE + POS_Y_LEAST;
                task->pos.w = one;
                offset_x = (rand_lfsr_unit() * OFFSET_X_RANGE + OFFSET_X_OFFSET) * 0.0625f;
                math_mtx_rot_zyx(&tilt, zero, offset_x + -0.25f, zero);
                tilt.m[3][0] = task->pos.x;
                tilt.m[3][1] = task->pos.y;
                tilt.m[3][2] = task->pos.z;
                ld_ext((void *)&tilt);
                from = g_sand_quad_points;
                for (corner = 0; corner < 64; from++, corner += 16)
                    ftrv((float *)from, (float *)((char *)wave->corner + corner));
                dir.x = rand_lfsr_unit() * DIR_X_RANGE + DIR_X_LEAST;
                dir.y = (rand() & SC_RAND_MAX) * DIR_Y_RANGE;
                dir.z = zero;
                dir.w = zero;
                ftrv((float *)&dir, (float *)&wave->speed);
                wave->rot_z = wave->rot_x = zero;
                wave->rot_y = zero;
                wave->rotation_mode = 0;
                wave->kind = 2;
                wave->point_count = POINT_COUNT;
                wave->own_uvs = 1;
                wave->own_points = 0;
                wave->shadow_alpha = 0;
                wave->look = source->look;
                wave->color = COLOR;
                wave->second = source->second;
                wave->rate = rand_lfsr_unit() * 0.125f + 0.71704f;
            }
        }
    }
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}
