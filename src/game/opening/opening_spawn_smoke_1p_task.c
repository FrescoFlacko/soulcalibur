/* @unit 8c0da5a0-8c0da660 -round=zero -speed */
#include "game/opening_scene.h"

typedef struct {
    char pad_00[0x20];
    float x, y, z;
    char pos_w[0x38 - 0x2C];
    int side;
} SmokeSpawner;

extern void opening_emit_smoke_task();
extern char g_opening_smoke_emitter_task_name[];

void opening_spawn_smoke_1p_task(void)
{
    Task *t = g_task_current;
    SceneState *s = &g_opening_state;
    int frame = s->slot[s->cur].frame;
    SmokeSpawner *n;

    if (frame >= 544 && frame <= 573) {
        n = (SmokeSpawner *)task_create(0, 1, opening_emit_smoke_task, g_opening_smoke_emitter_task_name);
        if (n) {
            n->x = 400.0f;
            n->y = 465.0f;
            n->z = 0.0f;
            n->side = 0;
        }
    }
    if (frame == 573)
        task_destroy(t, 1);
}
