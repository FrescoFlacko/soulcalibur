/* @unit 8c06f460-8c071220 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { float m[4][4]; } Matrix;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, wait;    /* 0x10 */
    int state;                          /* 0x14 */
    void (*run)(void);
    void (*draw)(void);
    Vec4 pos;                           /* 0x20 */
    int unk_30, unk_34, unk_38, unk_3C;
    int work[48];                       /* 0x40 */
} Task;
typedef struct {
    Vec4 at;
    float unk_10, unk_14, top_z, unk_1C;
    float w, h, sx, sy;                 /* 0x20 */
    float scale;                        /* 0x30 */
    unsigned char image, reload, low, turn, wide, tint;
    unsigned short frame;               /* 0x3A */
    unsigned head;                      /* 0x3C */
    int *uv;                            /* 0x40 */
} Sprite;
typedef struct {
    int cmd;
    float x0, y0, z0, x1, y1, z1, x2, y2, z2, x3, y3, z3;
    int uv0, uv1, uv2;
} Quad;
typedef struct { int word[8]; } Head;
typedef struct { int cmd, x, y, z; float u, v; int color, offset; } Vert;
typedef struct { int x, y, z, w; } IVec;
typedef struct { float u, v; } Uv;
typedef struct { int color, offset; } Color;
typedef struct {
    Vec3 center;
    float radius;                       /* 0x0C */
    Vec3 rot;                           /* 0x10 */
    int *head;                          /* 0x1C */
    unsigned char points, image, kind, flags;   /* 0x20 */
    Vec4 *vertices;                     /* 0x24 */
    int *colors;                        /* 0x28 */
    Uv *uvs;                            /* 0x2C */
    unsigned char *strip;               /* 0x30 */
    float u, v, w;                      /* 0x34 */
    Vec3 scale;                         /* 0x40 */
    int color;                          /* 0x4C */
} Mesh;
typedef struct {
    char pad_000[0x4C];
    int points;                         /* 0x4C */
    int *colors;                        /* 0x50 */
    Matrix view;                        /* 0x54 */
    Matrix screen;                      /* 0x94 */
    char pad_0D4[0x620];
    unsigned *images;                   /* 0x6F4 */
} Render;

extern int *g_task_sq_ptr;
extern float g_task_light_level;
extern Render g_render_state;
extern int g_camera_matrix[];
extern float math_vec3_inverse_length(Vec3 *v), math_view_direction_dot(void *a, Vec4 *b, Mesh *c);
extern int color_scale(int color, float k);
extern void render_project_points(Vec4 *in, IVec *out, int count, float w), color_split_over_range(int color, int *c0, int *c1);
extern void math_mtx_rot_zyx(Matrix *m, float x, float y, float z), math_mtx_rot_zxy_inverse(Matrix *m, float x, float y, float z);
extern void math_mtx_mul(Matrix *out, Matrix *a, Matrix *b);

/* Copies 24 bytes with 64-bit moves; both pointers are on 8-byte boundaries. */
#pragma inline_asm(copy24)
static void copy24(int *src, int *dst)
{
    FSCHG
    FMOV.S @R4+,FR0
    FMOV.S @R4+,FR2
    FMOV.S @R4+,FR4
    ADD #24,R5
    FMOV.S FR4,@-R5
    FMOV.S FR2,@-R5
    FMOV.S FR0,@-R5
    FSCHG
}

/* Scales the vertex colors of a mesh by `k`, up to 255 pairs or a zero color. */
void color_scale_vertex_list(unsigned char *src, unsigned char *dst, float k)
{
    int n;

    for (n = 255; n > 0 && *(int *)src; n--) {
        dst[3] = src[3];
        dst[2] = src[2] * k;
        dst[1] = src[1] * k;
        dst[0] = src[0] * k;
        if (*(int *)src) {
            dst[7] = src[3];
            dst[6] = src[6] * k;
            dst[5] = src[5] * k;
            dst[4] = src[4] * k;
        } else ((int *)dst)[1] = *(int *)src;
        src += 8;
        dst += 8;
    }
}

