/* @unit 8c0db6e0-8c0dbb20 -round=zero -speed */
#include "game/opening_setup.h"
typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    char pad_0C[0x1C - 0x0C];
    unsigned int address;
    char pad_20[0x40 - 0x20];
} Texture;
typedef struct {
    float rot_x, rot_y, rot_z;
    short image;
    char kind;
    char tint;
    char points, own_uv, own_points, shade;
    unsigned int *head;
    int color;
    int offset_color;
    char pad_20[0x30 - 0x20];
    Vec4 vertices[4];
    char pad_70[8];
    unsigned int parameter;
    unsigned int isp;
    unsigned int tsp;
    unsigned int texture;
    char pad_88[0x98 - 0x88];
    float phase;
    char pad_9C[0xAC - 0x9C];
    float spin;
} FaceWork;
typedef struct {
    char pad_00[0x12];
    short wait;
    char pad_14[0x20 - 0x14];
    float x, y, z, pos_w;
    char pad_30[0x38 - 0x30];
    unsigned int lifetime;
    unsigned int frames;
    FaceWork w;
} FaceTask;
#define RND() (rand() & 0x7FFF)
extern Texture g_texture_table[];
extern char g_opening_light_ray_task_name[];
extern int rand(void);
extern float rand_lfsr_unit(void);
extern void opening_animate_light_ray_task();
extern void wind_init_from_vector();
void opening_spawn_light_rays_task(void)
{
    Vec4 v[4];
    float base, g, h, x, y, z, far;
    int i, count, frame;
    Vec4 *p, *b, *c, *d;
    FaceTask *q;
    FaceWork *w;
    SceneState *s;
    Texture *tex;
    Task *t;

    t = g_task_current;
    s = &g_opening_state;
    tex = &g_texture_table[s->tex[0]];
    frame = t->frames;
    if (frame < 20) {
        if (0) /* SHC regalloc barrier */
            wind_init_from_vector(d);
        count = rand_lfsr_unit() * 8.0f + 1.0f;
        i = 0;
        p = &v[0];
        b = &v[1];
        c = &v[2];
        d = &v[3];
        base = frame * 0.35f + -3.5f;
        g = frame * 0.025f;
        h = -g;
        for (; i < count; i++) {
            if (0) /* SHC regalloc barrier */
                c++;
            if (0) /* SHC regalloc barrier */
                wind_init_from_vector(d);
            x = RND() * 7.6296274e-06f + 0.125f;
            y = rand_lfsr_unit() * 6.5f + 6.5f;
            far = rand_lfsr_unit() * 20.0f + 90.5f;
            p->x = -x;
            p->y = 0.0f;
            p->z = z = -8.0f - far;
            p->w = 1.0f;
            b->x = x;
            b->y = 0.0f;
            b->z = z;
            b->w = 1.0f;
            c->x = -x;
            c->y = -y;
            c->z = -8.0f;
            c->w = 1.0f;
            d->x = x;
            d->y = -y;
            d->z = -8.0f;
            d->w = 1.0f;
            if (0) /* SHC regalloc barrier */
                w->spin *= 6.10370137e-07f;
            q = (FaceTask *)task_create(4, 1, opening_animate_light_ray_task, g_opening_light_ray_task_name);
            q->wait = q->lifetime = (unsigned int)(rand_lfsr_unit() * 10.0f + 10.0f);
            q->x = base;
            q->y = 0.0f;
            q->z = 0.0f;
            q->pos_w = 1.0f;
            w = &q->w;
            w->phase = rand_lfsr_unit() * 0.35f;
            w->image = 2;
            w->kind = 1;
            w->points = 4;
            w->own_uv = 0;
            w->own_points = 0;
            if (0) /* SHC regalloc barrier */
                debug_print_stub(0);
            w->shade = 0;
            w->offset_color = 0;
            w->vertices[0] = *p;
            w->vertices[1] = *b;
            w->vertices[2] = *c;
            w->vertices[3] = *d;
            w->head = &w->parameter;
            w->parameter = 0x8080000B;
            w->isp = 0x88000000;
            w->tsp = 0x84B120DB;
            w->texture = (tex->address >> 3 & 0x1FFFFF) | tex->format;
            w->rot_x = 0.0f;
            w->rot_y = 0.0f;
            if (rand_lfsr_unit() < 0.5f) {
                w->rot_z = g + rand_lfsr_unit() * 0.05f + -0.25f;
                if (w->rot_z > -0.25f && w->rot_z < 0.25f)
                    w->spin = RND() * 6.10370137e-07f;
                else
                    w->spin = -(RND() * 6.10370137e-07f);
            } else {
                if (0) /* SHC regalloc barrier */
                    c++;
                w->rot_z = h - rand_lfsr_unit() * 0.05f + -0.25f;
                if (w->rot_z > -0.25f && w->rot_z < 0.25f)
                    w->spin = RND() * 6.10370137e-07f;
                else
                    w->spin = -(RND() * 6.10370137e-07f);
            }
        }
        if (0) /* SHC regalloc barrier */
            wind_init_from_vector(g);
    }
    if (0) /* SHC regalloc barrier */
        p++;
    t->frames++;
    if (0) /* SHC regalloc barrier */
        wind_init_from_vector(h);
    if (0) /* SHC regalloc barrier */
        c++;
    if (TASK_FRAMES(t) >= 80)
        task_destroy(t, 1);
}
