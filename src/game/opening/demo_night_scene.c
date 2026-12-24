/* @unit 8c08e0a0-8c08f2a0 -round=zero -speed */
/* Opening demo: the night scene with its sky, glare, flash and light curtain. */
#include "game/stage_task.h"
#include "game/sc_ui_defs.h"

/* The scene is cut by its own clock: each shot starts at one of these frames. */
#define FIRST_SHOT 92
#define SECOND_SHOT 132
#define THIRD_SHOT 134
#define FOURTH_SHOT 172
#define FIFTH_SHOT 174
#define SIXTH_SHOT 184
#define SEVENTH_SHOT 202
#define EIGHTH_SHOT 210
#define LAST_SHOT 216
#define SCENE_END 433
#define CAMERA_FIXED 22 /* camera mode: the scene sets the position itself */
#define AWAY 100.0f /* moves a model out of sight */
#define QUARTER_TURN 0.25f
#define GLARE_SIZE 4.5f
#define GLARE_DEPTH -8.0f
#define SKY_TOP_COLOR 0xFFED1010
#define SKY_BOTTOM_COLOR 0xFF050101
#define SKY_TSP 0x20200000
#define GLARE_PCW 0x8080000F
#define GLARE_TSP 0xB020ED
#define TEXTURE_SIZE 256

#define BACKDROP_DEPTH 0.001f /* behind everything else */
#define WEAPON_BONE 0x1800 /* offset of the weapon bone in the pose matrices */

typedef struct {
    unsigned short start;
    short length, mode;
} Step;

typedef struct {
    Step *step;
    int covers;
    float level, slope;
} Fade;

typedef struct {
    int unk_000[201];
    short red, green, blue; /* 0x324, first layer */
    short unk_32A[3];
    short red2, green2, blue2; /* 0x330, second layer */
} Screen;

typedef struct {
    int mode[18];
    float x, y, z;
    int unk_54;
    float distance;
    int unk_5C[3];
    float pitch;
    int unk_6C[4];
    float yaw;
    int unk_80[10];
    float unk_A8;
} Camera;

typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    float unk_00, unk_04, phase;
    short unk_0C;
    char unk_0E, unk_0F, unk_10, unk_11, unk_12, unk_13;
    void *packet; /* 0x14 */
    unsigned char inner_blue, inner_green, inner_red, alpha;
    unsigned char blue, green, red, unk_1F;
    int unk_20[4];
    Vec4 corner[4]; /* 0x30 */
    int unk_70[2];
    unsigned int parameter, isp, tsp, texture; /* 0x78 */
    int unk_88[4];
    float angle, speed; /* 0x98 */
    unsigned char base_alpha;
    float x, y, z, w; /* 0xA4 */
} Glare;

#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))

typedef struct {
    int unk_00[2];
    unsigned int format;
    int unk_0C[4];
    unsigned int address;
    int unk_20[8];
} Texture;
typedef struct {
    char unk_00[16];
    char *unk_10;
} SceneCam;
typedef struct {
    int time;
    int unk_04[4];
} SceneSlot;
typedef struct {
    int v;
} Cell;
typedef struct {
    char unk_000[1180];
    int time;
} SlotView;
typedef struct {
    char unk_000[256];
    SceneCam cameras[1];
    char unk_114[804 - 276];
    int current_slot;
    char unk_328[944 - 808];
    int texture; /* 0x3B0 */
    char unk_3B4[1180 - 948];
    int slot[35][5]; /* 0x49C, first word: frame */
    char unk_758[1896 - 1880];
    int stop;
} Scene;

extern Task *g_task_current;
extern Scene g_opening_state;
extern Texture g_texture_table[];
extern char k_task_name_demo_night_glare[];
extern float rand_lcg_unit(void);
extern Fade *g_task_current_work;
extern Screen g_system;
extern int g_system_fighter_draw_mode[];
extern Camera g_camera_state;
extern Step g_demo_flash_steps[];
extern char k_task_name_demo_flash[];
extern int rand(void);
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern void math_mtx_rot_zyx(Mtx *matrix, float x, float y, float z);
extern void task_destroy(Task *task, int mode);
extern Task *task_create(int group, int priority, void (*update)(void), char *name);

