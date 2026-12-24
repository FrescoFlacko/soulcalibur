/* @unit 8c0cfd00-8c0d02c0 -round=zero -speed */
/* Opening: the scene in which faces slide over the screen. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

#define FIRST_SHOT_END 92
#define SECOND_SHOT 231
#define SECOND_SHOT_END 321
#define SIDE_FACES_FRAMES 139 /* three faces that slide sideways */
#define TALL_FACES_FRAMES 136 /* three faces that slide up and down */
#define SIDE_SPEED 44.2857135f
#define TALL_SPEED 24.4444445f
#define SCENE_WAIT 456

extern void opening_update_faces_scene();
extern char g_opening_faces_scene_task_name[];
extern int opening_faces_camera_init(void);
void opening_init_faces_scene(void)
{
    Task *task;
    SceneWork *w;
    Fighter *fighter;
    SceneState *s = &g_opening_state;
    opening_faces_camera_init();
    fighter = &g_fighters[SEL.fighter];
    fighter->px = 0.0f;
    fighter->py = 0.0f;
    fighter->pz = 0.0f;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_faces_scene,
                       g_opening_faces_scene_task_name);
    w = (SceneWork *)(task + 1);
    task->wait = SCENE_WAIT;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(SC_FADE_NONE, 0);
    wind_clear();
}
typedef struct {
    int id;
    float x, y;
    float dx;
    float dy;
} PanelWork;
extern char g_opening_faces_camera_task_name[], g_opening_face_first_task_name[],
    g_opening_face_second_task_name[], g_opening_face_third_task_name[],
    g_opening_face_fourth_task_name[], g_opening_face_fifth_task_name[];
extern void opening_update_faces_camera_task();
extern void opening_slide_wide_face_task();
extern void opening_slide_tall_face_task();
extern void wind_init_from_vector();

/* Runs the scene with the faces: a model, three wide pictures that slide in from the sides, another model, and
 * three tall pictures that come from above and below. Frames are counted from the start of the scene. */
