/* @unit 8c0d02c0-8c0d0ee0 -round=zero -speed */
#include "game/opening_scene.h"
extern void opening_update_fire_scene();
extern char g_opening_fire_scene_task_name[];
void opening_init_fire_scene(void)
{
    Task *t;
    SceneWork *w;
    Fighter *p;
    CameraState *c;
    SceneState *s = &g_opening_state;
    p = &g_fighters[SEL.fighter];
    p->pz = p->py = p->px = 0.0f;
    c = &g_camera_state;
    c->mode = 16;
    c->distance = 2.0f;
    c->roll = 0.0f;
    c->yaw = 0.0f;
    c->pitch = 0.0f;
    c->target_z = 0.0f;
    c->target_y = 0.0f;
    c->target_x = 0.0f;
    c->distance = 0.48f;
    t = task_create(0, 1, opening_update_fire_scene, g_opening_fire_scene_task_name);
    w = (SceneWork *)(t + 1);
    t->wait = 278;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    w->rot_x = 0.25f;
    w->rot_y = 0.0f;
    w->rot_z = 0.0f;
    w->pos_x = 0.0f;
    w->pos_y = 0.0f;
    w->pos_z = 0.0f;
    fade_start(0, 0);
    wind_clear();
}
extern int g_opening_fight_motions_b[];
extern char g_opening_fire_spawner_task_name[];
extern void opening_create_fire_task();
void opening_update_fire_scene(void)
{
    Task *n;
    Task *t;
    SceneWork *w;
    SceneState *s;
    int sel;
    SceneModel *model;
    Vec3 *pos;
    int frame;
    SceneCam *cam;
    SceneCamera *v;
    Fighter *p;
    Vec3 *ang;
    char *q;
    Mtx *m;
    int step;
    float g;
    int u, y;
    s = &g_opening_state;
    t = g_task_current;
    w = g_task_current_work;
    sel = w->sel;
    frame = s->slot[sel].frame;
    p = &g_fighters[w->fighter];
    step = w->step;
    if (frame == 0) {
        cam = &s->cam[0];
        q = cam->image_data;
        palette_load(q + 20, 256, 16, 0x18000);
    }
    if (frame == 0) {
        n = task_create(0, 1, opening_create_fire_task, g_opening_fire_spawner_task_name);
        n->wait = 24;
        n->state = 2;
    }
    if (frame == 24) {
        pos = (Vec3 *)&w->pos_x;
        ang = (Vec3 *)&w->rot_x;

        ang->x = 0.18f;

        ang->y = 0.0f;
        ang->z = 0.11f;
        pos->x = -0.35f;
        pos->y = -0.3f;

        pos->z = 0.0f;
    }
    if (frame >= 24 && frame <= 59) {
        v = &g_render_state;
        model = s->model[0];
        m = model->mtx;
        pos = (Vec3 *)&w->pos_x;
        ang = (Vec3 *)&w->rot_x;
        math_mtx_rot_zyx(m, ang->x, ang->y, ang->z);
        m->m30 = pos->x;
        m->m31 = pos->y;
        m->m32 = pos->z;
        m->m23 = 1.0f;
        m->m13 = 1.0f;
        m->m03 = 1.0f;
        m->m33 = 1.0f;
        pos->x += 0.00375f;
        pos->y += 0.002f;
        ang->x += 0.0018f;

    if (0) p->px = p->py; /* SHC regalloc barrier */

        model_draw_shape(model, &v->view[1]);
    }
    if (0) p->px = p->py + p->pz; /* SHC regalloc barrier */

    if (frame == 59) {
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.target_y = 1.7f;
        g_camera_state.distance = 5.0f;
        g_camera_state.pitch = -0.08f;
        g_camera_state.yaw = 0.41f;
        g_camera_state.roll = 0.0f;
    }
    if (frame == 60) {
        fade_start(0, 0);
        t->frames = 0;
        p->px = p->py = p->pz = 0.0f;
        p->rx = p->ry = p->rz = 0.0f;
    }
    if (frame >= 60 && frame <= 81) {
        p->active = 1;
        opening_pose_fighter(p, g_opening_fight_motions_b[p->character], 6, t->frames + 1, 1);
        s->motion_1p_stopped = 0;
        g_camera_state.distance -= 0.05f;
    }
    if (frame == 82) {
        p->py = -100.0f;
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        n = task_create(0, 1, opening_create_fire_task, g_opening_fire_spawner_task_name);
        n->wait = 23;
        n->state = 2;
    }
    if (frame == 102) {
        camera_start_track(18);
        camera_play_track(p, 1.0f);
    }
    if (frame == 104) {
        p->px = p->py = p->pz = 0.0f;
        p->rx = p->ry = p->rz = 0.0f;
        t->frames = 0;
    }
    if (frame >= 104 && frame <= 137) {
        p->active = 1;
        opening_pose_fighter(p, 44, 2, TASK_FRAMES(t) + 1, 1);
        s->motion_1p_stopped = 0;
        camera_play_track(p, TASK_FRAMES(t) + 2.0f);
    }
    if (frame == 137) {
        ang = (Vec3 *)&w->rot_x;
        pos = (Vec3 *)&w->pos_x;
        ang->x = 0.165f;
        ang->y = 0.0f;
        ang->z = 0.25f;
        pos->x = 0.04f;
        pos->y = -0.25f;
        pos->z = 0.165f;
        g_camera_state.mode = 16;
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = 0.48f;
    }
    if (frame >= 138 && frame <= 171) {
        v = &g_render_state;
        model = s->model[0];
        m = model->mtx;
        pos = (Vec3 *)&w->pos_x;
        ang = (Vec3 *)&w->rot_x;
        math_mtx_rot_zyx(m, ang->x, ang->y, ang->z);
        m->m30 = pos->x;
        m->m31 = pos->y;
        m->m32 = pos->z;
        m->m03 = m->m13 = m->m23 = 1.0f;
        m->m33 = 1.0f;
        pos->y += 0.00275f;
        model_draw_shape(model, &v->view[1]);

    }
    if (frame == 170) {
        p->py = -100.0f;
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = 0.48f;
        n = task_create(0, 1, opening_create_fire_task, g_opening_fire_spawner_task_name);
        n->wait = 26;
        n->state = 2;
    }
    if (frame == 196) {
        ang = (Vec3 *)&w->rot_x;
        pos = (Vec3 *)&w->pos_x;
        ang->x = 0.38f;
        ang->y = -0.005f;
        ang->z = 0.354f;
        pos->x = 0.025f;
        pos->y = -0.055f;
        pos->z = 0.075f;
        g_camera_state.mode = 16;
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = 0.48f;
    }
    if (frame >= 196 && frame <= 203) {
        v = &g_render_state;
        model = s->model[0];
        m = model->mtx;
        pos = (Vec3 *)&w->pos_x;
        ang = (Vec3 *)&w->rot_x;
        math_mtx_rot_zyx(m, ang->x, ang->y, ang->z);
        m->m30 = pos->x;
        m->m31 = pos->y;
        m->m32 = pos->z;
        m->m23 = 1.0f;
        m->m13 = 1.0f;
        m->m03 = 1.0f;
        m->m33 = 1.0f;
        model_draw_shape(model, &v->view[1]);

    }
    if (frame == 202) {
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = 0.48f;
        n = task_create(0, 1, opening_create_fire_task, g_opening_fire_spawner_task_name);
        n->wait = 9;
        n->state = 2;
    }
    if (frame == 211) {
        ang = (Vec3 *)&w->rot_x;
        pos = (Vec3 *)&w->pos_x;
        ang->x = 0.15f;
        ang->y = -0.005f;
        ang->z = 0.55f;
        pos->x = -0.11f;
        pos->y = -0.02f;
        pos->z = 0.075f;
        g_camera_state.mode = 16;
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = 0.48f;
    }
    if (frame >= 211 && frame <= 217) {
        v = &g_render_state;
        model = s->model[0];
        m = model->mtx;
        pos = (Vec3 *)&w->pos_x;
        ang = (Vec3 *)&w->rot_x;
        math_mtx_rot_zyx(m, ang->x, ang->y, ang->z);
        m->m30 = pos->x;
        m->m31 = pos->y;
        m->m32 = pos->z;
        m->m23 = 1.0f;
        m->m13 = 1.0f;
        m->m03 = 1.0f;
        m->m33 = 1.0f;
        if (0) ang->x = 0.0f; /* SHC regalloc barrier */
        model_draw_shape(model, &v->view[1]);

    }
    if (frame == 216) {
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = 0.48f;
        n = task_create(0, 1, opening_create_fire_task, g_opening_fire_spawner_task_name);
        n->wait = 8;
        n->state = 2;
    }
    if (frame == 224) {
        ang = (Vec3 *)&w->rot_x;
        pos = (Vec3 *)&w->pos_x;
        ang->x = 0.345f;
        ang->y = -0.005f;
        ang->z = 0.645f;
        pos->x = -0.195f;
        pos->y = -0.255f;
        pos->z = 0.075f;
        g_camera_state.mode = 16;
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = 0.48f;
    }
    if (frame >= 224 && frame <= 228) {
        v = &g_render_state;
        model = s->model[0];
        m = model->mtx;
        pos = (Vec3 *)&w->pos_x;
        ang = (Vec3 *)&w->rot_x;
        math_mtx_rot_zyx(m, ang->x, ang->y, ang->z);
        m->m30 = pos->x;
        m->m31 = pos->y;
        m->m32 = pos->z;
        m->m23 = 1.0f;
        m->m13 = 1.0f;
        m->m03 = 1.0f;
        m->m33 = 1.0f;
        model_draw_shape(model, &v->view[1]);

    }
    if (frame == 227) {
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = 0.48f;
        n = task_create(0, 1, opening_create_fire_task, g_opening_fire_spawner_task_name);
        n->wait = 5;
        n->state = 2;
    }
    if (frame == 232) {
        ang = (Vec3 *)&w->rot_x;
        pos = (Vec3 *)&w->pos_x;
        if (0) ang++; /* SHC regalloc barrier */
        ang->x = 0.15f;
        ang->y = 0.0f;
        ang->z = -0.14f;
        pos->x = 0.3f;
        pos->y = -0.37f;
        pos->z = -0.105f;
        g_camera_state.mode = 23;
        g_camera_state.distance = 2.0f;
        g_camera_state.roll = 0.0f;
        g_camera_state.yaw = 0.0f;
        g_camera_state.pitch = 0.0f;
        g_camera_state.target_z = 0.0f;
        g_camera_state.target_y = 0.0f;
        g_camera_state.target_x = 0.0f;
        g_camera_state.distance = 0.48f;
    }
    if (frame >= 232 && frame <= 244) {
        v = &g_render_state;
        model = s->model[0];
        m = model->mtx;
        pos = (Vec3 *)&w->pos_x;
        ang = (Vec3 *)&w->rot_x;
        math_mtx_rot_zyx(m, ang->x, ang->y, ang->z);
        m->m30 = pos->x;
        m->m31 = pos->y;
        m->m32 = pos->z;
        m->m23 = 1.0f;
        m->m13 = 1.0f;
        m->m03 = 1.0f;
        m->m33 = 1.0f;
        model_draw_shape(model, &v->view[1]);

    }
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    if (0) if (frame > 3) step = 1; /* SHC regalloc barrier */
    t->frames++;
    s->slot[sel].frame++;
}
