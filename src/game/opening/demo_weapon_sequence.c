/* @unit 8c090b00-8c092500 -round=zero -speed */
#include "game/opening_scene.h"

#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))
/* The original debug prints ("#X#Y pos(%f,%f,%f)" and the like) are compiled out, but the constants the
 * compiler hoisted out of them are still loaded.  Their exact arguments are unknown. */
#define DEBUG_PRINT(call) while (0) { debug_text_print_stub call; break; }

typedef void (*TaskFunc)();
typedef struct { float r[3][4]; float x, y, z, w; } Bone;
typedef struct { char unk_0000[0x1800]; Bone arm[2]; } Rig;
typedef struct {
    int unk_00[2];
    int format;
    int unk_0C[4];
    unsigned int address;
    int unk_20[4];
    int flags;
    int unk_34[3];
} Texture;                          /* 0x40 bytes */
typedef struct {
    int unk_00, unk_04;
    int parameter, isp, tsp, texture, color;
} Packet;
typedef struct {
    float size;
    int unk_04;
    int parameter;                  /* 0x08 */
    int isp, tsp, texture;
    int color;
    int unk_1C[3];
    unsigned int skins;             /* 0x28 */
} Glow;
typedef struct {
    float count;
    float wait;
    int parameter;                  /* 0x08 */
    int isp, tsp, texture;
    int color;
    int unk_1C[3];
    unsigned int skins;             /* 0x28 */
} Emitter;
typedef struct {
    char unk_00[32];
    float width, height;            /* 0x20 */
    float scale_x, scale_y;
    float unk_30;
    char unk_34, unk_35, unk_36, flip;
    int unk_38;
    int *packet;                    /* 0x3C */
    unsigned int skins;             /* 0x40 */
    int *packet2;
    float speed_x, speed_y, speed_z, unk_54, scale, unk_5C, frame_rate;
} Smoke;

extern int g_task_paused;
extern char k_task_name_demo_dust_puff[], k_task_name_demo_weapon_dust_emitter[], k_task_name_demo_ground_dust_emitter[];
extern int g_vec4_origin[], g_view_matrix[];
extern Vec3 g_camera_position;
extern Mtx g_camera_matrix;
extern Texture g_texture_table[];
extern Vec4 k_demo_weapon1_offset, k_demo_weapon2_offset, k_demo_weapon3_offset, k_demo_weapon4_offset_a, k_demo_weapon4_offset_b;
extern Fighter g_fighter_2p;
extern int g_system_mode;
extern struct { Rig *rig; char unk_04[17884 - 4]; } g_fighter_model_bones[];

extern char k_task_name_demo_weapon1[], k_task_name_demo_weapon2[], k_task_name_demo_weapon3[], k_task_name_demo_weapon4[];

extern void opening_setup_weapon_fighter(int slot, int animation, int player);
extern void fighter_set_position(Fighter *player, float x, float y, float z, float angle);
extern int rand(void);
extern float rand_lfsr_unit(void);        /* random, 0 to 1 */
extern int rand_lfsr(void);
extern int syTmrGenGetCount(void);
extern void demo_weapon_dust_emitter_update(void);
extern void demo_dust_puff_update(void);
extern void math_load_matrix_and_translate(void *work, void *data);
extern unsigned int texture_create_uv_grid(unsigned int *out, unsigned int base, int count, int a, int b, int c, int d, int e,
                                 int w, int h, int x, int y, int both);
extern void demo_weapon1_update(void);
extern void demo_weapon2_update(void);
extern void demo_weapon3_update(void);
extern void demo_weapon4_update(void);
extern void midi_play_event(int n);
extern void opening_start_vibration(int a, int b, int c);
extern void debug_text_print_stub(void *format, ...);

