/* @unit 8c03da80-8c03dbc0 -round=zero -speed */
/* Shadows of the fighters. */
#include <machine.h>

#define QACR0 (*(int *)0xFF000038)
#define QACR1 (*(int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    float m[4][4];
} Matrix;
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
    int image; /* 0x18 */
    unsigned short parts; /* 0x1C */
    unsigned short unk_1E;
} Mesh;
typedef struct {
    int unk_00;
    int free;
} List;
typedef struct {
    int unk_00[19];
    int scale; /* 0x4C */
    int lit; /* 0x50 */
    int view[424]; /* 0x54 */
    List *list; /* 0x6F4 */
} Drawing;
typedef struct {
    char unk_0000[476];
    Matrix shadow; /* 0x1DC */
    float x, y, z; /* 0x21C */
    char unk_0228[17332];
} Model;
extern Drawing g_render_state;
extern Model g_fighter_models[];
extern void math_load_mtx_product(Matrix *, Matrix *);
extern void model_transform_part(int, Part *);
extern void model_project_points(int, int);
extern int model_emit_shadow_strips(int *, int, int, int);

/* Places the light that throws the shadow of a model. */
void model_set_shadow_light(int who, float x, float y, float z)
{
    Model *model = &g_fighter_models[who];

    model->x = x;
    model->y = y;
    model->z = z;
}

/* Sends the shadow of a model to the picture list. */
void model_draw_shadow(Model *model, Mesh *mesh, Matrix *joint, int color)
{
    Part *part = (Part *)(mesh + 1);
    int *free;
    unsigned int parts_left;
    int v;
    for (parts_left = mesh->parts; parts_left > 0; parts_left--, part++, joint++) {
        if (!part->count)
            continue;
        math_load_mtx_product(&model->shadow, joint);
        model_transform_part(g_render_state.scale, part);
    }
    model_project_points(g_render_state.scale, mesh->points);
    free = &g_render_state.list->free;
    v = *free;
    v >>= 24;
    QACR0 = QACR1 = v;
    {
        int *to = (int *)(((*free) & QUEUE_OFFSET) | STORE_QUEUE);
        to[0] = 0x81800031;
        to[1] = 0x20000000;
        *(to + 2) = (*(to + 3) = 0);
        _builtin_prefetch(to);
        to = to + 8;
        v = model_emit_shadow_strips(to, mesh->image, g_render_state.scale, color);
    }
    v &= 0x3ffffff;
    v += (*free) & QUEUE_AREA;
    *free = v;
}
