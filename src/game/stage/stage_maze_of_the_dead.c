/* @unit 8c08a020-8c08ad80 @fill NOP:00 -round=zero -speed */
/* Sets up and runs the Maze of the Dead: candles, glows and lights. Also the title screen's scene. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    int unk_000[2];
    float charge;
    int unk_00C[7];
    float stretch_x;
    float stretch_y;
    int unk_030;
    short unk_034;
    char unk_036;
    unsigned char flip;
    int unk_038[7];
    short unk_054;
    char unk_056;
    unsigned char alpha;
    int unk_058[3];
    float base_x;
    int unk_068;
    float base_z;
    int unk_070[6];
    float pulse_phase;
    float sway_phase;
} Effect;

extern Task *g_task_current;
extern Effect *g_task_current_work;
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern float math_cos_turns(float angle);
extern int rand(void);
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))
typedef struct {
    int unk_000[67];
    float right_x;
    int unk_110;
    float right_z;
} Camera;
extern Camera g_camera_state;

#define SWAY_SIZE 0.1f
#define SCALE_SWAY 0.15f
#define LEVEL_OFFSET 0.15f
#define LEVEL_GROWTH 59.7f

void candle_glow_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    Camera *camera;
    float angle;
    float sway;
    float scale;
    float level;
    float charge;

    if (task->wait == 0) {
        task->wait = 2;
        work->flip = (work->flip + 1) & 3;
    }
    angle = work->sway_phase;
    angle += rand_lfsr_unit() * 0.03f + RANDOM(0.03f);
    angle -= math_floor(angle);
    work->sway_phase = angle;
    sway = math_cos_turns(angle) * SWAY_SIZE;
    camera = &g_camera_state;
    task->pos.x = work->base_x + sway * camera->right_x;
    task->pos.z = work->base_z + sway * camera->right_z;
    angle = work->pulse_phase;
    angle += rand_lfsr_unit() * 0.07f + RANDOM(0.07f);
    angle -= math_floor(angle);
    work->pulse_phase = angle;
    scale = 1.0f + math_sin_turns(angle) * SCALE_SWAY;
    work->stretch_x = work->stretch_y = scale;
    charge = work->charge;
    if (charge > 0) {
        level = LEVEL_OFFSET + charge * 5.0f;
        if (level > 0.5f)
            level = 0.5f;
        level = (math_sin_turns(0.75f - level) + 1.0f) * 0.5f;
        level *= LEVEL_GROWTH;
        work->alpha = scale * level;
    }
}

typedef struct {
    int unk_000;
    int unk_004;
    float phase_a;
    float phase_b;
    int unk_010;
    short *source2;
    short *target2;
    short *source;
    short *target;
} Flash;

typedef short Row[11];
typedef struct {
    Row row[8];
} Palettes;
typedef struct {
    int unk_000[112];
    Palettes *colours; /* 0x1C0 */
    short palette[8][44]; /* 0x1C4 */
} Game;
extern Game g_match;

extern Task *task_create(int group, int priority, void (*update)(void), char *name);
extern char k_task_name_maze_light_blur[];

#define FLAME_SCALE 100.0f
#define FLAME_WIDTH 2.46f
#define FLAME_HEIGHT 0.006f
#define HALO_SIZE 11.6112f
#define FLAME_DEPTH 1.05f
#define HALO_DEPTH 1.15f
#define TARGET_SHARE 0.25f
#define FIRST_SWING 40.0f
#define SECOND_SWING 60.0f
#define TITLE_PICTURE 15
#define FIRST_STEP_LEAST 0.03f
#define FIRST_STEP_RANGE 0.071f
#define SECOND_STEP_LEAST 0.00415f
#define SECOND_STEP_RANGE 0.1234f

