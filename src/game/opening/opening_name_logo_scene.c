/* @unit 8c0ccf20-8c0cd100 -round=zero -speed */
#include "game/opening_scene.h"

extern void opening_name_logo_camera_init(void);
extern void opening_update_name_logo_scene();
extern void opening_update_name_logo_task();
extern void demo_ripple_sheet_update();
extern void demo_backdrop_update();
extern void opening_request_weapon_pack(void);
extern char g_opening_name_logo_scene_task_name[];
extern char g_opening_name_logo_task_name[];
extern char g_opening_ground_task_name[];
extern char g_opening_ground_backdrop_task_name[];
extern char g_opening_flying_weapon_scene_task_name[];
extern int opening_flying_weapon_camera_init(void);
extern void demo_weapon_sequence_update(void);

void opening_init_name_logo_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *t;
    SceneWork *w;

    opening_name_logo_camera_init();
    t = task_create(0, 1, opening_update_name_logo_scene, g_opening_name_logo_scene_task_name);
    w = (SceneWork *)(t + 1);
    t->wait = 480;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->sel = s->cur;
    t = task_create(0, 1, opening_update_name_logo_task, g_opening_name_logo_task_name);
    t->param = s->cur;
    t = task_create(0, 1, demo_ripple_sheet_update, g_opening_ground_task_name);
    t->wait = 200;
    t->state = 1;
    t = task_create(0, 1, demo_backdrop_update, g_opening_ground_backdrop_task_name);
    t->wait = 200;
    t->state = 1;
    opening_request_weapon_pack();
    SEL.frame = 0;
}

void opening_update_name_logo_scene(void)
{
    Task *t = g_task_current;
    register SceneWork *w = g_task_current_work;
    Fighter *p = g_fighters;
    register SceneState *s = &g_opening_state;
    int mode = w->mode;
    int sel = w->sel;
    int time = t->frames;
    register int frame = s->slot[w->sel].frame;

    if (frame == 4)
        camera_start_track(14);
    if (frame > 180 && frame < 1980)
        camera_play_track(p, frame - 180);
    if (t->param != s->cur)
        task_destroy(t, 0);
    s->slot[sel].frame++;
}

void opening_init_flying_weapon_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *t;

    opening_flying_weapon_camera_init();
    t = task_create(0, 1, demo_weapon_sequence_update, g_opening_flying_weapon_scene_task_name);
    t->param = s->cur;
    t->frames = 0;
    wind_clear();
}
