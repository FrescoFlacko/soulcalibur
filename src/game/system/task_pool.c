/* @unit 8c071220-8c071580 @fill NOP:00 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, wait;
    int state;
    void (*run)(void);
    int draw;
    float x, y, z, w;
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
typedef struct { int work[48]; } TaskWork;   /* follows every Task; the last word is its index */
typedef struct { Task task; TaskWork work; } TaskSlot;

extern unsigned g_task_model_list;
extern int g_task_model_list_end, g_task_current_work, g_task_run_count, g_task_capacity, g_task_prewarming;
extern unsigned g_task_pool[];
extern Task *g_task_list_head, *g_task_free_head, *g_task_list_tail, *g_task_next, *g_task_current;

/* Makes a list of free tasks at `base`; returns the end of it. */
void *task_pool_init(unsigned base, int count)
{
    int i;
    Task *t, *prev, *next;
    int index;

    g_task_model_list = 0;
    g_task_model_list_end = 0;
    *g_task_pool = (base + 31) & ~31;
    g_task_capacity = count;
    g_task_prewarming = 0;
    g_task_run_count = 0;
    g_task_current = 0;
    g_task_current_work = 0;
    prev = 0; index = 0;
    t = (Task *)*g_task_pool;
    next = (Task *)((TaskSlot *)t + 1);
    for (i = count - 1; i > 0; i--) {
        t->prev = prev;
        t->next = next;
        t->parent = 0;
        t->id = -1;
        t->run = 0;
        t->draw = 0;
        ((TaskWork *)(t + 1))->work[47] = index++;
        prev = t;
        t = next;
        next = (Task *)((TaskSlot *)next + 1);
    }
    t->prev = prev;
    t->next = 0;
    t->parent = 0;
    t->id = -1;
    t->run = 0;
    t->draw = 0;
    ((TaskWork *)(t + 1))->work[47] = index;
    g_task_list_head = 0;
    g_task_free_head = (Task *)*g_task_pool;
    g_task_list_tail = t;
    {
        TaskSlot *s = (TaskSlot *)t;
        s++;
        return s;
    }
}

/* Starts a task under the current one; 0 when none is free. */
Task *task_create(int id, int clear, void (*run)(void))
{
    Task *t = g_task_free_head, *n, *after;
    if (t->id != -1) return 0;
    n = t->next;
    if (n->id == -1) g_task_free_head = n;
    else g_task_free_head = 0;
    n->prev = 0;
    if (!(n = g_task_current)) {
        n = g_task_list_tail;
        n->next = t;
        t->prev = n;
        t->next = 0;
        g_task_list_tail = t;
        if (!g_task_list_head) g_task_list_head = t;
        t->depth = 0;
    } else {
        after = n->next;
        n->next = t;
        if (after) after->prev = t;
        else g_task_list_tail = t;
        t->prev = n;
        t->parent = n;
        t->next = after;
        t->depth = n->depth + 1;
        n->children++;
    }
    t->id = id;
    t->children = 0;
    t->wait = 0;
    t->state = 0;
    t->run = run;
    t->draw = 0;
    t->x = 0.0f;
    t->y = 0.0f;
    t->z = 0.0f;
    t->w = 0.0f;
    t->unk_38 = 0;
    t->unk_3C = 0;
    if (clear) {
        int *w = &((TaskWork *)(t + 1))->work[47];
        int i;
        for (i = 47; i; i--) *--w = 0;
    }
    return t;
}

#define FREE_TASK(t) \
    prev = (t)->prev; \
    next = (t)->next; \
    g_task_next = next; \
    if (!prev) { \
        g_task_free_head = (t); \
        g_task_list_head = next; \
        (t)->id = -1; \
    } else { \
        prev->next = next; \
        if (next) next->prev = prev; \
        free = g_task_free_head; \
        if (free) { \
            free->prev = (t); \
            (t)->next = free; \
        } else { \
            (t)->next = g_task_list_head; \
        } \
        (t)->prev = 0; \
        g_task_free_head = (t); \
        (t)->id = -1; \
        (t) = (t)->parent; \
        if (t) (t)->children--; \
    }

/* Ends a task: 0 it alone, 1 with those under it, 3 only those under it. */
void task_destroy(Task *t, int how)
{
    Task *prev, *next, *free;
    int depth;
    if (!t) t = g_task_current;
    if (!t) return;
    if ((unsigned)t < g_task_pool[0]) return;
    if ((unsigned)t >= g_task_pool[0] + 0x20000) return;
    if (t->id == -1) return;
again:
    switch (how) {
    case 0:
        if (t->children) {
            how = 1;
            goto again;
        }
        FREE_TASK(t)
        break;
    case 1:
        depth = t->depth;
        do {
    under:
            FREE_TASK(t)
            t = next;
        } while (t && t->depth > depth);
        break;
    case 2:
        break;
    case 3:
        if (t->children) {
            t = t->next;
            goto under;         /* with `depth` never set */
        }
        break;
    }
}

/* Where `count` words' worth of space from `base` ends. */
unsigned task_reserve_model_list(int count, unsigned base)
{
    base = (base + 31) & ~31;
    g_task_model_list = base;
    base += (count + 2) * 4;
    return base;
}