void demo_night_set_camera(Mtx *matrix, Vec3 *angle, int time)
{
    Camera *camera;
    float sway;

    angle->y = 0;
    angle->x = -0.25f - (FIRST_SHOT - time) * 0.0005434782f;
    angle->z =
        (time < 64 ? (math_sin_turns(0.5f + time * 0.00390625f) + 1.0f) * 0.015f : 0) + -0.25f;
    matrix->f[12] = 0;
    matrix->f[13] = 0.5f;
    matrix->f[14] = 1.2f - time * 0.010869565f;
    math_mtx_rot_zyx(matrix, angle->x, angle->y, angle->z);
    camera = &g_camera_state;
    camera->mode[0] = 23;
    camera->distance = 2.8f;
    camera->z = 0;
    camera->y = 0;
    camera->x = 0;
    camera->distance = 2.8f;
    camera->unk_A8 = 0;
    camera->yaw = 0;
    camera->pitch = 0;
    g_system_fighter_draw_mode[0] = 1;
}

void demo_flash_update(void)
{
    Task *task = g_task_current;
    Fade *fade = g_task_current_work;
    Screen *screen = &g_system;
    Step *step;
    float level;

    task = g_task_current;
    fade = g_task_current_work;
    step = fade->step;
    task->param++;
    screen = &g_system;
    if (task->wait > 0) {
    again:
        level = SC_COLOR_MAX_F - fade->level;
        if (level < 0)
            level = 0;
        else if (level > SC_COLOR_MAX_F)
            level = SC_COLOR_MAX_F;
        if (!fade->covers) {
            screen->red = 0;
            screen->green = 0;
            screen->blue = level;
            screen->red2 = 0;
            screen->green2 = 0;
            screen->blue2 = 0;
        } else {
            screen->red = 0;
            screen->green = 0;
            screen->blue = SC_COLOR_MAX;
            screen->red2 = 0;
            screen->green2 = 0;
            screen->blue2 = (SC_COLOR_MAX_F - level) / 3.0f;
        }
        fade->level -= fade->slope;
    } else if (task->param >= (unsigned)*(short *)&step->start) {
        task->wait = step->length;
        fade->level = 200.0f;
        fade->slope = fade->level / step->length;
        fade->covers = step->mode;
        step++;
        goto again;
    } else {
        screen->red = 0;
        screen->green = 0;
        screen->blue = SC_COLOR_MAX;
        screen->red2 = 0;
        screen->green2 = 0;
        screen->blue2 = 0;
        if (step->length == 0) {
            task_destroy(task, SC_TASK_END);
            return;
        }
    }
    fade->step = step;
}

void demo_flash_reset(void)
{
    Screen *screen = &g_system;

    screen->red = 0;
    screen->green = 0;
    screen->blue = SC_COLOR_MAX;
    screen->red2 = 0;
    screen->green2 = 0;
    screen->blue2 = 0;
}

void demo_flash_start(void)
{
    Task *task = task_create(SC_TASK_KIND_NO_DRAW, 1, demo_flash_update, k_task_name_demo_flash);

    if (task)
        *(Step **)(task + 1) = g_demo_flash_steps;
}

