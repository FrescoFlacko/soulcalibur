/* @unit 8c0fb9e0-8c0fcbc0 -round=zero -speed */
/* Opening: light beams, the tiles that flip over, and the background of Yoshimitsu's scene. */
#include "game/raw_access.h"
#include "game/sc_ui_defs.h"

#define TILE_COLUMNS 10
#define TILE_ROWS 8
#define TILE_HALF_SIZE 41.832f /* before the turned tile is projected */
#define TILE_VIEW_DISTANCE 1000.0f
#define TILE_VIEW_SCALE 765.0f
#define TILE_WIDTH 64.0f
#define TILE_COLOR 0xFFF0F0F0
#define TILE_TSP 0x20B020DB
#define SWEEP_COUNT 3
#define SWEEP_HALF_WIDTH 30.0f
#define BORDER_COLOR_REGISTER 0xA05F80B4 /* graphics chip: colour of what nothing covers */
#define BEAM_TOP -300.0f /* outside the screen, above and below */
#define BEAM_BOTTOM 800.0f
#define BEAM_FRAMES 100
#define BACK_BEAM_FRAMES 200
#define BEAM_WIDTH_MIN 20.0f
#define HSV_MAX 0xFFF
#define HSV_FULL 0x1000

#define BACKDROP_DEPTH 0.001f /* behind everything else */

typedef struct {
    float x, y;
    float dx, dy;
    float unk_10;
    float unk_14;
    float flip_speed;
    float half_width;
    int start;
    int end;
} Sweep;

typedef struct {
    float x, y;
    float dx, dy;
    short face, turning;
} FlipTile;

typedef struct {
    FlipTile spark[10][8];
    Sweep slide[3];
} FlipTileWork;

typedef struct {
    char unk_000[0x290];
    int time;
    char unk_294[0x390 - 0x294];
    FlipTileWork *work;
    char unk_394[0x3B0 - 0x394];
    int tex[2];
} OpeningScene;

typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    char unk_0C[0x1C - 0x0C];
    unsigned int addr;
    char unk_20[0x40 - 0x20];
} TexEntry;

typedef struct {
    char unk_00[0x38];
    short v[4];
    char unk_40[0x58 - 0x40];
} LightDef;

typedef struct {
    char unk_000[0x29C];
    LightDef light;
} SceneDefs;

typedef struct {
    unsigned char white;
    char unk_01[0x90 - 1];
} LightBorder;

typedef struct {
    float x, y;
    float w, h;
    float u, v;
    float du, dv;
    float z;
    unsigned int *color;
    unsigned int tsp, tcw;
} TaRect;

typedef union {
    unsigned int w;
    struct {
        unsigned char b, g, r, a;
    } c;
} Color;

typedef struct {
    short level;
    char unk_0002[0x45DC - 2];
} ModelFade;

typedef struct {
    float x, y, z;
    float vx, vy;
    float dx, dy;
    float w;
    int start, end;
} Beam;

typedef struct {
    char unk_0000[0x5C0C];
    int side;
} Fighter;

typedef struct {
    Beam b[16];
} BeamSet;

extern TexEntry g_texture_table[];
extern SceneDefs g_opening_scene_flip_tiles[];
extern char g_stage_light_sets[];
extern LightBorder g_fighter_light_border[];
extern void stage_light_set(LightDef *l);
extern int debug_log_stub();
extern void stage_light_update(char *p);
extern void math_mtx_rot_zyx_inverse(Mtx *m, float x, float y, float z);
extern void render_submit_texture_strip(Vec4 *v, Vec4 *uv, unsigned int *c, int n, int kind,
                                        unsigned int a, unsigned int b, unsigned int tsp,
                                        unsigned int tcw);

/* Compiled out, but the call still keeps its argument in a register up to this point. */
#define DEBUG_LOG \
    if (0)        \
    debug_log_stub
#define TEX_ADDR(t) ((t)->format | ((t)->addr >> 3 & 0x1FFFFF))

extern TaRect g_opening_yoshimitsu_bg_rect;
extern int g_system_stage_draw_flags;
extern ModelFade g_fighter_model_fade[];
extern void render_rect_opaque_textured(TaRect *r);
extern void render_rect_translucent_textured(TaRect *r);
extern int rand(void);

void opening_set_beam_velocity(Beam *beam)
{
    float frames = beam->end - beam->start;
    float target_x = beam->vx;
    float target_y = beam->vy;

    beam->vx = (target_x - beam->x) / frames;
    beam->vy = (target_y - beam->y) / frames;
}

