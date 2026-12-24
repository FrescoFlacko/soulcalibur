/* @unit 8c03fac0-8c03fee0 -round=zero -speed */
/* The light reflections that move over bodies and weapons. */
#include <machine.h>

#define WEAPON_WITH_EYE 0x100 /* weapon kinds with a moving part */
#define WEAPON_FLEX_1 0x200 /* bends */

#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    float xx, xy, xz, w0, yx, yy, yz, w1, zx, zy, zz, w2, x, y, z, w;
} Matrix;
typedef struct {
    char unk_00[12];
    unsigned short count; /* 0x0C */
    unsigned short kind; /* 0x0E */
    char unk_10[16];
} Part;
typedef struct {
    char unk_00[16];
    int shape; /* 0x10 */
    unsigned short points; /* 0x14 */
    unsigned short lights; /* 0x16 */
    int image; /* 0x18 */
    unsigned short parts; /* 0x1C */
    unsigned short unk_1E;
} Mesh;
typedef struct {
    float u, v, w;
    int unk_0C;
} Light;
typedef struct {
    float uv[2], w;
    int unk_0C;
} LightPair; /* the same record, indexed */
typedef struct {
    int unk_00[19];
    int scale; /* 0x4C */
    Light *lit; /* 0x50 */
    Matrix view; /* 0x54 */
    Matrix unk_0094[2];
    Matrix eye; /* 0x114 */
    char unk_0154[1440];
    int *lists; /* 0x6F4 */
} Drawing;
typedef struct {
    float size, u, v;
} Shine;
typedef struct {
    char unk_00[130];
    unsigned char shade, alpha;
} Skin;
typedef struct {
    Mesh *mesh, *body; /* 0x00 */
    char unk_0008[184];
    int texture[4]; /* 0x0C0 */
    char unk_00D0[224];
    int weapon_part_mask;
    char unk_01B4[28];
    Skin *skin; /* 0x1D0 */
    Matrix *joints; /* 0x1D4 */
    char unk_01D8[84];
    int blend; /* 0x22C */
    union {
        int all;
        unsigned char part[4];
    } color; /* 0x230 */
    Shine shine; /* 0x234 */
    char unk_0240[17308];
} Model;
#define QACR0 (*(int *)0xff000038)
#define QACR1 (*(int *)0xff00003c)
extern Drawing g_render_state;
extern Model g_fighter_models[];
extern void math_load_mtx_product(Matrix *, Matrix *);
extern int model_transform_part(int, Part *);
extern void model_envmap_part(Light *, int, int);
extern void model_project_points(int, int);
extern int model_emit_shine_strips(int *, int *, int *);
extern void model_update_weapon_eye(Drawing *, Mesh *, Matrix *, int);
void model_draw_shine_strips(Model *model, int image, int color);

/* Works out the points of a mesh and where the picture of the light falls on them. */
void model_calc_shine(Mesh *mesh, Matrix *joint, Shine *shine)
{
    Matrix turn;
    Matrix scaled_eye;
    float size = shine->size;
    Part *part = (Part *)(mesh + 1);
    int parts_left;
    float one;
    scaled_eye.xx = g_render_state.eye.xx * size;
    scaled_eye.yx = g_render_state.eye.yx * size;
    scaled_eye.zx = g_render_state.eye.zx * size;
    scaled_eye.xy = g_render_state.eye.xy * size;
    scaled_eye.yy = g_render_state.eye.yy * size;
    scaled_eye.zy = g_render_state.eye.zy * size;
    one = 1.0f;
    scaled_eye.xz = g_render_state.eye.xz * one;
    scaled_eye.yz = g_render_state.eye.yz * one;
    scaled_eye.zz = g_render_state.eye.zz * one;
    scaled_eye.w0 =
        (scaled_eye.w1 =
             (scaled_eye.w2 =
                  (scaled_eye.w = (scaled_eye.x = (scaled_eye.y = (scaled_eye.z = 0.0f))))));
    for (parts_left = mesh->parts; parts_left > 0; parts_left--, part++, joint++) {
        int to;
        if (part->count == 0)
            continue;
        math_load_mtx_product(&g_render_state.view, joint);
        to = model_transform_part(g_render_state.scale, part);
        turn = *joint;
        turn.x = (turn.y = (turn.z = 0.0f));
        math_load_mtx_product(&scaled_eye, &turn);
        model_envmap_part(g_render_state.lit, to, part->kind);
    }
    if (size != 0.0f) {
        Light *lit = g_render_state.lit;
        float u = shine->u;
        float v;
        int i;
        i = 0;
        v = shine->v;
        while (i < mesh->lights) {
            float w = lit->w;
            w = (w > 0.125f) ? (1.0f / w) : (8.0f);
            lit->u = (lit->u * w) + u;
            lit->v = (lit->v * w) + v;
            if (0)
                lit->v = u; /* SHC regalloc barrier */
            lit += 1;
            i++;
        }
    }
    model_project_points(g_render_state.scale, mesh->points);
}

/* Sends a mesh that the light shines on to its picture list. */
void model_draw_shine_strips(Model *model, int image, int color)
{
    Drawing *draw = &g_render_state;
    int *texture = model->texture;
    int list = model->skin->alpha < 252 ? 2 : 0;
    int *free = &draw->lists[list];
    int *to, end;

    to = (int *)(((QACR0 = QACR1 = (int)(to = (int *)(*free >> 24))), *free & QUEUE_OFFSET) |
                 STORE_QUEUE);
    to[0] = texture[0];
    to[1] = texture[1];
    to[2] = texture[2] & 0x367ffc0 | model->blend | (list ? 0x94100000 : 0x20080000) | 0x400000;
    to[3] = texture[3] + 0x18000000;
    prefetch(to);
    to += 8;
    model->color.part[3] = model->skin->alpha;
    to[6] = to[14] = model->color.all;
    to[7] = to[15] = model->skin->shade << 24;
    end = model_emit_shine_strips(to, &image, &draw->scale);
    end &= 0x3ffffff;
    end += *free & QUEUE_AREA;
    *free = end;
}

typedef struct {
    Matrix root[2], mesh[94], body[1];
} Joints;

void model_draw_body_shine(Model *model)
{
    model_calc_shine(model->mesh, ((Joints *)model->joints)->mesh, &model->shine);
    model_draw_shine_strips(model, model->mesh->image, -1);
}

void model_draw_weapon_shine(Model *model)
{
    Drawing *draw = &g_render_state;

    switch (model->body->shape) {
    case WEAPON_WITH_EYE:
        model_update_weapon_eye(draw, model->body, ((Joints *)model->joints)->body,
                                model - g_fighter_models);
        break;
    case WEAPON_FLEX_1:
        break;
    }
    model_calc_shine(model->body, ((Joints *)model->joints)->body, &model->shine);
    ((LightPair *)draw->lit)->uv[0] = ((LightPair *)draw->lit)->uv[1] = 0.0f;
    model_draw_shine_strips(model, model->body->image, model->weapon_part_mask);
}