void stage_maze_light_blur_update(void)
{
    Flash *work = (Flash *)g_task_current_work;
    float first, second;
    short *source, *target;
    int offset;

    first = work->phase_a;
    second = work->phase_b;
    first += FIRST_STEP_LEAST + rand_lfsr_unit() * FIRST_STEP_RANGE;
    second += SECOND_STEP_LEAST + rand_lfsr_unit() * SECOND_STEP_RANGE;
    first -= math_floor(first);
    second -= math_floor(second);
    work->phase_a = first;
    work->phase_b = second;
    source = work->source;
    target = work->target;
    offset = math_sin_turns(first) * FIRST_SWING;
    target[0] = source[0] + offset;
    target[1] = source[1] - offset * TARGET_SHARE;
    source = work->source2;
    target = work->target2;
    offset = math_sin_turns(second) * SECOND_SWING;
    target[0] = source[0] + offset;
    target[1] = source[1] - offset * TARGET_SHARE;
}

void *stage_maze_light_blur_create(void *caller)
{
    register Task *task = task_create(SC_TASK_KIND_NO_DRAW, 1, stage_maze_light_blur_update,
                                      k_task_name_maze_light_blur);
    register Flash *work = (Flash *)(task + 1);
    Game *game = &g_match;
    register Palettes *colours = game->colours;

    work->unk_000 = 0;
    work->unk_004 = 1;
    work->source2 = colours->row[5];
    work->target2 = game->palette[1];
    work->source = colours->row[1];
    work->target = game->palette[0];
    return caller;
}

extern void task_run_all(void);
extern int syTmrGenGetCount(void);
extern void rand_lfsr(void);

/* Step both generators a time-dependent number of times. */
void stage_maze_of_the_dead_update(void)
{
    int i;

    task_run_all();
    for (i = 127 & syTmrGenGetCount(); i > 0; i--) {
        rand_lfsr();
        rand();
    }
}

typedef struct {
    int unk_00[12];
    int format;
} Image;
typedef struct {
    Image *image;
    int second;
} Pair;
typedef struct {
    char unk_00[0x17afe0];
    char table[4];
} Memory;
typedef struct {
    float x, y, z, w;
} Place;
typedef struct {
    int unk_00[8];
    float width, height, stretch_x, stretch_y, depth_scale;
    char kind, reload_view, on_ground, turn;
    char wide_uvs, fade_ease;
    short frame;
    int *ta; /* 0x3C */
    void *look;
    int ta0, ta1, ta2, ta3; /* 0x44 */
    int color, offset_color, unk_5C[2]; /* 0x54 */
    Place from; /* 0x64 */
    int first; /* 0x74 */
    float phase, speed; /* 0x78 */
    int unk_80;
    float unk_84, pulse_phase, sway_phase;
} Light;
extern Memory *g_work_ram;
extern float g_stage_effect_depth;
extern Place *g_stage_position_list;
extern short g_stage_position_count;
extern char k_task_name_candle_group[], k_task_name_candle_flame[], k_task_name_candle_glow[],
    g_effect_full_uvs[];
extern int archive_get_entry(int file, int part);
extern void texture_load_pal4(int data, int count, int kind, Pair *image, char *memory);
extern int texture_create_uv_grid(int *points, int base, int count, int width, int height,
                                  int right, int down, int columns, int w, int h, int x, int y,
                                  int both);
extern void candle_group_task(void), candle_flame_init(void);

#define SWAY_PHASE_RANGE (1.0f / 32767.0f)
#define POINTS_COUNT 32
#define POINTS_CELL_WIDTH 32
#define POINTS_CELL_HEIGHT 63
#define POINTS_COLUMNS 8
#define POINTS_SHEET_WIDTH 256
#define POINTS_SHEET_HEIGHT 256
#define SPEED_LEAST 0.35f
#define SPEED_RANGE 0.1f
#define PHASE_RANGE 64.0f
#define FROM_Y_OFFSET 0.6f