int opening_is_inside_sweep(Sweep *sweep, float x, float y)
{
    float dir_x, dir_y, inv, front_x, back_x, front_y, back_y, past_front, past_back;

    dir_x = sweep->dx;
    dir_y = sweep->dy;
    inv = 1.0f / sqrt(dir_x * dir_x + dir_y * dir_y);
    front_x = sweep->x + sweep->dx * (inv * sweep->half_width);
    back_x = sweep->x - sweep->dx * (inv * sweep->half_width);
    front_y = sweep->y + sweep->dy * (inv * sweep->half_width);
    back_y = sweep->y - sweep->dy * (inv * sweep->half_width);
    past_front = y - front_y + sweep->dx / sweep->dy * (x - front_x);
    past_back = (x - back_x) * (sweep->dx / sweep->dy) + y - back_y;

    if (past_front < 0.0f && past_back > 0.0f)
        return 1;
    return 0;
}

void opening_set_sweep_velocity(Sweep *sweep)
{
    float frames = (float)sweep->end - (float)sweep->start;
    float x = sweep->x;
    float y = sweep->y;
    float target_x = sweep->dx;
    float target_y = sweep->dy;

    sweep->dx = (target_x - x) / frames;
    sweep->dy = (target_y - y) / frames;
}

void opening_draw_flip_tile(FlipTile *flip_tile, OpeningScene *opening, float x, float y)
{
    Vec4 v[4];
    Vec4 uv[4];
    float *corner;
    Vec4 *vertex;
    int i;

    uv[0].x = uv[0].y = uv[1].y = uv[2].x = 0.0f;
    uv[1].x = uv[2].y = uv[3].y = uv[3].x = 1.0f;
    {
        Mtx matrix;
        Vec4 corners[4];
        Vec4 out;
        float k;

        corners[0].x = -TILE_HALF_SIZE;
        corners[0].y = -TILE_HALF_SIZE;
        corners[0].z = 0.0f;
        corners[1].x = TILE_HALF_SIZE;
        corners[1].y = -TILE_HALF_SIZE;
        corners[1].z = 0.0f;
        corners[2].x = -TILE_HALF_SIZE;
        corners[2].y = TILE_HALF_SIZE;
        corners[2].z = 0.0f;
        corners[3].x = TILE_HALF_SIZE;
        corners[3].y = TILE_HALF_SIZE;
        corners[3].z = 0.0f;
        corners[0].w = corners[1].w = corners[2].w = corners[3].w = 1.0f;
        math_mtx_rot_zyx_inverse(&matrix, flip_tile->x, flip_tile->y, 0.0f);
        matrix.m30 = 0.0f;
        matrix.m31 = 0.0f;
        matrix.m32 = TILE_VIEW_DISTANCE;
        ld_ext((float(*)[4]) & matrix);
        v[0].z = v[1].z = v[2].z = v[3].z = BACKDROP_DEPTH;
        for (i = 0; i < 4; i++) {
            corner = &corners[i].x;
            ftrv(corner, (float *)&out);
            k = TILE_VIEW_SCALE / out.z;
            vertex = v + i;
            vertex->x = x + out.x * k;
            vertex->y = y + out.y * k;
        }
    }
    {
        unsigned int colors[4];
        TexEntry *entry = &g_texture_table[opening->tex[flip_tile->face]];
        unsigned int tsp, tcw;

        colors[0] = colors[1] = colors[2] = colors[3] = TILE_COLOR;
        tsp = TILE_TSP;
        tcw = entry->format | (entry->addr >> 3 & SC_TCW_ADDRESS);
        render_submit_texture_strip(v, uv, colors, 4, 0, 0x8080008A, SC_ISP_DEPTH_GREATER, tsp,
                                    tcw);
    }
}

