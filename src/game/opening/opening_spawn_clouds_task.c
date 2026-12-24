/* @unit 8c0d9960-8c0d9da0 -round=zero -speed */
/* Opening: creates clouds and the lines of speed around the middle of the screen. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

typedef struct {
    Vec4 v[4];
    char pad_40[0x80 - 0x40];
    float x, y, z;
    float rot_x, rot_y, rot_z;
    int tex;
} CloudWork;
typedef struct {
    char pad_00[0x40];
    CloudWork w;
} CloudTask;
extern float g_camera_pitch;
extern char g_opening_cloud_task_name[];
extern float rand_lfsr_unit(void);
extern void opening_draw_cloud_task(void);
typedef struct {
    float x, y, z;
    int unk_0C;
    float angle;
    float length;
    int color;
    int unk_1C;
    int unk_20;
    float phase;
    float speed;
    int alpha;
} SpeedLine;
typedef struct {
    unsigned char pad_00[0x38];
    int spawned;
    int frames;
    SpeedLine s[4];
} SpeedLineTask;
extern char g_opening_speed_line_task_name[];
extern int rand(void);
extern int rand_lfsr(void);
extern void demo_speed_lines_update(void);

void opening_spawn_clouds_task(void)
{
    int i;
    Task *task;
    int kind;
    int count;

    task = g_task_current;
    kind = 1;
    count = ((int)(rand_lfsr_unit() * 3.0f)) + 9;
    if (!task->frames) {
        int half;
        /* debug print, compiled out */
        if (0)
            debug_print_stub(0, task); /* SHC regalloc barrier */
        i = 0;
        half = count / 2;
        for (; i < count; i++) {
            CloudTask *cloud_task = (CloudTask *)task_create(
                SC_TASK_KIND_NO_DRAW, 1, opening_draw_cloud_task, g_opening_cloud_task_name);
            register CloudWork *w = &cloud_task->w;
            float size = (rand_lfsr_unit() * 4.0f) + 8.0f;
            float reach = size * 2.0f;
            float neg_reach = -reach;
            w->v[0].x = neg_reach;
            w->v[0].y = 0.0f;
            w->v[0].z = -size;
            w->v[0].w = 1.0f;
            w->v[1].x = reach;
            w->v[1].y = 0.0f;
            w->v[1].z = -size;
            w->v[1].w = 1.0f;
            w->v[2].x = neg_reach;
            w->v[2].y = 0.0f;
            w->v[2].z = size;
            w->v[2].w = 1.0f;
            w->v[3].x = reach;
            w->v[3].y = 0.0f;
            w->v[3].z = size;
            w->v[3].w = 1.0f;
            if (i < half)
                w->x = (-(rand_lfsr_unit() * 20.0f)) - 15.0f;
            else
                w->x = (rand_lfsr_unit() * 20.0f) + 15.0f;
            w->z = (rand_lfsr_unit() * 20.0f) - 10.0f;
            /* debug print, compiled out */
            if (0)
                debug_print_stub(0, w->z, w->x, 20.0f); /* SHC regalloc barrier */
            w->y = (rand_lfsr_unit() * 20.0f) + 60.0f;
            w->rot_x = -g_camera_pitch;
            w->rot_y = w->rot_z = 0.0f;
            w->tex = kind;
            kind++;
            if (kind == 6)
                kind = 1;
        }
    }
    task->frames++;
}

void opening_spawn_speed_lines_task(void)
{
    SpeedLineTask *spawner = (SpeedLineTask *)g_task_current;
    SpeedLineTask *group;
    SpeedLine *line, *lines;
    int i, j;
    float angle;
    float sine, cosine;

    if (spawner->spawned == 0) {
        for (i = 0; i < 80; i++) {
            group = (SpeedLineTask *)task_create(SC_TASK_KIND_NO_DRAW, 1, demo_speed_lines_update,
                                                 g_opening_speed_line_task_name);
            if (group) {
                lines = group->s;
                line = lines;
                j = 0;
                while (j < 3) {
                    angle = (float)(rand() & SC_RAND_MAX) * (1.0f / 32767.0f);
                    fsca((int)(angle * SC_ANGLE_UNITS), &sine, &cosine);
                    line->x = cosine * 800.0f;
                    line->y = sine * 800.0f;
                    line->z = 0.011f;
                    line->color = 0xd4d4d4;
                    line->angle = angle;
                    line++;
                    j++;
                }
                line->unk_1C = 0;
                line->length = (float)rand_lfsr() / 327.68f + 100.0f;
                line->unk_20 = 0;
                line->phase = rand_lfsr_unit();
                if (i < 40)
                    line->speed = -((float)rand_lfsr() / 1092.2667f) + 30.0f;
                else
                    line->speed = -((float)rand_lfsr() / 3276.8f) + 10.0f;
                line->alpha = -(rand_lfsr_unit() * 160.0f) + SC_COLOR_MAX_F;
                group->frames = 0;
            }
        }
    }
    spawner->spawned++;
}