/* Lights `count` candles, one at each of `at`, with a glow over each; returns the end of the memory used. */
int candles_create(int base, int file, Place *at, int count, int part, int kind, int color,
                   int glow)
{
    int points;
    Pair flame, halo;
    Light *work;
    Task *task;
    int left;
    Place *p;
    int i, end;

    texture_load_pal4(archive_get_entry(file, part++), 1, kind++, &flame, g_work_ram->table);
    texture_load_pal4(archive_get_entry(file, part), 1, kind, &halo, g_work_ram->table);
    end = texture_create_uv_grid(&points, base, POINTS_COUNT, POINTS_CELL_WIDTH, POINTS_CELL_HEIGHT,
                                 0, 1, POINTS_COLUMNS, POINTS_SHEET_WIDTH, POINTS_SHEET_HEIGHT, 0,
                                 0, 0);
    task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, candle_group_task, k_task_name_candle_group);
    g_task_current = task;
    p = at;
    left = count;
    for (i = 0; left > 0; --left) {
        task = task_create(SC_TASK_KIND_SPRITE, 1, candle_flame_init, k_task_name_candle_flame);
        work = (Light *)(task + 1);
        task->param = i++;
        work->from.x = task->pos.x = p->x;
        task->pos.y = p->y;
        work->from.y = task->pos.y;
        task->pos.z = p->z;
        work->from.z = task->pos.z;
        work->from.w = task->pos_w = 1.0f;
        work->width = FLAME_WIDTH * FLAME_SCALE;
        work->width = FLAME_WIDTH * FLAME_SCALE;
        work->height = FLAME_HEIGHT * FLAME_SCALE;
        work->stretch_x = 1.0f;
        work->stretch_y = 1.0f;
        work->depth_scale = FLAME_DEPTH * g_stage_effect_depth;
        work->kind = 2;
        work->reload_view = 0;
        work->on_ground = 1;
        work->turn = rand() & 1;
        work->wide_uvs = 0;
        work->frame = 0;
        work->ta = &work->ta0;
        work->look = (void *)(unsigned)points;
        work->fade_ease = 1;
        work->ta0 = SC_PVR_TA_SPRITE_STRIPS_2;
        work->ta1 = SC_PVR_ISP_SPRITE;
        work->ta2 = flame.image->format | SC_PVR_TSP_ADD;
        work->ta3 = flame.second;
        work->color = work->first = color;
        work->offset_color = 0;
        work->speed = SPEED_LEAST + RANDOM(SPEED_RANGE);
        work->phase = PHASE_RANGE * rand_lfsr_unit();
        work->sway_phase = (SWAY_PHASE_RANGE) * (rand() & SC_RAND_MAX);
        work->pulse_phase = rand_lfsr_unit();
        p = p + 1;
    }
    if (0U) {
        *(float *)&flame = 0.35f;
        *(int *)&flame = SC_PVR_TA_SPRITE_STRIPS_2;
    } /* SHC regalloc barrier */
    p = at;
    left = count;
    for (i = 0; left > 0; left -= 1) {
        task =
            task_create(SC_TASK_KIND_SPRITE_FACING, 1, candle_glow_update, k_task_name_candle_glow);
        work = (Light *)(task + 1);
        task->param = i++;
        work->from.x = task->pos.x = p->x;
        work->from.y = task->pos.y = FROM_Y_OFFSET + p->y;
        work->from.z = task->pos.z = p->z;
        work->from.w = task->pos_w = 1.0f;
        work->width = HALO_SIZE * FLAME_SCALE;
        work->height = HALO_SIZE * FLAME_SCALE;
        work->stretch_y = work->stretch_x = 1.0f;
        work->depth_scale = HALO_DEPTH * g_stage_effect_depth;
        work->kind = 2;
        work->reload_view = 0;
        work->on_ground = 0;
        work->turn = rand() & SC_ROLL_4;
        work->wide_uvs = 0;
        work->frame = 0;
        work->ta = &work->ta0;
        work->look = g_effect_full_uvs;
        work->fade_ease = 1;
        work->ta0 = SC_PVR_TA_SPRITE_STRIPS_2;
        work->ta1 = SC_PVR_ISP_SPRITE;
        work->ta2 = halo.image->format | SC_PVR_TSP_ADD;
        work->ta3 = halo.second;
        work->color = work->first = glow;
        work->offset_color = 0;
        work->unk_84 = RANDOM(1.0f);
        work->pulse_phase = RANDOM(1.0f);
        work->sway_phase = (SWAY_PHASE_RANGE) * (rand() & SC_RAND_MAX);
        p++;
    }
    g_task_current = 0;
    return end;
}

extern void texture_free_stage_pages(void);
extern void wind_init_rotating_reverse(void);
extern int task_pool_init(int memory, int count);

#define TASK_POOL_SIZE 200
#define CANDLES_GLOW (-4421)

