/* @unit 8c06aea0-8c06b100 -round=zero -speed */
/* Creates a stage's animated objects from its table. */
#include "game/stage_object.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    void (*update)(void);
    int parent;
    Vec3 rot;
} Design;
extern short g_stage_object_count;
extern const char k_fmt_stage_object_count_log[], k_msg_stage_objects_increased[];
extern char k_task_name_stage_object[];
extern int task_reserve_model_list(int, int);
extern void debug_log_stub(const char *, ...);
extern LeafTask *task_create(int, int, void (*)(void), void *);
extern Place *stage_get_texture(int);

/* Makes the stage's objects; a design's parent is -1, the number of an earlier object or 100 more. */
int stage_objects_create(int arg, Design *design)
{
    Matrix *list[256];
    int i;
    Design *first = design;
    int n = g_stage_object_count;
    arg = task_reserve_model_list(n, arg);
    debug_log_stub(k_fmt_stage_object_count_log, n);
    for (i = 0; i < n; i++, design++) {
        LeafTask *leaf_task;
        Leaf *l;
        Place *p;
        if (!design->update) {
            debug_log_stub(k_msg_stage_objects_increased);
            design = first;
        }
        leaf_task = task_create(SC_TASK_KIND_MODEL, 1, design->update, k_task_name_stage_object);
        l = &leaf_task->leaf;
        p = stage_get_texture(i);
        l->place = p;
        l->index = i;
        l->unk_04 = 0.3f;
        l->rot.x = design->rot.x + (float)p->rx * (1.0f / SC_ANGLE_UNITS);
        l->rot.y = design->rot.y + (float)p->ry * (1.0f / SC_ANGLE_UNITS);
        l->rot.z = design->rot.z + (float)p->rz * (1.0f / SC_ANGLE_UNITS);
        leaf_task->pos.x = p->pos.x;
        leaf_task->pos.y = p->pos.y;
        leaf_task->pos.z = p->pos.z;
        leaf_task->pos.w = 1.0f;
        if (design->parent < 0) {
            math_mtx_rot_zyx(&l->m, l->rot.x, l->rot.y, l->rot.z);
            l->m.t.x = leaf_task->pos.x;
            l->m.t.y = leaf_task->pos.y;
            l->m.t.z = leaf_task->pos.z;
            l->parent = 0;
        } else {
            int k = design->parent;
            if (k < 100) {
                l->parent = list[k];
                leaf_task->pos.x -= l->parent->t.x;
                leaf_task->pos.y -= l->parent->t.y;
                leaf_task->pos.z -= l->parent->t.z;
            } else {
                k -= 100;
                l->parent = list[k];
            }
        }
        list[i] = &l->m;
        l->phase = (float)(rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
        l->speed.x = rand_lfsr_unit();
        l->speed.y = rand_lfsr_unit();
        l->speed.z = (float)(rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
    }
    return arg;
}
