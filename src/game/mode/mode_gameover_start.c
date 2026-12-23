/* @unit 8c035a80-8c035b20 -round=zero -speed */
#include "game/fighter.h"

extern System g_system;
extern int g_stage_base_index;
extern Camera g_camera_state;
extern int stage_load_finish(void);
extern void stage_place_fighters();
extern void camera_update(void);
extern void fade_start();

void mode_gameover_start(void)
{
    Camera *p;

    while (!stage_load_finish())
        ;
    stage_place_fighters(g_stage_base_index);
    p = &g_camera_state;
    p->distance = 5.0f;
    p->yaw = 0.0f;
    p->pitch = -0.05f;
    camera_update();
    if (g_system.previous_main_mode == 39)
        fade_start(5, 30);
}
