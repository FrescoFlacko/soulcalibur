/* @unit 8c035a80-8c035b20 -round=zero -speed */
/* Enters the game over scene: waits for the stage and puts the camera in place. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

extern System g_system;
extern int g_stage_base_index;
extern Camera g_camera_state;
extern int stage_load_finish(void);
extern void stage_place_fighters();
extern void camera_update(void);
extern void fade_start();

#define CAMERA_DISTANCE 5.0f
#define CAMERA_PITCH (-0.05f)
#define FADE_FRAMES 30

void mode_gameover_start(void)
{
    Camera *p;

    while (!stage_load_finish())
        ;
    stage_place_fighters(g_stage_base_index);
    p = &g_camera_state;
    p->distance = CAMERA_DISTANCE;
    p->yaw = 0.0f;
    p->pitch = CAMERA_PITCH;
    camera_update();
    if (g_system.previous_main_mode == SC_MODE_RESULT)
        fade_start(SC_FADE_FROM_BLACK, FADE_FRAMES);
}
