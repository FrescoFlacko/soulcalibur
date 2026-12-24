/* @unit 8c06f460-8c071220 -round=zero -speed */
/* Runs every task of the pool and draws the sprites and meshes that hang on them. */
#include "game/sc_ui_defs.h"
#include "game/sh4_math.h"

#define LIGHT_FULL 0.99f                /* from here on colours are not dimmed */
#define SCREEN_LEFT -100.0f             /* sprites outside these are not drawn */
#define SCREEN_RIGHT 740.0f
#define FACE_AREA_MAX 12800.0f          /* larger faces are too near to draw */
#define SPRITE_AREA_MAX 24575.9985f
#define SMALL_OFFSET 256                /* a smaller value is an offset into the task's work */
#define KIND_MASK 127
#define KIND_NO_TURN 128
#define VERTEX_WORDS 8

#define ROT_ZXY_INVERSE 2               /* the order of a face's rotations; any other value is z, y, x */
#define ROT_ZYX_INVERSE 3
#define ROT_YZX 4
#define ON_GROUND 128                   /* placed by the ground's view matrix */

#define QACR0 (*(int *)0xFF000038)
#define QACR1 (*(int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000          /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF          /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000           /* the bits kept in the write pointer */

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
static void copy24(int *source, int *dest)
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
void color_scale_vertex_list(unsigned char *source, unsigned char *dest, float k)
{
    int left;

    for (left = 255; left > 0 && *(int *)source; left--) {
        dest[3] = source[3];
        dest[2] = source[2] * k;
        dest[1] = source[1] * k;
        dest[0] = source[0] * k;
        if (*(int *)source) {
            dest[7] = source[3];
            dest[6] = source[6] * k;
            dest[5] = source[5] * k;
            dest[4] = source[4] * k;
        } else ((int *)dest)[1] = *(int *)source;
        source += 8;
        dest += 8;
    }
}

/* Sends a flat screen-space sprite; the width and height become its right and bottom edges. */
void task_draw_screen_sprite(Task *task)
{
    Sprite *sprite = (Sprite *)task->work;
    Quad *v;
    float w, height, z, left, top;
    int turn, *uvs;

    if (sprite->head) {
        Head *header = (Head *)g_task_sq_ptr;
        int *words;
        unsigned head = sprite->head;

        if (head < SMALL_OFFSET) words = &task->work[head >> 2];
        else words = (int *)head;
        if (!((int)words & 7)) copy24(words, (int *)header);
        else {
            header->word[0] = words[0];
            header->word[1] = words[1];
            header->word[2] = words[2];
            header->word[3] = words[3];
            header->word[4] = words[4];
            header->word[5] = words[5];
        }
        prefetch(header);
        g_task_sq_ptr = (int *)(header + 1);
    }
    v = (Quad *)g_task_sq_ptr;
    z = task->pos.z;
    w = sprite->w;
    height = sprite->h;
    v->cmd = SC_TA_VERTEX_END;
    v->z0 = v->z1 = v->z2 = z;
    turn = sprite->turn;
    if (sprite->sx != 1.0f || sprite->sy != 1.0f) {
        w *= sprite->sx;
        height *= sprite->sy;
    }
    left = task->pos.x - w;
    w += task->pos.x;
    if (sprite->low) {
        top = task->pos.y - height - height;
        height = task->pos.y;
    } else {
        top = task->pos.y - height;
        height += task->pos.y;
    }
    if (!(turn & 1)) {
        v->x1 = v->x2 = w;
        v->x0 = v->x3 = left;
    } else {
        v->x1 = v->x2 = left;
        v->x0 = v->x3 = w;
    }
    if (!(turn & 2)) {
        v->y0 = v->y1 = top;
        v->y2 = v->y3 = height;
    } else {
        v->y0 = v->y1 = height;
        v->y2 = v->y3 = top;
    }
    prefetch(v);
    if (!sprite->wide) {
        uvs = sprite->uv + sprite->frame * 4;
        v->uv0 = *uvs++;
        v->uv1 = *uvs++;
        v->uv2 = *uvs;
    } else {
        uvs = sprite->uv;
        uvs += sprite->frame * 5;
        v->uv0 = uvs[1];
        v->uv1 = uvs[2];
        v->uv2 = uvs[4];
    }
    prefetch((int *)v + VERTEX_WORDS);
    g_task_sq_ptr = (int *)(v + 1);
}