/* Sends a flat screen-space sprite; w and h become its right and bottom edges. */
void task_draw_screen_sprite(Task *t)
{
    Sprite *s = (Sprite *)t->work;
    Quad *v;
    float w, h, z, l, top;
    int turn, *uv;

    if (s->head) {
        Head *d = (Head *)g_task_sq_ptr;
        int *p;
        unsigned head = s->head;

        if (head < 256) p = &t->work[head >> 2];
        else p = (int *)head;
        if (!((int)p & 7)) copy24(p, (int *)d);
        else {
            d->word[0] = p[0];
            d->word[1] = p[1];
            d->word[2] = p[2];
            d->word[3] = p[3];
            d->word[4] = p[4];
            d->word[5] = p[5];
        }
        prefetch(d);
        g_task_sq_ptr = (int *)(d + 1);
    }
    v = (Quad *)g_task_sq_ptr;
    z = t->pos.z;
    w = s->w;
    h = s->h;
    v->cmd = 0xf0000000;
    v->z0 = v->z1 = v->z2 = z;
    turn = s->turn;
    if (s->sx != 1.0f || s->sy != 1.0f) {
        w *= s->sx;
        h *= s->sy;
    }
    l = t->pos.x - w;
    w += t->pos.x;
    if (s->low) {
        top = t->pos.y - h - h;
        h = t->pos.y;
    } else {
        top = t->pos.y - h;
        h += t->pos.y;
    }
    if (!(turn & 1)) {
        v->x1 = v->x2 = w;
        v->x0 = v->x3 = l;
    } else {
        v->x1 = v->x2 = l;
        v->x0 = v->x3 = w;
    }
    if (!(turn & 2)) {
        v->y0 = v->y1 = top;
        v->y2 = v->y3 = h;
    } else {
        v->y0 = v->y1 = h;
        v->y2 = v->y3 = top;
    }
    prefetch(v);
    if (!s->wide) {
        uv = s->uv + s->frame * 4;
        v->uv0 = *uv++;
        v->uv1 = *uv++;
        v->uv2 = *uv;
    } else {
        uv = s->uv;
        uv += s->frame * 5;
        v->uv0 = uv[1];
        v->uv1 = uv[2];
        v->uv2 = uv[4];
    }
    prefetch((int *)v + 8);
    g_task_sq_ptr = (int *)(v + 1);
}

/* Draws a mesh task: builds its matrix, projects its points and sends its triangle strips to the
   store queue. Bit 1 of `flags` gives every strip vertex separate point, color and uv indices. */
