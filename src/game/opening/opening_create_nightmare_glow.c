/* @unit 8c0db460-8c0db600 -round=zero -speed */
/* Opening: creates the glow behind Nightmare. */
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
    unsigned int offset_color : 32;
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
extern char g_opening_nightmare_glow_task_name[];
extern float rand_lfsr_unit(void);
extern void opening_animate_nightmare_glow_task(void);

/* Creates the glow behind Nightmare: a task with a translucent textured square, 9 units wide, 8 units in front of
 * the camera. opening_animate_nightmare_glow_task moves it. */
void opening_create_nightmare_glow(void)
{
    Vec4 corners[4];
    Vec4 *z;
    Vec4 *corner;
    Vec4 *corner1;
    Vec4 *corner2;
    Vec4 *corner3;
    FaceWork *w;
    SceneState *state;
    Texture *texture;
    FaceTask *glow;

    state = &g_opening_state;
    texture = &g_texture_table[state->tex[0]];
    if (0) /* SHC regalloc barrier */
        *(float *)state = -4.5f;
    z = corners;
    if (0) /* SHC regalloc barrier */
        z++;
    corner = z;
    corner[0].x = -4.5f;
    corner[0].y = -4.5f;
    corner[0].z = -8.0f;
    corner[0].w = 0.0f;
    corner1 = corner + 1;
    if (0) { /* SHC regalloc barrier */
        corner1->x = 0;
        corner1->x = 0;
        corner1->x = 0;
        corner1->x = 0;
    }
    corner1->x = 4.5f;
    corner1->y = -4.5f;
    corner1->z = -8.0f;
    corner1->w = 0.0f;
    corner2 = corner + 2;
    corner2->x = -4.5f;
    corner2->y = 4.5f;
    corner2->z = -8.0f;
    corner2->w = 0.0f;
    corner3 = corner + 3;
    if (0) { /* SHC regalloc barrier */
        corner3->x = -8.0f;
        corner3->x = -8.0f;
        corner3->x = -8.0f;
        corner3->x = -8.0f;
    }
    corner3->x = 4.5f;
    corner3->y = 4.5f;
    corner3->z = -8.0f;
    corner3->w = 0.0f;
    if (0) /* SHC regalloc barrier */
        rand_lfsr_unit();
    glow = (FaceTask *)task_create(SC_TASK_KIND_FACE, 1, opening_animate_nightmare_glow_task,
                                   g_opening_nightmare_glow_task_name);
    glow->x = -3.0f;
    glow->y = -3.0f;
    glow->z = -8.0f;
    ((DustSeed *)corners)->phase = rand_lfsr_unit() * 0.35f;
    if (0) { /* SHC regalloc barrier */
        glow->x = -8.0f;
        glow->x = -8.0f;
        glow->x = -8.0f;
    }
    if (0) { /* SHC regalloc barrier */
        glow->x = -8.0f;
        glow->x = -8.0f;
        glow->x = -8.0f;
    }
    w = &glow->w;
    w->image = 0;
    w->kind = 1;
    w->points = 4;
    w->own_uv = 0;
    w->own_points = 0;
    w->shade = 0;
    w->offset_color = 0;
    w->vertices[0] = corner[0];
    w->vertices[1] = *corner1;
    w->vertices[2] = *corner2;
    w->vertices[3] = *corner3;
    w->head = &w->parameter;
    w->parameter = 0x8080008B;
    w->isp = SC_ISP_DEPTH_GREATER;
    w->tsp = 0x20B020ED;
    w->texture = (texture->address >> 3 & SC_TCW_ADDRESS) | texture->format;
    w->rot_z = 0.0f;
    w->rot_y = 0.0f;
    w->rot_x = 0.0f;
}
