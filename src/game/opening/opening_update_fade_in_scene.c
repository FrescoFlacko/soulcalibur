/* @unit 8c0cd1e0-8c0cd480 -round=zero -speed */
#include "game/opening_scene.h"

typedef struct {
    char pad_000[0x16C];
    int fighter_alpha[2];
    char pad_174[0x17C - 0x174];
    int face_detail;
} GameState;

extern GameState g_system;
extern Vec4 g_wind_vector;
extern int g_opening_fade_in_motions[];
extern char g_opening_default_scene_task_name[], g_opening_tracking_camera_task_name[];
extern void wind_update_steady(void);
extern void camera_set_opening_tracks(int a, int b);
extern void opening_tracking_camera_init(void);
extern void opening_update_tracking_camera_task();
extern void opening_update_tracking_scene();

void opening_update_fade_in_scene(void)
{
    Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    Fighter *p = &g_fighters[0];
    SceneState *s = &g_opening_state;
    int frame = s->slot[w->sel].frame;
    int sel = w->sel;
    int n;
    int m;

    p->px = p->py = p->pz = 0.0f;
    p->rx = p->ry = p->rz = 0.0f;
    wind_update_steady();
    if (0)                          /* compiled out, but it still reserves FR15 */
        math_mtx_rot_zyx(0, frame, 0.0f, 0.0f);
    p->wind = g_wind_vector;
    if (frame == 0)
        g_system.face_detail = 1;
    if (0)                          /* compiled out: shifts the scratch registers */
        debug_print_stub(0);
    n = p->character;
    p->character = 1;
    camera_play_track(p, (float)(s->camera_frame + -180));
    p->character = n;
    if (w->sel != s->cur)
        task_destroy(t, 1);
    if (frame > 0) {
        p->active = 1;
        opening_pose_fighter(p, g_opening_fade_in_motions[p->character], 14, frame + 1, 1);
        m = frame * 4;
        if (m > 255)
            m = 255;
        g_system.fighter_alpha[p->side] = m;
    } else {
        p->active = 0;
        g_system.fighter_alpha[p->side] = 0;
    }
    s->slot[sel].frame++;
}

void opening_init_tracking_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *t;
    SceneWork *w;
    Fighter *p;

    camera_set_opening_tracks(s->camera_track_data, s->camera_track_data_2);
    opening_tracking_camera_init();
    t = task_create(0, 1, opening_update_tracking_camera_task, g_opening_tracking_camera_task_name);
    t->wait = 355;
    t->state = 2;
    t->param = s->cur;
    t = task_create(0, 1, opening_update_tracking_scene, g_opening_default_scene_task_name);
    w = (SceneWork *)(t + 1);
    t->wait = 355;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    p->px = 0.0f;
    p->py = 0.0f;
    p->pz = 0.0f;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    wind_clear();
}