/* Sets the title's scene up. */
void *stage_maze_of_the_dead_setup(int m, int f)
{
    int memory = m;
    int file = f;
    texture_free_stage_pages();
    wind_init_rotating_reverse();
    {
        char *end;
        memory = task_pool_init(memory, TASK_POOL_SIZE);
        end = (char *)candles_create(memory, file, g_stage_position_list, g_stage_position_count, 0,
                                     16, -1, CANDLES_GLOW);
        end = stage_maze_light_blur_create(end);
        return end;
    }
}

typedef struct {
    float x, y, w, h, z;
} Box;
typedef struct {
    unsigned char blue, green, red, alpha;
} Colour;
typedef struct {
    short unk_00, fade;
    int unk_04[7];
    float near, far; /* 0x20 */
    unsigned level; /* 0x28 */
} Fog;
extern Fog g_scroll_plane;
extern unsigned g_task_run_count;
extern char *g_render_scratch;
extern char k_fmt_title_produced_by[], k_fmt_title_tagline[], k_fmt_title_soulcalibur[],
    k_fmt_title_soulcalibur_shadow[], k_fmt_title_for[], k_fmt_title_dreamcast[],
    k_fmt_title_tagline_measure[], k_fmt_title_soul_calibur_measure[];
extern void texture_build_twiddle_table(void), jpeg_init_cosine_table(void),
    scroll_load_numbered_picture(char *p, int n), scroll_draw(void);
extern void title_draw_logo_sprite(float x, float y, float w, unsigned color, unsigned mode,
                                   float h);
extern void text_set_depth(float);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern float text_measure(char *fmt, ...);
extern void render_gradient_box(Box *box, unsigned *colors, int mode, unsigned flags);

#define NEAR_SCALE (1.0f / 18.0f)
#define FADE_MOST 0.3f
#define FAR_OFFSET 3.0f
#define ALPHA_LIMIT 255
#define SHADE_LIMIT 0.85f
#define TITLE_DRAW_WIDTH_SCALE 1.1f
#define BOX_X_OFFSET 320.0f
#define BOX_Z 1851.8519f
#define BOX_W_SCALE 0.98f

