/* @unit 8c0cdaa0-8c0cdd20 -round=zero -speed */
/* Opening: runs Nightmare's scene, frame by frame: camera, poses and what appears around them;
   also starts the one of Astaroth. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void opening_update_nightmare_camera_task();
extern void opening_update_astaroth_scene();
extern char g_opening_nightmare_camera_task_name[];
extern char g_opening_scene_change_end_msg[];
extern char g_opening_astaroth_scene_task_name[];
extern void opening_create_nightmare_glow(void);

void opening_update_nightmare_scene(void)
{
    SceneState *scene = &g_opening_state;
    register Task *task = g_task_current;
    SceneWork *w = g_task_current_work;
    int sel = w->sel;
    int frame = scene->slot[w->sel].frame;
    Fighter *fighter = &g_fighters[w->fighter];
    Task *new_task;

    if (frame == 0) {
        new_task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_nightmare_camera_task,
                               g_opening_nightmare_camera_task_name);
        new_task->param = scene->cur;
        opening_create_nightmare_glow();
    }
    model_set_weapon_color(fighter->side, 0.0f, 0.0f, 0.0f);
    if (task->param != scene->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (scene->stop_requested) {
        scene->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
        debug_print_stub(g_opening_scene_change_end_msg);
    }
    task->frames++;
    if ((unsigned int)task->frames > 1) {
        fighter->active = 1;
        if (w->fighter == 0)
            opening_pose_fighter_1p(sel, frame + 1, 0);
        else
            opening_pose_fighter_2p(sel, frame + 1, 0);
    } else {
        fighter->active = 0;
    }
    if (frame == 350)
        fade_start(SC_FADE_TO_BLACK, 5);
    scene->slot[sel].frame++;
}

void opening_init_astaroth_scene(void)
{
    Task *task;
    SceneWork *w;
    Fighter *fighter;
    SceneState *s = &g_opening_state;

    camera_start_track(11);
    fighter = &g_fighters[SEL.fighter];
    fighter->px = fighter->py = fighter->pz = 0.0f;
    fighter->rx = fighter->ry = fighter->rz = 0.0f;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_astaroth_scene,
                       g_opening_astaroth_scene_task_name);
    w = (SceneWork *)(task + 1);
    task->wait = SC_OPENING_SCENE_FRAMES;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(SC_FADE_NONE, 0);
    wind_clear();
}
