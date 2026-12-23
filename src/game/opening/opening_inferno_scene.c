/* @unit 8c0d1f80-8c0d3b60 -round=zero -speed */
#include "game/opening_setup.h"

typedef struct {
    unsigned int color;
    unsigned int offset;
    Vec4 pos;
    Vec4 out;
    float u, v;
} RingVertex;

typedef struct {
    RingVertex v[52];
    Mtx m;
    float pos_x, pos_y, pos_z, rot_x;
    float rot_y, rot_z, scroll;
    int unk_A1C;
    float outer_radius, inner_radius, outer_growth, inner_growth;
    int frame;
    unsigned char alpha;
} EvilRing;

typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    char pad_0C[0x1C - 0x0C];
    unsigned int address;
    char pad_20[0x20];
} Texture;

typedef struct {
    unsigned int command;
    float x, y, z, u, v;
    unsigned int color;
    unsigned int offset_color;
} Vertex;

typedef struct { int unk_00[2]; unsigned int address; } Writer;

extern Writer *g_vertex_buffer_desc;
extern Texture g_texture_table[];
extern Mtx g_view_matrix;
extern void math_mtx_mul(Mtx *dst, Mtx *a, Mtx *b);
extern int render_project_to_screen(Vec4 *from, Vec4 *to);

typedef struct {
    Vec3 pos;
    float unk_0C;
    Vec3 vel;
    float unk_1C;
    Vec3 scale;
    float unk_2C;
    Vec3 grow;
    float unk_3C;
    Vec3 step;
    float unk_4C;
} Leaf;

typedef struct {
    int fighter;
    int unk_04;
    int sel;
    int unk_0C;
    float unk_10, unk_14, unk_18, unk_1C;
    float unk_20, unk_24, unk_28;
    char pad_2C[0x34 - 0x2C];
    Vec3 ang;
    int unk_40;
    Vec3 pos;
    int unk_50;
    Vec3 scale;
} StageWork;

typedef struct {
    Vec3 cur;
    float unk_0C;
    Vec3 rot;
    float unk_1C[5];
    Vec3 start;
    float unk_3C;
} Panel;

extern Leaf g_evil_scene_pieces[27];
extern float g_evil_scene_rise_speed;
extern Panel g_inferno_scene_models[6];
extern Vec4 g_opening_inferno_model_positions[6][2];
extern Vec4 g_opening_inferno_model_angles[6][2];
extern char g_opening_evil_scene_task_name[];
extern char g_opening_cloud_spawner_task_name[];
extern float rand_lfsr_unit(void);
extern void opening_draw_evil_background(int frame);
extern void opening_spawn_clouds_task(void);
extern void opening_start_vibration(int time, int a, int b);
extern void midi_play_event(int n);
void opening_update_evil_scene(void);

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

void opening_reset_evil_ring(void)
{
    SceneState *s = &g_opening_state;
    EvilRing *stage = (EvilRing *)s->work_top;
    EvilRing *p = stage;

    p->pos_x = 0.0f;
    p->pos_y = 66.2f;
    p->pos_z = 0.0f;
    p->rot_x = -0.25f;
    p->rot_z = 0.0f;
    p->rot_y = 0.0f;
    p->scroll = 0.0f;
    p->outer_radius = 0.1f;
    p->inner_radius = 0.11f;
    p->outer_growth = 1.004f;
    p->inner_growth = 1.004f;
    p->alpha = 128;
    p->frame = 0;
}