/* Draws the title: fades the picture in and lights up its two lines one after the other. */
void title_draw(int show, unsigned color)
{
    Colour back;
    Colour *colour;
    unsigned level;
    float time, near, wave, shade;
    Colour colors[4];
    Box box;

    if (!show) {
        texture_build_twiddle_table();
        jpeg_init_cosine_table();
        scroll_load_numbered_picture(g_render_scratch, TITLE_PICTURE);
        g_task_run_count = 0;
        return;
    }
    level = (unsigned char)color;
    g_scroll_plane.level = color;
    time = (float)(unsigned)(unsigned char)color * 0.008333333f;
    if (time > 1.0f)
        time = 1.0f;
    near = time;
    g_scroll_plane.fade =
        (FADE_MOST - (math_sin_turns(time * 0.5f + -0.25f) + 1.0f) * 0.15f) * SC_ANGLE_UNITS;
    g_scroll_plane.near = near;
    g_scroll_plane.far = FAR_OFFSET - time * 2.0f;
    scroll_draw();
    shade = (float)(unsigned)(unsigned char)color * 0.00392156862f;
    if (shade > 1.0f)
        shade = 1.0f;
    title_draw_logo_sprite(320.0f, 240.0f, 1923.0771f, color, SC_PVR_BLEND_ALPHA,
                           5.0f - shade * 4.0f);
    colour = (Colour *)&back;
    *(unsigned *)colour = color;
    colour->red = colour->green = colour->blue = 255 - colour->alpha;
    /* SHC regalloc barrier */
    if (0U) {
        *(int *)1000 = 2000;
        *(int *)1000 = 2000;
        *(int *)1001 = 2001;
        *(int *)1001 = 2001;
        *(int *)1002 = 2002;
        *(int *)1002 = 2002;
        *(int *)1003 = 2003;
        *(int *)1003 = 2003;
        *(int *)1004 = 2004;
        *(int *)1004 = 2004;
        *(int *)1005 = 2005;
        *(int *)1005 = 2005;
        *(int *)1006 = 2006;
        *(int *)1006 = 2006;
    } /* SHC regalloc barrier */
    if (colour->alpha < ALPHA_LIMIT)
        title_draw_logo_sprite(320.0f, 240.0f, 2777.0f, *(unsigned *)colour, 0xc000000,
                               shade * 6.0f);
    text_set_depth(1666.6668f);
    text_printf_centered(SC_VIEW_CENTER_X, 190.0f - (1.0f - shade) * 16.0f, k_fmt_title_produced_by,
                         level, 2.0f - near, near);
    text_printf_centered(SC_VIEW_CENTER_X, 300.0f, k_fmt_title_tagline, 0xffb0c8e8, level,
                         0xffe8e8e8);
    text_printf_centered(SC_VIEW_CENTER_X, 330.0f, k_fmt_title_soulcalibur, 1.0f, 1.25f, 7, level);
    text_printf_centered(321.0f, 333.0f, k_fmt_title_soulcalibur_shadow, 1562.5f, 1.03f, 1.28f, 1,
                         level >> 2);
    text_set_depth(1666.6668f);
    text_printf_centered(SC_VIEW_CENTER_X, 360.0f, k_fmt_title_for, 7, level);
    text_printf_centered(SC_VIEW_CENTER_X, 380.0f, k_fmt_title_dreamcast, 7, level);
    if (shade > SHADE_LIMIT || g_task_run_count) {
        if (shade > SHADE_LIMIT)
            g_task_run_count++;
        else
            g_task_run_count--;
        {
            float width, near, far;
            near = g_task_run_count * (NEAR_SCALE);
            far = near - 1.0f;
            if (near > 1.0f)
                near = 1.0f;
            if (far > 1.0f) {
                far = 1.0f;
            } else if (far < 0.0f)
                far = 0.0f;
            *(unsigned *)&colors[0] = *(unsigned *)&colors[2] = 0;
            *(unsigned *)&colors[1] = *(unsigned *)&colors[3] = 0x885040ff;
            width = text_measure(k_fmt_title_tagline_measure) * TITLE_DRAW_WIDTH_SCALE;
            box.x = BOX_X_OFFSET - width * 0.5f;
            box.y = 324.5f;
            box.z = BOX_Z;
            box.w = (1.0f - near * 0.98f) * width;
            box.h = 2.0f;
            render_gradient_box(&box, (unsigned *)colors, 2, SC_PVR_BLEND_ADD);
            box.x += box.w;
            *(unsigned *)&colors[0] = *(unsigned *)&colors[2] = *(unsigned *)&colors[1];
            colors[1].alpha = colors[3].alpha = far * 119.0f;
            near *= width;
            box.w = near * BOX_W_SCALE;
            render_gradient_box(&box, (unsigned *)colors, 2, SC_PVR_BLEND_ADD);
        }
        {
            float width, near, far;
            near = (float)(int)(g_task_run_count - 6) * (1.0f / 18.0f);
            far = near - 1.0f;
            if (near > 1.0f)
                near = 1.0f;
            if (far > 1.0f) {
                far = 1.0f;
                g_task_run_count--;
            } else if (far < 0.0f)
                far = 0.0f;
            *(unsigned *)&colors[0] = *(unsigned *)&colors[2] = 0;
            *(unsigned *)&colors[1] = *(unsigned *)&colors[3] = 0x885040ff;
            width = text_measure(k_fmt_title_soul_calibur_measure) * TITLE_DRAW_WIDTH_SCALE;
            box.x = BOX_X_OFFSET - width * 0.5f;
            box.y = 356.5f;
            box.z = BOX_Z;
            box.w = (1.0f - near * 0.98f) * width;
            box.h = 2.0f;
            render_gradient_box(&box, (unsigned *)colors, 2, SC_PVR_BLEND_ADD);
            box.x += box.w;
            *(unsigned *)&colors[0] = *(unsigned *)&colors[2] = *(unsigned *)&colors[1];
            colors[1].alpha = colors[3].alpha = far * 119.0f;
            near *= width;
            box.w = near * BOX_W_SCALE;
            render_gradient_box(&box, (unsigned *)colors, 2, SC_PVR_BLEND_ADD);
        }
    }
}
