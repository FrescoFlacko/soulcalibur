/* @unit 8c0d55e0-8c0d5780 -round=zero -speed */
/* Opening: runs Seung Mina's scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void wind_init_diagonal_reverse(void);
extern void wind_update_steady(void);
extern void opening_update_light_beams(SceneState *s, Fighter *p);
extern Vec4 g_wind_vector;

void opening_update_seung_mina_scene(void)
{
    register SceneState *scene = &g_opening_state;
    register Task *task = g_task_current;
    SceneWork *w = g_task_current_work;
    int sel = w->sel;
    register int frame = scene->slot[w->sel].frame;
    Fighter *fighter = &g_fighters[g_task_current_work->fighter];

    if (frame == 0)
        wind_init_diagonal_reverse();
    wind_update_steady();
    fighter->wind = g_wind_vector;
    if (task->param != scene->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (scene->stop_requested) {
        scene->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    camera_play_track(fighter, frame);
    opening_update_light_beams(scene, fighter);
    task->frames++;
    if (frame > 0) {
        if (w->fighter == 0)
            opening_pose_fighter_1p(sel, frame, 0);
        else
            opening_pose_fighter_2p(sel, frame, 0);
        fighter->active = 1;
    } else {
        fighter->active = 0;
    }
    scene->slot[sel].frame++;
    if (frame == 350)
        fade_start(SC_FADE_TO_BLACK, 5);
}
