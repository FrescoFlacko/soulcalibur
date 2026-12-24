/* @unit 8c071220-8c071580 @fill NOP:00 -round=zero -speed */
/* The pool of tasks: a tree of small jobs, each with a function called every frame. */
#include "game/sh4_math.h"
#include "game/sc_ui_defs.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, wait;
    int state;
    void (*run)(void);
    int draw;
    float x, y, z, w;
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
typedef struct {
    int work[48];
} TaskWork; /* follows every Task; the last word is its index */
typedef struct {
    Task task;
    TaskWork work;
} TaskSlot;

extern unsigned g_task_model_list;
extern int g_task_model_list_end, g_task_current_work, g_task_run_count, g_task_capacity,
    g_task_prewarming;
extern unsigned g_task_pool[];
extern Task *g_task_list_head, *g_task_free_head, *g_task_list_tail, *g_task_next, *g_task_current;

/* Makes a list of free tasks at `base`; returns the end of it. */
void *task_pool_init(unsigned base, int count)
{
    int i;
    Task *task, *prev, *next;
    int index;

    g_task_model_list = 0;
    g_task_model_list_end = 0;
    *g_task_pool = (base + SC_ALIGN_32) & ~SC_ALIGN_32;
    g_task_capacity = count;
    g_task_prewarming = 0;
    g_task_run_count = 0;
    g_task_current = 0;
    g_task_current_work = 0;
    prev = 0;
    index = 0;
    task = (Task *)*g_task_pool;
    next = (Task *)((TaskSlot *)task + 1);
    for (i = count - 1; i > 0; i--) {
        task->prev = prev;
        task->next = next;
        task->parent = 0;
        task->id = -1;
        task->run = 0;
        task->draw = 0;
        ((TaskWork *)(task + 1))->work[47] = index++;
        prev = task;
        task = next;
        next = (Task *)((TaskSlot *)next + 1);
    }
    task->prev = prev;
    task->next = 0;
    task->parent = 0;
    task->id = -1;
    task->run = 0;
    task->draw = 0;
    ((TaskWork *)(task + 1))->work[47] = index;
    g_task_list_head = 0;
    g_task_free_head = (Task *)*g_task_pool;
    g_task_list_tail = task;
    {
        TaskSlot *task_slot = (TaskSlot *)task;
        task_slot++;
        return task_slot;
    }
}

/* Starts a task under the current one; 0 when none is free. */
Task *task_create(int id, int clear, void (*run)(void))
{
    Task *task = g_task_free_head, *next, *after;
    if (task->id != -1)
        return 0;
    next = task->next;
    if (next->id == -1)
        g_task_free_head = next;
    else
        g_task_free_head = 0;
    next->prev = 0;
    if (!(next = g_task_current)) {
        next = g_task_list_tail;
        next->next = task;
        task->prev = next;
        task->next = 0;
        g_task_list_tail = task;
        if (!g_task_list_head)
            g_task_list_head = task;
        task->depth = 0;
    } else {
        after = next->next;
        next->next = task;
        if (after)
            after->prev = task;
        else
            g_task_list_tail = task;
        task->prev = next;
        task->parent = next;
        task->next = after;
        task->depth = next->depth + 1;
        next->children++;
    }
    task->id = id;
    task->children = 0;
    task->wait = 0;
    task->state = 0;
    task->run = run;
    task->draw = 0;
    task->x = 0.0f;
    task->y = 0.0f;
    task->z = 0.0f;
    task->w = 0.0f;
    task->unk_38 = 0;
    task->unk_3C = 0;
    if (clear) {
        int *w = &((TaskWork *)(task + 1))->work[47];
        int i;
        for (i = 47; i; i--)
            *--w = 0;
    }
    return task;
}

#define FREE_TASK(t)                      \
    prev = (t)->prev;                     \
    next = (t)->next;                     \
    g_task_next = next;                   \
    if (!prev) {                          \
        g_task_free_head = (t);           \
        g_task_list_head = next;          \
        (t)->id = -1;                     \
    } else {                              \
        prev->next = next;                \
        if (next)                         \
            next->prev = prev;            \
        free = g_task_free_head;          \
        if (free) {                       \
            free->prev = (t);             \
            (t)->next = free;             \
        } else {                          \
            (t)->next = g_task_list_head; \
        }                                 \
        (t)->prev = 0;                    \
        g_task_free_head = (t);           \
        (t)->id = -1;                     \
        (t) = (t)->parent;                \
        if (t)                            \
            (t)->children--;              \
    }

/* Ends a task: 0 it alone, 1 with those under it, 3 only those under it. */
void task_destroy(Task *task, int how)
{
    Task *prev, *next, *free;
    int depth;
    if (!task)
        task = g_task_current;
    if (!task)
        return;
    if ((unsigned)task < g_task_pool[0])
        return;
    if ((unsigned)task >= g_task_pool[0] + 0x20000)
        return;
    if (task->id == -1)
        return;
again:
    switch (how) {
    case SC_TASK_END:
        if (task->children) {
            how = SC_TASK_END_TREE;
            goto again;
        }
        FREE_TASK(task)
        break;
    case SC_TASK_END_TREE:
        depth = task->depth;
        do {
        under:
            FREE_TASK(task)
            task = next;
        } while (task && task->depth > depth);
        break;
    case 2:
        break;
    case SC_TASK_END_CHILDREN:
        if (task->children) {
            task = task->next;
            goto under; /* with `depth` never set */
        }
        break;
    }
}

/* Where `count` words' worth of space from `base` ends. */
unsigned task_reserve_model_list(int count, unsigned base)
{
    base = (base + SC_ALIGN_32) & ~SC_ALIGN_32;
    g_task_model_list = base;
    base += (count + 2) * 4;
    return base;
}
