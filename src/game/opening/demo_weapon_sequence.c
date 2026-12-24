/* @unit 8c090b00-8c092500 -round=zero -speed */
/* Opening demo: the four weapons that fly in, with their dust and speed lines. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

#define DEMO_FRAMES 120 /* wait of the task of each weapon fighter */
#define DEMO_LAST_FRAME 160
#define IMPACT_VIBRATION 50
#define LINE_COUNT 160 /* half of them bright, half dim */
#define BRIGHT_LINES 80
#define FAST_LINES 40
#define LINE_SPREAD 2080.0f
#define LINE_HEIGHT_SPREAD 1800.0f
#define LINE_DEPTH 0.011f
#define GOLD_LINE_COLOR 0xD4B080
#define BROWN_LINE_COLOR 0x503010
#define PALE_LINE_COLOR 0xC0D0E0
#define BLUE_LINE_COLOR 0x103050
#define BAND_LIGHT 0xE9DBA9 /* the three colours of the bands behind the fighter */
#define BAND_MIDDLE 0x503914
#define BAND_DARK 0x742F05
#define BAND_DEPTH 0.01f
#define BAND_DEPTH_FRONT 0.009f
#define DUST_COLOR 0xFF67573B
#define GROUND_DUST_COLOR 0xFF372511
#define DUST_TSP 0x8491A0C0
#define FIRST_WEAPON_CUE 826 /* camera frames that start the four fighters */
#define SECOND_WEAPON_CUE 1066
#define THIRD_WEAPON_CUE 1191
#define FOURTH_WEAPON_CUE 1366
#define TRACK_DELAY 180

#define WEAPON_BONE 0x1800 /* offset of the weapon bone in the pose matrices */

#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))
/* The original debug prints ("#X#Y pos(%f,%f,%f)" and the like) are compiled out, but the constants the
 * compiler hoisted out of them are still loaded.  Their exact arguments are unknown. */
#define DEBUG_PRINT(call)           \
    while (0) {                     \
        debug_text_print_stub call; \
        break;                      \
    }

typedef void (*TaskFunc)();
typedef struct {
    float r[3][4];
    float x, y, z, w;
} Bone;
typedef struct {
    char unk_0000[0x1800];
    Bone arm[2];
} Rig;
typedef struct {
    int unk_00[2];
    int format;
    int unk_0C[4];
    unsigned int address;
    int unk_20[4];
    int flags;
    int unk_34[3];
} Texture; /* 0x40 bytes */
typedef struct {
    int unk_00, unk_04;
    int parameter, isp, tsp, texture, color;
} Packet;
typedef struct {
    float size;
    int unk_04;
    int parameter; /* 0x08 */
    int isp, tsp, texture;
    int color;
    int unk_1C[3];
    unsigned int skins; /* 0x28 */
} Glow;
typedef struct {
    float count;
    float wait;
    int parameter; /* 0x08 */
    int isp, tsp, texture;
    int color;
    int unk_1C[3];
    unsigned int skins; /* 0x28 */
} Emitter;
typedef struct {
    char unk_00[32];
    float width, height; /* 0x20 */
    float scale_x, scale_y;
    float unk_30;
    char unk_34, unk_35, unk_36, flip;
    int unk_38;
    int *packet; /* 0x3C */
    unsigned int skins; /* 0x40 */
    int *packet2;
    float speed_x, speed_y, speed_z, unk_54, scale, unk_5C, frame_rate;
} Smoke;

extern int g_task_paused;
extern char k_task_name_demo_dust_puff[], k_task_name_demo_weapon_dust_emitter[],
    k_task_name_demo_ground_dust_emitter[];
extern int g_vec4_origin[], g_view_matrix[];
extern Vec3 g_camera_position;
extern Mtx g_camera_matrix;
extern Texture g_texture_table[];
extern Vec4 k_demo_weapon1_offset, k_demo_weapon2_offset, k_demo_weapon3_offset,
    k_demo_weapon4_offset_a, k_demo_weapon4_offset_b;