void opening_update_faces_scene(void)
{
    PanelWork *panel;
    SceneCam *cam;
    unsigned int i;
    SceneModel *model;
    SceneWork *work;
    Fighter *fighter;
    Task *task;
    int mode;
    int step;
    int u, y;
    Mtx *matrix;
    int time;
    char *image;
    SceneCamera *view;
    int sel;
    Task *child;
    SceneState *state;
    int frame;
    float track_frame;
    state = &g_opening_state;
    task = g_task_current;
    work = g_task_current_work;
    frame = state->slot[work->sel].frame;
    sel = work->sel;
    fighter = &g_fighters[work->fighter];
    if (0)
        wind_init_from_vector(work); /* SHC regalloc barrier */
    if (frame == 0) {
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_faces_camera_task,
                            g_opening_faces_camera_task_name);
        child->param = state->cur;
        cam = &state->cam[0];
        image = cam->image_data;
        palette_load(image + 20, 256, 256, SC_PALETTE_OPAQUE);
    }
    if (frame == 0)
        camera_start_track(77);
    if (0)
        fighter->px = 1.0f; /* SHC regalloc barrier */
    track_frame = frame;
    if (frame <= 3)
        camera_play_track(fighter, track_frame + 1.0f);
    /* The first model. */
    if (frame > 3 && frame <= FIRST_SHOT_END) {
        fighter->character = SC_CHAR_MITSURUGI;
        camera_play_track(fighter, track_frame + 2.0f);
        view = &g_render_state;
        model = state->model[0];
        matrix = model->mtx;
        if (0)
            state->stop_requested = 0; /* SHC regalloc barrier */
        for (i = 0; i < state->nmtx[0]; i++, matrix++) {
            math_mtx_rot_zyx(matrix, 0.0f, 0.0f, 0.0f);
            if (0)
                debug_print_stub(0, 1); /* SHC regalloc barrier */
            matrix->m32 = 0.0f;
            matrix->m31 = 0.0f;
            matrix->m30 = 0.0f;
            matrix->m23 = 1.0f;
            matrix->m13 = 1.0f;
            matrix->m03 = 1.0f;
            matrix->m33 = 1.0f;
        }
        model_draw_shape(model, &view->view[1]);
    }
    /* Wide faces. */
    if (0)
        work->mode = 0; /* SHC regalloc barrier */
    if (frame == FIRST_SHOT_END + 1) {
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_slide_wide_face_task,
                            g_opening_face_first_task_name);
        panel = (PanelWork *)(child + 1);
        child->wait = SIDE_FACES_FRAMES;
        child->state = SC_TASK_RUNS_FOR_TIME;
        child->param = state->cur;
        TASK_FRAMES(child) = 0;
        panel->id = 0;
        panel->x = SC_SCREEN_WIDTH_F;
        panel->y = 25.0f;
        panel->dx = -SIDE_SPEED;
        panel->dy = 0.0f;
        if (0)
            wind_init_from_vector(work); /* SHC regalloc barrier */
        if (0)
            wind_init_from_vector(work); /* SHC regalloc barrier */
        if (0)
            wind_init_from_vector(work); /* SHC regalloc barrier */
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_slide_wide_face_task,
                            g_opening_face_second_task_name);
        panel = (PanelWork *)(child + 1);
        child->wait = SIDE_FACES_FRAMES;
        child->state = SC_TASK_RUNS_FOR_TIME;
        child->param = state->cur;
        TASK_FRAMES(child) = 0;
        panel->id = 1;
        panel->x = -600.0f;
        panel->y = 170.0f;
        panel->dx = SIDE_SPEED;
        panel->dy = 0.0f;
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_slide_wide_face_task,
                            g_opening_face_third_task_name);
        panel = (PanelWork *)(child + 1);
        child->wait = SIDE_FACES_FRAMES;
        child->state = SC_TASK_RUNS_FOR_TIME;
        child->param = state->cur;
        TASK_FRAMES(child) = 0;
        panel->id = 2;
        panel->x = SC_SCREEN_WIDTH_F;
        panel->y = 315.0f;
        panel->dx = -SIDE_SPEED;
        panel->dy = 0.0f;
    }
    /* The second model. */
    if (frame == SECOND_SHOT) {
        camera_start_track(78);
        camera_play_track(fighter, (float)(frame - SECOND_SHOT) + 1.0f);
    }
    if (frame >= SECOND_SHOT + 1 && frame <= SECOND_SHOT_END) {
        camera_play_track(fighter, (float)(frame - (SECOND_SHOT + 1)) + 1.0f);
        view = &g_render_state;
        model = state->model[1];
        matrix = model->mtx;
        for (i = 0; i < state->nmtx[1]; i++, matrix++) {
            math_mtx_rot_zyx(matrix, 0.0f, 0.0f, 0.0f);
            matrix->m32 = 0.0f;
            matrix->m31 = 0.0f;
            if (0)
                i++; /* SHC regalloc barrier */
            matrix->m30 = 0.0f;
            matrix->m23 = 1.0f;
            matrix->m13 = 1.0f;
            matrix->m03 = 1.0f;
            matrix->m33 = 1.0f;
        }
        model_draw_shape(model, &view->view[1]);
    }
    /* Tall faces. */
    if (frame == SECOND_SHOT_END + 1) {
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_slide_tall_face_task,
                            g_opening_face_third_task_name);
        panel = (PanelWork *)(child + 1);
        child->wait = TALL_FACES_FRAMES;
        child->state = SC_TASK_RUNS_FOR_TIME;
        child->param = state->cur;
        TASK_FRAMES(child) = 0;
        panel->id = 3;
        panel->x = 40.0f;
        panel->y = SC_SCREEN_HEIGHT_F;
        panel->dx = 0.0f;
        panel->dy = -TALL_SPEED;
        if (0)
            debug_print_stub(0, 1, 2, 3, 4, 5, 6); /* SHC regalloc barrier */
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_slide_tall_face_task,
                            g_opening_face_fourth_task_name);
        panel = (PanelWork *)(child + 1);
        child->wait = TALL_FACES_FRAMES;
        child->state = SC_TASK_RUNS_FOR_TIME;
        child->param = state->cur;
        TASK_FRAMES(child) = 0;
        panel->id = 4;
        panel->x = 230.0f;
        panel->y = -400.0f;
        panel->dx = 0.0f;
        panel->dy = TALL_SPEED;
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_slide_tall_face_task,
                            g_opening_face_fifth_task_name);
        panel = (PanelWork *)(child + 1);
        child->wait = TALL_FACES_FRAMES;
        child->state = SC_TASK_RUNS_FOR_TIME;
        child->param = state->cur;
        TASK_FRAMES(child) = 0;
        panel->id = 5;
        panel->x = 420.0f;
        panel->y = SC_SCREEN_HEIGHT_F;
        panel->dx = 0.0f;
        panel->dy = -TALL_SPEED;
    }
    if (0)
        wind_init_from_vector(state); /* SHC regalloc barrier */
    /* The movie went on to another scene, or was stopped. */
    if (0)
        matrix = 0; /* SHC regalloc barrier */
    if (task->param != state->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (state->stop_requested) {
        state->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    task->frames++;
    state->slot[sel].frame++;
}