void demo_night_glare_update(void)
{
    Task *task = g_task_current;
    Glare *work = (Glare *)g_task_current_work;
    float level;

    if (task->param == 1)
        work->phase += work->speed * (RANDOM(0.06f) + 0.06f);
    else
        work->phase -= work->speed * (RANDOM(0.41415925f) + 0.31415927f);
    work->z += rand_lfsr_unit() * 0.00765f + 0.0195652155f;
    task->pos.x = work->x;
    task->pos.y = work->y;
    task->pos.z = work->z;
    work->unk_0E = 1;
    work->angle -= rand_lfsr_unit() * 0.0173205081f;
    work->angle -= math_floor(work->angle);
    level = (math_sin_turns(work->angle) + 1.0f) * 40.0f;
    work->alpha = work->base_alpha;
    work->inner_red = work->inner_green = work->inner_blue = 200;
    work->red = level;
    work->green = level * 0.511f + (math_sin_turns(work->angle * 11.12f) + 1.0f) * 4.0f;
    work->blue = level * 0.22360679f;
}

/* Start the two layers of the glare. */
/* The "if (0)" lines here and below emit no code: they only settle register and stack-slot order. */
void demo_night_glare_create(void)
{
    Task *task = g_task_current;
    Scene *scene = &g_opening_state;
    Texture *texture = &g_texture_table[scene->texture];
    Task *child;
    Glare *work;
    Vec4 corner[4];
    int i, j;

    corner[0].x = -GLARE_SIZE;
    if (0) {
        corner[2];
    } /* SHC regalloc barrier */
    corner[0].y = -GLARE_SIZE;
    if (0) {
        child;
    } /* SHC regalloc barrier */
    corner[0].z = GLARE_DEPTH;
    corner[0].w = 1.0f;
    if (0) {
        child;
    } /* SHC regalloc barrier */
    corner[1].x = GLARE_SIZE;
    corner[1].y = -GLARE_SIZE;
    corner[1].z = GLARE_DEPTH;
    corner[1].w = 1.0f;
    corner[2].x = -GLARE_SIZE;
    corner[2].y = GLARE_SIZE;
    corner[2].z = GLARE_DEPTH;
    corner[2].w = 1.0f;
    corner[3].x = GLARE_SIZE;
    corner[3].y = GLARE_SIZE;
    corner[3].z = GLARE_DEPTH;
    corner[3].w = 1.0f;
    if (task->frames == 0) {
        if (0)
            *(int *)&corner[2] = i; /* SHC regalloc barrier */
        for (i = 0; i < 2; i++) {
            child = task_create(SC_TASK_KIND_FACE, 1, demo_night_glare_update,
                                k_task_name_demo_night_glare);
            if (child) {
                work = (Glare *)(child + 1);
                if (0)
                    work->x = 0.0f; /* SHC regalloc barrier */
                if (i == 0) {
                    j = 0;
                    while (j < 4) {
                        corner[j].x *= 1.1f;
                        corner[j].y *= 1.1f;
                        j++;
                    }
                }
                child->wait = task->param;
                child->param = i + 1;
                child->state = SC_TASK_RUNS_FOR_TIME;
                work->x = 0.0f;
                work->y = i * 0.02236058f;
                work->z = i * 0.765f + 2.8360677f;
                work->w = 1.0f;
                child->pos_w = 1.0f;
                work->angle = rand_lfsr_unit() * 0.35f;
                work->speed = 0.001f;
                work->base_alpha = 176;
                work->unk_0C = 2;
                work->unk_0E = 1;
                work->unk_10 = 4;
                work->unk_11 = 0;
                work->unk_12 = 0;
                work->unk_13 = 0;
                *(int *)&work->blue = 0;
                work->corner[0] = corner[0];
                work->corner[1] = corner[1];
                work->corner[2] = corner[2];
                work->corner[3] = corner[3];
                work->packet = &work->parameter;
                work->parameter = GLARE_PCW;
                work->isp = SC_ISP_DEPTH_GREATER;
                work->tsp = (i == 0 ? 0x20000000 : SC_BLEND_ADD) | GLARE_TSP;
                work->texture =
                    (texture->address >> 3 & SC_TCW_ADDRESS) | texture->format | 0x2000000;
                work->unk_00 = 0.0f;
                work->unk_04 = 0.0f;
                work->phase = rand_lcg_unit();
            }
        }
    }
    task->frames = task->frames + 1;
}

