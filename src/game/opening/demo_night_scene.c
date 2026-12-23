/* @unit 8c08e0a0-8c08f2a0 -round=zero -speed */
#include "game/stage_task.h"

typedef struct { unsigned short start; short length, mode; } Step;

typedef struct {
    Step *step;
    int covers;
    float level, slope;
} Fade;

typedef struct {
    int unk_000[201];
    short red, green, blue;         /* 0x324, first layer */
    short unk_32A[3];
    short red2, green2, blue2;      /* 0x330, second layer */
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

typedef struct { float x, y, z, w; } Vec4;
typedef struct {
    float unk_00, unk_04, phase;
    short unk_0C;
    char unk_0E, unk_0F, unk_10, unk_11, unk_12, unk_13;
    void *packet;                   /* 0x14 */
    unsigned char inner_blue, inner_green, inner_red, alpha;
    unsigned char blue, green, red, unk_1F;
    int unk_20[4];
    Vec4 corner[4];                 /* 0x30 */
    int unk_70[2];
    unsigned int parameter, isp, tsp, texture;  /* 0x78 */
    int unk_88[4];
    float angle, speed;            /* 0x98 */
    unsigned char base_alpha;
    float x, y, z, w;               /* 0xA4 */
} Glare;

#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))

typedef struct { int unk_00[2]; unsigned int format; int unk_0C[4]; unsigned int address; int unk_20[8]; } Texture;
typedef struct { char unk_00[16]; char *unk_10; } SceneCam;
typedef struct { int time; int unk_04[4]; } SceneSlot;
typedef struct { int v; } Cell;
typedef struct { char unk_000[1180]; int time; } SlotView;
typedef struct {
    char unk_000[256];
    SceneCam cameras[1];
    char unk_114[804 - 276];
    int current_slot;
    char unk_328[944 - 808];
    int texture;                    /* 0x3B0 */
    char unk_3B4[1180 - 948];
    int slot[35][5];                /* 0x49C, first word: frame */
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
extern float rand_lfsr_unit(void);        /* random, 0 to 1 */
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
    angle->x = -0.25f - (92 - time) * 0.0005434782f;
    angle->z = (time < 64 ? (math_sin_turns(0.5f + time * 0.00390625f) + 1.0f) * 0.015f : 0) + -0.25f;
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
        level = 255.0f - fade->level;
        if (level < 0)
            level = 0;
        else if (level > 255.0f)
            level = 255.0f;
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
            screen->blue = 255;
            screen->red2 = 0;
            screen->green2 = 0;
            screen->blue2 = (255.0f - level) / 3.0f;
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
        screen->blue = 255;
        screen->red2 = 0;
        screen->green2 = 0;
        screen->blue2 = 0;
        if (step->length == 0) { task_destroy(task, 0); return; }
    }
    fade->step = step;
}

void demo_flash_reset(void)
{
    Screen *screen = &g_system;

    screen->red = 0;
    screen->green = 0;
    screen->blue = 255;
    screen->red2 = 0;
    screen->green2 = 0;
    screen->blue2 = 0;
}