int opening_init_flip_tiles(OpeningScene *opening)
{
    FlipTileWork *w = opening->work;
    int i, j;
    FlipTile *tile;
    FlipTile *row_tile;
    FlipTile(*row)[8];
    Sweep *sweep;

    for (row = w->spark; row < w->spark + TILE_COLUMNS; row += 1) {
        for (i = 0, row_tile = *row; i < 8; i++, row_tile++) {
            tile = row_tile;
            tile->x = 0.0f;
            tile->y = 0.0f;
            tile->dx = 0.0f;
            tile->dy = 0.0f;
            tile->face = 0;
            tile->turning = 0;
        }
    }
    sweep = w->slide;
    sweep->start = 10;
    sweep->end = 80;
    sweep->half_width = SWEEP_HALF_WIDTH;
    sweep->flip_speed = 0.008f;
    sweep->x = -10.0f;
    sweep->y = -10.0f;
    sweep->dx = 700.0f;
    sweep->dy = 500.0f;
    opening_set_sweep_velocity(sweep);
    sweep = w->slide;
    sweep += 1;
    sweep->start = 100;
    sweep->end = 200;
    sweep->half_width = SWEEP_HALF_WIDTH;
    sweep->flip_speed = 0.008f;
    sweep->x = 600.0f;
    sweep->y = -100.0f;
    sweep->dx = 25.0f;
    sweep->dy = 500.0f;
    opening_set_sweep_velocity(sweep);
    sweep = w->slide;
    sweep += 2;
    sweep->start = 280;
    sweep->end = 310;
    sweep->half_width = SWEEP_HALF_WIDTH;
    sweep->flip_speed = 0.01f;
    sweep->x = 700.0f;
    sweep->y = 100.0f;
    sweep->dx = -100.0f;
    sweep->dy = 300.0f;
    opening_set_sweep_velocity(sweep);
    return sizeof(FlipTileWork);
}

/* Moves and draws the wall of 10 by 8 tiles that turn over in Yoshimitsu's scene. An invisible sweep crosses the
 * wall; every tile it touches makes a quarter turn (half a unit of y) and shows its next face. Three sweeps follow
 * each other, with a light colour for each. */
void opening_update_flip_tiles(OpeningScene *opening)
{
    FlipTileWork *work = opening->work;
    int time = opening->time;
    int hit = 0;
    Sweep *slide, *sweep, *active_sweep;
    int i, j;
    float tile_width = TILE_WIDTH;
    float tile_height = 60.0f;
    float column_width, row_height;
    float zero;
    LightDef light;

    /* Move the sweeps. */
    for (slide = work->slide; slide < work->slide + SWEEP_COUNT; slide++) {
        sweep = slide;
        if (time >= sweep->start && time <= sweep->end) {
            sweep->x += sweep->dx;
            sweep->y += sweep->dy;
            hit = 1;
            active_sweep = sweep;
        }
    }
    /* Turn the tiles. */
    for (i = 0, zero = 0.0f; i < TILE_COLUMNS; i++) {
        for (j = 0; j < TILE_ROWS; j++) {
            FlipTile *tile = &work->spark[i][j];

            if (hit && opening_is_inside_sweep(active_sweep, i * tile_width + 32.0f,
                                               j * tile_height + 30.0f)) {
                tile->dx = sweep->flip_speed;
                tile->dy = sweep->flip_speed;
            }
            tile->x += tile->dx;
            tile->y += tile->dy;
            if (fabs(tile->y) > tile->face * 0.5f + 0.25f && tile->turning == 0) {
                tile->face++;
                tile->turning = 1;
                if (tile->face > 3)
                    tile->face = 0;
            }
            if (fabs(tile->y) > tile->face * 0.5f && tile->turning != 0) {
                tile->y = tile->face * 0.5f;
                tile->dy = zero;
                tile->x = tile->face * 0.5f;
                tile->dx = zero;
                tile->turning = 0;
            }
        }
    }
    /* The light: hue, saturation, brightness and a level that changes with the sweeps. */
    light = g_opening_scene_flip_tiles->light;
    if (time < 96)
        ;
    else if (time < 213) {
        light.v[0] = 0;
        light.v[1] = HSV_MAX;
        light.v[2] = HSV_FULL;
        light.v[3] = 860;
    } else if (time < 346) {
        light.v[0] = 126;
        light.v[1] = HSV_MAX;
        light.v[2] = HSV_FULL;
        light.v[3] = 655;
    } else {
        light.v[0] = 65;
        light.v[1] = HSV_MAX;
        light.v[2] = 2458;
        light.v[3] = 983;
    }
    stage_light_set(&light);
    stage_light_update(g_stage_light_sets);
    /* Draw them. */
    column_width = TILE_WIDTH;
    row_height = TILE_WIDTH;
    for (i = 0; i < TILE_COLUMNS; i++) {
        for (j = 0; j < TILE_ROWS; j++) {
            FlipTile *tile = &work->spark[i][j];
            OpeningScene *scene = opening;
            float y = j * row_height + 32.0f;

            opening_draw_flip_tile(tile, scene, i * column_width + 32.0f, y);
        }
    }
    DEBUG_LOG(zero);
}