typedef struct {
    int unk_00;
    float x, y, unk_0C, fall_speed;
} Effect;

typedef struct {
    float x, y, width, height, depth;
} Band;

extern Band g_demo_gradient_box;
extern unsigned int g_demo_gradient_colors[4];
extern void render_gradient_box(Band *band, unsigned int *colours, int mode, int flags);

void demo_night_sky_draw(void)
{
    Effect *work = (Effect *)g_task_current_work;
    Band *band = &g_demo_gradient_box;

    band->x = work->x;
    band->y = work->y;
    band->depth = 0.01f;
    band->width = SC_SCREEN_WIDTH_F;
    band->height = 1000.0f;
    g_demo_gradient_colors[0] = SKY_TOP_COLOR;
    g_demo_gradient_colors[1] = SKY_TOP_COLOR;
    g_demo_gradient_colors[2] = SKY_BOTTOM_COLOR;
    g_demo_gradient_colors[3] = SKY_BOTTOM_COLOR;
    render_gradient_box(band, g_demo_gradient_colors, SC_LIST_OPAQUE, SKY_TSP);
    work->y -= work->fall_speed;
}

typedef struct {
    int player;
    int unk_04;
    int slot; /* 0x08 */
    char unk_0C[52 - 12];
    Vec3 angle; /* 0x34 */
} Director;
typedef struct {
    char unk_0000[23564];
    int side; /* 0x5C0C */
    char unk_5C10[23960 - 23568];
    int active;
    char unk_5D9C[23980 - 23964];
    char *pose_matrices; /* 0x5DAC */
    char unk_5DB0[30908 - 23984];
    float px, py, pz; /* 0x78BC */
    char unk_78C8[0x86DC - 30920];
} Fighter;
typedef struct {
    char unk_0000[444];
    short unk_1BC, unk_1BE, unk_1C0;
    char unk_1C2[17884 - 450];
} FigurePart;
typedef struct {
    char unk_0000[444];
    short mood, time, blink;
    char unk_1C2[17884 - 450];
} Figure;

extern Fighter g_fighters[];
extern Figure g_fighter_models[];
extern char k_task_name_demo_night_glare_create[], k_task_name_demo_night_sky[];
extern void palette_load(char *a, int width, int height, int size);
extern void opening_pose_fighter_1p(int slot, int time, int c);
extern void opening_pose_fighter_2p(int slot, int time, int c);
extern void fade_start(int a, int b);
extern void opening_start_vibration(int a, int b, int c);