void task_draw_mesh(Task *t)
{
    Mesh *mesh = (Mesh *)t->work;
    int kind = mesh->kind;
    Vert *v;
    int color, offset;
    unsigned *image;
    int two;
    Matrix m;
    IVec *points;
    int n;
    float k;
    int *colors;
    unsigned char *strip;
    Uv *uvs;
    float u0, v0;
    float d = math_view_direction_dot(g_camera_matrix, &t->pos, mesh);

    if (!(d > mesh->radius)) return;
    if (!(kind & 128)) math_mtx_rot_zyx(&m, mesh->rot.x, mesh->rot.y, mesh->rot.z);
    else math_mtx_rot_zxy_inverse(&m, mesh->rot.x, mesh->rot.y, mesh->rot.z);
    kind &= 127;
    m.m[3][0] = t->pos.x;
    m.m[3][1] = t->pos.y;
    m.m[3][2] = t->pos.z;
    k = mesh->scale.x;
    if (k != 1.0f) {
        m.m[0][0] *= k;
        m.m[0][1] *= k;
        m.m[0][2] *= k;
    }
    k = mesh->scale.y;
    if (k != 1.0f) {
        m.m[1][0] *= k;
        m.m[1][1] *= k;
        m.m[1][2] *= k;
    }
    k = mesh->scale.z;
    if (k != 1.0f) {
        m.m[2][0] *= k;
        m.m[2][1] *= k;
        m.m[2][2] *= k;
    }
    math_mtx_mul(&m, &g_render_state.screen, &m);
    ld_ext((float *)&m);
    points = (IVec *)(g_render_state.points + 31 & -32);
    render_project_points(mesh->vertices, points, mesh->points, mesh->w);
    {
        int *head, *d;

        image = g_render_state.images + mesh->image;
        head = mesh->head;
        {
            unsigned *q = image;

            *(int *)0xff000038 = *(int *)0xff00003c = *q >> 24;
        }
        d = (int *)(*image & 0x3ffffff | 0xe0000000);
        d[0] = *head++;
        d[1] = *head++;
        d[2] = *head++;
        d[3] = *head;
        prefetch(d);
        v = (Vert *)(d + 8);
    }
    strip = mesh->strip;
    color = !(mesh->flags & 1) ? mesh->color : 0;
    two = mesh->flags & 2;
    if (!color) {
        if (g_task_light_level > 0.99f) colors = mesh->colors;
        else {
            color_scale_vertex_list((unsigned char *)mesh->colors, (unsigned char *)g_render_state.colors, g_task_light_level);
            colors = g_render_state.colors;
        }
    } else if (g_task_light_level < 0.991f) color = color_scale(color, g_task_light_level);
    u0 = mesh->u;
    v0 = mesh->v;
    uvs = mesh->uvs;
    n = *strip++;
    if (!two) {
        v->cmd = 0xe0000000;
        switch (kind) {
            case 0:
                v->offset = v[1].offset = 0;
                while (n) {
                    v[1].cmd = 0xe0000000;
                    for (; n > 1; n--) {
                        int i = *strip++;
                        IVec *p = &points[i];
                        Uv *q = &uvs[i];

                        if (!color) v->color = ((Color *)colors)[i].color;
                        else v->color = color;
                        v->x = p->x;
                        v->y = p->y;
                        v->z = p->z;
                        v->u = u0 + q->u;
                        v->v = v0 + q->v;
                        prefetch(v);
                        v++;
                    }
                    v->cmd = 0xf0000000;
                    {
                        int i = *strip++;
                        IVec *p = &points[i];
                        Uv *q = &uvs[i];

                        if (!color) v->color = ((Color *)colors)[i].color;
                        else v->color = color;
                        v->x = p->x;
                        v->y = p->y;
                        v->z = p->z;
                        v->u = u0 + q->u;
                        v->v = v0 + q->v;
                        prefetch(v);
                        v++;
                    }
                    n = *strip++;
                }
                break;
            case 1:
                while (n) {
                    v[1].cmd = 0xe0000000;
                    for (; n > 1; n--) {
                        int i = *strip++;
                        IVec *p = &points[i];
                        Color *c = &((Color *)colors)[i];
                        Uv *q = &uvs[i];

                        v->x = p->x;
                        v->y = p->y;
                        v->z = p->z;
                        v->color = c->color;
                        v->offset = c->offset;
                        v->u = u0 + q->u;
                        v->v = v0 + q->v;
                        prefetch(v);
                        v++;
                    }
                    v->cmd = 0xf0000000;
                    {
                        int i = *strip++;
                        IVec *p = &points[i];
                        Color *c = &((Color *)colors)[i];
                        Uv *q = &uvs[i];

                        v->x = p->x;
                        v->y = p->y;
                        v->z = p->z;
                        v->color = c->color;
                        v->offset = c->offset;
                        v->u = u0 + q->u;
                        v->v = v0 + q->v;
                        prefetch(v);
                        v++;
                    }
                    n = *strip++;
                }
                break;
            case 2:
                colors = mesh->colors;
                if (color) color_split_over_range(color, &color, &offset);
                while (n) {
                    v[1].cmd = 0xe0000000;
                    for (; n > 1; n--) {
                        int i = *strip++;
                        IVec *p;
                        Uv *q;

                        if (!color) color_split_over_range(colors[i], &v->color, &v->offset);
                        else {
                            v->color = color;
                            v->offset = offset;
                        }
                        q = &uvs[i];
                        p = &points[i];
                        v->x = p->x;
                        v->y = p->y;
                        v->z = p->z;
                        v->u = u0 + q->u;
                        v->v = v0 + q->v;
                        prefetch(v);
                        v++;
                    }
                    v->cmd = 0xf0000000;
                    {
                        int i = *strip++;
                        IVec *p;
                        Uv *q;

                        if (!color) color_split_over_range(colors[i], &v->color, &v->offset);
                        else {
                            v->color = color;
                            v->offset = offset;
                        }
                        p = &points[i];
                        q = &uvs[i];
                        v->x = p->x;
                        v->y = p->y;
                        v->z = p->z;
                        v->u = u0 + q->u;
                        v->v = v0 + q->v;
                        prefetch(v);
                        v++;
                    }
                    n = *strip++;
                }
                break;
        }
    } else {
        v->cmd = 0xe0000000;
        switch (kind) {
            case 0:
                v->offset = v[1].offset = 0;
                while (n) {
                    v[1].cmd = 0xe0000000;
                    for (; n > 1; n--) {
                        int *p = (int *)&points[*strip++];
                        Uv *q;

                        v->color = ((Color *)colors)[*strip++].color;
                        q = &uvs[*strip++];
                        v->x = *p++;
                        v->y = *p++;
                        v->z = *p;
                        v->u = u0 + q->u;
                        v->v = v0 + q->v;
                        prefetch(v);
                        v++;
                    }
                    v->cmd = 0xf0000000;
                    {
                        int *p = (int *)&points[*strip++];
                        Uv *q;

                        v->color = ((Color *)colors)[*strip++].color;
                        q = &uvs[*strip++];
                        v->x = *p++;
                        v->y = *p++;
                        v->z = *p;
                        v->u = u0 + q->u;
                        v->v = v0 + q->v;
                        prefetch(v);
                        v++;
                    }
                    n = *strip++;
                }
                break;
            case 1:
                while (n) {
                    v[1].cmd = 0xe0000000;
                    for (; n > 1; n--) {
                        IVec *p = &points[*strip++];
                        Color *c = &((Color *)colors)[*strip++];
                        Uv *q = &uvs[*strip++];

                        v->x = p->x;
                        v->y = p->y;
                        v->z = p->z;
                        v->color = c->color;
                        v->offset = c->offset;
                        v->u = u0 + q->u;
                        v->v = v0 + q->v;
                        prefetch(v);
                        v++;
                    }
                    v->cmd = 0xf0000000;
                    {
                        IVec *p = &points[*strip++];
                        Color *c = &((Color *)colors)[*strip++];
                        Uv *q = &uvs[*strip++];

                        v->x = p->x;
                        v->y = p->y;
                        v->z = p->z;
                        v->color = c->color;
                        v->offset = c->offset;
                        v->u = u0 + q->u;
                        v->v = v0 + q->v;
                        prefetch(v);
                        v++;
                    }
                    n = *strip++;
                }
                break;
            case 2:
                colors = mesh->colors;
                while (n) {
                    v[1].cmd = 0xe0000000;
                    for (; n > 1; n--) {
                        IVec *p = &points[*strip++];
                        Uv *q;

                        color_split_over_range(colors[*strip++], &v->color, &v->offset);
                        q = &uvs[*strip++];
                        v->x = p->x;
                        v->y = p->y;
                        v->z = p->z;
                        v->u = u0 + q->u;
                        v->v = v0 + q->v;
                        prefetch(v);
                        v++;
                    }
                    v->cmd = 0xf0000000;
                    {
                        IVec *p = &points[*strip++];
                        Uv *q;

                        color_split_over_range(colors[*strip++], &v->color, &v->offset);
                        q = &uvs[*strip++];
                        v->x = p->x;
                        v->y = p->y;
                        v->z = p->z;
                        v->u = u0 + q->u;
                        v->v = v0 + q->v;
                        prefetch(v);
                        v++;
                    }
                    n = *strip++;
                }
                break;
        }
    }
    {
        register unsigned mask = 0xfc000000;

        *image = mask & *image | (unsigned)v & 0x3ffffff;
    }
}

