/* @unit 8c03c020-8c03c680 @fill 00 -round=zero -speed */
/* The drifting stage: carries the ring along a path, sways the camera, and draws the scenery that goes by. */
#define g_render_state unused_draw /* the header has the short form of the work */
#include "game/model_draw.h"
#include "game/sc_gameplay_defs.h"
#undef g_render_state

/* The whole drawing work */
typedef struct {
    int unk_00[8];
    float depth; /* 0x20 */
    int unk_24[3];
    Point *place; /* 0x30 */
    int unk_34[6];
    int scale; /* 0x4C */
    Light *lit; /* 0x50 */
    Matrix view; /* 0x54 */
    char unk_0094[0xC0];
    Matrix far; /* 0x154 */
    char unk_0194[0x80];
    int blend; /* 0x214 */
    char unk_0218[0x1CC];
    Matrix place_turn, light_turn; /* 0x3E4 */
    char unk_0464[0x290];
    int *lists; /* 0x6F4 */
    char unk_06F8[0x6C];
    Texture textures[16]; /* 0x764 */
} Draw;

typedef struct {
    int unk_00[10];
    float step, speed; /* 0x28 */
    Matrix turn; /* 0x30 */
} Stage;
/* Points the store queue at a list and gives the address to write to */
#define OPEN(at) ((int *)(((QACR0 = QACR1 = (at) >> 24), (at)&0x3ffffff) | 0xe0000000))

extern Draw g_render_state;
extern Stage g_stage_drift;
extern void kmSetFogTable(float *);
extern void kmSetFogDensity(int);
extern void *memset(void *, int, int);
extern void math_mtx_rot_zyx(Matrix *, float, float, float);
extern void render_set_ground_matrix(Matrix *);
extern int render_emit_strips(int *, Strip **, int *);

Stage *stage_drift_get_state(void)
{
    return &g_stage_drift;
}

#define DEPTH_DIVISOR 16.0f
#define FOG_DENSITY 0xff07
#define STEP 0.25f
#define SPEED 0.0104166666f

/* Fills the fog table and puts the stage back to its first place. */
int stage_drift_init(int stage)
{
    Draw *draw = &g_render_state;
    float table[128];
    int i;
    float *to;

    *(int *)0xa05f80b0 = 0;
    *(int *)0xa05f80b4 = 0;
    for (to = table, i = 40; i > -88; i--) {
        float depth = (float)i / DEPTH_DIVISOR;
        if (depth < 0.0f)
            depth = 0.0f;
        else if (depth > 1.0f)
            depth = 1.0f;
        *to = depth;
        to++;
    }
    kmSetFogTable(&table[0]);
    kmSetFogDensity(FOG_DENSITY);
    memset(&g_stage_drift, 0, 112);
    g_stage_drift.step = STEP;
    g_stage_drift.speed = SPEED;
    math_mtx_rot_zyx(&g_stage_drift.turn, 0.0f, 0.25f, 0.0f);
    g_stage_drift.turn.x = draw->place->x;
    g_stage_drift.turn.y = 1.0f;
    g_stage_drift.turn.z = draw->place->z;
    render_set_ground_matrix(&g_stage_drift.turn);
    return stage;
}

/* Sends the strips of a model with shadows on it to the picture lists. */
void stage_drift_draw_strips(Draw *draw, Strip *strip)
{
    int *lists = draw->lists;

    while (strip->count) {
        int list = strip->flags & 64 ? 2 : 0;
        int *word;
        int *to, end;

        to = OPEN(lists[list]);
        word = draw->textures[strip->flags & 15].word;
        to[0] = word[0];
        to[1] = word[1];
        to[2] = word[2] & 0x327ffff | (strip->flags & 16 ? 0x80000 : 0) |
                (strip->flags & 64 ? 0x84100000 : 0x20080000) |
                (strip->flags & 128 ? 0 : 0x14000000);
        to[3] = (strip->flags & 48) << 23 | word[3];
        prefetch(to);
        to += 8;
        end = render_emit_strips(to, &strip, &draw->scale);
        lists[list] = (lists[list] & SC_SQ_KEEP_MASK) + (end & SC_SQ_ADDRESS_MASK);
    }
}

