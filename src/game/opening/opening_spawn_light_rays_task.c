/* @unit 8c0db6e0-8c0dbb20 -round=zero -speed */
/* Opening: creates rays of light for 80 frames. */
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

/* Creates up to eight rays of light per frame for 20 frames, and ends after 80. A ray is a long thin quad that
 * reaches into the depth. The rays start farther to the right with time, and turn away to both sides more and
 * more. */
void opening_spawn_light_rays_task(void)
{
    Vec4 corners[4];
    float start_x, right_turn, left_turn, half_width, length, far_z, extra_depth;
    int i, count, frame;
    Vec4 *corner0, *corner1, *corner2, *corner3;
    FaceTask *ray;
    FaceWork *face;
    SceneState *state;
    Texture *texture;
    Task *task;

    task = g_task_current;
    state = &g_opening_state;
    texture = &g_texture_table[state->tex[0]];
    frame = task->frames;
    if (frame < 20) {
        if (0) /* SHC regalloc barrier */
            wind_init_from_vector(corner3);
        count = rand_lfsr_unit() * 8.0f + 1.0f;
        i = 0;
        corner0 = &corners[0];
        corner1 = &corners[1];
        corner2 = &corners[2];
        corner3 = &corners[3];
        start_x = frame * 0.35f + -3.5f;
        right_turn = frame * 0.025f;
        left_turn = -right_turn;
        for (; i < count; i++) {
            if (0) /* SHC regalloc barrier */
                corner2++;
            if (0) /* SHC regalloc barrier */
                wind_init_from_vector(corner3);
            half_width = RND() * 7.6296274e-06f + 0.125f;
            length = rand_lfsr_unit() * 6.5f + 6.5f;
            extra_depth = rand_lfsr_unit() * 20.0f + 90.5f;
            corner0->x = -half_width;
            corner0->y = 0.0f;
            corner0->z = far_z = -8.0f - extra_depth;
            corner0->w = 1.0f;
            corner1->x = half_width;
            corner1->y = 0.0f;
            corner1->z = far_z;
            corner1->w = 1.0f;
            corner2->x = -half_width;
            corner2->y = -length;
            corner2->z = -8.0f;
            corner2->w = 1.0f;
            corner3->x = half_width;
            corner3->y = -length;
            corner3->z = -8.0f;
            corner3->w = 1.0f;
            if (0) /* SHC regalloc barrier */
                face->spin *= 6.10370137e-07f;
            ray = (FaceTask *)task_create(SC_TASK_KIND_FACE, 1, opening_animate_light_ray_task,
                                          g_opening_light_ray_task_name);
            ray->wait = ray->lifetime = (unsigned int)(rand_lfsr_unit() * 10.0f + 10.0f);
            ray->x = start_x;
            ray->y = 0.0f;
            ray->z = 0.0f;
            ray->pos_w = 1.0f;
            face = &ray->w;
            face->phase = rand_lfsr_unit() * 0.35f;
            face->image = 2;
            face->kind = 1;
            face->points = 4;
            face->own_uv = 0;
            face->own_points = 0;
            if (0) /* SHC regalloc barrier */
                debug_print_stub(0);
            face->shade = 0;
            face->offset_color = 0;
            face->vertices[0] = *corner0;
            face->vertices[1] = *corner1;
            face->vertices[2] = *corner2;
            face->vertices[3] = *corner3;
            face->head = &face->parameter;
            face->parameter = 0x8080000B;
            face->isp = SC_ISP_DEPTH_GREATER;
            face->tsp = 0x84B120DB;
            face->texture = (texture->address >> 3 & SC_TCW_ADDRESS) | texture->format;
            face->rot_x = 0.0f;
            face->rot_y = 0.0f;
            if (rand_lfsr_unit() < 0.5f) {
                face->rot_z = right_turn + rand_lfsr_unit() * 0.05f + -0.25f;
                if (face->rot_z > -0.25f && face->rot_z < 0.25f)
                    face->spin = RND() * 6.10370137e-07f;
                else
                    face->spin = -(RND() * 6.10370137e-07f);
            } else {
                if (0) /* SHC regalloc barrier */
                    corner2++;
                face->rot_z = left_turn - rand_lfsr_unit() * 0.05f + -0.25f;
                if (face->rot_z > -0.25f && face->rot_z < 0.25f)
                    face->spin = RND() * 6.10370137e-07f;
                else
                    face->spin = -(RND() * 6.10370137e-07f);
            }
        }
        if (0) /* SHC regalloc barrier */
            wind_init_from_vector(right_turn);
    }
    if (0) /* SHC regalloc barrier */
        corner0++;
    task->frames++;
    if (0) /* SHC regalloc barrier */
        wind_init_from_vector(left_turn);
    if (0) /* SHC regalloc barrier */
        corner2++;
    if (TASK_FRAMES(task) >= 80)
        task_destroy(task, SC_TASK_END_TREE);
}
