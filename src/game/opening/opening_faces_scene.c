/* @unit 8c0cfd00-8c0d02c0 -round=zero -speed */
#include "game/opening_scene.h"
extern void opening_update_faces_scene();
extern char g_opening_faces_scene_task_name[];
extern int opening_faces_camera_init(void);
void opening_init_faces_scene(void)
{
    Task *t;
    SceneWork *w;
    Fighter *p;
    SceneState *s = &g_opening_state;
    opening_faces_camera_init();
    p = &g_fighters[SEL.fighter];
    p->px = 0.0f;
    p->py = 0.0f;
    p->pz = 0.0f;
    t = task_create(0, 1, opening_update_faces_scene, g_opening_faces_scene_task_name);
    w = (SceneWork *)(t + 1);
    t->wait = 456;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    fade_start(0, 0);
    wind_clear();
}
typedef struct {
    int id;
    float x, y;
    float dx;
    float dy;
} PanelWork;
extern char g_opening_faces_camera_task_name[], g_opening_face_first_task_name[], g_opening_face_second_task_name[], g_opening_face_third_task_name[], g_opening_face_fourth_task_name[], g_opening_face_fifth_task_name[];
extern void opening_update_faces_camera_task();
extern void opening_slide_wide_face_task();
extern void opening_slide_tall_face_task();
extern void wind_init_from_vector();
void opening_update_faces_scene(void)
{
    PanelWork *pw;
    SceneCam *cam;
    unsigned int i;
    SceneModel *model;
    SceneWork *w;
    Fighter *p;
    Task *t;
    int mode;
    int step;
    int u, y;
    Mtx *m;
    int time;
    char *q;
    SceneCamera *v;
    int sel;
    Task *n;
    SceneState *s;
    int frame;
    float f;
    s = &g_opening_state;
    t = g_task_current;
    w = g_task_current_work;
    frame = s->slot[w->sel].frame;
    sel = w->sel;
    p = &g_fighters[w->fighter];
    if (0) wind_init_from_vector(w); /* SHC regalloc barrier */
    if (frame == 0) {
        n = task_create(0, 1, opening_update_faces_camera_task, g_opening_faces_camera_task_name);
        n->param = s->cur;
        cam = &s->cam[0];
        q = cam->image_data;
        palette_load(q + 20, 256, 256, 0x18000);
    }
    if (frame == 0)
        camera_start_track(77);
    if (0) p->px = 1.0f; /* SHC regalloc barrier */
    f = frame;
    if (frame <= 3)
        camera_play_track(p, f + 1.0f);
    if (frame > 3 && frame <= 92) {
        p->character = 1;
        camera_play_track(p, f + 2.0f);
        v = &g_render_state;
        model = s->model[0];
        m = model->mtx;
        if (0) s->stop_requested = 0; /* SHC regalloc barrier */
        for (i = 0; i < s->nmtx[0]; i++, m++) {
            math_mtx_rot_zyx(m, 0.0f, 0.0f, 0.0f);
            if (0) debug_print_stub(0, 1); /* SHC regalloc barrier */
            m->m32 = 0.0f;
            m->m31 = 0.0f;
            m->m30 = 0.0f;
            m->m23 = 1.0f;
            m->m13 = 1.0f;
            m->m03 = 1.0f;
            m->m33 = 1.0f;
        }
        model_draw_shape(model, &v->view[1]);
    }
    if (0) w->mode = 0; /* SHC regalloc barrier */
    if (frame == 93) {
        n = task_create(0, 1, opening_slide_wide_face_task, g_opening_face_first_task_name);
        pw = (PanelWork *)(n + 1);
        n->wait = 139;
        n->state = 2;
        n->param = s->cur;
        TASK_FRAMES(n) = 0;
        pw->id = 0;
        pw->x = 640.0f;
        pw->y = 25.0f;
        pw->dx = -44.2857135f;
        pw->dy = 0.0f;
    if (0) wind_init_from_vector(w); /* SHC regalloc barrier */
    if (0) wind_init_from_vector(w); /* SHC regalloc barrier */
    if (0) wind_init_from_vector(w); /* SHC regalloc barrier */
        n = task_create(0, 1, opening_slide_wide_face_task, g_opening_face_second_task_name);
        pw = (PanelWork *)(n + 1);
        n->wait = 139;
        n->state = 2;
        n->param = s->cur;
        TASK_FRAMES(n) = 0;
        pw->id = 1;
        pw->x = -600.0f;
        pw->y = 170.0f;
        pw->dx = 44.2857135f;
        pw->dy = 0.0f;
        n = task_create(0, 1, opening_slide_wide_face_task, g_opening_face_third_task_name);
        pw = (PanelWork *)(n + 1);
        n->wait = 139;
        n->state = 2;
        n->param = s->cur;
        TASK_FRAMES(n) = 0;
        pw->id = 2;
        pw->x = 640.0f;
        pw->y = 315.0f;
        pw->dx = -44.2857135f;
        pw->dy = 0.0f;
    }
    if (frame == 231) {
        camera_start_track(78);
        camera_play_track(p, (float)(frame - 231) + 1.0f);
    }
    if (frame >= 232 && frame <= 321) {
        camera_play_track(p, (float)(frame - 232) + 1.0f);
        v = &g_render_state;
        model = s->model[1];
        m = model->mtx;
        for (i = 0; i < s->nmtx[1]; i++, m++) {
            math_mtx_rot_zyx(m, 0.0f, 0.0f, 0.0f);
            m->m32 = 0.0f;
            m->m31 = 0.0f;
            if (0) i++; /* SHC regalloc barrier */
            m->m30 = 0.0f;
            m->m23 = 1.0f;
            m->m13 = 1.0f;
            m->m03 = 1.0f;
            m->m33 = 1.0f;
        }
        model_draw_shape(model, &v->view[1]);
    }
    if (frame == 322) {
        n = task_create(0, 1, opening_slide_tall_face_task, g_opening_face_third_task_name);
        pw = (PanelWork *)(n + 1);
        n->wait = 136;
        n->state = 2;
        n->param = s->cur;
        TASK_FRAMES(n) = 0;
        pw->id = 3;
        pw->x = 40.0f;
        pw->y = 480.0f;
        pw->dx = 0.0f;
        pw->dy = -24.4444445f;
        if (0) debug_print_stub(0, 1, 2, 3, 4, 5, 6); /* SHC regalloc barrier */
        n = task_create(0, 1, opening_slide_tall_face_task, g_opening_face_fourth_task_name);
        pw = (PanelWork *)(n + 1);
        n->wait = 136;
        n->state = 2;
        n->param = s->cur;
        TASK_FRAMES(n) = 0;
        pw->id = 4;
        pw->x = 230.0f;
        pw->y = -400.0f;
        pw->dx = 0.0f;
        pw->dy = 24.4444445f;
        n = task_create(0, 1, opening_slide_tall_face_task, g_opening_face_fifth_task_name);
        pw = (PanelWork *)(n + 1);
        n->wait = 136;
        n->state = 2;
        n->param = s->cur;
        TASK_FRAMES(n) = 0;
        pw->id = 5;
        pw->x = 420.0f;
        pw->y = 480.0f;
        pw->dx = 0.0f;
        pw->dy = -24.4444445f;
    }
    if (0) wind_init_from_vector(s); /* SHC regalloc barrier */
    if (0) m = 0; /* SHC regalloc barrier */
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    t->frames++;
    s->slot[sel].frame++;
}