void demo_flash_start(void)
{
    Task *task = task_create(0, 1, demo_flash_update, k_task_name_demo_flash);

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

    corner[0].x = -4.5f;
    if (0) { corner[2]; } /* SHC regalloc barrier */
    corner[0].y = -4.5f;
    if (0) { child; } /* SHC regalloc barrier */
    corner[0].z = -8.0f;
    corner[0].w = 1.0f;
    if (0) { child; } /* SHC regalloc barrier */
    corner[1].x = 4.5f;
    corner[1].y = -4.5f;
    corner[1].z = -8.0f;
    corner[1].w = 1.0f;
    corner[2].x = -4.5f;
    corner[2].y = 4.5f;
    corner[2].z = -8.0f;
    corner[2].w = 1.0f;
    corner[3].x = 4.5f;
    corner[3].y = 4.5f;
    corner[3].z = -8.0f;
    corner[3].w = 1.0f;
    if (task->frames == 0) {
        if (0) *(int *)&corner[2] = i; /* SHC regalloc barrier */
        for (i = 0; i < 2; i++) {
            child = task_create(4, 1, demo_night_glare_update, k_task_name_demo_night_glare);
            if (child) {
                work = (Glare *)(child + 1);
                if (0) work->x = 0.0f; /* SHC regalloc barrier */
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
                child->state = 2;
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
                work->parameter = 0x8080000F;
                work->isp = 0x88000000;
                work->tsp = (i == 0 ? 0x20000000 : 0x84000000) | 0xB020ED;
                work->texture = (texture->address >> 3 & 0x1FFFFF) | texture->format | 0x2000000;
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

typedef struct { float x, y, width, height, depth; } Band;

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
    band->width = 640.0f;
    band->height = 1000.0f;
    g_demo_gradient_colors[0] = 0xFFED1010;
    g_demo_gradient_colors[1] = 0xFFED1010;
    g_demo_gradient_colors[2] = 0xFF050101;
    g_demo_gradient_colors[3] = 0xFF050101;
    render_gradient_box(band, g_demo_gradient_colors, 0, 0x20200000);
    work->y -= work->fall_speed;
}

typedef struct {
    int player;
    int unk_04;
    int slot;                       /* 0x08 */
    char unk_0C[52 - 12];
    Vec3 angle;                     /* 0x34 */
} Director;
typedef struct {
    char unk_0000[23564];
    int side;                       /* 0x5C0C */
    char unk_5C10[23960 - 23568];
    int active;
    char unk_5D9C[23980 - 23964];
    char *pose;                     /* 0x5DAC */
    char unk_5DB0[30908 - 23984];
    float px, py, pz;               /* 0x78BC */
    char unk_78C8[0x86DC - 30920];
} Fighter;
typedef struct { char unk_0000[444]; short unk_1BC, unk_1BE, unk_1C0; char unk_1C2[17884 - 450]; } FigurePart;
typedef struct { char unk_0000[444]; short mood, time, blink; char unk_1C2[17884 - 450]; } Figure;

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
    char *q;
    SceneCam *cam;
    Figure *figure;

    scene = &g_opening_state;
    task = g_task_current;
    work = (Director *)g_task_current_work;
    time = ((SceneSlot *)((char *)scene + 1180))[slot = work->slot].time;
    player = &g_fighters[work->player];
    if (camera = &g_camera_state, time == 0) {
        cam = scene->cameras;
        q = cam->unk_10;
        palette_load(q + 20, 256, 256, 0x18000);
        child = task_create(0, 1, demo_night_glare_create, k_task_name_demo_night_glare_create);
        child->frames = 0;
        child->param = 91;
        child->wait = 91;
        child->state = 2;
        camera->mode[0] = 22;
        camera->z = 0;
        camera->y = 0;
        camera->x = 0;
        camera->distance = 2.8f;
        camera->unk_A8 = 0;
        camera->yaw = 0;
        camera->pitch = 0;
        demo_flash_start();
    }
    if (time > 0) {
        player->active = 1;
        if (work->player == 0)
            opening_pose_fighter_1p(slot, time + 1, 0);
        else
            opening_pose_fighter_2p(slot, time + 1, 0);
    } else
        player->active = 0;
    if (time > 1 && time < 92) {
        matrix = (Mtx *)(player->pose + 0x1800);
        angle = &work->angle;
        angle->y = 0;
        angle->x = -0.25f - (92 - time) * 0.0005434782f;
        angle->z = (time < 64 ? (math_sin_turns(0.5f + time * 0.00390625f) + 1.0f) * 0.015f : 0) + -0.25f;
        matrix->f[12] = 0;
        matrix->f[13] = 0.5f;
        matrix->f[14] = 1.2f - time * 0.010869565f;
        math_mtx_rot_zyx(matrix, angle->x, angle->y, angle->z);
        camera->mode[0] = 22;
        camera->distance = 2.8f;
        camera->z = 0;
        camera->y = 0;
        camera->x = 0;
        camera->distance = 2.8f;
        camera->unk_A8 = 0;
        camera->yaw = 0;
        camera->pitch = 0;
    }
    if (time >= 92 && time <= 202) {
        matrix = (Mtx *)(player->pose + 0x1800);
        matrix->f[13] = 100.0f;
    }
    if (time == 92) {
        child = task_create(0, 1, demo_night_sky_draw, k_task_name_demo_night_sky);
        child->wait = 110;
        child->state = 2;
        child->param = scene->current_slot;
        child->frames = 0;
        effect = (Effect *)(child + 1);
        effect->x = 0;
        effect->y = 0;
        effect->unk_0C = 0;
        effect->fall_speed = 2.0f;
    }
    if (time == 92) {
        player->py = 0;
        camera->mode[0] = 22;
        camera->pitch = 0.01f;
        camera->yaw = 0.256f;
        camera->unk_A8 = 0;
        camera->x = 0.188f;
        camera->y = 1.58f;
        camera->z = -0.03567f;
        camera->distance = 0.3433f;
    }
    if (time >= 92 && time <= 133) {
        camera->mode[0] = 22;
        camera->x -= 0.001f;
        camera->z += 0.001f;
        if (time == 108)
            fade_start(6, 45);
    }
    if (time >= 132 && time <= 133) {
        fade_start(0, 0);
        camera->mode[0] = 22;
        camera->distance = 0.6f;
        camera->x = -0.2f;
        camera->y = 1.0f;
        camera->z = -0.3f;
        camera->unk_A8 = 0;
        camera->pitch = 0;
        camera->yaw = -0.22f;
    }
    if (time >= 134 && time <= 172) {
        fade_start(0, 0);
        camera->mode[0] = 22;
        camera->y += 0.003f;
        if (time == 165)
            fade_start(6, 45);
    }
    if (time == 171) {
        fade_start(0, 0);
        camera->mode[0] = 22;
        camera->pitch = 0.002f;
        camera->unk_A8 = 0;
        camera->yaw = -0.13f;
    }
    if (time == 172) {
        camera->x = -0.1f;
        camera->y = 1.57f;
        camera->z = 0.15f;
        camera->distance = 0.4f;
    }
    if (time >= 174 && time <= 184) {
        if (time == 180)
            fade_start(6, 10);
    }
    if (time == 183) {
        camera->mode[0] = 22;
        camera->unk_A8 = 0;
        camera->pitch = 0;
        camera->yaw = 0.42f;
    }
    if (time == 184) {
        camera->distance = 0.8f;
        camera->x = 0;
        camera->y = 1.2f;
        camera->z = 0;
    }
    if (time == 185) {
        matrix = (Mtx *)(player->pose + 0x1800);
        matrix->f[13] = 100.0f;
        player->py = 0;
        fade_start(0, 0);
    }
    if (time == 196) {
        fade_start(0, 0);
        camera->mode[0] = 22;
        camera->x = -0.1f;
        camera->y = 1.57f;
        camera->z = 0.15f;
        camera->pitch = 0.002f;
        camera->unk_A8 = 0;
        camera->yaw = 0.15f;
        camera->distance = 0.4f;
    }
    if (time == 201) {
        matrix = (Mtx *)(player->pose + 0x1800);
        matrix->f[13] = 0;
        fade_start(0, 0);
        child = task_create(0, 1, demo_night_glare_create, k_task_name_demo_night_glare_create);
        child->wait = 7;
        child->state = 2;
        child->param = 7;
        child->frames = 0;
        player->py = 100.0f;
    }
    if (time == 202) {
        camera->mode[0] = 22;
        camera->z = 0;
        camera->y = 0;
        camera->x = 0;
        camera->distance = 2.524f;
        camera->unk_A8 = 0;
        camera->yaw = 0;
        camera->pitch = 0;
    }
    if (time >= 203 && time <= 209) {
        matrix = (Mtx *)(player->pose + 0x1800);
        angle = &work->angle;
        angle->y = 0;
        angle->x = -0.25f;
        angle->z = -0.25f;
        matrix->f[12] = 0;
        matrix->f[13] = 0.5f;
        matrix->f[14] = 0;
        math_mtx_rot_zyx(matrix, angle->x, angle->y, angle->z);
        camera->distance -= 0.005f;
    }
    if (time == 210) {
        child = task_create(0, 1, demo_night_sky_draw, k_task_name_demo_night_sky);
        child->wait = 6;
        child->state = 2;
        child->param = scene->current_slot;
        child->frames = 0;
        effect = (Effect *)(child + 1);
        effect->x = 0;
        effect->y = 0;
        effect->unk_0C = 0;
        effect->fall_speed = 2.0f;
    }
    if (time == 210) {
        matrix = (Mtx *)(player->pose + 0x1800);
        matrix->f[13] = 100.0f;
        player->py = 0;
        fade_start(0, 0);
        camera->mode[0] = 22;
        camera->x = -0.1f;
        camera->y = 1.37f;
        camera->z = 0.15f;
        camera->pitch = 0.005f;
        camera->unk_A8 = 0;
        camera->yaw = -0.13f;
        camera->distance = 1.4f;
    }
    if (time >= 210 && time <= 215) {
        matrix = (Mtx *)(player->pose + 0x1800);
        matrix->f[13] = 100.0f;
        camera->mode[0] = 22;
        camera->distance += 0.005f;
    }
    if (time == 216) {
        matrix = (Mtx *)(player->pose + 0x1800);
        angle = &work->angle;
        angle->y = 0;
        angle->x = -0.25f;
        angle->z = -0.25f;
        matrix->f[13] = 0.4f;
        player->py = 100.0f;
        fade_start(0, 0);
        camera->mode[0] = 22;
        camera->z = 0;
        camera->y = 0;
        camera->x = 0;
        camera->pitch = 0;
        camera->yaw = 0;
        camera->unk_A8 = 0;
        camera->distance = 0.3f;
    }
    if (time >= 216 && time <= 433) {
        matrix = (Mtx *)(player->pose + 0x1800);
        matrix->f[12] = 0.04f;
        matrix->f[14] = 0;
        matrix->f[13] = 0.4f;
        angle = &work->angle;
        angle->y = 0;
        angle->z = -0.25f;
        angle->x = -0.25f;
        camera->distance -= 0.0002f;
        math_mtx_rot_zyx(matrix, angle->x, angle->y, angle->z);
        if (time == 353)
            fade_start(6, 81);
        if (time >= 216 && time < 230) {
            g_fighter_models[player->side].mood = 0;
            g_fighter_models[player->side].blink = 0;
            if (0) g_fighter_models[player->side].time = 0; /* SHC regalloc barrier */
        }
    }
    if (time == 230)
        opening_start_vibration(10, -5, 30);
    if (task->param != scene->current_slot)
        task_destroy(task, 1);
    if (scene->stop) {
        scene->stop = 0;
        task_destroy(task, 1);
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
    float y, t, x;

    y = -(time * 0.75f);
    t = time;
    x = t * 0.15f + (t + 1.0f) * t * 0.00088f;
    quad->x = -x;
    quad->y = y;
    quad->z = 0.001f;
    quad->width = x * 1.55f + 640.0f;
    quad->height = 1200.0f;
    quad->texture_width = 256;
    quad->texture_height = 256;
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