void opening_draw_evil_ring(void)
{
    Mtx *m;
    SceneState *s = &g_opening_state;
    float step = 1.0f / 24.0f;
    EvilRing *p = (EvilRing *)s->work_top;
    float sn, cs;
    float outer;
    float ts, tc;
    unsigned int j;
    Mtx mtx;
    float inner;
    int n = 0;
    float u = 0.0f;
    int i;
    float a;
    Texture *tex;
    register unsigned int page;
    float scroll;
    unsigned int *address;
    RingVertex *q;
    unsigned int *head;
    Vertex *v;

    outer = p->outer_radius;
    inner = p->inner_radius;
    p->outer_growth += 0.0005f;
    p->inner_growth += 0.0003f;
    p->outer_radius *= p->outer_growth;
    p->inner_radius *= p->inner_growth;
    if (p->outer_radius > 160.0f)
        opening_reset_evil_ring();
    if ((unsigned int)p->frame < 20) {
        p->alpha += 8;
        p->alpha = MIN(p->alpha, 255);
    } else {
        p->alpha -= 2;
        p->alpha = MAX(p->alpha, 0);
    }
    p->frame++;
    if (0) /* SHC regalloc barrier */
        opening_reset_evil_ring();
    fsca(910, &ts, &tc);
    for (i = 0; i < 25; i++) {
        if (i < 24)
            a = i * step;
        else
            a = (i - 24) * step;
        fsca((int)(a * 65536.0f), &sn, &cs);
        p->v[n].pos.x = outer * cs;
        p->v[n].pos.y = outer * sn;
        p->v[n].pos.z = 0.0f;
        p->v[n].pos.w = 1.0f;
        p->v[n].u = u;
        p->v[n].v = 1.0f;
        p->v[n].color = 0xA0FFFFFF;
        p->v[n].offset = 0xA0000000;
        n++;
        p->v[n].pos.x = inner * cs;
        p->v[n].pos.y = inner * sn;
        p->v[n].pos.z = inner * ts;
        p->v[n].pos.w = 1.0f;
        p->v[n].u = u;
        p->v[n].v = 0.0f;
        p->v[n].color = 0xA0FFFFFF;
        p->v[n].offset = 0xA0000000;
        n++;
        u += 1.0f;
    }
    if (0) /* SHC regalloc barrier */
        p->v[n].offset = 0x84B020DB;
    q = p->v;
    m = &p->m;
    if (0) /* SHC regalloc barrier */
        v->y = page;
    math_mtx_rot_zyx(m, p->rot_x, p->rot_y, p->rot_z);
    m->m30 = p->pos_x;
    m->m31 = p->pos_y;
    m->m32 = p->pos_z;
    if (0) /* SHC regalloc barrier */
        n = 0x1FFFFF;
    if (0) /* SHC regalloc barrier */
        p->v[n].u = u;
    math_mtx_mul(&mtx, &g_view_matrix, m);
    ld_ext(&mtx);
    for (i = 0; i < 50; i += 2) {
        render_project_to_screen(&q->pos, &q->out);
        q++;
        render_project_to_screen(&q->pos, &q->out);
        q++;
    }
    q = p->v;
    tex = &g_texture_table[s->tex[0]];
    p->scroll += 0.08f;
    scroll = p->scroll;
    if (scroll > 2.0f)
        scroll -= 2.0f;
    if (0) /* SHC regalloc barrier */
        v->color = i;
    if (scroll < 0.0f)
        scroll += 2.0f;
    if (0) /* SHC regalloc barrier */
        v->offset_color = q->offset;
    address = &g_vertex_buffer_desc->address;
    *(unsigned int *)0xFF000038 = *(unsigned int *)0xFF00003C = *address >> 24;
    head = (unsigned int *)((*address & 0x3FFFFFF) | 0xE0000000);
    head[0] = 0x8280000E;
    head[1] = 0x88000000;
    head[2] = 0x84B020DB;
    head[3] = ((tex->address >> 3) & 0x1FFFFF) | tex->format;
    prefetch(head);
    head += 8;
    v = (Vertex *)head;
    v[0].command = v[1].command = 0xE0000000;
    for (j = 0; j < n; j++) {
        if (0) /* SHC regalloc barrier */
            j += j + j + j + j;
        if (j == n - 1)
            v->command = 0xF0000000;
        v->x = q->out.x;
        v->y = q->out.y;
        v->z = q->out.z;
        v->u = q->u + scroll;
        v->v = q->v;
        v->color = q->color;
        v->offset_color = q->offset;
        prefetch(v);
        v++;
        q++;
    }
    page = 0xFC000000;
    page &= *address;
    page |= (unsigned int)v & 0x3FFFFFF;
    *address = page;
}

