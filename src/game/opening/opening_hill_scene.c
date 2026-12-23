/* @unit 8c0ced60-8c0cf120 -round=zero -speed */
#include "game/opening_scene.h"

typedef struct {
    short unk_00;
    short key0_saturation;
    char pad_04[0x2E - 0x04];
    short key5_level;
} StageLightKeys;

extern Vec4 g_wind_vector;
extern char g_opening_hill_scene_task_name[], g_opening_cervantes_background_task_name[];
extern StageLightKeys g_opening_hill_light;
extern char g_stage_light_sets[];

typedef struct {
    int fighter;
    int unk_04;
    int sel;
    int unk_0C;
    int depth;
} CloseUpWork;

extern void opening_spawn_hill_background_task();
extern void wind_init_random_gusts(void);
extern void wind_update_gusting(void);
extern void stage_light_set(StageLightKeys *d);
extern void stage_light_update(void *p);
void opening_update_hill_scene(void);
void opening_update_hill_light(int n);

void opening_init_hill_scene(void)
{
    Task *t;
    SceneWork *w;
    Fighter *p;
    SceneState *s = &g_opening_state;

    p = &g_fighters[SEL.fighter];
    p->px = p->py = p->pz = 0.0f;
    p->rx = p->ry = p->rz = 0.0f;
    t = task_create(0, 1, opening_update_hill_scene, g_opening_hill_scene_task_name);
    w = (SceneWork *)(t + 1);
    t->wait = 399;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(0, 0);
    wind_clear();
    wind_init_random_gusts();
}

void opening_update_hill_light(int n)
{
    StageLightKeys *d;
    unsigned int x;

    n = n > 199 ? 199 : n;
    d = &g_opening_hill_light;
    d->key0_saturation += 11;
    d->key5_level = ((unsigned int)n * 4096 + 50) / 100;
    stage_light_set(d);
    stage_light_update(g_stage_light_sets);
}

void opening_update_hill_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *t = g_task_current;
    CloseUpWork *w = (CloseUpWork *)g_task_current_work;
    int sel = w->sel;
    int frame = s->slot[w->sel].frame;
    Fighter *p = &g_fighters[w->fighter];
    Task *n;
    StageLightKeys *d;
    int n1;

    if (frame == 0) {
        n = task_create(0, 1, opening_spawn_hill_background_task, g_opening_cervantes_background_task_name);
        n->param = s->cur;
        n->frames = 0;
        g_camera_state.mode = 23;
        g_camera_state.target_x = 0.0f;
        g_camera_state.target_y = 1.2f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.distance = 2.4f;
        d = &g_opening_hill_light;
        d->key0_saturation = 1992;
    }
    if (frame >= 0 && frame <= 88)
        g_camera_state.distance -= 0.001f;
    if (frame == 89) {
        fade_start(0, 0);
        g_camera_state.target_x = 0.0f;
        g_camera_state.target_y = 1.7f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.distance = 0.6f;
        w->depth = 0;
    }
    if (frame >= 89 && frame <= 254) {
        n1 = w->depth;
        g_camera_state.pitch += 0.0002f;
        g_camera_state.distance -= 0.002f;
        opening_update_hill_light(n1);
        w->depth += 3;
        if (frame == 220)
            fade_start(6, 41);
    }
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    wind_update_gusting();
    p->wind = g_wind_vector;
    t->frames++;
    if (frame > 0) {
        if (w->fighter == 0)
            opening_pose_fighter_1p(sel, frame, 0);
        else
            opening_pose_fighter_2p(sel, frame, 0);
        p->active = 1;
    } else {
        p->active = 0;
    }
    s->slot[sel].frame++;
}
