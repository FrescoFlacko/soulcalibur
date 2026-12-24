/* @unit 8c0d1f80-8c0d3b60 -round=zero -speed */
/* Opening: the "evil" scene with its ring, and the Inferno scene. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

#define RING_SECTORS 24
#define RING_SPOKE_COLOR 0xA0FFFFFF
#define RING_OFFSET_COLOR 0xA0000000
#define RING_TSP 0x84B020DB
#define RING_FADE_FRAMES 20
#define RING_RADIUS_MAX 160.0f
#define PIECE_COUNT 27 /* stones that rise around the evil sword */
#define LARGE_PIECES 14
#define EVIL_SCENE_WAIT 386
#define EVIL_RISE_END 248
#define EVIL_SCENE_END 355
#define MODEL_COUNT 6
#define INFERNO_SCENE_WAIT 701
#define POSE_END 255 /* then the parts fly together */
#define FLIGHT_END 378
#define LIGHT_START 396
#define SCENE_FADE 578
#define LIGHT_LAST_FRAME 199
#define LIGHT_RISE_FRAMES 45
#define SCENE_BRIGHTNESS 1.1f

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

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

typedef struct {
    int unk_00[2];
    unsigned int address;
} Writer;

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
    SceneState *scene = &g_opening_state;
    EvilRing *stage = (EvilRing *)scene->work_top;
    EvilRing *ring = stage;

    ring->pos_x = 0.0f;
    ring->pos_y = 66.2f;
    ring->pos_z = 0.0f;
    ring->rot_x = -0.25f;
    ring->rot_z = 0.0f;
    ring->rot_y = 0.0f;
    ring->scroll = 0.0f;
    ring->outer_radius = 0.1f;
    ring->inner_radius = 0.11f;
    ring->outer_growth = 1.004f;
    ring->inner_growth = 1.004f;
    ring->alpha = 128;
    ring->frame = 0;
}

/* Moves and draws the ring of dark light in the "evil" scene: a flat ring of 24 segments that grows faster and
 * faster, brightens for 20 frames and then fades. When it is wider than 160 units, it starts again from the
 * middle. */