/* Runs one player's night scene by frame number: fades, camera moves and the player's place. */
void demo_night_scene_update(void)
{
    Task *task;
    Director *work;
    Scene *scene;
    int slot, time;
    Fighter *player;
    Camera *camera;
    Task *child;
    Effect *effect;
    Vec3 *angle;
    Mtx *matrix;
    char *image;
    SceneCam *cam;
    Figure *figure;

    scene = &g_opening_state;
    task = g_task_current;
    work = (Director *)g_task_current_work;
    time = ((SceneSlot *)((char *)scene + 1180))[slot = work->slot].time;
    player = &g_fighters[work->player];
    /* First frame: load the palette, start the glare and reset the camera. */
    if (camera = &g_camera_state, time == 0) {
        cam = scene->cameras;
        image = cam->unk_10;
        palette_load(image + 20, 256, 256, SC_PALETTE_OPAQUE);
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, demo_night_glare_create,
                            k_task_name_demo_night_glare_create);
        child->frames = 0;
        child->param = 91;
        child->wait = 91;
        child->state = SC_TASK_RUNS_FOR_TIME;
        camera->mode[0] = CAMERA_FIXED;
        camera->z = 0;
        camera->y = 0;
        camera->x = 0;
        camera->distance = 2.8f;
        camera->unk_A8 = 0;
        camera->yaw = 0;
        camera->pitch = 0;
        demo_flash_start();
    }
    /* Pose the fighter from the motion data. */
    if (time > 0) {
        player->active = 1;
        if (work->player == 0)
            opening_pose_fighter_1p(slot, time + 1, 0);
        else
            opening_pose_fighter_2p(slot, time + 1, 0);
    } else
        player->active = 0;
    /* Before the first shot: move and turn the weapon in front of a fixed camera. */
    if (time > 1 && time < FIRST_SHOT) {
        matrix = (Mtx *)(player->pose_matrices + WEAPON_BONE);
        angle = &work->angle;
        angle->y = 0;
        angle->x = -0.25f - (FIRST_SHOT - time) * 0.0005434782f;
        angle->z =
            (time < 64 ? (math_sin_turns(0.5f + time * 0.00390625f) + 1.0f) * 0.015f : 0) + -0.25f;
        matrix->f[12] = 0;
        matrix->f[13] = 0.5f;
        matrix->f[14] = 1.2f - time * 0.010869565f;
        math_mtx_rot_zyx(matrix, angle->x, angle->y, angle->z);
        camera->mode[0] = CAMERA_FIXED;
        camera->distance = 2.8f;
        camera->z = 0;
        camera->y = 0;
        camera->x = 0;
        camera->distance = 2.8f;
        camera->unk_A8 = 0;
        camera->yaw = 0;
        camera->pitch = 0;
    }
    if (time >= FIRST_SHOT && time <= SEVENTH_SHOT) {
        matrix = (Mtx *)(player->pose_matrices + WEAPON_BONE);
        matrix->f[13] = AWAY;
    }
    /* First shot: start the night sky and place the camera. */
    if (time == FIRST_SHOT) {
        child =
            task_create(SC_TASK_KIND_NO_DRAW, 1, demo_night_sky_draw, k_task_name_demo_night_sky);
        child->wait = 110;
        child->state = SC_TASK_RUNS_FOR_TIME;
        child->param = scene->current_slot;
        child->frames = 0;
        effect = (Effect *)(child + 1);
        effect->x = 0;
        effect->y = 0;
        effect->unk_0C = 0;
        effect->fall_speed = 2.0f;
    }
    if (time == FIRST_SHOT) {
        player->py = 0;
        camera->mode[0] = CAMERA_FIXED;
        camera->pitch = 0.01f;
        camera->yaw = 0.256f;
        camera->unk_A8 = 0;
        camera->x = 0.188f;
        camera->y = 1.58f;
        camera->z = -0.03567f;
        camera->distance = 0.3433f;
    }
    if (time >= FIRST_SHOT && time <= THIRD_SHOT - 1) {
        camera->mode[0] = CAMERA_FIXED;
        camera->x -= 0.001f;
        camera->z += 0.001f;
        if (time == 108)
            fade_start(SC_FADE_TO_BLACK, 45);
    }
    /* Second to seventh shots: camera cuts with short fades. */
    if (time >= SECOND_SHOT && time <= THIRD_SHOT - 1) {
        fade_start(SC_FADE_NONE, 0);
        camera->mode[0] = CAMERA_FIXED;
        camera->distance = 0.6f;
        camera->x = -0.2f;
        camera->y = 1.0f;
        camera->z = -0.3f;
        camera->unk_A8 = 0;
        camera->pitch = 0;
        camera->yaw = -0.22f;
    }
    if (time >= THIRD_SHOT && time <= FOURTH_SHOT) {
        fade_start(SC_FADE_NONE, 0);
        camera->mode[0] = CAMERA_FIXED;
        camera->y += 0.003f;
        if (time == 165)
            fade_start(SC_FADE_TO_BLACK, 45);
    }
    if (time == 171) {
        fade_start(SC_FADE_NONE, 0);
        camera->mode[0] = CAMERA_FIXED;
        camera->pitch = 0.002f;
        camera->unk_A8 = 0;
        camera->yaw = -0.13f;
    }
    if (time == FOURTH_SHOT) {
        camera->x = -0.1f;
        camera->y = 1.57f;
        camera->z = 0.15f;
        camera->distance = 0.4f;
    }
    if (time >= FIFTH_SHOT && time <= SIXTH_SHOT) {
        if (time == 180)
            fade_start(SC_FADE_TO_BLACK, 10);
    }
    if (time == 183) {
        camera->mode[0] = CAMERA_FIXED;
        camera->unk_A8 = 0;
        camera->pitch = 0;
        camera->yaw = 0.42f;
    }
    if (time == SIXTH_SHOT) {
        camera->distance = 0.8f;
        camera->x = 0;
        camera->y = 1.2f;
        camera->z = 0;
    }
    if (time == 185) {
        matrix = (Mtx *)(player->pose_matrices + WEAPON_BONE);
        matrix->f[13] = AWAY;
        player->py = 0;
        fade_start(SC_FADE_NONE, 0);
    }
    if (time == 196) {
        fade_start(SC_FADE_NONE, 0);
        camera->mode[0] = CAMERA_FIXED;
        camera->x = -0.1f;
        camera->y = 1.57f;
        camera->z = 0.15f;
        camera->pitch = 0.002f;
        camera->unk_A8 = 0;
        camera->yaw = 0.15f;
        camera->distance = 0.4f;
    }
    if (time == 201) {
        matrix = (Mtx *)(player->pose_matrices + WEAPON_BONE);
        matrix->f[13] = 0;
        fade_start(SC_FADE_NONE, 0);
        child = task_create(SC_TASK_KIND_NO_DRAW, 1, demo_night_glare_create,
                            k_task_name_demo_night_glare_create);
        child->wait = 7;
        child->state = SC_TASK_RUNS_FOR_TIME;
        child->param = 7;
        child->frames = 0;
        player->py = AWAY;
    }
    /* Seventh shot: the weapon again, with the camera closing in. */
    if (time == SEVENTH_SHOT) {
        camera->mode[0] = CAMERA_FIXED;
        camera->z = 0;
        camera->y = 0;
        camera->x = 0;
        camera->distance = 2.524f;
        camera->unk_A8 = 0;
        camera->yaw = 0;
        camera->pitch = 0;
    }
    if (time >= 203 && time <= 209) {
        matrix = (Mtx *)(player->pose_matrices + WEAPON_BONE);
        angle = &work->angle;
        angle->y = 0;
        angle->x = -QUARTER_TURN;
        angle->z = -QUARTER_TURN;
        matrix->f[12] = 0;
        matrix->f[13] = 0.5f;
        matrix->f[14] = 0;
        math_mtx_rot_zyx(matrix, angle->x, angle->y, angle->z);
        camera->distance -= 0.005f;
    }
    /* Eighth shot: the fighter against the sky, with the camera pulling back. */
    if (time == EIGHTH_SHOT) {
        child =
            task_create(SC_TASK_KIND_NO_DRAW, 1, demo_night_sky_draw, k_task_name_demo_night_sky);
        child->wait = 6;
        child->state = SC_TASK_RUNS_FOR_TIME;
        child->param = scene->current_slot;
        child->frames = 0;
        effect = (Effect *)(child + 1);
        effect->x = 0;
        effect->y = 0;
        effect->unk_0C = 0;
        effect->fall_speed = 2.0f;
    }
    if (time == EIGHTH_SHOT) {
        matrix = (Mtx *)(player->pose_matrices + WEAPON_BONE);
        matrix->f[13] = AWAY;
        player->py = 0;
        fade_start(SC_FADE_NONE, 0);
        camera->mode[0] = CAMERA_FIXED;
        camera->x = -0.1f;
        camera->y = 1.37f;
        camera->z = 0.15f;
        camera->pitch = 0.005f;
        camera->unk_A8 = 0;
        camera->yaw = -0.13f;
        camera->distance = 1.4f;
    }
    if (time >= EIGHTH_SHOT && time <= LAST_SHOT - 1) {
        matrix = (Mtx *)(player->pose_matrices + WEAPON_BONE);
        matrix->f[13] = AWAY;
        camera->mode[0] = CAMERA_FIXED;
        camera->distance += 0.005f;
    }
    /* Last shot: close-up of the weapon, then fade to black. */
    if (time == LAST_SHOT) {
        matrix = (Mtx *)(player->pose_matrices + WEAPON_BONE);
        angle = &work->angle;
        angle->y = 0;
        angle->x = -QUARTER_TURN;
        angle->z = -QUARTER_TURN;
        matrix->f[13] = 0.4f;
        player->py = AWAY;
        fade_start(SC_FADE_NONE, 0);
        camera->mode[0] = CAMERA_FIXED;
        camera->z = 0;
        camera->y = 0;
        camera->x = 0;
        camera->pitch = 0;
        camera->yaw = 0;
        camera->unk_A8 = 0;
        camera->distance = 0.3f;
    }
    if (time >= LAST_SHOT && time <= SCENE_END) {
        matrix = (Mtx *)(player->pose_matrices + WEAPON_BONE);
        matrix->f[12] = 0.04f;
        matrix->f[14] = 0;
        matrix->f[13] = 0.4f;
        angle = &work->angle;
        angle->y = 0;
        angle->z = -QUARTER_TURN;
        angle->x = -QUARTER_TURN;
        camera->distance -= 0.0002f;
        math_mtx_rot_zyx(matrix, angle->x, angle->y, angle->z);
        if (time == 353)
            fade_start(SC_FADE_TO_BLACK, 81);
        if (time >= LAST_SHOT && time < 230) {
            g_fighter_models[player->side].mood = 0;
            g_fighter_models[player->side].blink = 0;
            if (0)
                g_fighter_models[player->side].time = 0; /* SHC regalloc barrier */
        }
    }
    if (time == 230)
        opening_start_vibration(10, -5, 30);
    /* End with the scene slot or when the scene is stopped. */
    if (task->param != scene->current_slot)
        task_destroy(task, SC_TASK_END_TREE);
    if (scene->stop) {
        scene->stop = 0;
        task_destroy(task, SC_TASK_END_TREE);
    }
    task->frames++;
    ((SceneSlot *)((char *)scene + 1180))[slot].time++;
}

