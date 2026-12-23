/* @unit 8c0d4660-8c0d4860 -round=zero -speed */
#include "game/opening_scene.h"

extern int g_system_face_detail;
extern Vec4 g_wind_vector;
extern char g_opening_maxi_background_task_name[];
extern void opening_draw_maxi_background_task();
extern void wind_init_rotating_strongest(void);
extern void wind_update_turning(void);

void opening_update_maxi_scene(void)
{
    register SceneState *s = &g_opening_state;
    register Task *t = g_task_current;
    register SceneWork *w = g_task_current_work;
    int frame = s->slot[w->sel].frame;
    char *q;
    Task *n;
    int time = t->frames;
    register Fighter *p = &g_fighters[w->fighter];
    int sel = w->sel;
    register CameraState *c;
    SceneCam *cam;
    int step = w->step;

    if (frame == 0) {
        c = &g_camera_state;
        c->mode = 22;
        c->distance = 3.2f;
        c->pitch = 0.25f;
        c->yaw = 0.0f;
        c->roll = 0.0f;
        c->target_x = 0.0f;
        c->target_y = 0.0f;
        c->target_z = 0.0f;
        cam = &s->cam[0];
        q = cam->image_data;
        palette_load(q + 20, 256, 256, 0x18000);
        n = task_create(0, 1, opening_draw_maxi_background_task, g_opening_maxi_background_task_name);
        n->frames = 0;
        g_system_face_detail = 1;
        wind_init_rotating_strongest();
    }
    wind_update_turning();
    p->wind = g_wind_vector;
    p->ground_height = -20.0f;
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    t->frames++;
    if (frame < 350 && frame > 0) {
        p->active = 1;
        opening_pose_fighter(p, 20, 14, frame, 0);
    } else {
        p->active = 0;
    }
    s->slot[sel].frame++;
    if (frame == 343)
        fade_start(6, 12);
}
