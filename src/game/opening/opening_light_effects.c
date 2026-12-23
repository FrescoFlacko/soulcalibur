/* @unit 8c0fb9e0-8c0fcbc0 -round=zero -speed */
#include "game/raw_access.h"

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
    struct { unsigned char b, g, r, a; } c;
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
extern void render_submit_texture_strip(Vec4 *v, Vec4 *uv, unsigned int *c, int n, int kind, unsigned int a, unsigned int b, unsigned int tsp, unsigned int tcw);

/* Compiled out, but the call still keeps its argument in a register up to this point. */
#define DEBUG_LOG if (0) debug_log_stub
#define TEX_ADDR(t) ((t)->format | ((t)->addr >> 3 & 0x1FFFFF))

extern TaRect g_opening_yoshimitsu_bg_rect;
extern int g_system_stage_draw_flags;
extern ModelFade g_fighter_model_fade[];
extern void render_rect_opaque_textured(TaRect *r);
extern void render_rect_translucent_textured(TaRect *r);
extern int rand(void);

void opening_set_beam_velocity(Beam *p)
{
    float n = p->end - p->start;
    float a = p->vx;
    float b = p->vy;

    p->vx = (a - p->x) / n;
    p->vy = (b - p->y) / n;
}

int opening_is_inside_sweep(Sweep *p, float x, float y)
{
    float vx, vy, k, x1, x0, y1, y0, a, b;

    vx = p->dx;
    vy = p->dy;
    k = 1.0f / sqrt(vx * vx + vy * vy);
    x1 = p->x + p->dx * (k * p->half_width);
    x0 = p->x - p->dx * (k * p->half_width);
    y1 = p->y + p->dy * (k * p->half_width);
    y0 = p->y - p->dy * (k * p->half_width);
    a = y - y1 + p->dx / p->dy * (x - x1);
    b = (x - x0) * (p->dx / p->dy) + y - y0;

    if (a < 0.0f && b > 0.0f)
        return 1;
    return 0;
}

void opening_set_sweep_velocity(Sweep *p)
{
    float n = (float)p->end - (float)p->start;
    float x = p->x;
    float y = p->y;
    float a = p->dx;
    float b = p->dy;

    p->dx = (a - x) / n;
    p->dy = (b - y) / n;
}

void opening_draw_flip_tile(FlipTile *p, OpeningScene *g, float x, float y)
{
    Vec4 v[4];
    Vec4 uv[4];
    float *r;
    Vec4 *q;
    int i;

    uv[0].x = uv[0].y = uv[1].y = uv[2].x = 0.0f;
    uv[1].x = uv[2].y = uv[3].y = uv[3].x = 1.0f;
    {
        Mtx m;
        Vec4 pos[4];
        Vec4 out;
        float k;

        pos[0].x = -41.832f;
        pos[0].y = -41.832f;
        pos[0].z = 0.0f;
        pos[1].x = 41.832f;
        pos[1].y = -41.832f;
        pos[1].z = 0.0f;
        pos[2].x = -41.832f;
        pos[2].y = 41.832f;
        pos[2].z = 0.0f;
        pos[3].x = 41.832f;
        pos[3].y = 41.832f;
        pos[3].z = 0.0f;
        pos[0].w = pos[1].w = pos[2].w = pos[3].w = 1.0f;
        math_mtx_rot_zyx_inverse(&m, p->x, p->y, 0.0f);
        m.m30 = 0.0f;
        m.m31 = 0.0f;
        m.m32 = 1000.0f;
        ld_ext((float (*)[4])&m);
        v[0].z = v[1].z = v[2].z = v[3].z = 0.001f;
        for (i = 0; i < 4; i++) {
            r = &pos[i].x;
            ftrv(r, (float *)&out);
            k = 765.0f / out.z;
            q = v + i;
            q->x = x + out.x * k;
            q->y = y + out.y * k;
        }
    }
    {
        unsigned int c[4];
        TexEntry *t = &g_texture_table[g->tex[p->face]];
        unsigned int tsp, tcw;

        c[0] = c[1] = c[2] = c[3] = 0xFFF0F0F0;
        tsp = 0x20B020DB;
        tcw = t->format | (t->addr >> 3 & 0x1FFFFF);
        render_submit_texture_strip(v, uv, c, 4, 0, 0x8080008A, 0x88000000, tsp, tcw);
    }
}

