/* @unit 8c0d4660-8c0d4860 -round=zero -speed */
/* Opening: runs Maxi's scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern int g_system_face_detail;
extern Vec4 g_wind_vector;
extern char g_opening_maxi_background_task_name[];
extern void opening_draw_maxi_background_task();
extern void wind_init_rotating_strongest(void);
extern void wind_update_turning(void);

void opening_update_maxi_scene(void)
{
    register SceneState *scene = &g_opening_state;
    register Task *task = g_task_current;
    register SceneWork *w = g_task_current_work;
    int frame = scene->slot[w->sel].frame;
    char *image;
    Task *new_task;
    int time = task->frames;
    register Fighter *fighter = &g_fighters[w->fighter];
    int sel = w->sel;
    register CameraState *camera;
    SceneCam *cam;
    int step = w->step;

    if (frame == 0) {
        camera = &g_camera_state;
        camera->mode = 22;
        camera->distance = 3.2f;
        camera->pitch = 0.25f;
        camera->yaw = 0.0f;
        camera->roll = 0.0f;
        camera->target_x = 0.0f;
        camera->target_y = 0.0f;
        camera->target_z = 0.0f;
        cam = &scene->cam[0];
        image = cam->image_data;
        palette_load(image + 20, 256, 256, SC_PALETTE_OPAQUE);
        new_task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_draw_maxi_background_task,
                               g_opening_maxi_background_task_name);
        new_task->frames = 0;
        g_system_face_detail = 1;
        wind_init_rotating_strongest();
    }
    wind_update_turning();
    fighter->wind = g_wind_vector;
    fighter->ground_height = -20.0f;
    if (task->param != scene->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (scene->stop_requested) {
        scene->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    task->frames++;
    if (frame < 350 && frame > 0) {
        fighter->active = 1;
        opening_pose_fighter(fighter, 20, 14, frame, 0);
    } else {
        fighter->active = 0;
    }
    scene->slot[sel].frame++;
    if (frame == 343)
        fade_start(SC_FADE_TO_BLACK, 12);
}