extern Fighter g_fighter_2p;
extern int g_system_mode;
extern struct {
    Rig *rig;
    char unk_04[17884 - 4];
} g_fighter_model_bones[];

extern char k_task_name_demo_weapon1[], k_task_name_demo_weapon2[], k_task_name_demo_weapon3[],
    k_task_name_demo_weapon4[];

extern void opening_setup_weapon_fighter(int slot, int animation, int player);
extern void fighter_set_position(Fighter *player, float x, float y, float z, float angle);
extern int rand(void);
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern int rand_lfsr(void);
extern int syTmrGenGetCount(void);
extern void demo_weapon_dust_emitter_update(void);
extern void demo_dust_puff_update(void);
extern void math_load_matrix_and_translate(void *work, void *data);
extern unsigned int texture_create_uv_grid(unsigned int *out, unsigned int base, int count, int a,
                                           int b, int c, int d, int e, int w, int h, int x, int y,
                                           int both);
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
    Vec4 *place = &v;
    Task *task;
    Glow *work;
    Texture *texture;
    unsigned int skins;
    SceneState *scene;

    ld_ext((float(*)[4])bone);
    place->x = offset->x;
    place->y = offset->y;
    place->z = offset->z;
    place->w = 1.0f;
    ftrv((float *)place, (float *)place);
    place->x = 0.0f;
    place->y = -0.414f;
    place->z = 1.155f;
    place->w = 1.0f;
    task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, (TaskFunc)demo_weapon_dust_emitter_update,
                       k_task_name_demo_weapon_dust_emitter);
    if (task) {
        scene = &g_opening_state;
        skins = scene->work_top;
        texture = &g_texture_table[scene->tex[8]];
        work = (Glow *)(task + 1);
        task->wait = 18;
        task->x = place->x;
        task->y = place->y;
        task->z = place->z;
        task->w = 1.0f;
        work->size = offset->w;
        work->parameter = SC_PCW_SPRITE_PAIR;
        work->isp = SC_ISP_SPRITE_GEQUAL;
        work->tsp = texture->flags | DUST_TSP;
        work->texture = (texture->address >> 3 & SC_TCW_ADDRESS) | texture->format;
        work->color = DUST_COLOR;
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
            task_destroy(task, SC_TASK_END_TREE);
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
                    child = task_create(SC_TASK_KIND_SPRITE, 1, (TaskFunc)demo_dust_puff_update,
                                        k_task_name_demo_dust_puff);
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
    Vec4 *place = &v;
    Task *task;
    Emitter *work;
    Texture *texture;
    SceneState *scene;
    unsigned int end;

    ld_ext((float(*)[4]) & g_camera_matrix);
    place->x = (RANDOM(4.0f) + 0.5f) * (rand_lfsr() & 1 ? 1.0f : -1.0f);
    place->y = -0.5f;
    place->z = rand_lfsr_unit() * 3.0f + 5.0f;
    place->w = 1.0f;
    ftrv((float *)place, (float *)place);
    task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, (TaskFunc)demo_ground_dust_emitter_update,
                       k_task_name_demo_ground_dust_emitter);
    if (task) {
        scene = &g_opening_state;
        end = scene->work_top;
        work = (Emitter *)(task + 1);
        texture = &g_texture_table[scene->tex[8]];
        task->wait = 13;
        task->x = place->x;
        task->y = place->y;
        task->z = place->z;
        work->count = 4.0f;
        work->parameter = SC_PCW_SPRITE_PAIR;
        work->isp = SC_ISP_SPRITE_GEQUAL;
        work->tsp = texture->flags | DUST_TSP;
        work->texture = (texture->address >> 3 & SC_TCW_ADDRESS) | texture->format;
        work->color = GROUND_DUST_COLOR;
        work->skins = skins;
        scene->work_top = end;
    }
}