void demo_weapon_dust_spawn(Bone *bone, Vec4 *offset)
{
    Vec4 v;
    Vec4 *p = &v;
    Task *task;
    Glow *work;
    Texture *texture;
    unsigned int skins;
    SceneState *scene;

    ld_ext((float (*)[4])bone);
    p->x = offset->x;
    p->y = offset->y;
    p->z = offset->z;
    p->w = 1.0f;
    ftrv((float *)p, (float *)p);
    p->x = 0.0f;
    p->y = -0.414f;
    p->z = 1.155f;
    p->w = 1.0f;
    task = task_create(8, 1, (TaskFunc)demo_weapon_dust_emitter_update, k_task_name_demo_weapon_dust_emitter);
    if (task) {
        scene = &g_opening_state;
        skins = scene->work_top;
        texture = &g_texture_table[scene->tex[8]];
        work = (Glow *)(task + 1);
        task->wait = 18;
        task->x = p->x;
        task->y = p->y;
        task->z = p->z;
        task->w = 1.0f;
        work->size = offset->w;
        work->parameter = 0xA0840009;
        work->isp = 0xCA400000;
        work->tsp = texture->flags | 0x8491A0C0;
        work->texture = (texture->address >> 3 & 0x1FFFFF) | texture->format;
        work->color = 0xFF67573B;
        skins = texture_create_uv_grid(&work->skins, skins, 24, 63, 63, 1, 1, 4, 256, 512, 0, 0, 0);
        scene->work_top = skins;
    }
}