typedef struct {
    float x, y, z, width, height, texture;
    int texture_width, texture_height;
    float unk_20, u, v, u_width, v_height;
    signed char alpha;
} Sprite;

extern void render_draw_sprite_uv(Sprite *sprite, Scene *scene);

/* A curtain of light that slides over the screen. */
void demo_light_curtain_update(void)
{
    Task *task = g_task_current;
    Scene *scene = &g_opening_state;
    Sprite sprite;
    Sprite *quad = &sprite;
    unsigned int time = task->frames;
    float y, elapsed, x;

    y = -(time * 0.75f);
    elapsed = time;
    x = elapsed * 0.15f + (elapsed + 1.0f) * elapsed * 0.00088f;
    quad->x = -x;
    quad->y = y;
    quad->z = BACKDROP_DEPTH;
    quad->width = x * 1.55f + SC_SCREEN_WIDTH_F;
    quad->height = 1200.0f;
    quad->texture_width = TEXTURE_SIZE;
    quad->texture_height = TEXTURE_SIZE;
    quad->texture = scene->texture;
    quad->unk_20 = 1.0f;
    quad->alpha = -1;
    quad->u = 0;
    quad->u_width = 1.0f;
    quad->v = 0;
    quad->v_height = 1.0f;
    render_draw_sprite_uv(quad, scene);
    task->frames++;
}
