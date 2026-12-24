/* @unit 8c0df360-8c0df540 -round=zero -speed */
/* Opening: creates falling leaves. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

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
} FaceWork;

typedef struct {
    char pad_00[0x20];
    float x, y, z;
    char pos_w[0x40 - 0x2C];
    FaceWork w;
} FaceTask;

typedef struct {
    char pad_00[0x78];
    float phase;
} DustSeed;

extern Texture g_texture_table[];
extern char g_opening_leaf_task_name[];
extern float rand_lfsr_unit(void);
extern void opening_animate_leaf_task(void);

/* Creates one falling leaf in the first frame: a textured square of 2.2 units. */
void opening_spawn_leaf_task(void)
{
    Vec4 corners[4];
    Vec4 *z, *corner, *corner1, *corner2, *corner3;
    FaceWork *face;
    SceneState *state;
    Task *task;
    Texture *texture;

    task = g_task_current;
    state = &g_opening_state;
    texture = &g_texture_table[state->tex[1]];
    z = corners;
    if (0) /* SHC regalloc barrier */
        z++;
    if (0) /* SHC regalloc barrier */
        *(float *)task = -1.1f;
    corner = z;
    corner[0].x = -1.1f;
    corner[0].y = -1.1f;
    corner1 = corner + 1;
    corner[0].z = 0.0f;
    corner[0].w = 0.0f;
    corner1 = corner + 1;
    if (0) { /* SHC regalloc barrier */
        corner1->x = 0;
        corner1->x = 0;
        corner1->x = 0;
    }
    corner1->x = 1.1f;
    corner1->y = -1.1f;
    corner1->z = 0.0f;
    corner1->w = 0.0f;
    corner2 = corner + 2;
    corner3 = corner + 3;
    if (0) /* SHC regalloc barrier */
        corner2->x = 0;
    corner2->x = -1.1f;
    corner2->y = 1.1f;
    corner2->z = 0.0f;
    corner2->w = 0.0f;
    corner3->x = 1.1f;
    corner3->y = 1.1f;
    corner3->z = 0.0f;
    corner3->w = 0.0f;
    if (task->frames == 0) {
        FaceTask *leaf;

        leaf = (FaceTask *)task_create(SC_TASK_KIND_FACE, 1, opening_animate_leaf_task,
                                       g_opening_leaf_task_name);
        leaf->x = -0.5f;
        leaf->y = 2.0f;
        leaf->z = 0.0f;
        ((DustSeed *)corners)->phase = rand_lfsr_unit() * 0.35f;
        if (0) { /* SHC regalloc barrier */
            leaf->x = 0;
            leaf->x = 0;
            leaf->x = 0;
            leaf->x = 0;
        }
        face = &leaf->w;
        face->image = 2;
        face->kind = 1;
        face->points = 4;
        face->own_uv = 0;
        face->own_points = 0;
        face->shade = 0;
        face->color = -1;
        face->offset_color = 0;
        face->vertices[0] = corner[0];
        face->vertices[1] = *corner1;
        face->vertices[2] = *corner2;
        face->vertices[3] = *corner3;
        face->head = &face->parameter;
        face->parameter = 0x8280000A;
        face->isp = SC_ISP_DEPTH_GREATER;
        face->tsp = 0x94B020ED;
        face->texture = (texture->address >> 3 & SC_TCW_ADDRESS) | texture->format | 0x02000000;
        face->rot_z = 0.0f;
        face->rot_y = 0.0f;
        face->rot_x = 0.0f;
    }
    task->frames++;
}