void demo_weapon1_start(void)
{
    Fighter *player = &g_fighters[0];
    Task *task;

    opening_setup_weapon_fighter(0, 1, 0);
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, (TaskFunc)demo_weapon1_update,
                       k_task_name_demo_weapon1);
    task->wait = DEMO_FRAMES;
    task->state = SC_TASK_RUNS_FOR_TIME;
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
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, (TaskFunc)demo_weapon2_update,
                       k_task_name_demo_weapon2);
    task->wait = DEMO_FRAMES;
    task->state = SC_TASK_RUNS_FOR_TIME;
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
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, (TaskFunc)demo_weapon3_update,
                       k_task_name_demo_weapon3);
    task->wait = DEMO_FRAMES;
    task->state = SC_TASK_RUNS_FOR_TIME;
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
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, (TaskFunc)demo_weapon4_update,
                       k_task_name_demo_weapon4);
    task->wait = DEMO_FRAMES;
    task->state = SC_TASK_RUNS_FOR_TIME;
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
    Bone *bone = (Bone *)(player->pose_matrices + WEAPON_BONE);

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
        opening_start_vibration(16, 6, IMPACT_VIBRATION);
    if ((unsigned int)task->param > DEMO_LAST_FRAME)
        task_destroy(task, SC_TASK_END);
}

void demo_weapon2_update(void)
{
    Vec4 offset;
    Bone matrix;
    Task *task = g_task_current;
    Fighter *player = &g_fighter_2p;
    Bone *bone = (Bone *)(player->pose_matrices + WEAPON_BONE);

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
        opening_start_vibration(16, 7, IMPACT_VIBRATION);
    if ((unsigned int)task->param > DEMO_LAST_FRAME)
        task_destroy(task, SC_TASK_END);
}

void demo_weapon3_update(void)
{
    Vec4 offset;
    Task *task = g_task_current;
    Fighter *player = &g_fighters[0];
    Bone *bone = (Bone *)(player->pose_matrices + WEAPON_BONE);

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
        bone = (Bone *)(player->pose_matrices + WEAPON_BONE);
        demo_weapon_dust_spawn(bone, &offset);
    }
    if (task->param == 57)
        midi_play_event(3);
    if (task->param == 63)
        midi_play_event(6);
    if (task->param == 68)
        opening_start_vibration(16, -7, IMPACT_VIBRATION);
    if ((unsigned int)task->param > DEMO_LAST_FRAME)
        task_destroy(task, SC_TASK_END);
}

void demo_weapon4_update(void)
{
    Vec4 offset;
    Task *task = g_task_current;
    Fighter *player = &g_fighter_2p;
    Bone *bone = (Bone *)(player->pose_matrices + WEAPON_BONE);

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
            opening_start_vibration(15, 7, IMPACT_VIBRATION);
    }
    if ((unsigned int)task->param > DEMO_LAST_FRAME)
        task_destroy(task, SC_TASK_END);
}

void demo_weapon_sequence_update(void)
{
    Task *task = g_task_current;
    SceneState *scene = &g_opening_state;
    Fighter *player = &g_fighters[0];
    int frame = scene->camera_frame;
    SceneCam *cam;
    char *image;

    if ((unsigned int)task->frames < 5) {
        cam = &scene->cam[8];
        image = cam->image_data;
        palette_load(image + 20, 256, 16, SC_PALETTE_OPAQUE);
    }
    if (scene->camera_frame == FIRST_WEAPON_CUE)
        demo_weapon1_start();
    if (scene->camera_frame == SECOND_WEAPON_CUE)
        demo_weapon2_start();
    if (scene->camera_frame == THIRD_WEAPON_CUE)
        demo_weapon3_start();
    if (scene->camera_frame == FOURTH_WEAPON_CUE)
        demo_weapon4_start();
    if (g_system_mode == SC_MODE_OPENING_THEATER)
        ;
    if (frame > TRACK_DELAY)
        camera_play_track(player, scene->camera_frame - TRACK_DELAY);
    if (task->param != scene->cur)
        task_destroy(task, SC_TASK_END);
    task->frames++;
}

/* Speed lines drawn over the screen, three to a task. */
typedef struct {
    Vec4 pos;
    float angle; /* 0x10 */
    float length;
    unsigned int color;
    int unk_1C;
    int unk_20;
    float phase; /* flicker */
    float speed;
    unsigned int alpha;
} Line;

