/* @unit 8c088780-8c088980 -round=zero -speed */
/* Creates the puff where something crosses the ring's edge. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    int unk_000[8];
    float width;
    float height;
    float scale_x;
    float scale_y;
    float unk_030;
    char unk_034;
    char unk_035;
    char unk_036;
    char flip;
    char unk_038;
    char unk_039;
    short unk_03A;
    int *packet;
    char *images;
    int parameter;
    int isp;
    int tsp;
    int tcw;
    int color;
    int unk_058[3];
    float speed_x;
    float speed_y;
    float speed_z;
    float frame_time;
} Effect;

typedef struct {
    int unk_00[7];
    unsigned int address;
} Texture;

extern Task *task_create(int group, int priority, void (*update)(void), char *name);
extern int rand(void);
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))
extern void ring_edge_puff_update(void);
extern Texture g_effect_glow_texture;
extern char k_task_name_ring_edge_puff[], g_smoke_puff_images[];

#define ABS(x) ((x) < 0 ? -(x) : (x))

#define SCALE_LEAST 0.9f
#define SCALE_RANGE 0.2f
#define WIDTH_LEAST 100
#define WIDTH_SCALE 0.615f
#define HEIGHT_LEAST 100
#define HEIGHT_SCALE 0.615f
#define FRAME_TIME 15.99f
#define PVR_ISP_WORD 0x8A400000
#define PVR_TSP_WORD 0x8491A0ED
#define PVR_TEXTURE_WORD 0x2EC00000

void ring_edge_puff_create(Vec3 *position, Vec3 *facing, Vec3 *speed)
{
    Task *task = task_create(SC_TASK_KIND_SPRITE_FACING, 1, ring_edge_puff_update,
                             k_task_name_ring_edge_puff);
    Effect *work;
    Texture *texture;
    float scale;

    if (task) {
        texture = &g_effect_glow_texture;
        work = (Effect *)(task + 1);
        scale = SCALE_LEAST + RANDOM(SCALE_RANGE);
        task->pos.x = position->x;
        task->pos.y = position->y;
        task->pos.z = position->z;
        task->pos_w = 1.0f;
        work->speed_x = task->pos.x * 0.001f - speed->x * scale * (facing->x > 0 ? 1.0f : -1.0f);
        work->speed_y = speed->y * scale;
        work->speed_z = _builtin_fabsf(task->pos.z * 0.001f) - speed->z * scale;
        work->width = ((rand() & SC_ROLL_128) + WIDTH_LEAST) * WIDTH_SCALE;
        work->height = ((rand() & SC_ROLL_128) + HEIGHT_LEAST) * HEIGHT_SCALE;
        work->scale_x = 1.0f;
        work->scale_y = 1.0f;
        work->unk_030 = 1.99f;
        work->unk_034 = 2;
        work->flip = rand() & SC_ROLL_4;
        work->unk_038 = 1;
        work->packet = &work->parameter;
        work->images = g_smoke_puff_images;
        work->frame_time = FRAME_TIME;
        work->parameter = SC_PVR_TA_SPRITE;
        work->isp = PVR_ISP_WORD;
        work->tsp = PVR_TSP_WORD;
        work->tcw = PVR_TEXTURE_WORD | ((texture->address >> 3) & SC_PVR_TEXTURE_ADDRESS);
        work->color = -1;
    }
}
