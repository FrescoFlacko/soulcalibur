/* @unit 8c093ba0-8c093d00 -round=zero -speed */
/* Title: starts the glow behind the logo. */
#include "game/stage_task.h"
#include "game/sc_ui_defs.h"

typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    Vec4 point[5];
} Shape;

typedef struct {
    Vec4 point[5];
    float phase[5]; /* 0x50 */
    float angle[5]; /* 0x64 */
    int task_name;
    Vec3 speed; /* 0x7C */
} Effect;

extern Task *task_create(int group, int priority, void (*update)(void), char *name);
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern int rand(void);
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))
extern void title_logo_glow_update(void);
extern char k_task_name_title_logo_glow[];
extern Shape k_title_logo_glow_points;

void title_logo_glow_start(float x, float y, float z, float dx, float dy, float dz)
{
    Task *task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, title_logo_glow_update,
                             k_task_name_title_logo_glow);
    register unsigned int i;
    Effect *work;
    Vec4 *source;
    Vec4 *corner;
    float scale;
    Shape shape;

    if (task) {

        source = (Vec4 *)&shape;
        if (0) /* SHC regalloc barrier */
            source = corner;
        *(Shape *)&shape = k_title_logo_glow_points;
        if (0) /* SHC regalloc barrier */
            work->task_name = (int)k_task_name_title_logo_glow;
        scale = 1.0f;

        work = (Effect *)(task + 1);

        for (i = 0; i < 5; i++) {

            corner = i + source;

            work->point[i].x = corner->x * scale;

            work->point[i].y = corner->y * scale;

            work->point[i].z = corner->z * scale;

            work->point[i].w = corner->w;

            work->phase[i] = rand_lfsr_unit();

            work->angle[i] = RANDOM(1.0f);
        }
        task->pos.x = x;

        task->pos.y = y;

        task->pos.z = z;

        task->pos_w = 1.0f;

        work->speed.x = dx;

        work->speed.y = dy;

        work->speed.z = dz;
    }
}