/* Draws a mesh task: builds its matrix, projects its points and sends its triangle strips to the
   store queue. Bit 1 of `flags` gives every strip vertex separate point, color and uv indices. */
void task_draw_mesh(Task *task)
{
    Mesh *mesh = (Mesh *)task->work;
    int kind = mesh->kind;
    Vert *v;
    int color, offset;
    unsigned *image;
    int two;
    Matrix matrix;
    IVec *points;
    int length;
    float k;
    int *colors;
    unsigned char *strip;
    Uv *uvs;
    float first_u, first_v;
    float depth = math_view_direction_dot(g_camera_matrix, &task->pos, mesh);

    /* Skip a mesh behind the camera. */
    if (!(depth > mesh->radius)) return;
    if (!(kind & KIND_NO_TURN)) math_mtx_rot_zyx(&matrix, mesh->rot.x, mesh->rot.y, mesh->rot.z);
    else math_mtx_rot_zxy_inverse(&matrix, mesh->rot.x, mesh->rot.y, mesh->rot.z);
    kind &= KIND_MASK;
    /* Build the model matrix: rotation, position, then scale per axis. */
    matrix.m[3][0] = task->pos.x;
    matrix.m[3][1] = task->pos.y;
    matrix.m[3][2] = task->pos.z;
    k = mesh->scale.x;
    if (k != 1.0f) {
        matrix.m[0][0] *= k;
        matrix.m[0][1] *= k;
        matrix.m[0][2] *= k;
    }
    k = mesh->scale.y;
    if (k != 1.0f) {
        matrix.m[1][0] *= k;
        matrix.m[1][1] *= k;
        matrix.m[1][2] *= k;
    }
    k = mesh->scale.z;
    if (k != 1.0f) {
        matrix.m[2][0] *= k;
        matrix.m[2][1] *= k;
        matrix.m[2][2] *= k;
    }
    /* Project all points into the cache-aligned point buffer. */
    math_mtx_mul(&matrix, &g_render_state.screen, &matrix);
    ld_ext((float *)&matrix);
    points = (IVec *)(g_render_state.points + SC_ALIGN_32 & ~SC_ALIGN_32);
    render_project_points(mesh->vertices, points, mesh->points, mesh->w);
    {
        /* Send the polygon header through the store queue. */
        int *head, *out;

        image = g_render_state.images + mesh->image;
        head = mesh->head;
        {
            unsigned *texel = image;

            QACR0 = QACR1 = *texel >> 24;
        }
        out = (int *)(*image & QUEUE_OFFSET | STORE_QUEUE);
        out[0] = *head++;
        out[1] = *head++;
        out[2] = *head++;
        out[3] = *head;
        prefetch(out);
        v = (Vert *)(out + 8);
    }
    /* One colour for the whole mesh, or a colour table dimmed by the light level. */
    strip = mesh->strip;
    color = !(mesh->flags & 1) ? mesh->color : 0;
    two = mesh->flags & 2;
    if (!color) {
        if (g_task_light_level > LIGHT_FULL) colors = mesh->colors;
        else {
            color_scale_vertex_list((unsigned char *)mesh->colors, (unsigned char *)g_render_state.colors, g_task_light_level);
            colors = g_render_state.colors;
        }
    } else if (g_task_light_level < 0.991f) color = color_scale(color, g_task_light_level);
    first_u = mesh->u;
    first_v = mesh->v;
    uvs = mesh->uvs;
    length = *strip++;
    /* Each strip entry is one index shared by point, colour and texture coordinate. */
    if (!two) {
        v->cmd = SC_TA_VERTEX;
        switch (kind) {
            /* Vertex colour only. */
            case 0:
                v->offset = v[1].offset = 0;
                while (length) {
                    v[1].cmd = SC_TA_VERTEX;
                    for (; length > 1; length--) {
                        int i = *strip++;
                        IVec *point = &points[i];
                        Uv *texel = &uvs[i];

                        if (!color) v->color = ((Color *)colors)[i].color;
                        else v->color = color;
                        v->x = point->x;
                        v->y = point->y;
                        v->z = point->z;
                        v->u = first_u + texel->u;
                        v->v = first_v + texel->v;
                        prefetch(v);
                        v++;
                    }
                    v->cmd = SC_TA_VERTEX_END;
                    {
                        int i = *strip++;
                        IVec *point = &points[i];
                        Uv *texel = &uvs[i];

                        if (!color) v->color = ((Color *)colors)[i].color;
                        else v->color = color;
                        v->x = point->x;
                        v->y = point->y;
                        v->z = point->z;
                        v->u = first_u + texel->u;
                        v->v = first_v + texel->v;
                        prefetch(v);
                        v++;
                    }
                    length = *strip++;
                }
                break;
            /* Vertex colour and offset colour, both from the table. */
            case 1:
                while (length) {
                    v[1].cmd = SC_TA_VERTEX;
                    for (; length > 1; length--) {
                        int i = *strip++;
                        IVec *point = &points[i];
                        Color *shade = &((Color *)colors)[i];
                        Uv *texel = &uvs[i];

                        v->x = point->x;
                        v->y = point->y;
                        v->z = point->z;
                        v->color = shade->color;
                        v->offset = shade->offset;
                        v->u = first_u + texel->u;
                        v->v = first_v + texel->v;
                        prefetch(v);
                        v++;
                    }
                    v->cmd = SC_TA_VERTEX_END;
                    {
                        int i = *strip++;
                        IVec *point = &points[i];
                        Color *shade = &((Color *)colors)[i];
                        Uv *texel = &uvs[i];

                        v->x = point->x;
                        v->y = point->y;
                        v->z = point->z;
                        v->color = shade->color;
                        v->offset = shade->offset;
                        v->u = first_u + texel->u;
                        v->v = first_v + texel->v;
                        prefetch(v);
                        v++;
                    }
                    length = *strip++;
                }
                break;
            /* One colour split into vertex colour and offset colour. */
            case 2:
                colors = mesh->colors;
                if (color) color_split_over_range(color, &color, &offset);
                while (length) {
                    v[1].cmd = SC_TA_VERTEX;
                    for (; length > 1; length--) {
                        int i = *strip++;
                        IVec *point;
                        Uv *texel;

                        if (!color) color_split_over_range(colors[i], &v->color, &v->offset);
                        else {
                            v->color = color;
                            v->offset = offset;
                        }
                        texel = &uvs[i];
                        point = &points[i];
                        v->x = point->x;
                        v->y = point->y;
                        v->z = point->z;
                        v->u = first_u + texel->u;
                        v->v = first_v + texel->v;
                        prefetch(v);
                        v++;
                    }
                    v->cmd = SC_TA_VERTEX_END;
                    {
                        int i = *strip++;
                        IVec *point;
                        Uv *texel;

                        if (!color) color_split_over_range(colors[i], &v->color, &v->offset);
                        else {
                            v->color = color;
                            v->offset = offset;
                        }
                        point = &points[i];
                        texel = &uvs[i];
                        v->x = point->x;
                        v->y = point->y;
                        v->z = point->z;
                        v->u = first_u + texel->u;
                        v->v = first_v + texel->v;
                        prefetch(v);
                        v++;
                    }
                    length = *strip++;
                }
                break;
        }
    } else {
        v->cmd = SC_TA_VERTEX;
        switch (kind) {
            /* The same three kinds, with separate point, colour and texture indexes. */
            case 0:
                v->offset = v[1].offset = 0;
                while (length) {
                    v[1].cmd = SC_TA_VERTEX;
                    for (; length > 1; length--) {
                        int *point = (int *)&points[*strip++];
                        Uv *texel;

                        v->color = ((Color *)colors)[*strip++].color;
                        texel = &uvs[*strip++];
                        v->x = *point++;
                        v->y = *point++;
                        v->z = *point;
                        v->u = first_u + texel->u;
                        v->v = first_v + texel->v;
                        prefetch(v);
                        v++;
                    }
                    v->cmd = SC_TA_VERTEX_END;
                    {
                        int *point = (int *)&points[*strip++];
                        Uv *texel;

                        v->color = ((Color *)colors)[*strip++].color;
                        texel = &uvs[*strip++];
                        v->x = *point++;
                        v->y = *point++;
                        v->z = *point;
                        v->u = first_u + texel->u;
                        v->v = first_v + texel->v;
                        prefetch(v);
                        v++;
                    }
                    length = *strip++;
                }
                break;
            case 1:
                while (length) {
                    v[1].cmd = SC_TA_VERTEX;
                    for (; length > 1; length--) {
                        IVec *point = &points[*strip++];
                        Color *shade = &((Color *)colors)[*strip++];
                        Uv *texel = &uvs[*strip++];

                        v->x = point->x;
                        v->y = point->y;
                        v->z = point->z;
                        v->color = shade->color;
                        v->offset = shade->offset;
                        v->u = first_u + texel->u;
                        v->v = first_v + texel->v;
                        prefetch(v);
                        v++;
                    }
                    v->cmd = SC_TA_VERTEX_END;
                    {
                        IVec *point = &points[*strip++];
                        Color *shade = &((Color *)colors)[*strip++];
                        Uv *texel = &uvs[*strip++];

                        v->x = point->x;
                        v->y = point->y;
                        v->z = point->z;
                        v->color = shade->color;
                        v->offset = shade->offset;
                        v->u = first_u + texel->u;
                        v->v = first_v + texel->v;
                        prefetch(v);
                        v++;
                    }
                    length = *strip++;
                }
                break;
            case 2:
                colors = mesh->colors;
                while (length) {
                    v[1].cmd = SC_TA_VERTEX;
                    for (; length > 1; length--) {
                        IVec *point = &points[*strip++];
                        Uv *texel;

                        color_split_over_range(colors[*strip++], &v->color, &v->offset);
                        texel = &uvs[*strip++];
                        v->x = point->x;
                        v->y = point->y;
                        v->z = point->z;
                        v->u = first_u + texel->u;
                        v->v = first_v + texel->v;
                        prefetch(v);
                        v++;
                    }
                    v->cmd = SC_TA_VERTEX_END;
                    {
                        IVec *point = &points[*strip++];
                        Uv *texel;

                        color_split_over_range(colors[*strip++], &v->color, &v->offset);
                        texel = &uvs[*strip++];
                        v->x = point->x;
                        v->y = point->y;
                        v->z = point->z;
                        v->u = first_u + texel->u;
                        v->v = first_v + texel->v;
                        prefetch(v);
                        v++;
                    }
                    length = *strip++;
                }
                break;
        }
    }
    {
        /* Store the new end of the vertex list. */
        register unsigned mask = QUEUE_AREA;

        *image = mask & *image | (unsigned)v & QUEUE_OFFSET;
    }
}