/* The size of the component of `a` along `b`. */
float math_abs_component_along(float *a, Vec3 *b)
{
    float v[4];
    float k = math_vec3_inverse_length(b);

    v[0] = b->x * k;
    v[1] = b->y * k;
    v[2] = b->z * k;
    v[3] = 0.0f;
    return fabsf(fipr(a, &v[0]));
}

typedef struct {
    Vec3 rot;
    unsigned short image;               /* 0x0C */
    unsigned char kind, tint;
    unsigned char points, own_uv, own_points, shade;    /* 0x10 */
    unsigned head;                      /* 0x14 */
    int color, offset;                  /* 0x18 */
    Vec4 first;                         /* 0x20 */
    union { Vec4 v[4]; Vec4 *p; } points_;    /* 0x30 */
    int *uv;                            /* 0x70 */
    int frame;                          /* 0x74 */
} Face;
typedef struct {
    int unk_00[5];
    float row0_w; int unk_18[3];
    float row1_w; int unk_28[3];
    float row2_w;
    Vec4 at;                            /* 0x38 */
    int unk_48[2];
    short keep, test;                   /* 0x50 */
} Model;
typedef struct { int cmd, x, y, z, uv, unk_14, color, offset; } Vert2;    /* Vert with packed 16-bit uv */
typedef struct { float x0, y0, x1, y1, x2, y2, x3, y3; } Rect;
typedef struct { char pad_000[0x118]; int pause; char pad_11C[0x1E8]; float fade, light; } System;

extern Task *g_task_list_head, *g_task_next, *g_task_current;
extern int *g_task_current_work;
extern int **g_task_model_list_end, **g_task_model_list, **g_render_model_list;
extern int *g_task_draw_list_slot;
extern int *g_vertex_buffer_desc;
extern int g_task_paused, g_task_active_count, g_task_prewarming, g_task_default_uvs[];
extern unsigned g_task_run_count;
extern Vec4 g_task_view_origin, g_vec4_origin;
extern Matrix g_view_matrix, g_ground_view_matrix, g_flat_view_matrix;
extern System g_system;
extern void math_load_matrix_and_translate(Matrix *m, Vec4 *v);
extern int render_project_sprite_standing(Vec4 *pos, Sprite *s, Rect *quad, float w, float h), render_project_sprite_centered(Vec4 *pos, Sprite *s, Rect *quad, float w, float h);
extern int color_scale_ease_out(int color, float k);
extern void task_destroy(Task *t, int n);
extern void math_mtx_rot_zyx_inverse(Matrix *m, float x, float y, float z);
extern void math_mtx_rot_yzx(Matrix *m, float x, float y, float z);

