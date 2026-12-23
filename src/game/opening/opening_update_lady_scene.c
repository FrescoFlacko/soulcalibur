/* @unit 8c0ceac0-8c0ced60 -round=zero -speed */
#include "game/opening_scene.h"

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

void opening_update_lady_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    int sel = w->sel;
    int frame = s->slot[w->sel].frame;
    Fighter *p = &g_fighters[w->fighter];
    Task *n;
    SceneCam *cam;
    char *q;
    Vec4 v;

    if (frame == 0) {
        cam = &s->cam[1];
        q = cam->image_data;
        palette_load(q + 20, 256, 16, 0x18000);
        cam = &s->cam[3];
        q = cam->image_data;
        palette_load(q + 20, 272, 16, 0x18000);
        cam = &s->cam[4];
        q = cam->image_data;
        palette_load(q + 20, 288, 16, 0x18000);
        v = g_opening_lady_wind;
        wind_init_from_vector(&v);
        g_task_current = s->scene_task;
        n = task_create(0, 1, opening_slide_leaf_picture_task, g_opening_leaf_picture_task_name);
        n->wait = 555;
        n->state = 1;
        n->param = s->cur;
        TASK_FRAMES(n) = 0;
        g_task_current = t;
        n = task_create(0, 1, demo_light_curtain_update, g_opening_lady_light_curtain_task_name);
        n->param = s->cur;
        TASK_FRAMES(n) = 0;
        task_create(0, 1, opening_spawn_grass_task, g_opening_grass_spawner_task_name);
    }
    if (frame == 250) {
        v = g_opening_lady_petal_area;
        stage_petals_create_in_area(s->tex[3], 17, 0, 6, &v, g_opening_lady_petal_spawn_triangle);
    }
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    wind_update_steady();
    p->wind = g_wind_vector;
    camera_play_track(p, (float)frame + 1.0f);
    t->frames++;
    if (frame > 3) {
        if (w->fighter == 0)
            opening_pose_fighter_1p(sel, frame + 1, 0);
        else
            opening_pose_fighter_2p(sel, frame + 1, 0);
        p->active = 1;
    } else {
        p->active = 0;
    }
    s->slot[sel].frame++;
}
