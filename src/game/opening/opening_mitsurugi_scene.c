/* @unit 8c0cd480-8c0cd9a0 -round=zero -speed */
#include "game/opening_scene.h"

typedef struct {
    short key0_hue;
    short key0_saturation;
    short key0_value;
    short pad[17];
    short key5_hue;
    short key5_saturation;
    short key5_value;
    short key5_level;
} StageLightKeys;

extern StageLightKeys g_opening_mitsurugi_light;
extern char g_stage_light_sets[], g_opening_mitsurugi_scene_task_name[];
extern void stage_light_set(StageLightKeys *d);
extern void stage_light_update(void *p);
extern void opening_mitsurugi_camera_init(void);
extern int rand_lfsr(void);
extern int rand(void);
extern Vec4 g_wind_vector;
extern Vec4 g_opening_mitsurugi_wind, g_opening_mitsurugi_petal_area;
extern char g_opening_mitsurugi_background_task_name[], g_opening_mitsurugi_petal_spawn_triangle[];
extern float g_system_scene_brightness;
extern void opening_draw_mitsurugi_background_task();
extern void wind_init_from_vector(Vec4 *v);
extern void wind_update_steady(void);
extern void stage_petals_create_in_area(int tex, int a, int b, int c, Vec4 *v, void *d);
extern void opening_update_mitsurugi_scene();

typedef struct {
    char a[64];
    char b[64];
} PetalWork;

typedef struct {
    int fighter;
    int unk_04;
    int sel;
    int unk_0C;
    int depth;
} CloseUpWork;

void opening_update_tracking_scene(void)
{
    register SceneState *s = &g_opening_state;
    Task *t = g_task_current;
    SceneWork *w = g_task_current_work;
    register int sel = w->sel;
    register int frame = s->slot[w->sel].frame;

    if (t->param != s->cur) {
        task_destroy(t, 0);
    }
    if (w->fighter == 0) {
        opening_pose_fighter_1p(sel, frame, 0);
    } else {
        opening_pose_fighter_2p(sel, frame, 0);
    }
    s->slot[sel].frame++;
}

void opening_reset_mitsurugi_light(void)
{
    g_opening_mitsurugi_light.key0_hue = 3801;
    g_opening_mitsurugi_light.key0_saturation = 2390;
    g_opening_mitsurugi_light.key0_value = 1;
    g_opening_mitsurugi_light.key5_hue = 100;
    g_opening_mitsurugi_light.key5_saturation = 123;
    g_opening_mitsurugi_light.key5_value = 3932;
    g_opening_mitsurugi_light.key5_level = 0;
}

void opening_update_mitsurugi_light(int n)
{
    StageLightKeys *d;

    if (n > 159)
        n = 159;
    d = &g_opening_mitsurugi_light;
    d->key0_saturation += 11;
    d->key5_level = ((unsigned int)n * 4096 + 50) / 100;
    stage_light_set(d);
    stage_light_update(g_stage_light_sets);
}

void opening_init_mitsurugi_scene(void)
{
    Task *t;
    SceneWork *w;
    Fighter *p;
    SceneState *s = &g_opening_state;

    opening_mitsurugi_camera_init();
    p = &g_fighters[SEL.fighter];
    p->px = p->py = p->pz = 0.0f;
    p->rx = p->ry = p->rz = 0.0f;
    t = task_create(0, 1, opening_update_mitsurugi_scene, g_opening_mitsurugi_scene_task_name);
    w = (SceneWork *)(t + 1);
    t->wait = 355;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    S32(w, 0x10) = 0;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(0, 0);
    opening_reset_mitsurugi_light();
    wind_clear();
}

void opening_update_mitsurugi_scene(void)
{
    SceneState *s;
    Task *t;
    CloseUpWork *w;
    int frame;
    Fighter *p;
    int i;
    int sel;
    SceneCam *cam;
    char *q;
    Task *n;
    Task *k;
    int u;
    int y;
    PetalWork *pw;
    Vec4 v;

    s = &g_opening_state;
    t = g_task_current;
    w = (CloseUpWork *)g_task_current_work;
    frame = s->slot[w->sel].frame;
    p = &g_fighters[w->fighter];
    sel = w->sel;
    if (frame == 0) {
        cam = &s->cam[3];
        q = cam->image_data;
        palette_load(q + 20, 256, 16, 0x18000);
        if (0) /* SHC regalloc barrier */
            debug_print_stub(0, t);
        while (0) ; /* SHC regalloc barrier */
        n = task_create(0, 1, opening_draw_mitsurugi_background_task, g_opening_mitsurugi_background_task_name);
        if (0) /* SHC regalloc barrier */
            n++;
        if (0) { /* SHC regalloc barrier */
            u = g_stage_light_sets[0];
            y = g_stage_light_sets[1];
        }
        k = n;
        pw = (PetalWork *)(n + 1);
        k->wait = 353;
        k->state = 2;
        i = 0;
        if (0) { /* SHC regalloc barrier */
            debug_print_stub(0, u, y);
            debug_print_stub(0, u, y);
            debug_print_stub(0, u, y);
            k->state = 0;
        }
        for (; i < 64; i++) {
            pw->a[i] = rand_lfsr() % 3;
            pw->b[i] = rand() & 3;
        }
        n->param = s->cur;
        n->frames = 0;
        if (0) /* SHC regalloc barrier */
            n++;
        v = g_opening_mitsurugi_wind;
        wind_init_from_vector(&v);
    }
    if (frame == 250) {
        v = g_opening_mitsurugi_petal_area;
        stage_petals_create_in_area(s->tex[3], 16, 0, 100, &v, g_opening_mitsurugi_petal_spawn_triangle);
    }
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (0) /* SHC regalloc barrier */
        debug_print_stub(0, frame);
    model_set_weapon_color(p->side, 0.0f, 0.0f, 0.0f);
    camera_play_track(p, frame);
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
    wind_update_steady();
    p->wind = g_wind_vector;
    g_system_scene_brightness = 1.0f;
    if (frame > 280) {
        opening_update_mitsurugi_light(w->depth);
        w->depth += 3;
    }
    if (frame == 350)
        fade_start(6, 5);
}