extern char k_task_name_demo_speed_lines[];
extern float math_floor(float x); /* integer part */
extern float math_sin_turns(float angle);
extern float math_cos_turns(float angle);
extern void render_line_gradient(Vec4 *a, Vec4 *b, unsigned int color, int, unsigned int, int);

void demo_speed_lines_update(void)
{
    Vec4 from, to;
    float sine, cosine;
    Vec4 *end, *start;
    Task *task;
    Line *work;
    Line *line;
    float x, y, z, dx, dy, length;
    unsigned int color, alpha, mode;
    int i;

    task = g_task_current;
    work = (Line *)g_task_current_work;
    mode = SC_BLEND_ADD;
    start = &from;
    end = &to;

    line = work;
    i = 3;
    while (i > 0) {
        fsca((int)(line->angle * SC_ANGLE_UNITS), &sine, &cosine);
        length = line->length;
        x = line->pos.x;
        y = line->pos.y;
        z = line->pos.z;
        start->x = x;
        start->y = y;
        start->z = z;
        dx = cosine * length;
        dy = sine * length;
        x = line->pos.x + dx;
        y = line->pos.y + dy;
        z = line->pos.z;
        end->x = x;
        end->y = y;
        end->z = z;

        line->phase += RANDOM(0.1f);
        line->phase -= math_floor(line->phase);
        color = line->alpha;
        alpha = color * (math_sin_turns(line->phase) * 0.2f + 0.8f);
        color = line->color | alpha << 24;
        render_line_gradient(start, end, color, 0, mode, line->unk_20);
        end->x = start->x + (start->x - end->x) * 0.1f;
        end->y = start->y + (start->y - end->y) * 0.1f;
        render_line_gradient(start, end, color, 0, mode, line->unk_20);
        line->pos.x -= line->speed * cosine;
        line->pos.y -= line->speed * sine;
        i--;
        line++;
    }
    task->frames++;
}

/* Creates the 160 tasks of the horizontal speed lines, with three lines each. The first half are light and spread
 * evenly; the others are dark and bunch towards the middle of the screen (y = 240). Lines move faster the farther they are
 * from the middle of the screen. */