void opening_init_evil_scene(void)
{
    SceneState *s = &g_opening_state;
    Fighter *p = &g_fighters[SEL.fighter];
    Task *t;
    StageWork *w;
    Leaf *leaf;
    int i;

    p->px = 0.0f;
    p->py = 0.0f;
    p->pz = 0.0f;
    p->rx = 0.0f;
    p->ry = 0.0f;
    p->rz = 0.0f;
    camera_start_track(58);
    t = task_create(0, 1, opening_update_evil_scene, g_opening_evil_scene_task_name);
    w = (StageWork *)(t + 1);
    t->wait = 386;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->fighter = SEL.fighter;
    w->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(w->sel);
    if (0) /* SHC regalloc barrier */
        s++;
    w->ang.x = 0.0f;
    w->ang.y = 0.0f;
    w->ang.z = 0.0f;
    w->pos.x = 0.0f;
    w->pos.y = 0.0f;
    w->pos.z = 0.0f;
    w->scale.x = 1.0f;
    w->scale.y = 1.0f;
    w->scale.z = 1.0f;
    w->unk_14 = w->unk_18 = w->unk_1C = 0.0f;
    fade_start(1, 10);
    opening_reset_evil_ring();
    s->unk_0920 = 1.0f;
    for (i = 0; i < 27; i++) {
        g_evil_scene_pieces[i].pos.y = 0.0f;
        g_evil_scene_pieces[i].pos.x = 0.0f;
        g_evil_scene_pieces[i].pos.z = 0.0f;
        g_evil_scene_pieces[i].scale.x = 0.5f;
        g_evil_scene_pieces[i].scale.y = rand_lfsr_unit() * 2.0f + 1.0f;
        g_evil_scene_pieces[i].scale.z = 0.0f;
        g_evil_scene_pieces[i].step.x = 0.0f;
        g_evil_scene_pieces[i].step.y = -(rand_lfsr_unit() * 0.01f) + rand_lfsr_unit() * 0.01f;
        g_evil_scene_pieces[i].step.z = 0.0f;
        g_evil_scene_pieces[i].grow.x = 0.0f;
        g_evil_scene_pieces[i].grow.y = rand_lfsr_unit() * 0.005f + 0.005f;
        g_evil_scene_pieces[i].grow.z = 0.0f;
    }
    for (i = 0; i < 14; i++) {
        g_evil_scene_pieces[i].vel.y = rand_lfsr_unit() * 0.25f;
        g_evil_scene_pieces[i].vel.x = 0.0f;
        g_evil_scene_pieces[i].vel.z = 0.0f;
    }
    for (i = 14; i < 27; i++) {
        g_evil_scene_pieces[i].vel.y = rand_lfsr_unit() * 0.45f + 0.05f;
        g_evil_scene_pieces[i].vel.x = 0.0f;
        g_evil_scene_pieces[i].vel.z = 0.0f;
    }
}

