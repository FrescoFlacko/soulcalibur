/* @unit 8c0905e0-8c090800 -round=zero -speed */
/* Opening demo: one puff of dust that grows, slows down and thins out. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))

typedef struct {
    char unk_00[19];
    unsigned char alpha;
} Packet;
typedef struct {
    char unk_00[32];
    float width, height; /* 0x20 */
    float scale_x, scale_y;
    float unk_30;
    char unk_34, unk_35, unk_36, unk_37;
    short unk_38;
    unsigned short frame; /* 0x3A */
    int *packet; /* 0x3C */
    unsigned int skins; /* 0x40 */
    Packet *packet2;
    float speed_x, speed_y, speed_z, unk_54, scale, frame_time, frame_rate;
} Smoke;

extern int rand(void);
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern float math_sin_turns(float angle);

void demo_dust_puff_update(void)
{
    Task *task = g_task_current;
    Smoke *work = (Smoke *)g_task_current_work;
    float frame, scale;

    frame = work->frame_time;
    frame += work->frame_rate;
    work->frame = frame;
    work->frame_time = frame;
    if (work->frame >= 24) {
    done:
        task_destroy(task, SC_TASK_END);
        return;
    }
    scale = math_sin_turns(frame * 0.0208333321f);
    if (scale > 1.0f)
        scale = 1.0f;
    scale *= work->scale;
    if (frame > 12.0f && scale < 0.032f)
        goto done;
    work->packet2->alpha = scale * SC_COLOR_MAX_F;
    task->x += work->speed_x;
    task->y += work->speed_y;
    task->z += work->speed_z;
    if (task->param == 0) {
        work->speed_x *= 0.97f;
        work->speed_z *= 0.97f;
        work->speed_y *= 1.02f;
    } else {
        work->speed_x *= 0.9821f;
        work->speed_z *= 1.005f;
        work->speed_y += rand_lfsr_unit() * 0.001f;
    }
    if (work->scale_x < 0.765f) {
        work->scale_x += (RANDOM(0.1f) + 0.9f) * 0.264575124f;
        work->scale_y += (rand_lfsr_unit() * 0.1f + 0.9f) * 0.251378447f;
    } else {
        work->scale_x += 0.031572f;
        work->scale_y += 0.039811f;
    }
}
