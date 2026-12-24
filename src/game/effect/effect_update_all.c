/* @unit 8c0c1d40-8c0c2462 -round=zero -speed */
/* Runs all effects once a frame. */
#include <machine.h>
#include <umachine.h>
#include "game/sc_ui_defs.h"

typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    float x, y, z;
    int w;
} Mark;
typedef struct {
    float m[4][4];
} Mtx;

typedef struct {
    char unk_000[0x1D4];
    Mtx *joint; /* 0x1D4 */
} Book;

typedef struct {
    char unk_0000[0x5924];
    Mark to[16]; /* 0x5924 */
    Mark from[16]; /* 0x5A24 */
    Vec4 tip[2], base[2]; /* 0x5B24 */
    Vec4 last_tip[2], last_base[2]; /* 0x5B64 */
    char unk_5BA4[0x5D40 - 0x5BA4];
    int style; /* 0x5D40 */
    char unk_5D44[0x5D98 - 0x5D44];
    int active; /* 0x5D98 */
    Book *book;
    char unk_5DA0[0x86DC - 0x5DA0];
} Player; /* 0x86DC bytes */

/* An effect on the list, with its own data after it. */
typedef struct Task {
    struct Task *prev, *next;
    int state; /* 0x08 */
    int (*run)(void *data);
    int data[1]; /* 0x10 */
} Task;

typedef struct {
    int magic;
    Task *free;
    Task *used;
    Task *tail;
} Pool;

typedef struct {
    int unk_000[69];
    int frame, paused; /* 0x114 */
    int unk_11C[209];
    int split, area, limit; /* 0x460 */
} System;

extern Pool *g_effect_pool;
extern int g_effect_frame_count;
extern Player g_fighters[2];
extern Vec4 *g_weapon_blade_ends[];
extern int g_effect_bone_table[];
extern System g_system;
extern int rand(void);
extern void effect_draw_weapon_glow(Player *player);

/* Place the weapon points of both players, then run the list of effects. */
void effect_update_all(void)
{
    register Task *old;
    register Vec4 *from;
    register int flags;
    Vec4 *tip;
    register Task *prev;
    register int kind;
    register Mark *place;
    register Vec4 *base;
    register Pool *pool;
    Mtx *body;
    register Task *task;
    register Task *next;
    register Player *player;
    register Mtx *joint;
    register Vec4 *table;
    int side;
    Vec4 *to;
    register int i;
    register Vec4 *source;
    register int index;
    register Mark *mark;

    pool = g_effect_pool;
    if (!pool || pool->magic != 0x6666656F)
        return;
    while (0) {
    } /* SHC regalloc barrier */
    player = &g_fighters[0];
    pool->free;
    side = 0;
    do {
        if (player->active) {
            tip = player->tip;
            base = player->base;
            to = player->last_tip;
            from = player->last_base;
            *to++ = *tip++;
            *to = *tip;
            *from++ = *base++;
            *from = *base;
            tip--;
            base--;
            joint = player->book->joint + 96;
            if (player->style == SC_CHAR_MAXI_TWO_NUNCHAKU)
                index = 0;
            else
                index = 0;
            table = g_weapon_blade_ends[player->style];
            ld_ext((float *)(joint + index));
            ftrv((float *)table, (float *)tip);
            table++;
            ftrv((float *)table, (float *)base);
            if (0) {
                index = 0;
            } /* SHC regalloc barrier */
            table++;
            joint++;
            ld_ext((float *)(joint + index * 2));
            tip++;
            ftrv((float *)table, (float *)tip);
            table++;
            base++;
            ftrv((float *)table, (float *)base);
            mark = player->to;
            place = player->from;
            for (i = 0; i < 16; i++, mark++, place++) {
                kind = mark->w;
                flags = place->w;
                if (kind && (flags & 0x8000)) {
                    index = flags & 63;
                    if (index < 32)
                        source = (Vec4 *)player->book->joint[g_effect_bone_table[index]].m[3];
                    else
                        source = &player->tip[index - 32];
                    ((Vec4 *)place)->w = 1.0f;
                    body = player->book->joint;
                    ld_ext((float *)body);
                    ftrvsub((float *)place, (float *)body->m[3], (float *)mark);
                    mark->x += source->x;
                    mark->y += source->y;
                    mark->z += source->z;
                    mark->w = kind;
                    place->w = flags;
                }
            }
            effect_draw_weapon_glow(player);
        }
        side++;
        player++;
    } while (side < 2);
    if (!g_system.paused)
        g_effect_frame_count = (rand() & 3) << 30 | rand() << 15 | rand();
    pool = g_effect_pool;
    task = pool->used;
    if (g_system.area > g_system.limit)
        g_system.split = 3;
    else if (g_system.split)
        g_system.split--;
    g_system.area = 0;
    while (task) {
        if (task->state > 0) {
            if (task->run(task->data))
                task->state = -2;
        } else if (task->state < 0) {
            task->state++;
            if (!task->state) {
                prev = task->prev;
                next = task->next;
                if (prev) {
                    if (task == pool->used)
                        pool->used = next;
                    prev->next = next;
                    if (!next)
                        pool->tail = prev;
                    else
                        next->prev = prev;
                    old = pool->free;
                    pool->free = task;
                    task->next = old;
                    task->prev = 0;
                    old->prev = task;
                } else
                    pool->used = next;
                task = next;
                continue;
            }
        }
        task = task->next;
    }
}
