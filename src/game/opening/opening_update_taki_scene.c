/* @unit 8c0d41c0-8c0d4540 -round=zero -speed */
#include "game/opening_scene.h"

typedef struct {
    char pad_000[0x16C];
    int fighter_alpha[2];
} SystemState;

extern SystemState g_system;
extern Vec4 g_wind_vector;
extern Vec4 g_opening_taki_wind;
extern char g_opening_taki_background_task_name[];
extern Vec4 g_opening_taki_petal_area;
extern char g_opening_taki_petal_spawn_triangle[];
extern void opening_draw_taki_background_task();
extern void wind_init_from_vector(Vec4 *v);
extern void stage_petals_create_in_area(int tex, int a, int b, int c, Vec4 *v, void *d);
extern void wind_update_steady(void);
extern int opening_setup_human_step(int fighter);

void opening_update_taki_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    int frame = s->slot[w->sel].frame;
    int sel = w->sel;
    Fighter *p = &g_fighters[w->fighter];
    Fighter *o = p->opponent;
    Task *n;
    int time = t->frames;
    SceneCam *cam;
    char *q;
    Vec4 color;
    int step = w->step;

    if (frame == 0) {
        camera_start_track(16);
        cam = &s->cam[0];
        q = cam->image_data;
        palette_load(q + 20, 256, 256, 0x18000);
        cam = &s->cam[4];
        q = cam->image_data;
        palette_load(q + 20, 496, 16, 0x18000);
        color = g_opening_taki_wind;
        wind_init_from_vector(&color);
        n = task_create(0, 1, opening_draw_taki_background_task, g_opening_taki_background_task_name);
        n->wait = 352;
        n->state = 2;
        n->param = 0;
        n->frames = 0;
    }
    if (frame == 10) {
        color = g_opening_taki_petal_area;
        stage_petals_create_in_area(s->tex[4], 31, 0, 4, &color, g_opening_taki_petal_spawn_triangle);
    }
    wind_update_steady();
    p->wind = g_wind_vector;
    if (frame >= 4 && w->step == 0) {
        s->setup_current_slot = 1;
        if (opening_setup_human_step(o->side) == 0) {
            s->setup_current_slot = 0;
            w->step = 1;
            o->px = 0.0f;
            o->py = 0.0f;
            o->pz = 0.0f;
            o->rx = 0.0f;
            o->ry = 0.0f;
            o->rz = 0.0f;
        }
    }
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    t->frames++;
    if (frame > 30 && frame < 300) {
        o->active = 1;
        g_system.fighter_alpha[o->side] = 128;
        opening_pose_fighter(o, 95, 6, frame + 1, 0);
    } else {
        o->active = 0;
        g_system.fighter_alpha[o->side] = 255;
        s->side_in_use[o->side].in_use = 0;
        s->weapon_in_use[o->side].in_use = 0;
    }
    if (frame == 300) {
        s->side_in_use[o->side].in_use = 0;
        s->weapon_in_use[o->side].in_use = 0;
        o->active = 0;
    }
    s->motion_1p_stopped = 0;
    if (frame > 4) {
        p->active = 1;
        opening_pose_fighter(p, 21, 6, frame + 1, 0);
    }
    camera_play_track(p, TASK_FRAMES(t));
    s->slot[sel].frame++;
    if (frame == 345)
        fade_start(6, 10);
}