int opening_set_white_border(int unused, char *owner)
{
    *(int *)BORDER_COLOR_REGISTER = SC_COLOR_LIGHT_GREY;
    g_fighter_light_border[*(int *)(owner + 0x5C0C)].white = 0xFF;
    return 0;
}

void opening_draw_yoshimitsu_background(OpeningScene *opening, Fighter *fighter)
{
    int fade;
    int time = opening->time;

    {
        unsigned int color[4];
        TaRect rect;
        Color overlay;
        TexEntry *texture;

        rect = g_opening_yoshimitsu_bg_rect;
        texture = g_texture_table + opening->tex[0];
        rect.tsp = 0x2040202D;
        rect.tcw = TEX_ADDR(texture);
        if (time < 80)
            ;
        else if (time < 400)
            ;
        color[0] = color[1] = color[2] = color[3] = 0xFFFFFFFF;
        rect.color = color;
        rect.z = 0.0001f;
        render_rect_opaque_textured(&rect);
        overlay.w = 0x80FFFFFF;
        rect.tsp = 0x945020ED;
        rect.tcw = TEX_ADDR(texture);
        if (time <= 180)
            overlay.c.a = 240 - time;
        else if (time < 210)
            overlay.c.a = 60 - (time - 180) * 2;
        else
            overlay.c.a = 0;
        rect.z = 1000.0f;
        color[0] = color[1] = color[2] = color[3] = overlay.w;
        render_rect_translucent_textured(&rect);
    }
    {
        Color back;

        back.w = SC_COLOR_LIGHT_GREY;
        if (time <= 200)
            back.c.r = 200 - time;
        else
            back.c.r = 0;
        *(int *)BORDER_COLOR_REGISTER = back.w;
    }
    g_system_stage_draw_flags = 0;
    if (time < 100)
        fade = 250 - time;
    else if (time < 175)
        fade = 150 - (time - 100) * 2;
    else
        fade = 0;
    g_fighter_model_fade[fighter->side].level = fade;
}

/* Sets up 16 light beams, which cross the screen from random places at its upper and lower edges. The first eight
 * are broad and lie in front, 10 frames apart; the others are slower, 30 frames apart. Returns the size of the
 * work area. */
int opening_init_light_beams(OpeningScene *opening)
{
    Beam *new_beam;
    int start;
    Sweep *sweep;
    int range = 20;
    int i;
    int j;
    Beam *slot;
    BeamSet *beam = (BeamSet *)opening->work;

    for (i = 0; i < 8; i++) {
        float w;

        slot = &beam->b[i];
        new_beam = slot;
        new_beam->x = rand() % SC_SCREEN_WIDTH;
        new_beam->vx = rand() % SC_SCREEN_WIDTH;
        if (i % 2) {
            new_beam->y = BEAM_TOP;
            new_beam->vy = BEAM_BOTTOM;
        } else {
            new_beam->y = BEAM_BOTTOM;
            new_beam->vy = BEAM_TOP;
        }
        new_beam->dx = 100.0f;
        new_beam->dy = rand() % 100 - 50.0f;
        new_beam->z = 1000.0f + i;
        w = 1.5f;
        new_beam->start = start = i * 10;
        new_beam->end = start + BEAM_FRAMES;
        sweep = (Sweep *)new_beam;
        opening_set_beam_velocity((Beam *)sweep);
        new_beam->w = (rand() % range + BEAM_WIDTH_MIN) * w;
    }
    for (j = 0; j < 16 - i; j++) {
        float w;

        slot = &beam->b[j + i];
        new_beam = slot;
        if (0) /* compiled out */
            new_beam->x = 0.0f;
        new_beam->x = rand() % SC_SCREEN_WIDTH;
        new_beam->vx = rand() % SC_SCREEN_WIDTH;
        if (0) /* compiled out */
            j = 0;
        if (j % 2) {
            new_beam->y = BEAM_TOP;
            new_beam->vy = BEAM_BOTTOM;
        } else {
            new_beam->y = BEAM_BOTTOM;
            new_beam->vy = BEAM_TOP;
        }
        new_beam->dx = 100.0f;
        new_beam->dy = rand() % 100 - 50.0f;
        new_beam->z = BACKDROP_DEPTH - i * 0.0001f;
        w = 1.0f;
        start = j * 30;
        new_beam->start = start;
        new_beam->end = start + BACK_BEAM_FRAMES;
        opening_set_beam_velocity(new_beam);
        new_beam->w = (rand() % range + BEAM_WIDTH_MIN) * w;
    }
    return sizeof(BeamSet);
}