void opening_draw_evil_ring(void)
{
    Mtx *world;
    SceneState *state = &g_opening_state;
    float step = 1.0f / RING_SECTORS;
    EvilRing *ring = (EvilRing *)state->work_top;
    float sine, cosine;
    float outer;
    float tilt_sine, tilt_cosine;
    unsigned int j;
    Mtx view_world;
    float inner;
    int corner = 0;
    float texture_u = 0.0f;
    int i;
    float turn;
    Texture *texture;
    register unsigned int page;
    float scroll;
    unsigned int *address;
    RingVertex *point;
    unsigned int *head;
    Vertex *vertex;

    outer = ring->outer_radius;
    inner = ring->inner_radius;
    ring->outer_growth += 0.0005f;
    ring->inner_growth += 0.0003f;
    ring->outer_radius *= ring->outer_growth;
    ring->inner_radius *= ring->inner_growth;
    if (ring->outer_radius > RING_RADIUS_MAX)
        opening_reset_evil_ring();
    if ((unsigned int)ring->frame < RING_FADE_FRAMES) {
        ring->alpha += 8;
        ring->alpha = MIN(ring->alpha, 255);
    } else {
        ring->alpha -= 2;
        ring->alpha = MAX(ring->alpha, 0);
    }
    ring->frame++;
    if (0) /* SHC regalloc barrier */
        opening_reset_evil_ring();
    fsca(910, &tilt_sine, &tilt_cosine);
    /* The points: an outer and an inner one for every 24th of a turn, and the first two again. */
    for (i = 0; i < RING_SECTORS + 1; i++) {
        if (i < RING_SECTORS)
            turn = i * step;
        else
            turn = (i - RING_SECTORS) * step;
        fsca((int)(turn * SC_ANGLE_UNITS), &sine, &cosine);
        ring->v[corner].pos.x = outer * cosine;
        ring->v[corner].pos.y = outer * sine;
        ring->v[corner].pos.z = 0.0f;
        ring->v[corner].pos.w = 1.0f;
        ring->v[corner].u = texture_u;
        ring->v[corner].v = 1.0f;
        ring->v[corner].color = RING_SPOKE_COLOR;
        ring->v[corner].offset = RING_OFFSET_COLOR;
        corner++;
        ring->v[corner].pos.x = inner * cosine;
        ring->v[corner].pos.y = inner * sine;
        ring->v[corner].pos.z = inner * tilt_sine;
        ring->v[corner].pos.w = 1.0f;
        ring->v[corner].u = texture_u;
        ring->v[corner].v = 0.0f;
        ring->v[corner].color = RING_SPOKE_COLOR;
        ring->v[corner].offset = RING_OFFSET_COLOR;
        corner++;
        texture_u += 1.0f;
    }
    if (0) /* SHC regalloc barrier */
        ring->v[corner].offset = RING_TSP;
    point = ring->v;
    world = &ring->m;
    if (0) /* SHC regalloc barrier */
        vertex->y = page;
    /* Project them. */
    math_mtx_rot_zyx(world, ring->rot_x, ring->rot_y, ring->rot_z);
    world->m30 = ring->pos_x;
    world->m31 = ring->pos_y;
    world->m32 = ring->pos_z;
    if (0) /* SHC regalloc barrier */
        corner = 0x1FFFFF;
    if (0) /* SHC regalloc barrier */
        ring->v[corner].u = texture_u;
    math_mtx_mul(&view_world, &g_view_matrix, world);
    ld_ext(&view_world);
    for (i = 0; i < 50; i += 2) {
        render_project_to_screen(&point->pos, &point->out);
        point++;
        render_project_to_screen(&point->pos, &point->out);
        point++;
    }
    point = ring->v;
    /* The texture runs round the ring. */
    texture = &g_texture_table[state->tex[0]];
    ring->scroll += 0.08f;
    scroll = ring->scroll;
    if (scroll > 2.0f)
        scroll -= 2.0f;
    if (0) /* SHC regalloc barrier */
        vertex->color = i;
    if (scroll < 0.0f)
        scroll += 2.0f;
    if (0) /* SHC regalloc barrier */
        vertex->offset_color = point->offset;
    address = &g_vertex_buffer_desc->address;
    /* Write through the store queue at the end of the vertex buffer. */
    QACR0 = QACR1 = *address >> 24;
    head = (unsigned int *)((*address & QUEUE_OFFSET) | STORE_QUEUE);
    head[0] = 0x8280000E;
    head[1] = SC_ISP_DEPTH_GREATER;
    head[2] = RING_TSP;
    head[3] = ((texture->address >> 3) & SC_TCW_ADDRESS) | texture->format;
    prefetch(head);
    head += 8;
    vertex = (Vertex *)head;
    vertex[0].command = vertex[1].command = SC_TA_VERTEX;
    for (j = 0; j < corner; j++) {
        if (0) /* SHC regalloc barrier */
            j += j + j + j + j;
        if (j == corner - 1)
            vertex->command = SC_TA_VERTEX_END;
        vertex->x = point->out.x;
        vertex->y = point->out.y;
        vertex->z = point->out.z;
        vertex->u = point->u + scroll;
        vertex->v = point->v;
        vertex->color = point->color;
        vertex->offset_color = point->offset;
        prefetch(vertex);
        vertex++;
        point++;
    }
    page = QUEUE_AREA;
    page &= *address;
    page |= (unsigned int)vertex & QUEUE_OFFSET;
    *address = page;
}

/* Starts the "evil" scene, which runs for 386 frames, and gives the 27 pieces of its model random heights and
 * speeds. */