/* The size of the component of `axis` along `vector`. */
float math_abs_component_along(float *axis, Vec3 *vector)
{
    float v[4];
    float k = math_vec3_inverse_length(vector);

    v[0] = vector->x * k;
    v[1] = vector->y * k;
    v[2] = vector->z * k;
    v[3] = 0.0f;
    return fabsf(fipr(axis, &v[0]));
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
            Task *current = t;

            g_task_current = current;
            g_task_current_work = current->work;
            prefetch(g_task_current_work);
            g_task_next = current->next;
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
        if (kind == SC_TASK_KIND_SELF_DRAWN || kind == SC_TASK_KIND_NO_DRAW || kind == SC_TASK_KIND_MESH) {
            if (image >= 0) FLUSH();
            image = -1;
        } else if (t->id == SC_TASK_KIND_PRIMITIVES) {
            int image_id = t->work[0];

            if (image >= 0) {
                if (image != image_id) FLUSH() else goto same;
            }
            LOAD_IMAGE(image_id);
same:;
        }
        prefetch(g_task_current_work + VERTEX_WORDS);
        if (!g_task_paused || t->id >= SC_TASK_KIND_PRIMITIVES) {
            switch (t->state) {
                /* 0 runs every frame, 1 waits and then runs, 2 runs until the time is over, 3 only draws while it
                 * waits. */
                case SC_TASK_RUNS:
                    { void (*fn)(void) = t->run; if (fn) fn(); }
                    break;
                case SC_TASK_WAITS:
                    if (!wait) t->state = SC_TASK_RUNS;
                    break;
                case SC_TASK_RUNS_FOR_TIME:
                    { void (*fn)(void) = t->run; if (fn) fn(); }
                    if (!wait) task_destroy(t, SC_TASK_END_TREE);
                    break;
                case SC_TASK_WAITS_DRAWN:
                    if (!wait) t->state = SC_TASK_RUNS;
                    { void (*fn)(void) = t->draw; if (fn) fn(); }
                    break;
            }
        } else { void (*fn)(void) = t->draw; if (fn) fn(); }
        if (g_task_prewarming || g_task_run_count < 2) {
            { int *list = g_vertex_buffer_desc; while (0) *list = 0; } /* SHC regalloc barrier */
            continue;
        }
        switch (t->id) {
            case SC_TASK_KIND_SPRITE: {               /* sprite placed by its own projection */
                Sprite *sprite = (Sprite *)t->work;
                Rect *corners;
                float k, w, h, room[16];
                int (*proj)(Vec4 *pos, Sprite *sprite, Rect *quad, float w, float h), off;
                int *uvs, turn;
                Quad *v;

                if (sprite->reload) math_load_matrix_and_translate(&g_view_matrix, &g_vec4_origin);
                w = sprite->w;
                corners = (Rect *)((int)room + SC_ALIGN_32 & ~SC_ALIGN_32);
                h = sprite->h;
                if (sprite->sx != 1.0f || sprite->sy != 1.0f) {
                    w = w * sprite->sx;
                    h = h * sprite->sy;
                }
                proj = !sprite->low ? render_project_sprite_centered : render_project_sprite_standing;
                off = proj(&t->pos, sprite, corners, w, h);
                if (off || corners->x0 < SCREEN_LEFT || corners->x0 > SCREEN_RIGHT) continue;
                { int image_id = sprite->image; SET_IMAGE(image_id); }
                if (sprite->head) {
                    int *words;
                    unsigned head = sprite->head;
                    Head *header = (Head *)g_task_sq_ptr;

                    if (head < SMALL_OFFSET) words = (int *)((int)t->work + (head >> 2 << 2));
                    else words = (int *)head;
                    if (!((int)words & 7)) {
                        copy24(words, (int *)header);
                    } else {
                        header->word[0] = words[0];
                        header->word[1] = words[1];
                        header->word[2] = words[2];
                        header->word[3] = words[3];
                        if (g_task_light_level > LIGHT_FULL) {
                            header->word[4] = words[4];
                            header->word[5] = words[5];
                        } else if (!sprite->tint) {
                            header->word[4] = color_scale(words[4], g_task_light_level);
                            header->word[5] = color_scale(words[5], g_task_light_level);
                        } else {
                            header->word[4] = color_scale_ease_out(words[4], g_task_light_level);
                            header->word[5] = color_scale_ease_out(words[5], g_task_light_level);
                        }
                    }
                    prefetch(header);
                    g_task_sq_ptr = (int *)(header + 1);
                }
                v = (Quad *)g_task_sq_ptr;
                v->cmd = SC_TA_VERTEX_END;
                k = sprite->scale;
                if (k && k != 1.0f) {
                    v->z0 = v->z1 = sprite->top_z * k;
                    v->z2 = v->z3 = sprite->at.z * k;
                } else {
                    v->z0 = v->z1 = sprite->top_z;
                    v->z2 = v->z3 = sprite->at.z;
                }
                v->x0 = corners->x0;
                v->x1 = corners->x1;
                v->x2 = corners->x2;
                v->y0 = corners->y1;
                v->y1 = corners->y0;
                prefetch(v);
                v->y2 = corners->y3;
                v->x3 = corners->x3;
                v->y3 = corners->y2;
                turn = sprite->turn;
                uvs = sprite->uv + sprite->frame * 4;
                switch (turn) {
                    case 0: v->uv0 = *uvs++; v->uv1 = *uvs++; v->uv2 = *uvs; break;
                    case 1: v->uv0 = uvs[1]; v->uv1 = uvs[0]; v->uv2 = uvs[3]; break;
                    case 2: v->uv0 = uvs[3]; v->uv1 = uvs[2]; v->uv2 = uvs[1]; break;
                    case 3: v->uv1 = uvs[2]; v->uv0 = uvs[3]; v->uv2 = uvs[0]; break;
                }
                prefetch((int *)v + VERTEX_WORDS);
                g_task_sq_ptr = (int *)(v + 1);
                break;
            }
            case SC_TASK_KIND_SPRITE_FACING: {               /* sprite facing the camera */
                Quad *v;
                int turn, *uvs;
                float top, z, w, h, left, k, x;
                Sprite *sprite = (Sprite *)t->work;
                Vec4 *at;

                if (sprite->reload) math_load_matrix_and_translate(&g_view_matrix, &g_vec4_origin);
                ftrv((float *)&t->pos, (float *)&sprite->at);
                at = &sprite->at;
                k = at->z;
                if (k > 0.0f) {
                    z = 1.0f / k;
                    if (sprite->scale == 0.0f) at->z = z;
                    else at->z = z * sprite->scale;
                } else continue;
                at->x = SC_SCREEN_CENTER_X + at->x * z;
                at->y = SC_SCREEN_CENTER_Y + at->y * z;
                x = at->x;
                if (x < -80.0f || x > 720.0f) continue;
                { int image_id = sprite->image; SET_IMAGE(image_id); }
                if (sprite->head) {
                    unsigned head = sprite->head;
                    Head *header = (Head *)g_task_sq_ptr;
                    int *words;

                    if (head < SMALL_OFFSET) words = (int *)((int)t->work + (head >> 2 << 2));
                    else words = (int *)head;
                    if ((unsigned)words[4] >> 24 < 4) continue;
                    if (!((int)words & 7)) {
                        copy24(words, (int *)header);
                    } else {
                        header->word[0] = words[0];
                        header->word[1] = words[1];
                        header->word[2] = words[2];
                        header->word[3] = words[3];
                        if (g_task_light_level > LIGHT_FULL) {
                            header->word[4] = words[4];
                            header->word[5] = words[5];
                        } else if (!sprite->tint) {
                            header->word[4] = color_scale(words[4], g_task_light_level);
                            header->word[5] = color_scale(words[5], g_task_light_level);
                        } else {
                            header->word[4] = color_scale_ease_out(words[4], g_task_light_level);
                            header->word[5] = color_scale_ease_out(words[5], g_task_light_level);
                        }
                    }
                    prefetch(header);
                    g_task_sq_ptr = (int *)(header + 1);
                }
                at = &sprite->at;
                z = at->z;
                w = sprite->w * z;
                h = sprite->h * z;
                if (w < 0.5f) w = 0.5f;
                if (h < 0.5f) h = 0.5f;
                if (sprite->image) { if (w * h > SPRITE_AREA_MAX) continue; }
                v = (Quad *)g_task_sq_ptr;
                v->cmd = SC_TA_VERTEX_END;
                v->z0 = v->z1 = v->z2 = z;
                turn = sprite->turn;
                if (sprite->sx != 1.0f || sprite->sy != 1.0f) {
                    w *= sprite->sx;
                    h *= sprite->sy;
                }
                left = at->x - w;
                w += at->x;
                if (sprite->low) {
                    top = at->y - h - h;
                    h = at->y;
                } else {
                    top = at->y - h;
                    h += at->y;
                }
                if (!(turn & 1)) {
                    v->x1 = v->x2 = w;
                    v->x0 = v->x3 = left;
                } else {
                    v->x1 = v->x2 = left;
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
                if (!sprite->wide) {
                    uvs = sprite->uv + sprite->frame * 4;
                    v->uv0 = *uvs++;
                    v->uv1 = *uvs++;
                    v->uv2 = *uvs;
                } else {
                    uvs = sprite->uv;
                    uvs += sprite->frame * 5;
                    v->uv0 = uvs[1];
                    v->uv1 = uvs[2];
                    v->uv2 = uvs[4];
                }
                prefetch((int *)v + VERTEX_WORDS);
                g_task_sq_ptr = (int *)(v + 1);
                while (0) ;         /* keeps this ending apart from case 1 */
                continue;
            }
            case SC_TASK_KIND_SPRITE_3: {
                Sprite *sprite = (Sprite *)t->work;

                { int image_id = sprite->image; SET_IMAGE(image_id); }
                task_draw_screen_sprite(t);
                continue;
            }
            case SC_TASK_KIND_FACE: {               /* turned face, with a shadow */
                Face *face = (Face *)t->work;
                int texture = face->image;
                Vec4 out[8];
                Matrix turn, world, flat;
                int *uvs, offset_color, color, points_left, i;
                Vert2 *v;
                Vec4 *dest, *source;
                float x, k, y, light, near, far;

                if (face->kind & 7) {
                    switch (face->kind) {
                        case ROT_ZXY_INVERSE: math_mtx_rot_zxy_inverse(&turn, face->rot.x, face->rot.y, face->rot.z); break;
                        case ROT_ZYX_INVERSE: math_mtx_rot_zyx_inverse(&turn, face->rot.x, face->rot.y, face->rot.z); break;
                        case ROT_YZX: math_mtx_rot_yzx(&turn, face->rot.x, face->rot.y, face->rot.z); break;
                        default: math_mtx_rot_zyx(&turn, face->rot.x, face->rot.y, face->rot.z); break;
                    }
                    COPY_POS();
                    math_mtx_mul(&world, !(face->kind & ON_GROUND) ? &g_view_matrix : &g_ground_view_matrix, &turn);
                    ld_ext((float *)&world);
                }
                near = 1.0f;
                dest = out;
                if (!face->own_points) {
                    source = face->points_.v;
                } else {
                    source = face->points_.v;
                    near = source->z;
                    if (near == 0.0f) near = 1.02f;
                    source = *(Vec4 **)source;
                }
                points_left = face->points & 7;
                far = near + 0.02f;
                for (i = 0; points_left > 0; points_left--, i++, dest++) {
                    ftrv((float *)source, (float *)dest);
                    source++;
                    if (i == 0) {
                        face->first.x = dest->x;
                        face->first.y = dest->y;
                        face->first.z = dest->z;
                    }
                    k = dest->z;
                    if (k > 0.0f) k = 1.0f / k;
                    else goto next;
                    dest->z = (t->pos.y > 0.05f ? far : near) * k;
                    dest->x = dest->x * k + SC_SCREEN_CENTER_X;
                    dest->y = dest->y * k + SC_SCREEN_CENTER_Y;
                }
                if (0) if (points_left) ;     /* gives points_left its register */
                source = out;
                if (source->z > 3.5f) {
                    Vec4 *corner_a = source, *corner_b = corner_a + 1, *corner_c = corner_a + 2;
                    float area = fabsf(corner_b->x * corner_a->y - corner_b->y * corner_a->x + corner_a->x * corner_c->y - corner_a->y * corner_c->x + corner_c->x * corner_b->y - corner_c->y * corner_b->x);

                    if ((face->points & 7) == 3) area *= 0.5f;
                    if (area > FACE_AREA_MAX) continue;
                }
                SET_IMAGE(texture);
                if (face->head) {
                    int *words;
                    Head *header = (Head *)g_task_sq_ptr;

                    {
                        unsigned head = face->head;

                        if (head < SMALL_OFFSET) words = (int *)((int)t->work + (head >> 2 << 2));
                        else words = (int *)head;
                    }
                    if ((int)words > 0) ; else {
                        header->word[0] = words[0];
                        header->word[1] = words[1];
                        header->word[2] = words[2];
                        header->word[3] = words[3];
                        prefetch(header);
                        header++;
                    }
                    g_task_sq_ptr = (int *)header;
                }
                v = (Vert2 *)g_task_sq_ptr;
                v->cmd = v[1].cmd = SC_TA_VERTEX;
                light = g_task_light_level;
                if (light > LIGHT_FULL) {
                    color = face->color;
                    offset_color = face->offset;
                } else if (!face->tint) {
                    color = color_scale(face->color, light);
                    offset_color = color_scale(face->offset, light);
                } else {
                    color = color_scale_ease_out(face->color, light);
                    offset_color = color_scale_ease_out(face->offset, light);
                }
                v->color = v[1].color = color;
                if (0) g_task_active_count = (int)task_destroy;   /* keeps its address out of r14 above */
                v->offset = v[1].offset = offset_color;
                dest = out;
                if (!face->own_uv) uvs = g_task_default_uvs;
                else uvs = face->uv + face->frame * 4;
                for (points_left = (face->points - 1) & 7; points_left > 0; points_left--) {
                    v->x = ((IVec *)dest)->x;
                    v->y = ((IVec *)dest)->y;
                    v->z = ((IVec *)dest)->z;
                    v->uv = *uvs++;
                    prefetch(v);
                    dest++;
                    v++;
                }
                v->cmd = SC_TA_VERTEX_END;
                v->x = ((IVec *)dest)->x;
                v->y = ((IVec *)dest)->y;
                v->z = ((IVec *)dest)->z;
                v->uv = *uvs;
                prefetch(v);
                g_task_sq_ptr = (int *)(v + 1);
                if (!face->shade) continue;
                if (texture != 2 || t->pos.y <= 0.003f) continue;
                if (!face->kind) {
                    st_ext((float *)&world);
                    math_mtx_rot_zyx(&turn, face->rot.x, face->rot.y, face->rot.z);
                    COPY_POS();
                }
                math_mtx_mul(&flat, &g_flat_view_matrix, &turn);
                ld_ext((float *)&flat);
                dest = out;
                if (!face->own_points) source = face->points_.v;
                else source = face->points_.p;
                for (points_left = face->points & 7; points_left > 0; points_left--, dest++) {
                    ftrv((float *)source, (float *)dest);
                    source++;
                    x = dest->x;
                    k = dest->z;
                    if (k > 0.0f) k = 1.0f / k;
                    else goto restore;
                    y = dest->y;
                    dest->z = k * 0.96f;
                    dest->x = x * k + SC_SCREEN_CENTER_X;
                    dest->y = y * k + SC_SCREEN_CENTER_Y;
                }
                v = (Vert2 *)g_task_sq_ptr;
                points_left = (face->points - 1) & 7;
                dest = out;
                uvs = g_task_default_uvs;
                v->offset = v[1].offset = 0;
                v->color = v[1].color = face->shade << 24;
                v->cmd = v[1].cmd = SC_TA_VERTEX;
                for (; points_left > 0; points_left--) {
                    v->x = ((IVec *)dest)->x;
                    v->y = ((IVec *)dest)->y;
                    v->z = ((IVec *)dest)->z;
                    v->uv = *uvs++;
                    prefetch(v);
                    dest++;
                    v++;
                }
                v->cmd = SC_TA_VERTEX_END;
                v->x = ((IVec *)dest)->x;
                v->y = ((IVec *)dest)->y;
                v->z = ((IVec *)dest)->z;
                v->uv = *uvs;
                prefetch(v);
                g_task_sq_ptr = (int *)(v + 1);
restore:
                if (!face->kind) ld_ext((float *)&world);
                continue;
            }
            case SC_TASK_KIND_MESH:
                task_draw_mesh(t);
                continue;
            case SC_TASK_KIND_MODEL: {
                Model *sprite = (Model *)t->work;
                Vec4 at;

                if (sprite->test) {
                    math_load_matrix_and_translate(&g_view_matrix, &g_vec4_origin);
                    ftrv((float *)&sprite->at, (float *)&at);
                    if (at.z < g_task_view_origin.z) continue;
                }
                *g_task_model_list_end = (int *)sprite;
                g_task_model_list_end++;
                if (!sprite->keep) sprite->row0_w = sprite->row1_w = sprite->row2_w = 1.0f;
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
