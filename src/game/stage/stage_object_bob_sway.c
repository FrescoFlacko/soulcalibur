/* @unit 8c06a460-8c06a640 -round=zero -speed */
/* Stage object that bobs and sways. */

typedef struct {
    char pad[32];
    float x, y, z;
} Src;
typedef struct {
    float f[16];
} ModelMatrix;
typedef struct {
    int a0, a4;
    ModelMatrix m;
    int f72;
    void *parent;
    short f80, f82;
    float rx, ry, rz, vx, vy, vz;
    int f108, f112;
    float ph;
} Obj;
extern Src *g_task_current;
extern Obj *g_task_current_work;
extern float rand_lfsr_unit(void), math_sin_turns(float), math_floor(float);
extern void math_mtx_rot_zyx_inverse(float *, float, float, float),
    math_mtx_mul(float *, void *, float *);
void stage_object_bob_sway(void)
{
    Src *src = g_task_current;
    Obj *o = g_task_current_work;
    o->ph += rand_lfsr_unit() * 0.02f + 0.003f;
    o->vx += rand_lfsr_unit() * 0.003f + 0.001f;
    o->vz += rand_lfsr_unit() * 0.006f + 0.003f;
    o->m.f[13] = src->y + math_sin_turns(o->ph) * 0.15f - 0.085f;
    o->f82 = 1;
    if (!o->parent) {
        o->vy += rand_lfsr_unit() * 0.01f + 0.005f;
        math_mtx_rot_zyx_inverse((float *)&o->m, o->rx + math_sin_turns(o->vx) * 0.0045f,
                                 o->ry + math_sin_turns(o->vy) * 0.005f,
                                 o->rz + math_sin_turns(o->vz) * 0.0073f);
    } else {
        o->m.f[12] = src->x;
        o->m.f[13] = src->y;
        o->m.f[14] = src->z;
        math_mtx_rot_zyx_inverse((float *)&o->m, o->rx, o->ry, o->rz);
        math_mtx_mul((float *)&o->m, o->parent, (float *)&o->m);
    }
    o->ph -= math_floor(o->ph);
    o->vx -= math_floor(o->vx);
    o->vy -= math_floor(o->vy);
    o->vz -= math_floor(o->vz);
}
