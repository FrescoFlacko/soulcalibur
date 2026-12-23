/* @unit 8c0c1426-8c0c1d40 @fill 00:NOP -round=zero -speed */
#include <machine.h>
#define fsca(a, s, c)   _builtin_fsca(a, s, c)

typedef struct { float x, y, z, w; } Vec4;
typedef struct { float x, y, z; int w; } Mark;
typedef struct { short x, y; } Pair;

typedef struct {
    char unk_0000[0x5908];
    int trail[6];                /* 0x5908 */
    int spot_index;                   /* 0x5920 */
    Mark to[16];                    /* 0x5924 */
    Mark from[16];                  /* 0x5A24 */
    char unk_5B24[0x5BF8 - 0x5B24];
    Pair size;                      /* 0x5BF8 */
    int mask;                   /* 0x5BFC */
    char unk_5C00[0x5C30 - 0x5C00];
    int kind;                       /* 0x5C30 */
    int unk_5C34;
    int costume;                    /* 0x5C38 */
    char unk_5C3C[0x5D98 - 0x5C3C];
    int active;                     /* 0x5D98 */
    char unk_5D9C[0x86DC - 0x5D9C];
} Player;                           /* 0x86DC bytes */

typedef struct Task {
    struct Task *prev, *next;
    int data[936];
} Task;                             /* 0xEA8 bytes */

typedef struct {
    int magic;
    Task *free;
    Task *used;
    Task *tail;
} Pool;

typedef struct {
    int unk_000[69];
    int frame, paused;              /* 0x114 */
    int unk_11C[209];
    int split, area, limit;         /* 0x460 */
} System;

typedef struct {
    char unk_0000[0x404];
    Mark ring[128];                 /* 0x0404 */
    Mark speed[128];                /* 0x0C04 */
    Vec4 cone[128];                 /* 0x1404 */
    Mark drop[128];                 /* 0x1C04 */
    int unk_2404;
    int quiet;                      /* 0x2408 */
} Table;

extern Pool *g_effect_pool;
extern Player g_fighters[2];
extern Pair g_fighter_effect_sizes[];
extern int g_effect_palettes[];
extern System g_system;
extern Table g_effect_work;
extern int rand(void);
extern void effect_drift_pool_create(void);
extern void effect_start_limb_flames(Player *player, int code);
extern void effect_start_weapon_burst(Player *player, int code);
extern void effect_spawn_drift_picture(Player *player, int slot, int code);
extern void palette_load(int *palette, int first, int count, int flags);
void effect_build_random_tables(void);
void math_spherical_to_point(Vec4 *to, float radius, int turn, int tilt);

/* Empty the list of effects and set up the weapon points of both players. */
void effect_pool_init(void)
{
    register Pool *pool;
    register Task *task, *prev;
    register int i;
    register Mark *to, *from;
    register int *word;
    register Player *player;
    register int side;

    pool = g_effect_pool;
    if (!pool)
        return;
    task = (Task *) (pool + 1);
    pool->free = task;
    pool->used = 0;
    prev = 0;
    for (i = 0; i < 15; i++) {
        task->prev = prev;
        task->next = task + 1;
        prev = task;
        task++;
    }
    pool->tail = task;
    task->prev = prev;
    task->next = 0;
    pool->magic = 0x6666656F;
    effect_drift_pool_create();
    player = g_fighters;
    for (side = 0; side < 2; side++, player++) {
        player->size = g_fighter_effect_sizes[player->kind - 1];
        player->spot_index = 15;
        to = player->to;
        from = player->from;
        for (i = 0; i < 16; i++, to++, from++) {
            to->w = from->w = 0;
            to->x;
        }
        word = player->trail;
        for (i = 0; i < 6; i++, word++)
            *word = 0;
        if (player->active && player->kind == 19) {
            g_effect_work.quiet = 1;
            if (player->costume == 2) {
                effect_spawn_drift_picture(player, 0, 0x86);
                effect_start_weapon_burst(player, 0xC7E0);
                effect_start_weapon_burst(player, 0xB7EB);
                effect_start_limb_flames(player, 0x89D3);
            }
            effect_start_limb_flames(player, 0x8114);
            effect_start_weapon_burst(player, 0xC7FD);
            g_effect_work.quiet = 0;
        }
        player->mask = 0;
    }
    effect_build_random_tables();
    palette_load(g_effect_palettes, 0x1A0, 0x260, 0);
    g_system.split = g_system.area = 0;
}

/* Mark the list of effects as gone. */
void effect_pool_disable(void)
{
    register Pool *pool;

    pool = g_effect_pool;
    if (pool)
        pool->magic = 0x656D6164;
}

/* Mark the list of effects as usable again. */
void effect_pool_enable(void)
{
    register Pool *pool;

    pool = g_effect_pool;
    if (pool)
        pool->magic = 0x6666656F;
}

/* Fill the tables of random directions used by the effects. */
void effect_build_random_tables(void)
{
    register int i;
    register Mark *mark, *speed;
    register Vec4 *cone;
    register float radius;
    register float scale;

    mark = g_effect_work.ring;
    speed = g_effect_work.speed;
    for (i = 0; i < 128; i++, mark++, speed++) {
        radius = (float) ((rand() & 255) + 172) * 0.001f;
        math_spherical_to_point((Vec4 *) mark, radius, rand() << 1, rand() << 1);
        if (i >= 64)
            mark->w = i - 64;
        else
            mark->w = i;
        scale = (float) (speed->w = (rand() & 3) + 8);
        speed->w--;
        speed->x = mark->x * scale;
        speed->y = mark->y * scale;
        speed->z = mark->z * scale;
    }
    cone = g_effect_work.cone;
    for (i = 0; i < 128; i++, cone++) {
        radius = (float) ((rand() & 255) + 172) * 0.001f;
        if (i & 1)
            math_spherical_to_point(cone, radius, rand() - 0x4000, rand() & 0x3FFF);
        else
            math_spherical_to_point(cone, radius / 2.0f, 0x4000 - rand(), (rand() & 0x3FFF) - 0x4000);
        cone->w = 1.0f;
    }
    mark = g_effect_work.drop;
    for (i = 0; i < 128; i++, mark++) {
        radius = (float) ((rand() & 255) - 58) * 0.001f;
        math_spherical_to_point((Vec4 *) mark, radius, (rand() & 0x1FFF) - 0x1000, (rand() & 0xFFF) - 0x800);
        if (mark->y < 0.0f) {
            if (i & 1) {
                mark->x *= -1.0f;
                mark->y *= -1.0f;
                mark->z *= -1.0f;
            } else {
                mark->x /= 4.0f;
                mark->y /= 4.0f;
                mark->z /= 4.0f;
            }
        }
        mark->w = (rand() & 15) + 17;
    }
}

/* The point at a distance along a direction given as two angles. */
void math_spherical_to_point(Vec4 *to, float radius, int turn, int tilt)
{
    float sine, cosine, sine2, cosine2;

    fsca(turn, &sine, &cosine);
    fsca(tilt, &sine2, &cosine2);
    to->x = radius * cosine * cosine2;
    to->y = radius * cosine * sine2;
    to->z = -(radius * sine);
}
