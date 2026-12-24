/* @unit 8c094200-8c094820 @fill NOP:00 -round=zero -speed */
/* Title: creates the streaks of light that run into the logo. */
#include "game/stage_task.h"
#include "game/sc_ui_defs.h"

typedef struct {
    float x, y, z, w;
} Vec4;
typedef union {
    unsigned int value;
    struct {
        unsigned char blue, green, red, alpha;
    } part;
} Colour;

typedef struct {
    Vec4 from;
    Vec4 to; /* 0x10 */
    Colour colour; /* 0x20 */
    float phase; /* 0x24 */
} Trail;

typedef struct {
    Trail trail[4];
} Trails;

extern Task *g_task_current;
extern char k_task_name_title_light_streaks_parent[], k_task_name_title_light_streaks[];
extern Task *task_create(int group, int priority, void (*update)(void), char *name);
extern float math_sin_turns(float turns);
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern float rand_lcg_unit(void);
extern int rand(void);
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))
extern void title_light_streaks_update(void), title_light_streaks_parent_update(void);

void title_light_streaks_start(Vec3 *center, int count, float size)
{
    Task *saved = g_task_current;
    Task *task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, title_light_streaks_parent_update,
                             k_task_name_title_light_streaks_parent);
    float scale, slope, life, length, radius, height, sine, cosine, angle;
    int i, j;
    Trail *trail;

    task->pos.x = center->x;
    task->pos.y = center->y;
    task->pos.z = center->z;
    task->pos_w = 1.0f;
    if (0) /* SHC regalloc barrier */
        size++;
    g_task_current = task;
    scale = size * 0.00055f;
    slope = math_sin_turns(0.09333f);
    for (i = 0; i < count; i++) {
        task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, title_light_streaks_update,
                           k_task_name_title_light_streaks);
        if (task) {
            trail = ((Trails *)(task + 1))->trail;
            task->frames = (i > count * 0.5f) + (i > count * 0.75f) - 4;
            life = (math_sin_turns(RANDOM(0.25f) + 0.75f) + 1.0f) * size * 1.0f;
            height = life * scale + 0.2f;
            length = slope * height;
            if (0) /* SHC regalloc barrier */
                scale++;
            task->wait = life;
            while (0) /* SHC regalloc barrier */
                task++;
            task->pos_w = 1.0f;
            if (0) /* SHC regalloc barrier */
                length++;
            task->state = SC_TASK_WAITS;
            while (0) /* SHC regalloc barrier */
                i = 5;
            for (j = 4; j > 0; j--) {
                radius = length * (rand_lfsr_unit() * (1.0f - 0.7f) + 0.7f);
                angle = RANDOM(1.0f);
                fsca((int)(angle * 65535.0f), &sine, &cosine);
                trail->from.x = task->pos.x + sine * radius;
                trail->from.y = task->pos.y + cosine * radius;
                trail->from.z = task->pos.z + (rand_lfsr_unit() * 0.05f + 0.975f) * height;
                trail->from.w = 1.0f;
                trail->to.x = task->pos.x;
                trail->to.y = task->pos.y;
                trail->to.z = task->pos.z;
                trail->to.w = 1.0f;
                trail->colour.part.red = (rand_lcg_unit() * 0.1f + 0.9f) * 254.0f;
                trail->colour.part.green = (RANDOM(0.4f) + 0.6f) * 254.0f;
                trail->colour.part.blue = (rand_lfsr_unit() * 0.3f + 0.7f) * 108.0f;
                trail->phase = 0.0f;
                trail++;
            }
        }
    }
    g_task_current = saved;
}