/* Saves how far the current list has grown in the low bits of its entry. */
#define FLUSH() { register int m_ = 0xfc000000; *g_task_draw_list_slot = m_ & *g_task_draw_list_slot | (int)g_task_sq_ptr & 0x3ffffff; }
#define COPY_POS() { Vec4 *b_ = (Vec4 *)turn.m[3], *a_ = &t->pos; *b_ = *a_; }
/* Points the store queues at the list for image `n`. */
#define LOAD_IMAGE(n) \
    g_task_draw_list_slot = (n) + g_vertex_buffer_desc; \
    *(int *)0xff000038 = *(int *)0xff00003c = (unsigned)*g_task_draw_list_slot >> 24; \
    g_task_sq_ptr = (int *)(*g_task_draw_list_slot & 0x3ffffff | 0xe0000000); \
    image = (n);
#define SET_IMAGE(n) \
    if (image != (n)) { \
        if (image >= 0) FLUSH(); \
        LOAD_IMAGE(n) \
    }

/*
 * Runs every task and draws the ones that are sprites (1-3), faces (4) or
 * meshes (5); models (6) are only collected in a list for later.
 */
void task_run_all(void)
{
    int kind, wait;
    Task *t = g_task_list_head;
    int image = -1;
    int count = 0;

    math_load_matrix_and_translate(&g_view_matrix, &g_vec4_origin);
    ftrv((float *)&g_vec4_origin, (float *)&g_task_view_origin);
    g_task_paused = g_task_paused & 1 | g_system.pause << 1;
    g_task_model_list_end = g_task_model_list;
    g_task_light_level = g_system.fade * g_system.light;
    g_task_current = 0;
    g_task_current_work = 0;
    g_task_run_count++;
    for (; t; t = g_task_next, count++) {
        /* SHC regalloc barrier */
        if (g_task_prewarming) { int *list = g_vertex_buffer_desc; while (0) *list = 0; }
        {
            Task *c = t;

            g_task_current = c;
            g_task_current_work = c->work;
            prefetch(g_task_current_work);
            g_task_next = c->next;
        }
        if (!g_task_paused) {
            wait = t->wait;
            if (wait != 0) {
                if (wait > 0) wait--;
                else wait++;
                t->wait = wait;
            }
        }
        kind = t->id;
        if (kind == 8 || kind == 0 || kind == 5) {
            if (image >= 0) FLUSH();
            image = -1;
        } else if (t->id == 7) {
            int n = t->work[0];

            if (image >= 0) {
                if (image != n) FLUSH() else goto same;
            }
            LOAD_IMAGE(n);
same:;
        }
        prefetch(g_task_current_work + 8);
        if (!g_task_paused || t->id >= 7) {
            switch (t->state) {
                case 0:
                    { void (*fn)(void) = t->run; if (fn) fn(); }
                    break;
                case 1:
                    if (!wait) t->state = 0;
                    break;
                case 2:
                    { void (*fn)(void) = t->run; if (fn) fn(); }
                    if (!wait) task_destroy(t, 1);
                    break;
                case 3:
                    if (!wait) t->state = 0;
                    { void (*fn)(void) = t->draw; if (fn) fn(); }
                    break;
            }
        } else { void (*fn)(void) = t->draw; if (fn) fn(); }
        if (g_task_prewarming || g_task_run_count < 2) {
            { int *list = g_vertex_buffer_desc; while (0) *list = 0; } /* SHC regalloc barrier */
            continue;
        }
        switch (t->id) {
            case 1: {               /* sprite placed by its own projection */
                Sprite *s = (Sprite *)t->work;
                Rect *q;
                float k, w, h, room[16];
                int (*proj)(Vec4 *pos, Sprite *s, Rect *quad, float w, float h), off;
                int *uv, turn;
                Quad *v;

                if (s->reload) math_load_matrix_and_translate(&g_view_matrix, &g_vec4_origin);
                w = s->w;
                q = (Rect *)((int)room + 31 & -32);
                h = s->h;
                if (s->sx != 1.0f || s->sy != 1.0f) {
                    w = w * s->sx;
                    h = h * s->sy;
                }
                proj = !s->low ? render_project_sprite_centered : render_project_sprite_standing;
                off = proj(&t->pos, s, q, w, h);
                if (off || q->x0 < -100.0f || q->x0 > 740.0f) continue;
                { int n = s->image; SET_IMAGE(n); }
                if (s->head) {
                    int *p;
                    unsigned head = s->head;
                    Head *d = (Head *)g_task_sq_ptr;

                    if (head < 256) p = (int *)((int)t->work + (head >> 2 << 2));
                    else p = (int *)head;
                    if (!((int)p & 7)) {
                        copy24(p, (int *)d);
                    } else {
                        d->word[0] = p[0];
                        d->word[1] = p[1];
                        d->word[2] = p[2];
                        d->word[3] = p[3];
                        if (g_task_light_level > 0.99f) {
                            d->word[4] = p[4];
                            d->word[5] = p[5];
                        } else if (!s->tint) {
                            d->word[4] = color_scale(p[4], g_task_light_level);
                            d->word[5] = color_scale(p[5], g_task_light_level);
                        } else {
                            d->word[4] = color_scale_ease_out(p[4], g_task_light_level);
                            d->word[5] = color_scale_ease_out(p[5], g_task_light_level);
                        }
                    }
                    prefetch(d);
                    g_task_sq_ptr = (int *)(d + 1);
                }
                v = (Quad *)g_task_sq_ptr;
                v->cmd = 0xf0000000;
                k = s->scale;
                if (k && k != 1.0f) {
                    v->z0 = v->z1 = s->top_z * k;
                    v->z2 = v->z3 = s->at.z * k;
                } else {
                    v->z0 = v->z1 = s->top_z;
                    v->z2 = v->z3 = s->at.z;
                }
                v->x0 = q->x0;
                v->x1 = q->x1;
                v->x2 = q->x2;
                v->y0 = q->y1;
                v->y1 = q->y0;
                prefetch(v);
                v->y2 = q->y3;
                v->x3 = q->x3;
                v->y3 = q->y2;
                turn = s->turn;
                uv = s->uv + s->frame * 4;
                switch (turn) {
                    case 0: v->uv0 = *uv++; v->uv1 = *uv++; v->uv2 = *uv; break;
                    case 1: v->uv0 = uv[1]; v->uv1 = uv[0]; v->uv2 = uv[3]; break;
                    case 2: v->uv0 = uv[3]; v->uv1 = uv[2]; v->uv2 = uv[1]; break;
                    case 3: v->uv1 = uv[2]; v->uv0 = uv[3]; v->uv2 = uv[0]; break;
                }
                prefetch((int *)v + 8);
                g_task_sq_ptr = (int *)(v + 1);
                break;
            }
            case 2: {               /* sprite facing the camera */
                Quad *v;
                int turn, *uv;
                float top, z, w, h, l, k, x;
                Sprite *s = (Sprite *)t->work;
                Vec4 *at;

                if (s->reload) math_load_matrix_and_translate(&g_view_matrix, &g_vec4_origin);
                ftrv((float *)&t->pos, (float *)&s->at);
                at = &s->at;
                k = at->z;
                if (k > 0.0f) {
                    z = 1.0f / k;
                    if (s->scale == 0.0f) at->z = z;
                    else at->z = z * s->scale;
                } else continue;
                at->x = 320.0f + at->x * z;
                at->y = 240.0f + at->y * z;
                x = at->x;
                if (x < -80.0f || x > 720.0f) continue;
                { int n = s->image; SET_IMAGE(n); }
                if (s->head) {
                    unsigned head = s->head;
                    Head *d = (Head *)g_task_sq_ptr;
                    int *p;

                    if (head < 256) p = (int *)((int)t->work + (head >> 2 << 2));
                    else p = (int *)head;
                    if ((unsigned)p[4] >> 24 < 4) continue;
                    if (!((int)p & 7)) {
                        copy24(p, (int *)d);
                    } else {
                        d->word[0] = p[0];
                        d->word[1] = p[1];
                        d->word[2] = p[2];
                        d->word[3] = p[3];
                        if (g_task_light_level > 0.99f) {
                            d->word[4] = p[4];
                            d->word[5] = p[5];
                        } else if (!s->tint) {
                            d->word[4] = color_scale(p[4], g_task_light_level);
                            d->word[5] = color_scale(p[5], g_task_light_level);
                        } else {
                            d->word[4] = color_scale_ease_out(p[4], g_task_light_level);
                            d->word[5] = color_scale_ease_out(p[5], g_task_light_level);
                        }
                    }
                    prefetch(d);
                    g_task_sq_ptr = (int *)(d + 1);
                }
                at = &s->at;
                z = at->z;
                w = s->w * z;
                h = s->h * z;
                if (w < 0.5f) w = 0.5f;
                if (h < 0.5f) h = 0.5f;
                if (s->image) { if (w * h > 24575.9985f) continue; }
                v = (Quad *)g_task_sq_ptr;
                v->cmd = 0xf0000000;
                v->z0 = v->z1 = v->z2 = z;
                turn = s->turn;
                if (s->sx != 1.0f || s->sy != 1.0f) {
                    w *= s->sx;
                    h *= s->sy;
                }
                l = at->x - w;
                w += at->x;
                if (s->low) {
                    top = at->y - h - h;
                    h = at->y;
                } else {
                    top = at->y - h;
                    h += at->y;
                }
                if (!(turn & 1)) {
                    v->x1 = v->x2 = w;
                    v->x0 = v->x3 = l;
                } else {
                    v->x1 = v->x2 = l;
                    v->x0 = v->x3 = w;
                }
                if (!(turn & 2)) {
                    v->y0 = v->y1 = top;
                    v->y2 = v->y3 = h;
                } else {
                    v->y0 = v->y1 = h;
                    v->y2 = v->y3 = top;
                }
                prefetch(v);
                if (!s->wide) {
                    uv = s->uv + s->frame * 4;
                    v->uv0 = *uv++;
                    v->uv1 = *uv++;
                    v->uv2 = *uv;
                } else {
                    uv = s->uv;
                    uv += s->frame * 5;
                    v->uv0 = uv[1];
                    v->uv1 = uv[2];
                    v->uv2 = uv[4];
                }
                prefetch((int *)v + 8);
                g_task_sq_ptr = (int *)(v + 1);
                while (0) ;         /* keeps this ending apart from case 1 */
                continue;
            }
            case 3: {
                Sprite *s = (Sprite *)t->work;

                { int n = s->image; SET_IMAGE(n); }
                task_draw_screen_sprite(t);
                continue;
            }
            case 4: {               /* turned face, with a shadow */
                Face *f = (Face *)t->work;
                int tex = f->image;
                Vec4 out[8];
                Matrix turn, m, flat;
                int *uv, c1, c0, n, i;
                Vert2 *v;
                Vec4 *dst, *src;
                float x, k, y, light, near, far;

                if (f->kind & 7) {
                    switch (f->kind) {
                        case 2: math_mtx_rot_zxy_inverse(&turn, f->rot.x, f->rot.y, f->rot.z); break;
                        case 3: math_mtx_rot_zyx_inverse(&turn, f->rot.x, f->rot.y, f->rot.z); break;
                        case 4: math_mtx_rot_yzx(&turn, f->rot.x, f->rot.y, f->rot.z); break;
                        default: math_mtx_rot_zyx(&turn, f->rot.x, f->rot.y, f->rot.z); break;
                    }
                    COPY_POS();
                    math_mtx_mul(&m, !(f->kind & 128) ? &g_view_matrix : &g_ground_view_matrix, &turn);
                    ld_ext((float *)&m);
                }
                near = 1.0f;
                dst = out;
                if (!f->own_points) {
                    src = f->points_.v;
                } else {
                    src = f->points_.v;
                    near = src->z;
                    if (near == 0.0f) near = 1.02f;
                    src = *(Vec4 **)src;
                }
                n = f->points & 7;
                far = near + 0.02f;
                for (i = 0; n > 0; n--, i++, dst++) {
                    ftrv((float *)src, (float *)dst);
                    src++;
                    if (i == 0) {
                        f->first.x = dst->x;
                        f->first.y = dst->y;
                        f->first.z = dst->z;
                    }
                    k = dst->z;
                    if (k > 0.0f) k = 1.0f / k; else goto next;
                    dst->z = (t->pos.y > 0.05f ? far : near) * k;
                    dst->x = dst->x * k + 320.0f;
                    dst->y = dst->y * k + 240.0f;
                }
                if (0) if (n) ;     /* gives n its register */
                src = out;
                if (src->z > 3.5f) {
                    Vec4 *a = src, *b = a + 1, *c = a + 2;
                    float area = fabsf(b->x * a->y - b->y * a->x + a->x * c->y - a->y * c->x + c->x * b->y - c->y * b->x);

                    if ((f->points & 7) == 3) area *= 0.5f;
                    if (area > 12800.0f) continue;
                }
                SET_IMAGE(tex);
                if (f->head) {
                    int *p;
                    Head *d = (Head *)g_task_sq_ptr;

                    {
                        unsigned head = f->head;

                        if (head < 256) p = (int *)((int)t->work + (head >> 2 << 2));
                        else p = (int *)head;
                    }
                    if ((int)p > 0) ; else {
                        d->word[0] = p[0];
                        d->word[1] = p[1];
                        d->word[2] = p[2];
                        d->word[3] = p[3];
                        prefetch(d);
                        d++;
                    }
                    g_task_sq_ptr = (int *)d;
                }
                v = (Vert2 *)g_task_sq_ptr;
                v->cmd = v[1].cmd = 0xe0000000;
                light = g_task_light_level;
                if (light > 0.99f) {
                    c0 = f->color;
                    c1 = f->offset;
                } else if (!f->tint) {
                    c0 = color_scale(f->color, light);
                    c1 = color_scale(f->offset, light);
                } else {
                    c0 = color_scale_ease_out(f->color, light);
                    c1 = color_scale_ease_out(f->offset, light);
                }
                v->color = v[1].color = c0;
                if (0) g_task_active_count = (int)task_destroy;   /* keeps its address out of r14 above */
                v->offset = v[1].offset = c1;
                dst = out;
                if (!f->own_uv) uv = g_task_default_uvs;
                else uv = f->uv + f->frame * 4;
                for (n = (f->points - 1) & 7; n > 0; n--) {
                    v->x = ((IVec *)dst)->x;
                    v->y = ((IVec *)dst)->y;
                    v->z = ((IVec *)dst)->z;
                    v->uv = *uv++;
                    prefetch(v);
                    dst++;
                    v++;
                }
                v->cmd = 0xf0000000;
                v->x = ((IVec *)dst)->x;
                v->y = ((IVec *)dst)->y;
                v->z = ((IVec *)dst)->z;
                v->uv = *uv;
                prefetch(v);
                g_task_sq_ptr = (int *)(v + 1);
                if (!f->shade) continue;
                if (tex != 2 || t->pos.y <= 0.003f) continue;
                if (!f->kind) {
                    st_ext((float *)&m);
                    math_mtx_rot_zyx(&turn, f->rot.x, f->rot.y, f->rot.z);
                    COPY_POS();
                }
                math_mtx_mul(&flat, &g_flat_view_matrix, &turn);
                ld_ext((float *)&flat);
                dst = out;
                if (!f->own_points) src = f->points_.v;
                else src = f->points_.p;
                for (n = f->points & 7; n > 0; n--, dst++) {
                    ftrv((float *)src, (float *)dst);
                    src++;
                    x = dst->x;
                    k = dst->z;
                    if (k > 0.0f) k = 1.0f / k; else goto restore;
                    y = dst->y;
                    dst->z = k * 0.96f;
                    dst->x = x * k + 320.0f;
                    dst->y = y * k + 240.0f;
                }
                v = (Vert2 *)g_task_sq_ptr;
                n = (f->points - 1) & 7;
                dst = out;
                uv = g_task_default_uvs;
                v->offset = v[1].offset = 0;
                v->color = v[1].color = f->shade << 24;
                v->cmd = v[1].cmd = 0xe0000000;
                for (; n > 0; n--) {
                    v->x = ((IVec *)dst)->x;
                    v->y = ((IVec *)dst)->y;
                    v->z = ((IVec *)dst)->z;
                    v->uv = *uv++;
                    prefetch(v);
                    dst++;
                    v++;
                }
                v->cmd = 0xf0000000;
                v->x = ((IVec *)dst)->x;
                v->y = ((IVec *)dst)->y;
                v->z = ((IVec *)dst)->z;
                v->uv = *uv;
                prefetch(v);
                g_task_sq_ptr = (int *)(v + 1);
restore:
                if (!f->kind) ld_ext((float *)&m);
                continue;
            }
            case 5:
                task_draw_mesh(t);
                continue;
            case 6: {
                Model *s = (Model *)t->work;
                Vec4 at;

                if (s->test) {
                    math_load_matrix_and_translate(&g_view_matrix, &g_vec4_origin);
                    ftrv((float *)&s->at, (float *)&at);
                    if (at.z < g_task_view_origin.z) continue;
                }
                *g_task_model_list_end = (int *)s;
                g_task_model_list_end++;
                if (!s->keep) s->row0_w = s->row1_w = s->row2_w = 1.0f;
                continue;
            }
        }
next:;
    }
    g_task_active_count = count;
    if (image >= 0) FLUSH();
    if (g_task_model_list_end) {
        *g_task_model_list_end = 0;
        g_render_model_list = g_task_model_list;
    }
}
