/* @unit 8c07ff40-8c080340 -round=zero -speed */
/* The glow around the top of a fountain. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    int unk_00[2];
    float heat; /* 0x08 */
    int unk_0C[6];
    int image; /* 0x24 */
    char part[15]; /* 0x28 */
    unsigned char shade; /* 0x37 */
    short unk_38, frame; /* 0x38 */
    int unk_3C[5];
    unsigned int flags; /* 0x50 */
    char unk_54[3];
    unsigned char colour[4], offset[4]; /* 0x57 */
    char unk_5F[25];
    float tint[3]; /* 0x78 */
    float bright; /* 0x84 */
    int unk_88[4];
    float angle; /* 0x98 */
    int unk_9C[3];
    int hidden; /* 0xA8 */
} Fire;
typedef struct {
    int kind;
    float size, rate, life; /* 0x04 */
    int unk_10[2];
    float unk_18; /* 0x18 */
    int unk_1C;
    float sx, sy, stretch_x, stretch_y, depth_scale; /* 0x20 */
    unsigned char ta_list, reload_view, on_ground, flip;
    short wide_uvs, frame;
    char *part; /* 0x3C */
    int image; /* 0x40 */
    float spin; /* 0x44 */
    float dx, dy, dz; /* 0x48 */
    int unk_54;
    Vec3 from; /* 0x58 */
    int unk_64[2];
    float time; /* 0x6C */
} Ember;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth; /* 0x0C */
    short id, life; /* 0x10 */
    int unk_14;
    void (*run)(void);
    int unk_1C;
    float x, y, z, w;
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
extern Task *g_task_current;
extern void *g_task_current_work;
extern char k_task_name_fountain_spray[];
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern void fountain_spray_update(void);
extern float math_sin_turns(float), math_get_last_cos(void), rand_lfsr_unit(void);
extern int rand(void), syTmrGenGetCount(void);
#define R() (rand() & 0x7fff)

#define FULL_LIGHT 255.0f
#define SPRAY_REACH 4.5f
#define HEAT_LIMIT 0.065f
#define DIR_X_WAVE_RATE 0.000018311105f
#define SPRAY_Y_OFFSET 1.5f
#define SPRAY_Y (-0.83f)
#define LIFE_RANGE 0.25f
#define DROP_LIFE_LEAST 0.75f
#define LIFE_SCALE 255.0f
#define SPRAY_LIFE_LEAST 16
#define WIDTH 92.249993f

/* The glow around the fountain's top: takes its colour from the parent and now and then throws off a drop of spray. */
void fountain_top_glow_update(void)
{
    Task *task = g_task_current, *spray;
    Fire *glow = (Fire *)g_task_current_work, *from;
    Ember *drop;
    float dir_x, dir_z, reach, value, bright;
    float *tint;
    unsigned char *low, *high;
    int i;

    from = (Fire *)(task->parent + 1);
    glow->hidden = from->hidden;
    if (from->hidden) {
        task->id = 0;
        glow->heat = -1.0f;
        goto after;
    }
    task->id = 1;
    glow->frame = from->frame;
    glow->shade = from->shade;
    if (glow->heat > HEAT_LIMIT)
        glow->flags |= 0x2000;
    else
        glow->flags = glow->flags & 0xffff9fff;
    bright = from->bright;
    tint = glow->tint;
    low = &glow->colour[3];
    high = &glow->offset[3];
    if (0)
        glow->heat = *tint; /* SHC regalloc barrier */
    if (0)
        glow->shade = *high; /* SHC regalloc barrier */
    for (i = 3; i; tint++, low--, high--, i--) {
        value = *tint * bright;
        if (value > FULL_LIGHT) {
            *low = 255;
            *high = (int)(value - FULL_LIGHT);
            continue;
        }
        *low = (int)value;
        *high = 0;
    }
after:
    if (rand() >= 3276 && !(glow->heat > 0.0f))
        return;
    spray =
        task_create(SC_TASK_KIND_PRIMITIVES, 1, fountain_spray_update, k_task_name_fountain_spray);
    if (!spray)
        return;
    drop = (Ember *)(spray + 1);
    drop->kind = 2;
    dir_x = math_sin_turns(R() * DIR_X_WAVE_RATE + glow->angle);
    dir_z = math_get_last_cos();
    spray->w = 1.0f;
    if (R() * SC_RAND_TO_UNIT > 0.7f) {
        reach = rand_lfsr_unit() * 0.6f + 0.4f;
        dir_x *= reach;
        dir_z = dir_z * reach;
        spray->x = task->x + dir_x;
        spray->z = task->z + dir_z;
        reach = rand_lfsr_unit() * 0.5f;
        spray->y = task->y + reach + SPRAY_Y_OFFSET;
        drop->dy = (rand_lfsr_unit() * 0.65f + 0.3f) * 0.16666666f;
    } else {
        reach = rand_lfsr_unit() * 0.2f + 0.8f;
        dir_x *= reach;
        dir_z = dir_z * reach;
        spray->x = task->x + dir_x * SPRAY_REACH;
        spray->z = task->z + dir_z * SPRAY_REACH;
        spray->y = SPRAY_Y;
        drop->dy = -0.17f;
    }
    drop->dx = dir_x * (R() * 0.000021362956f + 0.2f) * 0.16666666f;
    drop->dz = dir_z * (rand_lfsr_unit() * 0.7f + 0.2f) * 0.16666666f;
    drop->from.x = task->x;
    drop->from.z = task->z;
    drop->from.y = 0.0f;
    drop->unk_18 = -1.0f;
    drop->spin = (R() * 0.0000012207403f + 0.04f) * 615.0f;
    drop->size = (R() * 0.0000076296274f + 0.75f) * 200.0f;
    drop->rate = (rand_lfsr_unit() * 0.2f + 0.8f) * 240.0f;
    drop->life = (rand_lfsr_unit() * LIFE_RANGE + DROP_LIFE_LEAST) * LIFE_SCALE;
    drop->time = (R() * 0.0000091555528f + 0.7f) * 150.0f;
    spray->life = (rand() >> 7) + SPRAY_LIFE_LEAST;
    drop->sx = drop->sy = WIDTH;
    drop->depth_scale = drop->stretch_x = drop->stretch_y = 1.0f;
    drop->ta_list = 2;
    drop->reload_view = 0;
    drop->on_ground = 1;
    drop->flip = syTmrGenGetCount() & 1;
    drop->frame = 0;
    from = (Fire *)(task->parent->parent + 1);
    drop->part = from->part;
    drop->image = from->image;
}