extern int g_system_paused;
extern int stage_light_ground_group(Draw *, Group *);
#define fsca(a, s, c) _builtin_fsca(a, s, c)
typedef struct {
    char unk_000[0x370];
    float side, up, front;
} Joints;
typedef struct {
    char unk_0000[0x1D4];
    Joints *joints;
    char unk_01D8[0x4404];
} Model;
typedef struct {
    int time, unk_04, unk_08;
    int side; /* 0x0C */
    int step, path; /* 0x10 */
    int angle; /* 0x18 */
    int unk_1C[3];
    float stride, sway; /* 0x28 */
    Matrix turn; /* 0x30 */
} Walk;
#define g_stage_drift (*(Walk *)&g_stage_drift)
typedef struct {
    char unk_00[0xB8];
    float pitch_offset, yaw_offset, roll_offset;
} Camera;
extern Model g_fighter_models[2];
extern signed char g_stage_drift_paths[][32];
extern Camera g_camera_state;
extern float math_atan2_turns(float, float);
extern void math_mtx_rot_zxy_bams(Matrix *, int, int, int);

#define PITCH_OFFSET_SCALE 0.8f
#define X_LIMIT 25.0f

/* Walks the light of the stage along its path, which splits by the side the fighters are on. */
void stage_drift_update(Draw *draw)
{
    float sine, cosine;
    float middle, x, z, turn, mean;
    int next, a, b;
    float spare[12];

    g_stage_drift.time++;
    middle = (g_fighter_models[0].joints->side + g_fighter_models[1].joints->side) / 2.0f;
    mean = (g_fighter_models[0].joints->front + g_fighter_models[1].joints->front) / 2.0f;
    g_stage_drift.side = middle > 0.0f;
    next = g_stage_drift_paths[g_stage_drift.path][g_stage_drift.step];
    if (next < 0) {
        g_stage_drift.path =
            g_stage_drift_paths[g_stage_drift.path][1 + g_stage_drift.step + g_stage_drift.side];
        next = g_stage_drift_paths[g_stage_drift.path][g_stage_drift.step = 0];
    }
    x = draw->place[next].x - g_stage_drift.turn.x;
    z = draw->place[next].z - g_stage_drift.turn.z;
    turn = -math_atan2_turns(x, z) + 0.5f;
    x = x * x + z * z;
    a = (int)(turn * SC_ANGLE_UNITS) - g_stage_drift.angle;
    a = a << 16 >> 16;
    g_stage_drift.angle += a >> 5;
    fsca(g_stage_drift.angle, &sine, &cosine);
    g_stage_drift.turn.x += sine * g_stage_drift.stride;
    g_stage_drift.turn.z -= cosine * g_stage_drift.stride;
    fsca(g_stage_drift.time * 0xf1, &sine, &cosine);
    a = sine * 384.0f;
    g_camera_state.pitch_offset = cosine * g_stage_drift.sway * PITCH_OFFSET_SCALE;
    fsca(g_stage_drift.time * 0x89, &sine, &cosine);
    b = sine * 512.0f;
    g_camera_state.roll_offset = cosine * g_stage_drift.sway;
    math_mtx_rot_zxy_bams(&g_stage_drift.turn, a, -g_stage_drift.angle, b);
    g_stage_drift.turn.y = 1.0f;
    render_set_ground_matrix(&g_stage_drift.turn);
    if (x < X_LIMIT)
        g_stage_drift.step++;
}

typedef struct {
    Strip *strips;
    Point *points;
    unsigned short first, count;
    int unk_0C[2];
    float x, y, z; /* 0x14 */
} Placard;
typedef struct {
    char unk_00[14];
    unsigned char groups, unk_0F;
    int unk_10[4];
    Placard group[1];
} Scene;

/* Draws the far things of the stage that are near enough. */
void stage_drift_draw_scenery(Draw *draw, Scene *scene)
{
    Point spare, at, to;
    Placard *group;
    int i;

    if (!g_system_paused)
        stage_drift_update(draw);
    group = &scene->group[4];
    at.w = 1.0f;
    for (i = 0; i < scene->groups; i++, group++) {
        if (!group->first)
            continue;
        at.x = group->x;
        at.y = group->y;
        at.z = group->z;
        ld_ext(&draw->far);
        ftrv(&at, &to);
        if (to.z > 0.0f)
            to.z /= 2.0f;
        else
            to.z *= 4.0f;
        if (to.x * to.x + to.z * to.z > 6400.0f)
            continue;
        if (stage_light_ground_group(draw, (Group *)group))
            stage_drift_draw_strips(draw, group->strips);
    }
}