void opening_init_evil_scene(void)
{
    SceneState *s = &g_opening_state;
    Fighter *fighter = &g_fighters[SEL.fighter];
    Task *task;
    StageWork *work;
    Leaf *leaf;
    int i;

    fighter->px = 0.0f;
    fighter->py = 0.0f;
    fighter->pz = 0.0f;
    fighter->rx = 0.0f;
    fighter->ry = 0.0f;
    fighter->rz = 0.0f;
    camera_start_track(58);
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_evil_scene,
                       g_opening_evil_scene_task_name);
    work = (StageWork *)(task + 1);
    task->wait = EVIL_SCENE_WAIT;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = s->cur;
    task->frames = 0;
    work->fighter = SEL.fighter;
    work->sel = s->cur;
    SEL.frame = 0;
    opening_claim_scene_side(work->sel);
    if (0) /* SHC regalloc barrier */
        s++;
    work->ang.x = 0.0f;
    work->ang.y = 0.0f;
    work->ang.z = 0.0f;
    work->pos.x = 0.0f;
    work->pos.y = 0.0f;
    work->pos.z = 0.0f;
    work->scale.x = 1.0f;
    work->scale.y = 1.0f;
    work->scale.z = 1.0f;
    work->unk_14 = work->unk_18 = work->unk_1C = 0.0f;
    fade_start(SC_FADE_CLAMP_FROM_BLACK, 10);
    opening_reset_evil_ring();
    s->unk_0920 = 1.0f;
    /* The pieces; the later half rises faster. */
    for (i = 0; i < PIECE_COUNT; i++) {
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
    for (i = 0; i < LARGE_PIECES; i++) {
        g_evil_scene_pieces[i].vel.y = rand_lfsr_unit() * 0.25f;
        g_evil_scene_pieces[i].vel.x = 0.0f;
        g_evil_scene_pieces[i].vel.z = 0.0f;
    }
    for (i = LARGE_PIECES; i < PIECE_COUNT; i++) {
        g_evil_scene_pieces[i].vel.y = rand_lfsr_unit() * 0.45f + 0.05f;
        g_evil_scene_pieces[i].vel.x = 0.0f;
        g_evil_scene_pieces[i].vel.z = 0.0f;
    }
}

/* Runs the "evil" scene: a column grows out of the ground until frame 248, with pieces that rise round it, and
 * from frame 190 the ring spreads. It ends in white. */
