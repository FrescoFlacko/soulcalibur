/* @unit 8c06aea0-8c06b100 -round=zero -speed */
#include "game/stage_object.h"

typedef struct { void (*update)(void); int parent; Vec3 rot; } Design;
extern short g_stage_object_count;
extern const char k_fmt_stage_object_count_log[], k_msg_stage_objects_increased[];
extern char k_task_name_stage_object[];
extern int task_reserve_model_list(int, int);
extern void debug_log_stub(const char *, ...);
extern LeafTask *task_create(int, int, void (*)(void), void *);
extern Place *stage_get_texture(int);

/* Makes the stage's leaves; a design's parent is -1, the number of an earlier leaf or 100 more. */
int stage_objects_create(int arg, Design *d)
{
    Matrix *list[256];
    int i;
    Design *first = d;
    int n = g_stage_object_count;
    arg = task_reserve_model_list(n, arg);
    debug_log_stub(k_fmt_stage_object_count_log, n);
    for (i = 0; i < n; i++, d++) {
        LeafTask *t;
        Leaf *l;
        Place *p;
        if (!d->update) {
            debug_log_stub(k_msg_stage_objects_increased);
            d = first;
        }
        t = task_create(6, 1, d->update, k_task_name_stage_object);
        l = &t->leaf;
        p = stage_get_texture(i);
        l->place = p;
        l->index = i;
        l->unk_04 = 0.3f;
        l->rot.x = d->rot.x + (float)p->rx * (1.0f / 65536.0f);
        l->rot.y = d->rot.y + (float)p->ry * (1.0f / 65536.0f);
        l->rot.z = d->rot.z + (float)p->rz * (1.0f / 65536.0f);
        t->pos.x = p->pos.x;
        t->pos.y = p->pos.y;
        t->pos.z = p->pos.z;
        t->pos.w = 1.0f;
        if (d->parent < 0) {
            math_mtx_rot_zyx(&l->m, l->rot.x, l->rot.y, l->rot.z);
            l->m.t.x = t->pos.x;
            l->m.t.y = t->pos.y;
            l->m.t.z = t->pos.z;
            l->parent = 0;
        } else {
            int k = d->parent;
            if (k < 100) {
                l->parent = list[k];
                t->pos.x -= l->parent->t.x;
                t->pos.y -= l->parent->t.y;
                t->pos.z -= l->parent->t.z;
            } else {
                k -= 100;
                l->parent = list[k];
            }
        }
        list[i] = &l->m;
        l->phase = (float)(rand() & 0x7fff) * 3.051851e-05f;
        l->speed.x = rand_lfsr_unit();
        l->speed.y = rand_lfsr_unit();
        l->speed.z = (float)(rand() & 0x7fff) * 3.051851e-05f;
    }
    return arg;
}