void opening_update_evil_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *t = g_task_current;
    StageWork *w = (StageWork *)g_task_current_work;
    int sel = w->sel;
    int frame = s->slot[sel].frame;
    Fighter *p = &g_fighters[w->fighter];
    Task *n;
    SceneCamera *v;
    SceneModel *model;
    Vec3 *ang;
    Vec3 *pos;
    Vec3 *scale;
    Mtx *m;
    Leaf *leaf;
    Leaf *q;
    Leaf *end;
    int i;

    if (frame == 0) {
        g_evil_scene_rise_speed = 0.01f;
        n = task_create(0, 1, opening_spawn_clouds_task, g_opening_cloud_spawner_task_name);
        n->frames = 0;
    }
    opening_draw_evil_background(frame);
    scale = &w->scale;
    if (frame < 248) {
        s->unk_0920 += g_evil_scene_rise_speed;
        g_evil_scene_rise_speed += 0.00048f;
        scale->x -= 0.002f;
        scale->z -= 0.002f;
    } else {
        scale->x += 0.001f;
        scale->z += 0.001f;
    }
    if (frame == 2)
        opening_start_vibration(242, -2, 30);
    if (frame == 248)
        opening_start_vibration(130, 7, 30);
    if (frame == 25)
        midi_play_event(11);
    if (frame > 10) {
        v = &g_render_state;
        ang = &w->ang;
        pos = &w->pos;
        scale = &w->scale;
        model = s->model[1];
        m = model->mtx;
        if (0) /* SHC regalloc barrier */
            p = t;
        math_mtx_rot_zyx(m, ang->x, ang->y, ang->z);
        m->m30 = pos->x;
        m->m31 = pos->y;
        m->m32 = pos->z;
        m->m03 = scale->x;
        m->m13 = s->unk_0920;
        m->m23 = scale->z;
        m->m33 = 1.0f;
        leaf = g_evil_scene_pieces;
        m = model->mtx + 2;
        for (q = leaf + 2; q < leaf + 27; q++, m++) {
            math_mtx_rot_zyx(m, 0.0f, 0.0f, 0.0f);
            m->m30 = pos->x;
            m->m31 = q->pos.y;
            m->m32 = pos->z;
            m->m03 = 1.0f;
            m->m13 = q->scale.y;
            m->m23 = 1.0f;
            m->m33 = 1.0f;
            q->scale.y += q->grow.y;
            q->pos.y += q->vel.y;
            q->step.y += 0.002f;
        }
        model_draw_shape(model, &v->view[1]);
        model = s->model[0];
        m = model->mtx;
        for (i = 0; i < 2; m++, i++) {
            math_mtx_rot_zyx(m, 0.0f, 0.0f, 0.0f);
            m->m30 = m->m31 = m->m32 = 0.0f;
            m->m03 = 1.0f;
            m->m13 = 1.0f;
            m->m23 = 1.0f;
            m->m33 = 1.0f;
        }
        model_draw_shape(model, &v->view[1]);
    }
    if (frame > 190)
        opening_draw_evil_ring();
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    if (frame > 1 && frame < 355) {
        p->character = 1;
        g_camera_state.mode = 22;
        camera_play_track(p, (float)frame + 1.0f);
    }
    if (0) /* SHC regalloc barrier */
        g_camera_state.mode = 7;
    t->frames++;
    s->slot[sel].frame++;
    if (frame == 351)
        fade_start(8, 30);
}

void opening_set_inferno_model_pose(int n)
{
    Panel *p;
    int i;

    if (n < 0 || n > 1)
        return;
    for (i = 0; i < 6; i++) {
        g_inferno_scene_models[i].cur.x = g_opening_inferno_model_positions[i][n].x / 10.0f;
        g_inferno_scene_models[i].cur.y = g_opening_inferno_model_positions[i][n].y / 10.0f;
        g_inferno_scene_models[i].cur.z = g_opening_inferno_model_positions[i][n].z / 10.0f;
    }
    for (i = 0; i < 6; i++) {
        g_inferno_scene_models[i].rot.x = g_opening_inferno_model_angles[i][n].x / 360.0f;
        g_inferno_scene_models[i].rot.y = g_opening_inferno_model_angles[i][n].y / 360.0f;
        g_inferno_scene_models[i].rot.z = g_opening_inferno_model_angles[i][n].z / 360.0f;
    }
}

void opening_reset_inferno_first_model(void)
{
    Panel *s = g_inferno_scene_models;

    s->cur.x = s->start.x;
    s->cur.y = s->start.y;
    s->cur.z = s->start.z;
}

typedef struct {
    Vec4 v[4];
    Mtx m;
    float x, y, z;
    float rot_x, rot_y, rot_z;
} GroundQuad;

typedef struct {
    short key0_hue, key0_saturation, unk_04, unk_06, key1_hue, key1_saturation;
    char pad_0C[0x54 - 0x0C];
    short key10_value;
} StageLightKeys;

extern StageLightKeys g_opening_inferno_light;
extern char g_stage_light_sets[];
extern void stage_light_set(StageLightKeys *p);
extern void stage_light_update(char *p);

typedef struct {
    int fighter;
    int unk_04;
    int sel;
    char pad_0C[0x24 - 0x0C];
    struct { int a[6]; } unk_24;
} RunWork;

extern char g_opening_fire_scene_task_name[];
extern char *g_effect_pool;
extern void opening_update_inferno_scene(void);
extern int archive_get_entry(int file, int index);
extern void effect_load_boss_textures(Fighter *p, int a, char *b);
extern void effect_pool_init(void);

