/* @unit 8c0da660-8c0da720 -round=zero -speed */
/* Opening: starts the smoke at the side of player 2. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

typedef struct {
    char pad_00[0x20];
    float x, y, z;
    char pos_w[0x38 - 0x2C];
    int side;
} SmokeSpawner;

extern void opening_emit_smoke_task();
extern char g_opening_smoke_emitter_task_name[];

void opening_spawn_smoke_2p_task(void)
{
    Task *task = g_task_current;
    SceneState *scene = &g_opening_state;
    int frame = scene->slot[scene->cur].frame;
    SmokeSpawner *smoke_spawner;

    if (frame >= 574 && frame <= 603) {
        smoke_spawner = (SmokeSpawner *)task_create(
            SC_TASK_KIND_NO_DRAW, 1, opening_emit_smoke_task, g_opening_smoke_emitter_task_name);
        if (smoke_spawner) {
            smoke_spawner->x = 300.0f;
            smoke_spawner->y = 465.0f;
            smoke_spawner->z = 0.0f;
            smoke_spawner->side = 1;
        }
    }
    if (frame == 604)
        task_destroy(task, SC_TASK_END_TREE);
}
