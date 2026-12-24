/* @unit 8c0cdfc0-8c0ce140 -round=zero -speed */
/* Opening: runs Xianghua's scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern int g_system_face_detail;
extern char g_opening_xianghua_scene_cut_msg[];
extern void opening_update_flip_tiles(SceneState *s);

void opening_update_xianghua_scene(void)
{
    register SceneState *scene = &g_opening_state;
    register Task *task = g_task_current;
    SceneWork *w = g_task_current_work;
    int time = task->frames;
    int frame = scene->slot[w->sel].frame;
    int sel = w->sel;
    register Fighter *fighter = &g_fighters[w->fighter];

    if (frame == 0)
        g_system_face_detail = 1;
    opening_update_flip_tiles(scene);
    if (task->param != scene->cur) {
        debug_print_stub(g_opening_xianghua_scene_cut_msg);
        task_destroy(task, SC_TASK_END_TREE);
    }
    if (scene->stop_requested) {
        scene->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    camera_play_track(fighter, frame);
    task->frames++;
    if ((unsigned int)task->frames > 1) {
        fighter->active = 1;
        opening_pose_fighter(fighter, 13, 6, frame + 1, 1);
    } else {
        fighter->active = 0;
    }
    scene->slot[sel].frame++;
    if (frame == 350)
        fade_start(SC_FADE_TO_BLACK, 5);
}
