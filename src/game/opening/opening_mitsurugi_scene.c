/* @unit 8c0cd480-8c0cd9a0 -round=zero -speed */
/* Opening: Mitsurugi's scene with its light, and the scene in which the camera follows the
   fighter. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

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
    register SceneState *scene = &g_opening_state;
    Task *task = g_task_current;
    SceneWork *w = g_task_current_work;
    register int sel = w->sel;
    register int frame = scene->slot[w->sel].frame;

    if (task->param != scene->cur) {
        task_destroy(task, SC_TASK_END);
    }
    if (w->fighter == 0) {
        opening_pose_fighter_1p(sel, frame, 0);
    } else {
        opening_pose_fighter_2p(sel, frame, 0);
    }
    scene->slot[sel].frame++;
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

void opening_update_mitsurugi_light(int frame)
{
    StageLightKeys *keys;

    if (frame > 159)
        frame = 159;
    keys = &g_opening_mitsurugi_light;
    keys->key0_saturation += 11;
    keys->key5_level = ((unsigned int)frame * 4096 + 50) / 100;
    stage_light_set(keys);
    stage_light_update(g_stage_light_sets);
}

void opening_init_mitsurugi_scene(void)
{
    Task *task;
    SceneWork *w;
    Fighter *fighter;
    SceneState *s = &g_opening_state;

    opening_mitsurugi_camera_init();
    fighter = &g_fighters[SEL.fighter];
    fighter->px = fighter->py = fighter->pz = 0.0f;
    fighter->rx = fighter->ry = fighter->rz = 0.0f;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_mitsurugi_scene,
                       g_opening_mitsurugi_scene_task_name);
    w = (SceneWork *)(task + 1);
    task->wait = SC_OPENING_SCENE_FRAMES;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    S32(w, 0x10) = 0;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(SC_FADE_NONE, 0);
    opening_reset_mitsurugi_light();
    wind_clear();
}

/* Runs Mitsurugi's scene: he moves before rows of letters in random colours; cherry petals start to fall at frame
 * 250, and the light goes down from frame 280. */
void opening_update_mitsurugi_scene(void)
{
    SceneState *state;
    Task *task;
    CloseUpWork *work;
    int frame;
    Fighter *fighter;
    int i;
    int sel;
    SceneCam *cam;
    char *image;
    Task *child;
    Task *k;
    int u;
    int y;
    PetalWork *letters;
    Vec4 v;

    state = &g_opening_state;
    task = g_task_current;
    work = (CloseUpWork *)g_task_current_work;
    frame = state->slot[work->sel].frame;
    fighter = &g_fighters[work->fighter];
    sel = work->sel;
    if (frame == 0) {
        cam = &state->cam[3];
        image = cam->image_data;
        palette_load(image + 20, 256, 16, SC_PALETTE_OPAQUE);
        if (0) /* SHC regalloc barrier */
            debug_print_stub(0, task);
        while (0)
            ; /* SHC regalloc barrier */
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_draw_mitsurugi_background_task,
                            g_opening_mitsurugi_background_task_name);
        if (0) /* SHC regalloc barrier */
            child++;
        if (0) { /* SHC regalloc barrier */
            u = g_stage_light_sets[0];
            y = g_stage_light_sets[1];
        }
        k = child;
        /* A random letter and colour for each place. */
        letters = (PetalWork *)(child + 1);
        k->wait = 353;
        k->state = SC_TASK_RUNS_FOR_TIME;
        i = 0;
        if (0) { /* SHC regalloc barrier */
            debug_print_stub(0, u, y);
            debug_print_stub(0, u, y);
            debug_print_stub(0, u, y);
            k->state = 0;
        }
        for (; i < 64; i++) {
            letters->a[i] = rand_lfsr() % 3;
            letters->b[i] = rand() & 3;
        }
        child->param = state->cur;
        child->frames = 0;
        if (0) /* SHC regalloc barrier */
            child++;
        v = g_opening_mitsurugi_wind;
        wind_init_from_vector(&v);
    }
    if (frame == 250) {
        v = g_opening_mitsurugi_petal_area;
        stage_petals_create_in_area(state->tex[3], 16, 0, 100, &v,
                                    g_opening_mitsurugi_petal_spawn_triangle);
    }
    /* The movie went on to another scene, or was stopped. */
    if (task->param != state->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (0) /* SHC regalloc barrier */
        debug_print_stub(0, frame);
    model_set_weapon_color(fighter->side, 0.0f, 0.0f, 0.0f);
    camera_play_track(fighter, frame);
    task->frames++;
    if (frame > 0) {
        if (work->fighter == 0)
            opening_pose_fighter_1p(sel, frame, 0);
        else
            opening_pose_fighter_2p(sel, frame, 0);
        fighter->active = 1;
    } else {
        fighter->active = 0;
    }
    state->slot[sel].frame++;
    wind_update_steady();
    fighter->wind = g_wind_vector;
    g_system_scene_brightness = 1.0f;
    if (frame > 280) {
        opening_update_mitsurugi_light(work->depth);
        work->depth += 3;
    }
    if (frame == 350)
        fade_start(SC_FADE_TO_BLACK, 5);
}