void opening_update_evil_scene(void)
{
    SceneState *state = &g_opening_state;
    Task *task = g_task_current;
    StageWork *work = (StageWork *)g_task_current_work;
    int sel = work->sel;
    int frame = state->slot[sel].frame;
    Fighter *fighter = &g_fighters[work->fighter];
    Task *child;
    SceneCamera *view;
    SceneModel *model;
    Vec3 *ang;
    Vec3 *position;
    Vec3 *scale;
    Mtx *matrix;
    Leaf *leaf;
    Leaf *piece;
    Leaf *end;
    int i;

    if (frame == 0) {
        g_evil_scene_rise_speed = 0.01f;
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_spawn_clouds_task,
                            g_opening_cloud_spawner_task_name);
        child->frames = 0;
    }
    opening_draw_evil_background(frame);
    /* The column gets taller and thinner. */
    scale = &work->scale;
    if (frame < EVIL_RISE_END) {
        state->unk_0920 += g_evil_scene_rise_speed;
        g_evil_scene_rise_speed += 0.00048f;
        scale->x -= 0.002f;
        scale->z -= 0.002f;
    } else {
        scale->x += 0.001f;
        scale->z += 0.001f;
    }
    if (frame == 2)
        opening_start_vibration(242, -2, 30);
    if (frame == EVIL_RISE_END)
        opening_start_vibration(130, 7, 30);
    if (frame == 25)
        midi_play_event(11);
    if (frame > 10) {
        view = &g_render_state;
        ang = &work->ang;
        position = &work->pos;
        scale = &work->scale;
        model = state->model[1];
        matrix = model->mtx;
        if (0) /* SHC regalloc barrier */
            fighter = task;
        math_mtx_rot_zyx(matrix, ang->x, ang->y, ang->z);
        matrix->m30 = position->x;
        matrix->m31 = position->y;
        matrix->m32 = position->z;
        matrix->m03 = scale->x;
        matrix->m13 = state->unk_0920;
        matrix->m23 = scale->z;
        matrix->m33 = 1.0f;
        /* The pieces, one matrix each. */
        leaf = g_evil_scene_pieces;
        matrix = model->mtx + 2;
        for (piece = leaf + 2; piece < leaf + PIECE_COUNT; piece++, matrix++) {
            math_mtx_rot_zyx(matrix, 0.0f, 0.0f, 0.0f);
            matrix->m30 = position->x;
            matrix->m31 = piece->pos.y;
            matrix->m32 = position->z;
            matrix->m03 = 1.0f;
            matrix->m13 = piece->scale.y;
            matrix->m23 = 1.0f;
            matrix->m33 = 1.0f;
            piece->scale.y += piece->grow.y;
            piece->pos.y += piece->vel.y;
            piece->step.y += 0.002f;
        }
        model_draw_shape(model, &view->view[1]);
        /* The ground. */
        model = state->model[0];
        matrix = model->mtx;
        for (i = 0; i < 2; matrix++, i++) {
            math_mtx_rot_zyx(matrix, 0.0f, 0.0f, 0.0f);
            matrix->m30 = matrix->m31 = matrix->m32 = 0.0f;
            matrix->m03 = 1.0f;
            matrix->m13 = 1.0f;
            matrix->m23 = 1.0f;
            matrix->m33 = 1.0f;
        }
        model_draw_shape(model, &view->view[1]);
    }
    if (frame > 190)
        opening_draw_evil_ring();
    /* The movie went on to another scene, or was stopped. */
    if (task->param != state->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (state->stop_requested) {
        state->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    if (frame > 1 && frame < EVIL_SCENE_END) {
        fighter->character = SC_CHAR_MITSURUGI;
        g_camera_state.mode = SC_CAM_WIDE_LIMIT;
        camera_play_track(fighter, (float)frame + 1.0f);
    }
    if (0) /* SHC regalloc barrier */
        g_camera_state.mode = SC_CAM_FOLLOW_2P;
    task->frames++;
    state->slot[sel].frame++;
    if (frame == 351)
        fade_start(SC_FADE_TO_WHITE, 30);
}

void opening_set_inferno_model_pose(int pose)
{
    Panel *panel;
    int i;

    if (pose < 0 || pose > 1)
        return;
    for (i = 0; i < MODEL_COUNT; i++) {
        g_inferno_scene_models[i].cur.x = g_opening_inferno_model_positions[i][pose].x / 10.0f;
        g_inferno_scene_models[i].cur.y = g_opening_inferno_model_positions[i][pose].y / 10.0f;
        g_inferno_scene_models[i].cur.z = g_opening_inferno_model_positions[i][pose].z / 10.0f;
    }
    for (i = 0; i < MODEL_COUNT; i++) {
        g_inferno_scene_models[i].rot.x = g_opening_inferno_model_angles[i][pose].x / 360.0f;
        g_inferno_scene_models[i].rot.y = g_opening_inferno_model_angles[i][pose].y / 360.0f;
        g_inferno_scene_models[i].rot.z = g_opening_inferno_model_angles[i][pose].z / 360.0f;
    }
}

void opening_reset_inferno_first_model(void)
{
    Panel *panel = g_inferno_scene_models;

    panel->cur.x = panel->start.x;
    panel->cur.y = panel->start.y;
    panel->cur.z = panel->start.z;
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
    struct {
        int a[6];
    } unk_24;
} RunWork;

extern char g_opening_fire_scene_task_name[];
extern char *g_effect_pool;
extern void opening_update_inferno_scene(void);
extern int archive_get_entry(int file, int index);
extern void effect_load_boss_textures(Fighter *p, int a, char *b);
extern void effect_pool_init(void);

/* Draws a black square of half a metre on the ground at x, z. */
void opening_draw_ground_quad(float x, float z)
{
    register unsigned int page;
    Vec4 *corner;
    GroundQuad *quad;
    GroundQuad work;
    Mtx view_world;
    Vec4 out[4];
    unsigned int i;
    unsigned int color;
    float half;
    unsigned int *head;
    unsigned int *address;
    Mtx *world;
    Vertex *vertex;

    quad = &work;
    world = &quad->m;
    half = 0.25f;
    /* The square, moved to its place and projected. */
    quad->v[0].x = -0.25f;
    quad->v[0].y = 0.0f;
    quad->v[0].z = -0.25f;
    quad->v[0].w = 1.0f;
    quad->v[1].x = half;
    quad->v[1].y = 0.0f;
    quad->v[1].z = -0.25f;
    quad->v[1].w = 1.0f;
    quad->v[2].x = -0.25f;
    quad->v[2].y = 0.0f;
    quad->v[2].z = half;
    quad->v[2].w = 1.0f;
    quad->v[3].x = half;
    quad->v[3].y = 0.0f;
    quad->v[3].z = half;
    quad->v[3].w = 1.0f;
    quad->y = 0.0f;
    quad->x = x;
    quad->z = z;
    quad->rot_z = 0.0f;
    quad->rot_y = 0.0f;
    quad->rot_x = 0.0f;
    math_mtx_rot_zyx(world, 0.0f, 0.0f, 0.0f);
    world->m30 = quad->x;
    world->m31 = quad->y;
    world->m32 = quad->z;
    math_mtx_mul(&view_world, &g_view_matrix, world);
    ld_ext(&view_world);
    if (0) /* SHC regalloc barrier */
        stage_light_set(0);
    for (i = 0; i < 4; i++)
        render_project_to_screen(&quad->v[i], &out[i]);
    if (0) /* SHC regalloc barrier */
        stage_light_set(0);
    address = (unsigned int *)g_vertex_buffer_desc;
    /* Write through the store queue at the end of the vertex buffer. */
    QACR0 = QACR1 = *address >> 24;
    head = (unsigned int *)((*address & QUEUE_OFFSET) | STORE_QUEUE);
    head[0] = SC_PCW_COLOR_STRIP;
    head[1] = 0x88800000;
    head[2] = 0x209000C0;
    head[3] = 0;
    prefetch(head);
    head += 8;
    vertex = (Vertex *)head;
    vertex[0].command = vertex[1].command = SC_TA_VERTEX;
    corner = &out[0];
    vertex->x = corner->x;
    vertex->y = corner->y;
    vertex->z = corner->z;
    color = SC_COLOR_BLACK;
    if (0) /* SHC regalloc barrier */
        color++;
    vertex->color = color;
    prefetch(vertex);
    corner = &out[1];
    vertex++;
    vertex->x = corner->x;
    vertex->y = corner->y;
    vertex->z = corner->z;
    vertex->color = color;
    prefetch(vertex);
    corner = &out[2];
    vertex++;
    vertex->x = corner->x;
    vertex->y = corner->y;
    vertex->z = corner->z;
    vertex->color = color;
    prefetch(vertex);
    vertex++;
    vertex->command = SC_TA_VERTEX_END;
    corner = &out[3];
    vertex->x = corner->x;
    vertex->y = corner->y;
    vertex->z = corner->z;
    vertex->color = color;
    prefetch(vertex);
    vertex++;
    color <<= 2;
    page = color & *address;
    page |= (unsigned int)vertex & QUEUE_OFFSET;
    *address = page;
}

void opening_update_inferno_light(int frame)
{
    StageLightKeys *keys;

    if (frame > LIGHT_LAST_FRAME)
        frame = LIGHT_LAST_FRAME;
    keys = &g_opening_inferno_light;
    if (frame < LIGHT_RISE_FRAMES) {
        keys->key0_saturation += 22;
        keys->key0_hue -= 11;
        keys->key10_value += 82;
    }
    if (frame > LIGHT_RISE_FRAMES)
        keys->key10_value += 41;
    stage_light_set(keys);
    stage_light_update(g_stage_light_sets);
}

void opening_reset_inferno_light(void)
{
    StageLightKeys *keys = &g_opening_inferno_light;

    keys->key0_hue = 967;
    keys->key0_saturation = 3584;
    keys->key1_hue = 114;
    keys->key1_saturation = 3584;
    keys->key10_value = 0;
}

void opening_init_inferno_scene(void)
{
    SceneState *scene = &g_opening_state;
    SceneArc *arc = &scene->human_files;
    int side = scene->slot[scene->cur].fighter;
    Fighter *fighter = &g_fighters[side];
    Task *task;
    RunWork *w;
    int i;

    fighter->px = fighter->py = fighter->pz = 0.0f;
    fighter->rx = fighter->ry = fighter->rz = 0.0f;
    camera_reset();
    camera_start_track(59);
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_update_inferno_scene,
                       g_opening_fire_scene_task_name);
    w = (RunWork *)(task + 1);
    task->wait = INFERNO_SCENE_WAIT;
    task->state = SC_TASK_RUNS_FOR_TIME;
    task->param = scene->cur;
    task->frames = 0;
    w->fighter = scene->slot[scene->cur].fighter;
    w->sel = scene->cur;
    scene->slot[scene->cur].frame = 0;
    opening_claim_scene_side(w->sel);
    for (i = 0; i < MODEL_COUNT * sizeof(int); i += sizeof(int))
        *(int *)((char *)&w->unk_24 + i) = 0;
    fade_start(SC_FADE_NONE, 0);
    g_effect_pool = scene->image_buffers[side];
    fighter->character = SC_CHAR_INFERNO;
    fighter->active = 1;
    fighter->costume = SC_COSTUME_EXTRA;
    effect_load_boss_textures(fighter, archive_get_entry((int)arc->archive, 5),
                              scene->image_buffers[1 - side]);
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

/* Runs the last scene. Until frame 254 Inferno moves in a light that swells and fades, with an aurora and streaks;
 * from 255 six models appear one after the other, each with a sound; from 378 the title logo stands before a glow
 * until the picture goes black. */
void opening_update_inferno_scene(void)
{
    SceneState *state = &g_opening_state;
    Task *task = g_task_current;
    StageWork *work = (StageWork *)g_task_current_work;
    int frame = ((SceneSlot *)((char *)state + 1180))[work->sel].frame;
    int sel = work->sel;
    Fighter *fighter = &g_fighters[work->fighter];
    float top = 1.6f;
    CameraState *cam = &g_camera_state;
    Task *child;
    SceneCamera *view;
    SceneModel *model;
    Mtx *matrix;
    float time;
    int i;
    unsigned int j;
    Vec3 *position;
    Vec3 *rot;
    System *sys;

    if (frame == 391) {
        cam->mode = SC_CAM_WIDE_LIMIT;
        cam->distance = top;
        cam->pitch = 0.0f;
        cam->yaw = 0.0f;
        cam->roll = 0.0f;
        cam->target_x = 0.0f;
        cam->target_y = 0.0f;
        cam->target_z = 0.0f;
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, opening_spawn_light_rays_task,
                            g_opening_light_ray_spawner_task_name);
        if (0) { /* SHC regalloc barrier */
            task->frames = 0;
            return;
        }
        child->param = 0;
        child->frames = 0;
    } else if (0) /* SHC regalloc barrier */
        task_destroy(task, SC_TASK_END);
    /* The six models. */
    if (time = frame, frame >= POSE_END && frame < FLIGHT_END) {
        view = &g_render_state;
        if (frame == POSE_END)
            task->frames = 0;
        if (frame == POSE_END)
            opening_set_inferno_model_pose(0);
        else
            opening_set_inferno_model_pose(1);
        for (i = 0; i < MODEL_COUNT; i++) {
            if (g_opening_inferno_cue_frames[i] < frame) {
                model = state->model[i + 1];
                position = &g_inferno_scene_models[i].cur;
                rot = &g_inferno_scene_models[i].rot;
                matrix = model->mtx;
                for (j = 0; j < state->nmtx[i + 1]; j++, matrix++) {
                    math_mtx_rot_zyx(matrix, rot->x, rot->y, rot->z);
                    matrix->m30 = position->x;
                    matrix->m31 = position->y;
                    matrix->m32 = position->z;
                    matrix->m03 = matrix->m13 = matrix->m23 = 1.0f;
                    matrix->m33 = 1.0f;
                }
                model_draw_shape(model, &view->view[1]);
            }
        }
        camera_start_track(80);
        camera_play_track(fighter, time - (float)POSE_END);
    }
    /* Sound and vibration when each one appears. */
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
    /* The title logo. */
    if (frame == FLIGHT_END) {
        cam->mode = SC_CAM_WIDE_LIMIT;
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
    if (frame == FLIGHT_END + 1)
        fade_start(SC_FADE_FROM_WHITE, 22);
    if (frame == FLIGHT_END + 1)
        title_logo_glow_start(0.0f, 0.0f, -4.5f, 4.0f, 10.0f, 140.0f);
    if (frame >= FLIGHT_END + 1) {
        view = &g_render_state;
        model = state->model[0];
        if (0)
            ; /* SHC regalloc barrier */
        matrix = model->mtx;
        for (j = 0; j < state->nmtx[0]; j++, matrix++) {
            math_mtx_rot_zyx(matrix, 0.185f, 0.01f, 0.0f);
            matrix->m30 = matrix->m31 = matrix->m32 = 0.0f;
            matrix->m03 = matrix->m13 = matrix->m23 = 1.0f;
            matrix->m33 = 1.0f;
        }
        model_draw_shape(model, &view->view[1]);
        if (cam->distance < top)
            cam->distance += 0.1f;
        else
            cam->distance = top;
        if (frame >= LIGHT_START)
            opening_update_inferno_light(frame - LIGHT_START);
    }
    if (frame == 383)
        opening_start_vibration(88, 4, 16);
    if (frame == SCENE_FADE)
        fade_start(SC_FADE_TO_BLACK, 48);
    /* The movie went on to another scene, or was stopped. */
    if (task->param != state->cur)
        task_destroy(task, SC_TASK_END_TREE);
    if (state->stop_requested) {
        state->stop_requested = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    task->frames++;
    sys = &g_system;
    /* Inferno; the two later pairs of brightness settings replace the first ones. */
    if (frame > 0 && frame < POSE_END) {
        sys->effects_on = 1;
        opening_pose_fighter(fighter, (char *)45, 2, frame + 1, 1);
        if (0) /* SHC regalloc barrier */
            sys->scene_brightness = SCENE_BRIGHTNESS;
        if (frame >= 1 && frame <= 24)
            sys->scene_brightness = math_sin_turns(time / 96.0f) * SCENE_BRIGHTNESS;
        if (frame > 24)
            sys->scene_brightness =
                math_sin_turns((time - 24.0f) / 920.0f + 0.25f) * SCENE_BRIGHTNESS;
        if (frame >= 1 && time <= 60.0f)
            sys->scene_brightness = math_sin_turns(time / 240.0f) * SCENE_BRIGHTNESS;
        if (time > 60.0f)
            sys->scene_brightness =
                math_sin_turns((time - 60.0f) / 776.0f + 0.25f) * SCENE_BRIGHTNESS;
        sys->light_level = 1.0f;
        if (frame == 5)
            state->work_top =
                title_aurora_create(&g_texture_table[state->tex[1]], state->work_top, 251);
        if (frame == 20) {
            title_light_streaks_start(&g_fighter_model_bones[fighter->side].pose->bone4_pos, 50,
                                      180.0f);
            if (0) /* SHC regalloc barrier */
                debug_log_stub(0);
            if (0) /* SHC regalloc barrier */
                time = 0.01f;
        }
        fighter->active = 1;
        cam->mode = SC_CAM_WIDE_LIMIT;
        cam->max_distance = 3000.0f;
        camera_play_track(fighter, (float)(unsigned int)task->frames + 1.0f);
    } else {
        sys->effects_on = 0;
        fighter->active = 0;
    }
    state->slot[sel].frame++;
}