void demo_speed_lines_spawn_horizontal(void)
{
    Task *task = g_task_current;
    Task *child;
    Line *items;
    Line *line;
    float height;
    int i, j;

    if (task->param == 0) {
        for (i = 0; i < LINE_COUNT; i++) {
            child = task_create(SC_TASK_KIND_NO_DRAW, 1, (TaskFunc)demo_speed_lines_update,
                                k_task_name_demo_speed_lines);
            if (child) {
                items = (Line *)((char *)child + 64);
                line = items;
                j = 0;
                while (j < 3) {
                    if (i < BRIGHT_LINES) {
                        line->pos.y = rand_lfsr() / 68.2666626f;
                        line->pos.z = LINE_DEPTH;
                        line->color = GOLD_LINE_COLOR;
                        if (i < 60) {
                            line->angle = 0.5f;
                            line->pos.x = -RANDOM(LINE_SPREAD) + SC_SCREEN_WIDTH_F;
                        } else
                            line->pos.x = RANDOM(LINE_SPREAD);
                    } else {
                        height = RANDOM(0.5f) - 0.25f;
                        if (height < 0.0f)
                            line->pos.y =
                                -((math_cos_turns(height - 0.5f) + 1.0f) * 240.0f) + 240.0f;
                        else
                            line->pos.y = -(math_cos_turns(height) * 240.0f) + 480.0f;
                        line->pos.z = LINE_DEPTH;
                        line->color = BROWN_LINE_COLOR;
                        if (i < 140) {
                            line->angle = 0.5f;
                            line->pos.x = -RANDOM(LINE_SPREAD) + SC_SCREEN_WIDTH_F;
                        } else
                            line->pos.x = RANDOM(LINE_SPREAD);
                    }
                    line->unk_1C = 0;
                    if (line->pos.y < SC_SCREEN_CENTER_Y)
                        height = -line->pos.y + SC_SCREEN_CENTER_Y;
                    else
                        height = line->pos.y - SC_SCREEN_CENTER_Y;
                    line->length = rand_lfsr() / 327.68f + 100.0f;
                    line->unk_20 = 0;
                    line->phase = rand_lfsr_unit();
                    if (i < FAST_LINES)
                        line->speed =
                            -(rand_lfsr() / (32768.0f / 30.0f)) + height * 0.05773503f + 30.0f;
                    else
                        line->speed =
                            -(rand_lfsr() / (32768.0f / 10.0f)) + height * 0.0329809785f + 10.0f;
                    line->alpha = (int)(-(rand_lfsr_unit() * 160.0f) + SC_COLOR_MAX_F);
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
        for (i = 0; i < LINE_COUNT; i++) {
            child = task_create(SC_TASK_KIND_NO_DRAW, 1, (TaskFunc)demo_speed_lines_update,
                                k_task_name_demo_speed_lines);
            if (child) {
                items = (Line *)((char *)child + 64);
                line = items;
                j = 0;
                while (j < 3) {
                    if (i < BRIGHT_LINES) {
                        line->pos.x = rand_lfsr() / (32768.0f / 250.0f) +
                                      (rand_lfsr() / 32768.0f < 0.5f ? 0.0f : 390.0f);
                        line->pos.y = rand_lfsr() / (32768.0f / LINE_HEIGHT_SPREAD);
                        line->pos.z = LINE_DEPTH;
                        line->color = PALE_LINE_COLOR;
                    } else {
                        offset = RANDOM(0.5f) - 0.25f;
                        if (offset < 0.0f)
                            line->pos.x =
                                -((math_cos_turns(offset - 0.5f) + 1.0f) * 320.0f) + 320.0f;
                        else
                            line->pos.x = -(math_cos_turns(offset) * 320.0f) + SC_SCREEN_WIDTH_F;
                        line->pos.y = rand_lfsr() / (32768.0f / LINE_HEIGHT_SPREAD);
                        line->pos.z = LINE_DEPTH;
                        line->color = BLUE_LINE_COLOR;
                    }
                    line->unk_1C = 0;
                    if (line->pos.x < SC_SCREEN_CENTER_X)
                        offset = -line->pos.x + SC_SCREEN_CENTER_X;
                    else
                        offset = line->pos.x - SC_SCREEN_CENTER_X;
                    line->angle = 0.25f;
                    line->length = rand_lfsr() / 327.68f + 100.0f;
                    line->unk_20 = 0;
                    line->phase = rand_lfsr_unit();
                    if (i < FAST_LINES)
                        line->speed =
                            -(rand_lfsr() / (32768.0f / 30.0f)) + offset * 0.05773503f + 30.0f;
                    else
                        line->speed =
                            -(rand_lfsr() / (32768.0f / 10.0f)) + offset * 0.0329809785f + 10.0f;
                    line->alpha = (int)(-(rand_lfsr_unit() * 160.0f) + SC_COLOR_MAX_F);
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
typedef struct {
    float left, top, right, bottom, z;
} Box;

extern unsigned int g_demo_gradient_colors[4];
extern Box g_demo_gradient_box;
extern float pow(float base, float exponent);
extern int color_scale_clamped(int color, float level);
extern void render_gradient_box(Box *box, unsigned int *colors, int, int);

#define SHADE(color, level) (color_scale_clamped(color, level) | 0xFF000000)

/* Draws the backdrop of the horizontal weapons: six bands of colour, mirrored at the middle of the screen. The
 * bands drift apart with time, and each colour gets slowly brighter or darker. */
void demo_gradient_bands_horizontal(void)
{
    Task *task = g_task_current;
    Box *band = &g_demo_gradient_box;
    float fall, fast;
    float top, rise, slide, creep, upper_edge, top_edge, lower_edge;

    rise = pow(1.0073f, (unsigned int)task->param);
    fall = pow(0.9995f, (unsigned int)task->param);
    fast = pow(0.9905f, (unsigned int)task->param);
    top = pow(1.0103f, (unsigned int)task->param);
    task->param++;
    slide = (unsigned int)task->param * 0.3f;
    creep = slide * 0.3f;

    /* The upper half: brown, dark brown, light, and the bright middle. */
    band->left = 0.0f;
    band->top = 0.0f;
    band->z = BAND_DEPTH;
    band->right = SC_SCREEN_WIDTH_F;
    band->bottom = upper_edge = 120.0f - slide;
    g_demo_gradient_colors[0] = SHADE(BAND_DARK, top);
    g_demo_gradient_colors[1] = SHADE(BAND_DARK, top);
    g_demo_gradient_colors[2] = SHADE(BAND_MIDDLE, fast);
    g_demo_gradient_colors[3] = SHADE(BAND_MIDDLE, fast);
    render_gradient_box(band, g_demo_gradient_colors, SC_LIST_OPAQUE, 0);

    band->left = 0.0f;
    band->top = upper_edge;
    band->z = BAND_DEPTH;
    band->right = SC_SCREEN_WIDTH_F;
    band->bottom = lower_edge = slide + creep + 100.0f;
    g_demo_gradient_colors[0] = SHADE(BAND_MIDDLE, fast);
    g_demo_gradient_colors[1] = SHADE(BAND_MIDDLE, fast);
    g_demo_gradient_colors[2] = SHADE(BAND_LIGHT, fall);
    g_demo_gradient_colors[3] = SHADE(BAND_LIGHT, fall);
    render_gradient_box(band, g_demo_gradient_colors, SC_LIST_OPAQUE, 0);

    band->left = 0.0f;
    band->top = creep + 220.0f;
    band->z = BAND_DEPTH_FRONT;
    band->right = SC_SCREEN_WIDTH_F;
    band->bottom = top_edge = 20.0f - creep;
    g_demo_gradient_colors[0] = SHADE(BAND_LIGHT, fall);
    g_demo_gradient_colors[1] = SHADE(BAND_LIGHT, fall);
    g_demo_gradient_colors[2] = SHADE(BAND_LIGHT, rise);
    g_demo_gradient_colors[3] = SHADE(BAND_LIGHT, rise);
    render_gradient_box(band, g_demo_gradient_colors, SC_LIST_OPAQUE, 0);

    band->left = 0.0f;
    /* The lower half, the same in reverse. */
    band->top = 240.0f;
    band->z = BAND_DEPTH_FRONT;
    band->right = SC_SCREEN_WIDTH_F;
    band->bottom = top_edge;
    g_demo_gradient_colors[0] = SHADE(BAND_LIGHT, rise);
    g_demo_gradient_colors[1] = SHADE(BAND_LIGHT, rise);
    g_demo_gradient_colors[2] = SHADE(BAND_LIGHT, fall);
    g_demo_gradient_colors[3] = SHADE(BAND_LIGHT, fall);
    render_gradient_box(band, g_demo_gradient_colors, SC_LIST_OPAQUE, 0);

    band->left = 0.0f;
    band->top = 260.0f - creep;
    band->z = BAND_DEPTH;
    band->right = SC_SCREEN_WIDTH_F;
    band->bottom = lower_edge;
    g_demo_gradient_colors[0] = SHADE(BAND_LIGHT, fall);
    g_demo_gradient_colors[1] = SHADE(BAND_LIGHT, fall);
    g_demo_gradient_colors[2] = SHADE(BAND_MIDDLE, fast);
    g_demo_gradient_colors[3] = SHADE(BAND_MIDDLE, fast);
    render_gradient_box(band, g_demo_gradient_colors, SC_LIST_OPAQUE, 0);

    band->left = 0.0f;
    band->top = slide + 360.0f;
    band->z = BAND_DEPTH;
    band->right = SC_SCREEN_WIDTH_F;
    band->bottom = upper_edge;
    g_demo_gradient_colors[0] = SHADE(BAND_MIDDLE, fast);
    g_demo_gradient_colors[1] = SHADE(BAND_MIDDLE, fast);
    g_demo_gradient_colors[2] = SHADE(BAND_DARK, top);
    g_demo_gradient_colors[3] = SHADE(BAND_DARK, top);
    render_gradient_box(band, g_demo_gradient_colors, SC_LIST_OPAQUE, 0);
}