void opening_draw_ground_quad(float x, float z)
{
    register unsigned int page;
    Vec4 *p;
    GroundQuad *w;
    GroundQuad work;
    Mtx mtx;
    Vec4 out[4];
    unsigned int i;
    unsigned int col;
    float h;
    unsigned int *head;
    unsigned int *address;
    Mtx *m;
    Vertex *v;

    w = &work;
    m = &w->m;
    h = 0.25f;
    w->v[0].x = -0.25f;
    w->v[0].y = 0.0f;
    w->v[0].z = -0.25f;
    w->v[0].w = 1.0f;
    w->v[1].x = h;
    w->v[1].y = 0.0f;
    w->v[1].z = -0.25f;
    w->v[1].w = 1.0f;
    w->v[2].x = -0.25f;
    w->v[2].y = 0.0f;
    w->v[2].z = h;
    w->v[2].w = 1.0f;
    w->v[3].x = h;
    w->v[3].y = 0.0f;
    w->v[3].z = h;
    w->v[3].w = 1.0f;
    w->y = 0.0f;
    w->x = x;
    w->z = z;
    w->rot_z = 0.0f;
    w->rot_y = 0.0f;
    w->rot_x = 0.0f;
    math_mtx_rot_zyx(m, 0.0f, 0.0f, 0.0f);
    m->m30 = w->x;
    m->m31 = w->y;
    m->m32 = w->z;
    math_mtx_mul(&mtx, &g_view_matrix, m);
    ld_ext(&mtx);
    if (0) /* SHC regalloc barrier */
        stage_light_set(0);
    for (i = 0; i < 4; i++)
        render_project_to_screen(&w->v[i], &out[i]);
    if (0) /* SHC regalloc barrier */
        stage_light_set(0);
    address = (unsigned int *)g_vertex_buffer_desc;
    *(unsigned int *)0xFF000038 = *(unsigned int *)0xFF00003C = *address >> 24;
    head = (unsigned int *)((*address & 0x3FFFFFF) | 0xE0000000);
    head[0] = 0x80880002;
    head[1] = 0x88800000;
    head[2] = 0x209000C0;
    head[3] = 0;
    prefetch(head);
    head += 8;
    v = (Vertex *)head;
    v[0].command = v[1].command = 0xE0000000;
    p = &out[0];
    v->x = p->x;
    v->y = p->y;
    v->z = p->z;
    col = 0xFF000000;
    if (0) /* SHC regalloc barrier */
        col++;
    v->color = col;
    prefetch(v);
    p = &out[1];
    v++;
    v->x = p->x;
    v->y = p->y;
    v->z = p->z;
    v->color = col;
    prefetch(v);
    p = &out[2];
    v++;
    v->x = p->x;
    v->y = p->y;
    v->z = p->z;
    v->color = col;
    prefetch(v);
    v++;
    v->command = 0xF0000000;
    p = &out[3];
    v->x = p->x;
    v->y = p->y;
    v->z = p->z;
    v->color = col;
    prefetch(v);
    v++;
    col <<= 2;
    page = col & *address;
    page |= (unsigned int)v & 0x3FFFFFF;
    *address = page;
}

void opening_update_inferno_light(int n)
{
    StageLightKeys *s;

    if (n > 199)
        n = 199;
    s = &g_opening_inferno_light;
    if (n < 45) {
        s->key0_saturation += 22;
        s->key0_hue -= 11;
        s->key10_value += 82;
    }
    if (n > 45)
        s->key10_value += 41;
    stage_light_set(s);
    stage_light_update(g_stage_light_sets);
}

void opening_reset_inferno_light(void)
{
    StageLightKeys *s = &g_opening_inferno_light;

    s->key0_hue = 967;
    s->key0_saturation = 3584;
    s->key1_hue = 114;
    s->key1_saturation = 3584;
    s->key10_value = 0;
}