int opening_init_flip_tiles(OpeningScene *g)
{
    FlipTileWork *w = g->work;
    int i, j;
    FlipTile *q;
    FlipTile *p;
    FlipTile (*t)[8];
    Sweep *s;

    for (t = w->spark; t < w->spark + 10; t += 1) {
        for (i = 0, p = *t; i < 8; i++, p++) {
            q = p;
            q->x = 0.0f;
            q->y = 0.0f;
            q->dx = 0.0f;
            q->dy = 0.0f;
            q->face = 0;
            q->turning = 0;
        }
    }
    s = w->slide;
    s->start = 10;
    s->end = 80;
    s->half_width = 30.0f;
    s->flip_speed = 0.008f;
    s->x = -10.0f;
    s->y = -10.0f;
    s->dx = 700.0f;
    s->dy = 500.0f;
    opening_set_sweep_velocity(s);
    s = w->slide;
    s += 1;
    s->start = 100;
    s->end = 200;
    s->half_width = 30.0f;
    s->flip_speed = 0.008f;
    s->x = 600.0f;
    s->y = -100.0f;
    s->dx = 25.0f;
    s->dy = 500.0f;
    opening_set_sweep_velocity(s);
    s = w->slide;
    s += 2;
    s->start = 280;
    s->end = 310;
    s->half_width = 30.0f;
    s->flip_speed = 0.01f;
    s->x = 700.0f;
    s->y = 100.0f;
    s->dx = -100.0f;
    s->dy = 300.0f;
    opening_set_sweep_velocity(s);
    return sizeof(FlipTileWork);
}

void opening_update_flip_tiles(OpeningScene *g)
{
    FlipTileWork *w = g->work;
    int time = g->time;
    int hit = 0;
    Sweep *s, *q, *h;
    int i, j;
    float sx = 64.0f;
    float sy = 60.0f;
    float sx2, sy2;
    float zero;
    LightDef l;

    for (s = w->slide; s < w->slide + 3; s++) {
        q = s;
        if (time >= q->start && time <= q->end) {
            q->x += q->dx;
            q->y += q->dy;
            hit = 1;
            h = q;
        }
    }
    for (i = 0, zero = 0.0f; i < 10; i++) {
        for (j = 0; j < 8; j++) {
            FlipTile *p = &w->spark[i][j];

            if (hit && opening_is_inside_sweep(h, i * sx + 32.0f, j * sy + 30.0f)) {
                p->dx = q->flip_speed;
                p->dy = q->flip_speed;
            }
            p->x += p->dx;
            p->y += p->dy;
            if (fabs(p->y) > p->face * 0.5f + 0.25f && p->turning == 0) {
                p->face++;
                p->turning = 1;
                if (p->face > 3)
                    p->face = 0;
            }
            if (fabs(p->y) > p->face * 0.5f && p->turning != 0) {
                p->y = p->face * 0.5f;
                p->dy = zero;
                p->x = p->face * 0.5f;
                p->dx = zero;
                p->turning = 0;
            }
        }
    }
    l = g_opening_scene_flip_tiles->light;
    if (time < 96)
        ;
    else if (time < 213) {
        l.v[0] = 0;
        l.v[1] = 0xFFF;
        l.v[2] = 0x1000;
        l.v[3] = 860;
    } else if (time < 346) {
        l.v[0] = 126;
        l.v[1] = 0xFFF;
        l.v[2] = 0x1000;
        l.v[3] = 655;
    } else {
        l.v[0] = 65;
        l.v[1] = 0xFFF;
        l.v[2] = 2458;
        l.v[3] = 983;
    }
    stage_light_set(&l);
    stage_light_update(g_stage_light_sets);
    sx2 = 64.0f;
    sy2 = 64.0f;
    for (i = 0; i < 10; i++) {
        for (j = 0; j < 8; j++) {
            FlipTile *p = &w->spark[i][j];
            OpeningScene *g2 = g;
            float y = j * sy2 + 32.0f;

            opening_draw_flip_tile(p, g2, i * sx2 + 32.0f, y);
        }
    }
    DEBUG_LOG(zero);
}

