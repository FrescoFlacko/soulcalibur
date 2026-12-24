/* @unit 8c090800-8c090b00 -round=zero -speed */
/* Opening demo: raises puffs of dust where a weapon lands. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))

typedef void (*TaskFunc)();
typedef struct {
    float count;
    float wait;
    int parameter; /* 0x08 */
    int isp, tsp, texture;
    int color;
    int unk_1C[3];
    unsigned int skins; /* 0x28 */
} Emitter;
typedef struct {
    char unk_00[32];
    float width, height; /* 0x20 */
    float scale_x, scale_y;
    float unk_30;
    char unk_34, unk_35, unk_36, flip;
    int unk_38;
    int *packet; /* 0x3C */
    unsigned int skins; /* 0x40 */
    int *packet2;
    float speed_x, speed_y, speed_z, unk_54, scale, unk_5C, frame_rate;
} Smoke;

extern int g_task_paused;
extern char k_task_name_demo_dust_puff[];
extern int g_vec4_origin[], g_view_matrix[];
extern int rand(void);
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern float rand_lcg_unit(void);
extern int syTmrGenGetCount(void);
extern void demo_dust_puff_update(void);
extern void math_load_matrix_and_translate(void *work, void *data);

void demo_weapon_dust_emitter_update(void)
{
    Task *task = g_task_current;
    Emitter *work = (Emitter *)g_task_current_work;
    Task *child;
    Smoke *smoke;
    int i;
    float size, wait;

    wait = work->wait;
    if (!g_task_paused) {
        task->frames++;
        if ((unsigned int)task->frames > 90) {
            task_destroy(task, SC_TASK_END_TREE);
            return;
        }
        if (task->wait > 0) {
            if (wait > 0.0f) {
                wait -= 1.0f;
                work->wait = wait;
            } else {
                for (i = work->count - rand_lfsr_unit() * 1.5f; i > 0; i--) {
                    child =
                        task_create(SC_TASK_KIND_SPRITE_FACING, 1, (TaskFunc)demo_dust_puff_update,
                                    k_task_name_demo_dust_puff);
                    if (child) {
                        smoke = (Smoke *)(child + 1);
                        child->x = task->x + RANDOM(0.1f) + -0.05f;
                        child->z = task->z + rand_lfsr_unit() * 0.1f + -0.05f;
                        child->y = task->y + rand_lcg_unit() * 0.2f + -0.1f;
                        child->w = 1.0f;
                        smoke->width = 12.0f * 0.615f;
                        smoke->height = 12.0f * 0.615f;
                        smoke->scale_x = 0.05f;
                        smoke->scale_y = 0.05f;
                        smoke->unk_30 = 19.997f;
                        smoke->speed_y = rand_lfsr_unit() * 0.0123f;
                        size = (rand_lfsr_unit() * 1.1f + 0.05f) * 0.173205078f;
                        fsca((int)((rand() & SC_RAND_MAX) * (65535.0f * (1.0f / 32767.0f))),
                             &smoke->speed_x, &smoke->speed_z);
                        smoke->speed_x *= size;
                        smoke->speed_z = smoke->speed_z * size + 0.05f;
                        smoke->scale = rand_lfsr_unit() * 0.5f + 0.5f;
                        smoke->frame_rate = RANDOM(0.2f) + 0.43f;
                        smoke->unk_34 = 2;
                        smoke->unk_36 = 1;
                        smoke->flip = syTmrGenGetCount() & 1;
                        smoke->packet = &work->parameter;
                        smoke->packet2 = &work->parameter;
                        smoke->skins = work->skins;
                    }
                }
                work->wait = rand() & 1;
            }
        }
    }
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}