void demo_ground_dust_emitter_update(void)
{
    Task *task = g_task_current;
    Emitter *work = (Emitter *)g_task_current_work;
    Task *child;
    Smoke *smoke;
    int i;
    float size, wait, left;

    if (!g_task_paused) {
        task->frames++;
        if ((unsigned int)task->frames > 60) {
            task_destroy(task, 1);
            return;
        }
        wait = work->wait;
        if (task->wait > 0) {
            if (wait > 0.0f) {
                wait -= 1.0f;
                left = wait;
                work->wait = left;
            } else {
                for (i = work->count - rand_lfsr_unit(); i > 0; i--) {
                    child = task_create(1, 1, (TaskFunc)demo_dust_puff_update, k_task_name_demo_dust_puff);
                    if (child) {
                        smoke = (Smoke *)(child + 1);
                        child->param = 1;
                        child->x = g_camera_position.x + RANDOM(10.0f) + -5.0f;
                        child->z = rand_lfsr_unit() * 22.0f + -24.0f;
                        child->y = -0.4f;
                        child->w = 1.0f;
                        size = (rand() & 31) + 75;
                        smoke->width = size * 0.615f;
                        smoke->height = size * 0.001f;
                        smoke->scale_x = 0.5f;
                        smoke->scale_y = 0.5f;
                        smoke->unk_30 = 9.821f;
                        smoke->speed_y = -0.00765f;
                        smoke->speed_x = (RANDOM(1.0f) + -0.5f) * 0.02236068f;
                        size = rand_lfsr_unit() * 0.05f + 0.6f;
                        smoke->speed_z = size;
                        smoke->scale = rand_lfsr_unit() * 0.35f + 0.65f;
                        smoke->frame_rate = RANDOM(0.2f) + 0.43f;
                        smoke->unk_34 = 2;
                        smoke->unk_36 = 1;
                        smoke->flip = syTmrGenGetCount() & 1;
                        smoke->packet = &work->parameter;
                        smoke->packet2 = &work->parameter;
                        smoke->skins = work->skins;
                    }
                }
                work->wait = rand() & 1;
            }
        }
    }
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

void demo_ground_dust_spawn(unsigned int skins)
{
    Vec4 v;
    Vec4 *p = &v;
    Task *task;
    Emitter *work;
    Texture *texture;
    SceneState *scene;
    unsigned int end;

    ld_ext((float (*)[4])&g_camera_matrix);
    p->x = (RANDOM(4.0f) + 0.5f) * (rand_lfsr() & 1 ? 1.0f : -1.0f);
    p->y = -0.5f;
    p->z = rand_lfsr_unit() * 3.0f + 5.0f;
    p->w = 1.0f;
    ftrv((float *)p, (float *)p);
    task = task_create(8, 1, (TaskFunc)demo_ground_dust_emitter_update, k_task_name_demo_ground_dust_emitter);
    if (task) {
        scene = &g_opening_state;
        end = scene->work_top;
        work = (Emitter *)(task + 1);
        texture = &g_texture_table[scene->tex[8]];
        task->wait = 13;
        task->x = p->x;
        task->y = p->y;
        task->z = p->z;
        work->count = 4.0f;
        work->parameter = 0xA0840009;
        work->isp = 0xCA400000;
        work->tsp = texture->flags | 0x8491A0C0;
        work->texture = (texture->address >> 3 & 0x1FFFFF) | texture->format;
        work->color = 0xFF372511;
        work->skins = skins;
        scene->work_top = end;
    }
}

void demo_weapon1_start(void)
{
    Fighter *player = &g_fighters[0];
    Task *task;

    opening_setup_weapon_fighter(0, 1, 0);
    task = task_create(0, 1, (TaskFunc)demo_weapon1_update, k_task_name_demo_weapon1);
    task->wait = 120;
    task->state = 2;
    task->param = 0;
    task->frames = 0;
    fighter_set_position(player, 0, 0, 0, 0);
    player->px = 0;
    player->py = 0;
    player->pz = 0;
    player->unk_5DA4 = 0;
}

void demo_weapon2_start(void)
{
    Fighter *player = &g_fighters[1];
    Task *task;
    int state;

    opening_setup_weapon_fighter(1, 8, 1);
    task = task_create(0, 1, (TaskFunc)demo_weapon2_update, k_task_name_demo_weapon2);
    task->wait = 120;
    task->state = 2;
    state = 0;
    task->param = state;
    task->frames = state;
    fighter_set_position(player, 0, 0, 0, 0);
    player->px = 0;
    player->py = 0;
    player->pz = 0;
    player->unk_5DA4 = 0;
}

void demo_weapon3_start(void)
{
    Fighter *player = &g_fighters[0];
    Task *task;

    opening_setup_weapon_fighter(2, 11, 0);
    task = task_create(0, 1, (TaskFunc)demo_weapon3_update, k_task_name_demo_weapon3);
    task->wait = 120;
    task->state = 2;
    task->param = 0;
    task->frames = 0;
    fighter_set_position(player, 0, 0, 0, 0);
    player->px = 0;
    player->py = 0;
    player->pz = -0.2f;
    player->unk_5DA4 = 0;
}

void demo_weapon4_start(void)
{
    Fighter *player = &g_fighters[1];
    Task *task;
    int state;

    opening_setup_weapon_fighter(3, 20, 1);
    task = task_create(0, 1, (TaskFunc)demo_weapon4_update, k_task_name_demo_weapon4);
    task->wait = 120;
    task->state = 2;
    state = 0;
    task->param = state;
    task->frames = state;
    fighter_set_position(player, 0, 0, 0, 0);
    player->px = 0;
    player->py = 0;
    player->pz = 0;
    player->unk_5DA4 = 0;
}

void demo_weapon1_update(void)
{
    Vec4 offset;
    Task *task = g_task_current;
    Fighter *player = &g_fighters[0];
    Bone *bone = (Bone *)(player->pose_matrices + 0x1800);

    opening_pose_fighter(player, 0, 4, task->frames + 1, 1);
    if ((unsigned int)task->frames > 5) {
        player->unk_5DA4 = 1;
        player->active = 1;
    } else {
        player->unk_5DA4 = 0;
        player->active = 0;
    }
    while (0) { /* SHC regalloc barrier */
        debug_text_print_stub(task, player->px, player->py, player->pz);
        debug_text_print_stub(task, 32.0f, bone->x);
        break;
    }
    task->param++;
    task->frames++;
    if (task->param == 55) {
        offset = k_demo_weapon1_offset;
        demo_weapon_dust_spawn(bone, &offset);
    }
    if (task->param == 59)
        midi_play_event(2);
    if (task->param == 63)
        midi_play_event(6);
    if (task->param == 71)
        opening_start_vibration(16, 6, 50);
    if ((unsigned int)task->param > 160)
        task_destroy(task, 0);
}

void demo_weapon2_update(void)
{
    Vec4 offset;
    Bone matrix;
    Task *task = g_task_current;
    Fighter *player = &g_fighter_2p;
    Bone *bone = (Bone *)(player->pose_matrices + 0x1800);

    DEBUG_PRINT((task, 32.0f, 32.0f, player->side))
    opening_pose_fighter(player, 1, 4, task->frames + 1, 1);
    if ((unsigned int)task->frames > 5) {
        player->unk_5DA4 = 1;
        player->active = 1;
    } else {
        player->unk_5DA4 = 0;
        player->active = 0;
    }
    DEBUG_PRINT((task, 32.0f, 32.0f, player->px, player->py, player->pz))
    task->param++;
    task->frames++;
    if (task->param == 55) {
        offset = k_demo_weapon2_offset;
        math_mtx_rot_zyx((Mtx *)&matrix, 0.0f, 0.0f, 0.0f);
        matrix.x = bone->x;
        matrix.y = bone->y;
        matrix.z = bone->z;
        demo_weapon_dust_spawn(bone, &offset);
    }
    if (task->param == 59)
        midi_play_event(2);
    if (task->param == 63)
        midi_play_event(5);
    if (task->param == 69)
        opening_start_vibration(16, 7, 50);
    if ((unsigned int)task->param > 160)
        task_destroy(task, 0);
}

void demo_weapon3_update(void)
{
    Vec4 offset;
    Task *task = g_task_current;
    Fighter *player = &g_fighters[0];
    Bone *bone = (Bone *)(player->pose_matrices + 0x1800);

    opening_pose_fighter(player, 2, 4, task->frames + 1, 1);
    if ((unsigned int)task->frames > 5) {
        player->unk_5DA4 = 1;
        player->active = 1;
    } else {
        player->unk_5DA4 = 0;
        player->active = 0;
    }
    while (0) { /* SHC regalloc barrier */
        debug_text_print_stub(task, 32.0f, bone->x, bone->y, bone->z);
        debug_text_print_stub(task, 32.0f, bone->x, bone->y, bone->z);
        debug_text_print_stub(task, player->px, player->py, player->pz);
        break;
    }
    task->param++;
    task->frames++;
    if (task->param == 55) {
        offset = k_demo_weapon3_offset;
        bone = (Bone *)(player->pose_matrices + 0x1800);
        demo_weapon_dust_spawn(bone, &offset);
    }
    if (task->param == 57)
        midi_play_event(3);
    if (task->param == 63)
        midi_play_event(6);
    if (task->param == 68)
        opening_start_vibration(16, -7, 50);
    if ((unsigned int)task->param > 160)
        task_destroy(task, 0);
}

void demo_weapon4_update(void)
{
    Vec4 offset;
    Task *task = g_task_current;
    Fighter *player = &g_fighter_2p;
    Bone *bone = (Bone *)(player->pose_matrices + 0x1800);

    opening_pose_fighter(player, 3, 4, task->frames + 1, 1);
    if ((unsigned int)task->frames > 5) {
        player->unk_5DA4 = 1;
        player->active = 1;
    } else {
        player->unk_5DA4 = 0;
        player->active = 0;
    }
    DEBUG_PRINT((task, 32.0f, 32.0f, bone->x, bone->y, bone->z))
    task->param++;
    task->frames++;
    bone = g_fighter_model_bones[player->side].rig->arm;
    if (task->param == 53) {
        offset = k_demo_weapon4_offset_a;
        demo_weapon_dust_spawn(bone, &offset);
    }
    if (task->param == 54)
        midi_play_event(4);
    if (task->param == 63) {
        offset = k_demo_weapon4_offset_b;
        demo_weapon_dust_spawn(bone + 1, &offset);
    }
    if (task->param == 64)
        midi_play_event(4);
    if (task->param == 68) {
        midi_play_event(5);
        if (task->param == 68)
            opening_start_vibration(15, 7, 50);
    }
    if ((unsigned int)task->param > 160)
        task_destroy(task, 0);
}

void demo_weapon_sequence_update(void)
{
    Task *task = g_task_current;
    SceneState *scene = &g_opening_state;
    Fighter *player = &g_fighters[0];
    int frame = scene->camera_frame;
    SceneCam *cam;
    char *q;

    if ((unsigned int)task->frames < 5) {
        cam = &scene->cam[8];
        q = cam->image_data;
        palette_load(q + 20, 256, 16, 0x18000);
    }
    if (scene->camera_frame == 826)
        demo_weapon1_start();
    if (scene->camera_frame == 1066)
        demo_weapon2_start();
    if (scene->camera_frame == 1191)
        demo_weapon3_start();
    if (scene->camera_frame == 1366)
        demo_weapon4_start();
    if (g_system_mode == 47)
        ;
    if (frame > 180)
        camera_play_track(player, scene->camera_frame - 180);
    if (task->param != scene->cur)
        task_destroy(task, 0);
    task->frames++;
}

/* Speed lines drawn over the screen, three to a task. */
typedef struct {
    Vec4 pos;
    float angle;                    /* 0x10 */
    float length;
    unsigned int color;
    int unk_1C;
    int unk_20;
    float phase;                    /* flicker */
    float speed;
    unsigned int alpha;
} Line;

extern char k_task_name_demo_speed_lines[];
extern float math_floor(float x);     /* integer part */
extern float math_sin_turns(float angle);
extern float math_cos_turns(float angle);
extern void render_line_gradient(Vec4 *a, Vec4 *b, unsigned int color, int, unsigned int, int);

void demo_speed_lines_update(void)
{
    Vec4 from, to;
    float s, c;
    Vec4 *b, *a;
    Task *task;
    Line *work;
    Line *line;
    float x, y, z, dx, dy, length;
    unsigned int color, alpha, mode;
    int i;

    task = g_task_current;
    work = (Line *)g_task_current_work;
    mode = 0x84000000;
    a = &from;
    b = &to;

    line = work;
    i = 3;
    while (i > 0) {
        fsca((int)(line->angle * 65536.0f), &s, &c);
        length = line->length;
        x = line->pos.x;
        y = line->pos.y;
        z = line->pos.z;
        a->x = x;
        a->y = y;
        a->z = z;
        dx = c * length;
        dy = s * length;
        x = line->pos.x + dx;
        y = line->pos.y + dy;
        z = line->pos.z;
        b->x = x;
        b->y = y;
        b->z = z;

        line->phase += RANDOM(0.1f);
        line->phase -= math_floor(line->phase);
        color = line->alpha;
        alpha = color * (math_sin_turns(line->phase) * 0.2f + 0.8f);
        color = line->color | alpha << 24;
        render_line_gradient(a, b, color, 0, mode, line->unk_20);
        b->x = a->x + (a->x - b->x) * 0.1f;
        b->y = a->y + (a->y - b->y) * 0.1f;
        render_line_gradient(a, b, color, 0, mode, line->unk_20);
        line->pos.x -= line->speed * c;
        line->pos.y -= line->speed * s;
        i--;
        line++;
    }
    task->frames++;
}

void demo_speed_lines_spawn_horizontal(void)
{
    Task *task = g_task_current;
    Task *child;
    Line *items;
    Line *line;
    float height;
    int i, j;

    if (task->param == 0) {
        for (i = 0; i < 160; i++) {
            child = task_create(0, 1, (TaskFunc)demo_speed_lines_update, k_task_name_demo_speed_lines);
            if (child) {
                items = (Line *)((char *)child + 64);
                line = items;
                j = 0;
                while (j < 3) {
                    if (i < 80) {
                        line->pos.y = rand_lfsr() / 68.2666626f;
                        line->pos.z = 0.011f;
                        line->color = 0xD4B080;
                        if (i < 60) {
                            line->angle = 0.5f;
                            line->pos.x = -RANDOM(2080.0f) + 640.0f;
                        } else
                            line->pos.x = RANDOM(2080.0f);
                    } else {
                        height = RANDOM(0.5f) - 0.25f;
                        if (height < 0.0f)
                            line->pos.y = -((math_cos_turns(height - 0.5f) + 1.0f) * 240.0f) + 240.0f;
                        else
                            line->pos.y = -(math_cos_turns(height) * 240.0f) + 480.0f;
                        line->pos.z = 0.011f;
                        line->color = 0x503010;
                        if (i < 140) {
                            line->angle = 0.5f;
                            line->pos.x = -RANDOM(2080.0f) + 640.0f;
                        } else
                            line->pos.x = RANDOM(2080.0f);
                    }
                    line->unk_1C = 0;
                    if (line->pos.y < 240.0f)
                        height = -line->pos.y + 240.0f;
                    else
                        height = line->pos.y - 240.0f;
                    line->length = rand_lfsr() / 327.68f + 100.0f;
                    line->unk_20 = 0;
                    line->phase = rand_lfsr_unit();
                    if (i < 40)
                        line->speed = -(rand_lfsr() / (32768.0f / 30.0f)) + height * 0.05773503f + 30.0f;
                    else
                        line->speed = -(rand_lfsr() / (32768.0f / 10.0f)) + height * 0.0329809785f + 10.0f;
                    line->alpha = (int)(-(rand_lfsr_unit() * 160.0f) + 255.0f);
                    j++;
                    line++;
                }
                child->frames = 0;
            }
        }
    }
    task->param++;
}

void demo_speed_lines_spawn_vertical(void)
{
    Task *task = g_task_current;
    Task *child;
    Line *items;
    Line *line;
    float offset;
    int i, j;

    if (task->param == 0) {
        for (i = 0; i < 160; i++) {
            child = task_create(0, 1, (TaskFunc)demo_speed_lines_update, k_task_name_demo_speed_lines);
            if (child) {
                items = (Line *)((char *)child + 64);
                line = items;
                j = 0;
                while (j < 3) {
                    if (i < 80) {
                        line->pos.x = rand_lfsr() / (32768.0f / 250.0f) + (rand_lfsr() / 32768.0f < 0.5f ? 0.0f : 390.0f);
                        line->pos.y = rand_lfsr() / (32768.0f / 1800.0f);
                        line->pos.z = 0.011f;
                        line->color = 0xC0D0E0;
                    } else {
                        offset = RANDOM(0.5f) - 0.25f;
                        if (offset < 0.0f)
                            line->pos.x = -((math_cos_turns(offset - 0.5f) + 1.0f) * 320.0f) + 320.0f;
                        else
                            line->pos.x = -(math_cos_turns(offset) * 320.0f) + 640.0f;
                        line->pos.y = rand_lfsr() / (32768.0f / 1800.0f);
                        line->pos.z = 0.011f;
                        line->color = 0x103050;
                    }
                    line->unk_1C = 0;
                    if (line->pos.x < 320.0f)
                        offset = -line->pos.x + 320.0f;
                    else
                        offset = line->pos.x - 320.0f;
                    line->angle = 0.25f;
                    line->length = rand_lfsr() / 327.68f + 100.0f;
                    line->unk_20 = 0;
                    line->phase = rand_lfsr_unit();
                    if (i < 40)
                        line->speed = -(rand_lfsr() / (32768.0f / 30.0f)) + offset * 0.05773503f + 30.0f;
                    else
                        line->speed = -(rand_lfsr() / (32768.0f / 10.0f)) + offset * 0.0329809785f + 10.0f;
                    line->alpha = (int)(-(rand_lfsr_unit() * 160.0f) + 255.0f);
                    j++;
                    line++;
                }
                child->frames = 0;
            }
        }
    }
    task->param++;
}

/* A rectangle filled with a colour gradient. */
typedef struct { float left, top, right, bottom, z; } Box;

extern unsigned int g_demo_gradient_colors[4];
extern Box g_demo_gradient_box;
extern float pow(float base, float exponent);
extern int color_scale_clamped(int color, float level);
extern void render_gradient_box(Box *box, unsigned int *colors, int, int);

#define SHADE(color, level) (color_scale_clamped(color, level) | 0xFF000000)

void demo_gradient_bands_horizontal(void)
{
    Task *task = g_task_current;
    Box *band = &g_demo_gradient_box;
    float fall, fast;
    float top, rise, slide, creep, y1, y3, y2;

    rise = pow(1.0073f, (unsigned int)task->param);
    fall = pow(0.9995f, (unsigned int)task->param);
    fast = pow(0.9905f, (unsigned int)task->param);
    top = pow(1.0103f, (unsigned int)task->param);
    task->param++;
    slide = (unsigned int)task->param * 0.3f;
    creep = slide * 0.3f;

    band->left = 0.0f;
    band->top = 0.0f;
    band->z = 0.01f;
    band->right = 640.0f;
    band->bottom = y1 = 120.0f - slide;
    g_demo_gradient_colors[0] = SHADE(0x742F05, top);
    g_demo_gradient_colors[1] = SHADE(0x742F05, top);
    g_demo_gradient_colors[2] = SHADE(0x503914, fast);
    g_demo_gradient_colors[3] = SHADE(0x503914, fast);
    render_gradient_box(band, g_demo_gradient_colors, 0, 0);

    band->left = 0.0f;
    band->top = y1;
    band->z = 0.01f;
    band->right = 640.0f;
    band->bottom = y2 = slide + creep + 100.0f;
    g_demo_gradient_colors[0] = SHADE(0x503914, fast);
    g_demo_gradient_colors[1] = SHADE(0x503914, fast);
    g_demo_gradient_colors[2] = SHADE(0xE9DBA9, fall);
    g_demo_gradient_colors[3] = SHADE(0xE9DBA9, fall);
    render_gradient_box(band, g_demo_gradient_colors, 0, 0);

    band->left = 0.0f;
    band->top = creep + 220.0f;
    band->z = 0.009f;
    band->right = 640.0f;
    band->bottom = y3 = 20.0f - creep;
    g_demo_gradient_colors[0] = SHADE(0xE9DBA9, fall);
    g_demo_gradient_colors[1] = SHADE(0xE9DBA9, fall);
    g_demo_gradient_colors[2] = SHADE(0xE9DBA9, rise);
    g_demo_gradient_colors[3] = SHADE(0xE9DBA9, rise);
    render_gradient_box(band, g_demo_gradient_colors, 0, 0);

    band->left = 0.0f;
    band->top = 240.0f;
    band->z = 0.009f;
    band->right = 640.0f;
    band->bottom = y3;
    g_demo_gradient_colors[0] = SHADE(0xE9DBA9, rise);
    g_demo_gradient_colors[1] = SHADE(0xE9DBA9, rise);
    g_demo_gradient_colors[2] = SHADE(0xE9DBA9, fall);
    g_demo_gradient_colors[3] = SHADE(0xE9DBA9, fall);
    render_gradient_box(band, g_demo_gradient_colors, 0, 0);

    band->left = 0.0f;
    band->top = 260.0f - creep;
    band->z = 0.01f;
    band->right = 640.0f;
    band->bottom = y2;
    g_demo_gradient_colors[0] = SHADE(0xE9DBA9, fall);
    g_demo_gradient_colors[1] = SHADE(0xE9DBA9, fall);
    g_demo_gradient_colors[2] = SHADE(0x503914, fast);
    g_demo_gradient_colors[3] = SHADE(0x503914, fast);
    render_gradient_box(band, g_demo_gradient_colors, 0, 0);

    band->left = 0.0f;
    band->top = slide + 360.0f;
    band->z = 0.01f;
    band->right = 640.0f;
    band->bottom = y1;
    g_demo_gradient_colors[0] = SHADE(0x503914, fast);
    g_demo_gradient_colors[1] = SHADE(0x503914, fast);
    g_demo_gradient_colors[2] = SHADE(0x742F05, top);
    g_demo_gradient_colors[3] = SHADE(0x742F05, top);
    render_gradient_box(band, g_demo_gradient_colors, 0, 0);
}