int opening_set_white_border(int a, char *b)
{
    *(int *)0xA05F80B4 = 0xFFE0E0E0;
    g_fighter_light_border[*(int *)(b + 0x5C0C)].white = 0xFF;
    return 0;
}

void opening_draw_yoshimitsu_background(OpeningScene *s, Fighter *f)
{
    int v;
    int n = s->time;

    {
        unsigned int color[4];
        TaRect r;
        Color c;
        TexEntry *tex;

        r = g_opening_yoshimitsu_bg_rect;
        tex = g_texture_table + s->tex[0];
        r.tsp = 0x2040202D;
        r.tcw = TEX_ADDR(tex);
        if (n < 80)
            ;
        else if (n < 400)
            ;
        color[0] = color[1] = color[2] = color[3] = 0xFFFFFFFF;
        r.color = color;
        r.z = 0.0001f;
        render_rect_opaque_textured(&r);
        c.w = 0x80FFFFFF;
        r.tsp = 0x945020ED;
        r.tcw = TEX_ADDR(tex);
        if (n <= 180)
            c.c.a = 240 - n;
        else if (n < 210)
            c.c.a = 60 - (n - 180) * 2;
        else
            c.c.a = 0;
        r.z = 1000.0f;
        color[0] = color[1] = color[2] = color[3] = c.w;
        render_rect_translucent_textured(&r);
    }
    {
        Color back;

        back.w = 0xFFE0E0E0;
        if (n <= 200)
            back.c.r = 200 - n;
        else
            back.c.r = 0;
        *(int *)0xA05F80B4 = back.w;
    }
    g_system_stage_draw_flags = 0;
    if (n < 100)
        v = 250 - n;
    else if (n < 175)
        v = 150 - (n - 100) * 2;
    else
        v = 0;
    g_fighter_model_fade[f->side].level = v;
}

int opening_init_light_beams(OpeningScene *g)
{
    Beam *b;
    int c;
    Sweep *s;
    int range = 20;
    int i;
    int j;
    Beam *b2;
    BeamSet *beam = (BeamSet *)g->work;

    for (i = 0; i < 8; i++) {
        float w;

        b2 = &beam->b[i];
        b = b2;
        b->x = rand() % 640;
        b->vx = rand() % 640;
        if (i % 2) {
            b->y = -300.0f;
            b->vy = 800.0f;
        } else {
            b->y = 800.0f;
            b->vy = -300.0f;
        }
        b->dx = 100.0f;
        b->dy = rand() % 100 - 50.0f;
        b->z = 1000.0f + i;
        w = 1.5f;
        b->start = c = i * 10;
        b->end = c + 100;
        s = (Sweep *)b;
        opening_set_beam_velocity((Beam *)s);
        b->w = (rand() % range + 20.0f) * w;
    }
    for (j = 0; j < 16 - i; j++) {
        float w;

        b2 = &beam->b[j + i];
        b = b2;
        if (0) /* compiled out */
            b->x = 0.0f;
        b->x = rand() % 640;
        b->vx = rand() % 640;
        if (0) /* compiled out */
            j = 0;
        if (j % 2) {
            b->y = -300.0f;
            b->vy = 800.0f;
        } else {
            b->y = 800.0f;
            b->vy = -300.0f;
        }
        b->dx = 100.0f;
        b->dy = rand() % 100 - 50.0f;
        b->z = 0.001f - i * 0.0001f;
        w = 1.0f;
        c = j * 30;
        b->start = c;
        b->end = c + 200;
        opening_set_beam_velocity(b);
        b->w = (rand() % range + 20.0f) * w;
    }
    return sizeof(BeamSet);
}