void opening_init_inferno_scene(void)
{
    SceneState *s = &g_opening_state;
    SceneArc *a = &s->human_files;
    int side = s->slot[s->cur].fighter;
    Fighter *p = &g_fighters[side];
    Task *t;
    RunWork *w;
    int i;

    p->px = p->py = p->pz = 0.0f;
    p->rx = p->ry = p->rz = 0.0f;
    camera_reset();
    camera_start_track(59);
    t = task_create(0, 1, opening_update_inferno_scene, g_opening_fire_scene_task_name);
    w = (RunWork *)(t + 1);
    t->wait = 701;
    t->state = 2;
    t->param = s->cur;
    t->frames = 0;
    w->fighter = s->slot[s->cur].fighter;
    w->sel = s->cur;
    s->slot[s->cur].frame = 0;
    opening_claim_scene_side(w->sel);
    for (i = 0; i < 6 * sizeof(int); i += sizeof(int))
        *(int *)((char *)&w->unk_24 + i) = 0;
    fade_start(0, 0);
    g_effect_pool = s->image_buffers[side];
    p->character = 19;
    p->active = 1;
    p->costume = 2;
    effect_load_boss_textures(p, archive_get_entry((int)a->archive, 5), s->image_buffers[1 - side]);
    effect_pool_init();
    opening_reset_inferno_light();
    wind_clear();
}

typedef struct {
    char pad_000[0x180];
    int effects_on;
    char pad_184[0x304 - 0x184];
    float scene_brightness;
    float light_level;
} System;

typedef struct {
    Mtx unk_00;
    char pad_40[0x130 - 0x40];
    Vec3 bone4_pos;
} Pose;

typedef struct {
    Pose *pose;
    char pad_0004[0x45DC - 0x0004];
} Body;

extern System g_system;
extern Body g_fighter_model_bones[];
extern int g_opening_inferno_cue_frames[];
extern char g_opening_light_ray_spawner_task_name[];
extern void opening_spawn_light_rays_task(void);
extern void bgm_fade_out(int n);
extern void title_logo_glow_start(float a, float b, float c, float d, float e, float f);
extern int title_aurora_create(Texture *tex, int a, int b);
extern void title_light_streaks_start(Vec3 *pos, int count, float size);

