/* @unit 8c0fcbc0-8c0fce60 @fill NOP:00 -round=zero -speed */
/* Draw the light beams of a scene and pulse its light. */
typedef struct {
    float x, y;
    float w, h;
    float u, v;
    float du, dv;
    float z;
    unsigned int *color;
    unsigned int tsp, tcw;
} TaRect;

typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    char unk_0C[0x1C - 0x0C];
    unsigned int address;
    char unk_20[0x40 - 0x20];
} TexEntry;

typedef struct {
    float x, y, z;
    float vx, vy;
    float dx, dy;
    float w;
    int start, end;
} Beam;

typedef struct {
    Beam b[16];
} BeamSet;

typedef struct {
    char unk_000[0x290];
    int time;
    char unk_294[0x390 - 0x294];
    BeamSet *beam;
    char unk_394[0x3B0 - 0x394];
    int tex[2];
} BeamWork;

typedef struct {
    char unk_00[0x3C];
    short unk_3C;
    char unk_3E[0x58 - 0x3E];
} LightDef;

typedef struct {
    char unk_000[0x29C];
    LightDef light;
} SceneDefs;

extern TaRect g_opening_light_beam_rect;
extern TexEntry g_texture_table[];
extern SceneDefs g_opening_scene_light_beams;
extern char g_stage_light_sets[];
extern void stage_light_set(LightDef *l);
extern void stage_light_update(char *p);
extern int debug_log_stub();
extern float math_sin_turns(float a);
extern void render_rect_translucent_textured(TaRect *r);

/* Defined earlier in the original file, so its address is reloaded for every use.  An address of
   plain data is treated the same way, which an external function's is not. */
extern const char opening_draw_light_beam;
#define DRAW_BEAM ((void (*)(Beam *, BeamWork *))&opening_draw_light_beam)

#define DEBUG_LOG if (0) debug_log_stub     /* compiled out, but it still keeps the two calls before it apart */

void opening_update_light_beams(BeamWork *g)
{
    BeamSet *beam = g->beam;
    int t = g->time;
    Beam *b;
    int i;
    SceneDefs *d;

    {
        unsigned int c[4];
        TaRect r;
        TexEntry *tex;

        r = g_opening_light_beam_rect;
        tex = &g_texture_table[g->tex[0]];
        c[0] = c[1] = c[2] = c[3] = 0xFFFFFFFF;
        r.color = c;
        r.tsp = 0x949020DB;
        r.tcw = (tex->address >> 3 & 0x1FFFFF) | tex->format;
        render_rect_translucent_textured(&r);
    }
    for (i = 0; i < 16; i++) {
        b = &beam->b[i];
        if (t >= b->start && t <= b->end) {
            DRAW_BEAM(b, g);
            b->x += b->vx;
            b->y += b->vy;
        }
    }
    if ((d = &g_opening_scene_light_beams, g->time < 120) && g->time > 30) {
        LightDef l;

        l = d->light;
        l.unk_3C = ((unsigned short)(int)(math_sin_turns(g->time / 10.0f) * 20.0f + 20.0f) * 4096 + 50) / 100;
        stage_light_set(&l);
        DEBUG_LOG();
    } else {
        LightDef l;

        l = d->light;
        l.unk_3C = ((unsigned short)(int)(math_sin_turns(g->time / 10.0f) * 5.0f + 10.0f) * 4096 + 50) / 100;
        stage_light_set(&l);
        DEBUG_LOG();
    }
    stage_light_update(g_stage_light_sets);
}
