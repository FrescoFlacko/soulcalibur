/* @unit 8c03cea0-8c03d140 @fill 00 -round=zero -speed */
/* Lights the points of a model's mesh and draws it. */

#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

#define prefetch(p) _builtin_prefetch(p)
#define QACR0 (*(int *)0xff000038)
#define QACR1 (*(int *)0xff00003c)

typedef struct {
    float at[4][4];
} Matrix;
typedef struct {
    signed char flags, unk_01, unk_02, count;
} Strip;
typedef struct {
    char unk_00[12];
    unsigned short count; /* 0x0C */
    unsigned short kind; /* 0x0E */
    char unk_10[16];
} Part;
typedef struct {
    char unk_00[20];
    unsigned short points; /* 0x14 */
    unsigned short lights; /* 0x16 */
    Strip *strips; /* 0x18 */
    unsigned short parts; /* 0x1C */
    unsigned short unk_1E;
    Part part[1]; /* 0x20 */
} Mesh;
typedef struct {
    int unk_00[19];
    int scale; /* 0x4C */
    int lit; /* 0x50 */
    Matrix view; /* 0x54 */
    char unk_0094[0x660];
    int *lists; /* 0x6F4 */
} Drawing;
typedef union {
    Matrix turn;
    struct {
        char unk_00[130];
        unsigned char shade, alpha;
    } s;
} Skin;
typedef struct {
    Matrix all[2];
    Matrix body[1];
} Joints;
typedef struct {
    Mesh *mesh, *body; /* 0x000 */
    char unk_0008[184];
    int texture[4]; /* 0x0C0 */
    char unk_00D0[200];
    unsigned char kind; /* 0x198 */
    char unk_0199[55];
    Skin *skin; /* 0x1D0 */
    Joints *joints; /* 0x1D4 */
    char unk_01D8[132];
    int colors[4]; /* 0x25C */
} Model;
extern Drawing g_render_state;
extern void math_load_mtx_product(Matrix *, Matrix *);
extern int model_transform_part(int, Part *);
extern void math_load_rot_product(Matrix *, Matrix *);
extern void model_light_part(int, int, int);
extern void model_shade_lights(int, int, Matrix *);
extern void model_project_points(int, int);
extern int model_emit_strips(int *, Strip **, int *, int *, int);

/* Works out the points and lights of every part of a mesh from its joints. */
void model_transform_mesh(Mesh *mesh, Matrix *joint, Matrix *turn)
{
    Part *part = mesh->part;
    int parts_left, points;

    for (parts_left = mesh->parts; parts_left > 0; parts_left--, part++, joint++) {
        if (part->count == 0)
            continue;
        math_load_mtx_product(&g_render_state.view, joint);
        points = model_transform_part(g_render_state.scale, part);
        math_load_rot_product(turn, joint);
        model_light_part(g_render_state.lit, points, part->kind);
    }
    model_shade_lights(g_render_state.lit, mesh->lights, turn + 1);
    model_project_points(g_render_state.scale, mesh->points);
}

/* Sends the head mesh of a model to its picture list. */
void model_draw_body(Model *model)
{
    Drawing *draw = &g_render_state;
    Strip *strip;
    int list, mode;
    int *texture, *lists;
    unsigned int color;

    model_transform_mesh(model->mesh, model->joints->body, (Matrix *)model->skin);
    strip = model->mesh->strips;
    list = model->skin->s.alpha < 252 ? 2 : 0;
    mode = model->kind == 3 ? 0x84100000 : 0x94100000;
    color = -1;
    lists = draw->lists;
    texture = model->texture;
    texture[2] = texture[2] & 0x367ffc0 | 0x40002d;
    while (strip->count) {
        register int *to;
        int end;

        if (0)
            color = 1; /* SHC regalloc barrier */
        if (strip->flags & 64)
            list |= 2;
        to = (int *)(((QACR0 = QACR1 = lists[list] >> 24), lists[list] & QUEUE_OFFSET) |
                     STORE_QUEUE);
        to[0] = texture[0];
        to[1] = texture[1];
        to[2] = (list ? mode : 0x20080000) | texture[2];
        to[3] = texture[3] + ((strip->flags & 48) << 23) + ((strip->flags & 3) << 14);
        prefetch(to);
        to += 8;
        end = model_emit_strips(to, &strip, &draw->scale, model->colors, color);
        end &= 0x3ffffff;
        end += lists[list] & QUEUE_AREA;
        lists[list] = end;
    }
    if (0)
        *(int *)draw = 48; /* SHC regalloc barrier */
}
