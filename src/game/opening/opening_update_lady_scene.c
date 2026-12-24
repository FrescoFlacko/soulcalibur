/* @unit 8c0ceac0-8c0ced60 -round=zero -speed */
/* Opening: runs the lady's scene, frame by frame: camera, poses and what appears around them. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

extern void wind_init_from_vector(Vec4 *v);
extern void stage_petals_create_in_area(int tex, int a, int b, int c, Vec4 *v, void *d);
extern void wind_update_steady(void);
extern void opening_slide_leaf_picture_task();
extern void demo_light_curtain_update();
extern void opening_spawn_grass_task();
extern Vec4 g_opening_lady_wind;
extern Vec4 g_opening_lady_petal_area;
extern Vec4 g_wind_vector;
extern char g_opening_leaf_picture_task_name[];
extern char g_opening_lady_light_curtain_task_name[];
extern char g_opening_grass_spawner_task_name[];
extern char g_opening_lady_petal_spawn_triangle[];

/* Runs the lady's scene, with a picture of leaves that slides past, a curtain of light and grass; petals fall from
 * frame 250. */
void opening_update_lady_scene(void)
{
    SceneState *state = &g_opening_state;
    Task *task = g_task_current;
    SceneWork *work = g_task_current_work;
    int sel = work->sel;
    int frame = state->slot[work->sel].frame;
    Fighter *fighter = &g_fighters[work->fighter];
    Task *child;
    SceneCam *cam;
    char *image;
    Vec4 v;

    if (frame == 0) {
        cam = &state->cam[1];
        image = cam->image_data;
        palette_load(image + 20, 256, 16, SC_PALETTE_OPAQUE);
        cam = &state->cam[3];
        image = cam->image_data;
        palette_load(image + 20, 272, 16, SC_PALETTE_OPAQUE);
        cam = &state->cam[4];
        image = cam->image_data;
        palette_load(image + 20, 288, 16, SC_PALETTE_OPAQUE);
        v = g_opening_lady_wind;
        wind_init_from_vector(&v);
        /* The leaves live longer than the scene, so they belong to its parent. */
        g_task_current = state->scene_task;
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_slide_leaf_picture_task,
                            g_opening_leaf_picture_task_name);
        child->wait = 555;
        child->state = SC_TASK_WAITS;
        child->param = state->cur;
        TASK_FRAMES(child) = 0;
        g_task_current = task;
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, demo_light_curtain_update,
                            g_opening_lady_light_curtain_task_name);
        child->param = state->cur;
        TASK_FRAMES(child) = 0;
        task_create(SC_TASK_KIND_NO_DRAW, 1, opening_spawn_grass_task,
                    g_opening_grass_spawner_task_name);
    }
    if (frame == 250) {
        v = g_opening_lady_petal_area;
        stage_petals_create_in_area(state->tex[3], 17, 0, 6, &v,
                                    g_opening_lady_petal_spawn_triangle);
    }
    /* The movie went on to another scene, or was stopped. */
    if (task->param != state->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (state->stop_requested) {
        state->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    wind_update_steady();
    fighter->wind = g_wind_vector;
    camera_play_track(fighter, (float)frame + 1.0f);
    task->frames++;
    if (frame > 3) {
        if (work->fighter == 0)
            opening_pose_fighter_1p(sel, frame + 1, 0);
        else
            opening_pose_fighter_2p(sel, frame + 1, 0);
        fighter->active = 1;
    } else {
        fighter->active = 0;
    }
    state->slot[sel].frame++;
}