void opening_update_inferno_scene(void)
{
    SceneState *s = &g_opening_state;
    Task *t = g_task_current;
    StageWork *w = (StageWork *)g_task_current_work;
    int frame = ((SceneSlot *)((char *)s + 1180))[w->sel].frame;
    int sel = w->sel;
    Fighter *p = &g_fighters[w->fighter];
    float top = 1.6f;
    CameraState *cam = &g_camera_state;
    Task *n;
    SceneCamera *v;
    SceneModel *model;
    Mtx *m;
    float f;
    int i;
    unsigned int j;
    Vec3 *pos;
    Vec3 *rot;
    System *sys;

    if (frame == 391) {
        cam->mode = 22;
        cam->distance = top;
        cam->pitch = 0.0f;
        cam->yaw = 0.0f;
        cam->roll = 0.0f;
        cam->target_x = 0.0f;
        cam->target_y = 0.0f;
        cam->target_z = 0.0f;
        n = task_create(0, 1, opening_spawn_light_rays_task, g_opening_light_ray_spawner_task_name);
        if (0) { /* SHC regalloc barrier */
            t->frames = 0;
            return;
        }
        n->param = 0;
        n->frames = 0;
    } else if (0) /* SHC regalloc barrier */
        task_destroy(t, 0);
    if (f = frame, frame >= 255 && frame < 378) {
        v = &g_render_state;
        if (frame == 255)
            t->frames = 0;
        if (frame == 255)
            opening_set_inferno_model_pose(0);
        else
            opening_set_inferno_model_pose(1);
        for (i = 0; i < 6; i++) {
            if (g_opening_inferno_cue_frames[i] < frame) {
                model = s->model[i + 1];
                pos = &g_inferno_scene_models[i].cur;
                rot = &g_inferno_scene_models[i].rot;
                m = model->mtx;
                for (j = 0; j < s->nmtx[i + 1]; j++, m++) {
                    math_mtx_rot_zyx(m, rot->x, rot->y, rot->z);
                    m->m30 = pos->x;
                    m->m31 = pos->y;
                    m->m32 = pos->z;
                    m->m03 = m->m13 = m->m23 = 1.0f;
                    m->m33 = 1.0f;
                }
                model_draw_shape(model, &v->view[1]);
            }
        }
        camera_start_track(80);
        camera_play_track(p, f - 255.0f);
    }
    if (g_opening_inferno_cue_frames[0] == frame)
        midi_play_event(13);
    if (g_opening_inferno_cue_frames[1] == frame)
        midi_play_event(14);
    if (g_opening_inferno_cue_frames[2] == frame)
        midi_play_event(15);
    if (g_opening_inferno_cue_frames[3] == frame)
        midi_play_event(16);
    if (g_opening_inferno_cue_frames[4] == frame)
        midi_play_event(17);
    if (g_opening_inferno_cue_frames[5] == frame)
        midi_play_event(18);
    if (g_opening_inferno_cue_frames[0] == frame)
        opening_start_vibration(7, -4, 20);
    if (g_opening_inferno_cue_frames[1] == frame)
        opening_start_vibration(7, 4, 20);
    if (g_opening_inferno_cue_frames[2] == frame)
        opening_start_vibration(30, -6, 9);
    if (frame == 258)
        midi_play_event(9);
    if (frame == 378) {
        cam->mode = 22;
        cam->distance = 0.2f;
        cam->pitch = 0.0f;
        cam->yaw = 0.0f;
        cam->roll = 0.0f;
        cam->target_x = 0.0f;
        cam->target_y = 0.0f;
        cam->target_z = 0.0f;
        bgm_fade_out(200);
        midi_play_event(10);
        opening_update_inferno_light(0);
    }
    if (frame == 379)
        fade_start(7, 22);
    if (frame == 379)
        title_logo_glow_start(0.0f, 0.0f, -4.5f, 4.0f, 10.0f, 140.0f);
    if (frame >= 379) {
        v = &g_render_state;
        model = s->model[0];
        if (0) ; /* SHC regalloc barrier */
        m = model->mtx;
        for (j = 0; j < s->nmtx[0]; j++, m++) {
            math_mtx_rot_zyx(m, 0.185f, 0.01f, 0.0f);
            m->m30 = m->m31 = m->m32 = 0.0f;
            m->m03 = m->m13 = m->m23 = 1.0f;
            m->m33 = 1.0f;
        }
        model_draw_shape(model, &v->view[1]);
        if (cam->distance < top)
            cam->distance += 0.1f;
        else
            cam->distance = top;
        if (frame >= 396)
            opening_update_inferno_light(frame - 396);
    }
    if (frame == 383)
        opening_start_vibration(88, 4, 16);
    if (frame == 578)
        fade_start(6, 48);
    if (t->param != s->cur)
        task_destroy(t, 1);
    if (s->stop_requested) {
        s->stop_requested = 0;
        task_destroy(t, 1);
    }
    t->frames++;
    sys = &g_system;
    if (frame > 0 && frame < 255) {
        sys->effects_on = 1;
        opening_pose_fighter(p, (char *)45, 2, frame + 1, 1);
        if (0) /* SHC regalloc barrier */
            sys->scene_brightness = 1.1f;
        if (frame >= 1 && frame <= 24)
            sys->scene_brightness = math_sin_turns(f / 96.0f) * 1.1f;
        if (frame > 24)
            sys->scene_brightness = math_sin_turns((f - 24.0f) / 920.0f + 0.25f) * 1.1f;
        if (frame >= 1 && f <= 60.0f)
            sys->scene_brightness = math_sin_turns(f / 240.0f) * 1.1f;
        if (f > 60.0f)
            sys->scene_brightness = math_sin_turns((f - 60.0f) / 776.0f + 0.25f) * 1.1f;
        sys->light_level = 1.0f;
        if (frame == 5)
            s->work_top = title_aurora_create(&g_texture_table[s->tex[1]], s->work_top, 251);
        if (frame == 20) {
            title_light_streaks_start(&g_fighter_model_bones[p->side].pose->bone4_pos, 50, 180.0f);
            if (0) /* SHC regalloc barrier */
                debug_log_stub(0);
            if (0) /* SHC regalloc barrier */
                f = 0.01f;
        }
        p->active = 1;
        cam->mode = 22;
        cam->max_distance = 3000.0f;
        camera_play_track(p, (float)(unsigned int)t->frames + 1.0f);
    } else {
        sys->effects_on = 0;
        p->active = 0;
    }
    s->slot[sel].frame++;
}
