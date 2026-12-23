/* @unit 8c08d7e0-8c08dea0 -round=zero -speed */
#include "game/stage_task.h"
#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
typedef struct { float x, y, z, w; } Vec4;
typedef union {
    unsigned int value;
    struct { unsigned char blue, green, red, alpha; } part;
} Colour;
typedef struct { short pitch, yaw, unk_04, level; } Flare;
typedef struct {
    int sprite;
    Colour colour;                  /* 0x04 */
    float width, height;            /* 0x08 */
    float along_x, along_y;         /* 0x10 */
    int unk_18[2];
    float shrink_x, shrink_y;       /* 0x20 */
    float wave_a, wave_b;           /* 0x28 */
    float angle, spin;              /* 0x30 */
    float depth;                    /* 0x38 */
    float glow;                     /* 0x3C */
} Element;
typedef struct { unsigned int word[8]; } Sprite;
typedef struct { unsigned int w0, w1, w2, w3, w4, w5, w6, w7; } Packet;
typedef struct { unsigned int control, ax, ay, az, bx, by, bz, cx, cy, cz, dx, dy, unk_30, auv, buv, cuv; } Poly;
typedef struct { unsigned int x, y, z, w; } Point;
typedef struct {
    Sprite sprite[6];
    char unk_C0[0xD8 - 0xC0];
    Element element[22];            /* 0xD8 */
    float glow;                     /* 0x658 */
} FlareData;
typedef struct {
    char unk_000[0x118];
    int paused;                     /* 0x118 */
    char unk_11C[0x330 - 0x11C];
    short red2, green2, blue2;
} State;
extern State g_system;
extern Vec4 k_lens_flare_light_vector;
typedef struct { short unk_00[11]; short pitch, yaw; } View;
extern View *g_current_stage;
extern Mtx g_view_matrix;
extern unsigned int *g_vertex_buffer_desc;
extern FlareData *g_lens_flare;
extern Vec4 g_lens_flare_quad_corners[4];
extern float g_task_light_level;
extern void math_mtx_rot_zyx(Mtx *m, float x, float y, float z);
extern void math_mtx_mul(Mtx *a, Mtx *b, Mtx *dst);
extern float math_hypot_2d(float x, float y);
extern float math_sin_turns(float turns);
extern float math_floor(float turns);
extern float rand_lfsr_unit(void);        /* random, 0 to 1 */
extern void render_load_sprite_matrix_2d(float angle, float x, float y, float width, float height);

/* Lens flare. Builds the light's screen position, hides the flare when that is off screen, and otherwise
   animates and queues its elements. The `(0)` lines emit no code; they only settle register ties. */
void lens_flare_draw(Flare *flare)
{
    State *state = &g_system;
    int paused = state->paused;
    Mtx m;
    float sx;
    float sy;
    unsigned int *q;
    unsigned int *pos;
    Element *e;
    float glow;
    float fade;
    float dist;
    float dy;
    float dx;
    float scale;
    int a;
    int i;
    int n;
    int level;
    if (flare->level <= 0)
        goto hide;
    {
        Vec4 in;
        Vec4 out;
        float w;
        float pitch;
        float yaw;
        in = k_lens_flare_light_vector;
        if (flare->pitch == -1) {
            short *view = &g_current_stage->pitch;
            pitch = view[0] * (1.0f / 4096.0f);
            yaw = view[1] * (1.0f / 4096.0f) + 0.5f;
        } else {
            pitch = flare->pitch * (1.0f / 4096.0f);
            yaw = flare->yaw * (1.0f / 4096.0f) + 0.5f;
        }
        math_mtx_rot_zyx(&m, pitch, yaw, 0.0f);
        m.f[12] = 0.0f;
        m.f[13] = 0.0f;
        m.f[14] = 0.0f;
        if (0) sx += sx; /* SHC regalloc barrier */
        math_mtx_mul(&m, &g_view_matrix, &m);
        ld_ext((float (*)[4])&m);
        ftrv((float *)&in, (float *)&out);
        w = out.z;
        if (w > 0.0f) {
            w = 1.0f / w;
            sx = out.x * w + 320.0f;
            sy = out.y * w + 240.0f;
            while (0) sx = sy; /* SHC regalloc barrier */
            if (0) state = 0;
            if (0) sx += sx;
            if (0) sx += sy;
            if (sx >= -100.0f && sx <= 740.0f && sy >= -100.0f && sy <= 580.0f)
                goto draw;
        }
hide:
        state->blue2 = 0;
        return;
    }
draw:
    pos = g_vertex_buffer_desc + 2;
    QACR0 = QACR1 = *pos >> 24;
    q = (unsigned int *)((*pos & 0x3FFFFFF) | 0xE0000000);
    e = g_lens_flare->element;
    scale = g_task_light_level;
    dx = sx - 320.0f;
    dy = sy - 240.0f;
    dist = math_hypot_2d(dx, dy);
    if (dist > 380.0f)
        dist = 380.0f;
    dist = 1.0f - math_sin_turns(dist / 380.0f * 0.25f + 0.25f);
    fade = dist * scale;
    glow = g_lens_flare->glow;
    level = flare->level;
    {
        float x;

        n = level * 22 / 6;
        if (n <= 3)
            n = 2;
        if (level > 2)
            x = n * 49.0f / 22.0f + 30.0f;
        else
            x = n * 39.0f / 22.0f + 10.0f;
        a = (1.0f - fade) * x;
    }
    if (a > 255)
        a = 255;
    else if (a < 0)
        a = 0;
    state->red2 = 36;
    state->green2 = 70;
    state->blue2 = a * scale * scale;
    for (i = 0; i < n; i++, e++) {
        if (!paused) {
            float wave_a = e->wave_a;
            float wave_b = e->wave_b;
            float s;
            float base;
            wave_a += rand_lfsr_unit() * 0.2f + 0.265f;
            wave_b += rand_lfsr_unit() * 0.003f + 0.003f;
            e->wave_a = wave_a;
            e->wave_b = wave_b;
            base = e->glow * glow;
            s = base + base * ((math_sin_turns(wave_b) + 1.0f) * 0.25f + 0.75f) * ((math_sin_turns(wave_a) + 1.0f) * 0.5f + 0.5f);
            s -= s * fade * e->shrink_x;
            if (s > 255.0f)
                s = 255.0f;
            e->colour.part.alpha = s;
        }
        {
            float angle = e->angle;
            if (!paused) {
                angle += e->spin + rand_lfsr_unit() * e->spin * 0.1f;
                angle -= math_floor(angle);
                e->angle = angle;
            }
            if (e->colour.part.alpha > 3) {
                float px = dx * e->along_x + 320.0f;
                float py = dy * e->along_y + 240.0f;
                float width;
                float height;
                if (n > 2) {
                    width = e->width - e->width * dist * e->shrink_x;
                    height = e->height - e->height * dist * e->shrink_y;
                } else {
                    width = (e->width - e->width * dist * e->shrink_x) * 1.11f;
                    height = (e->height - e->height * dist * e->shrink_y) * 1.11f;
                }
                render_load_sprite_matrix_2d(angle, px, py, width, height);
                if (i != 0 || level != 2) {
                    Packet *p = (Packet *)q;
                    Sprite *sprite = &g_lens_flare->sprite[e->sprite];
                    p->w0 = sprite->word[0];
                    p->w1 = sprite->word[1];
                    p->w2 = sprite->word[2];
                    p->w3 = sprite->word[3];
                    if (n > 2) {
                        p->w4 = e->colour.value;
                        p->w5 = 0x180000;
                    } else {
                        Colour c;
                        p->w5 = 0;
                        c.part.alpha = e->colour.part.alpha;
                        c.part.red = e->colour.part.red * 0.32f;
                        c.part.green = e->colour.part.green * 0.32f;
                        c.part.blue = e->colour.part.blue * 0.17f;
                        p->w4 = c.value;
                    }
                    prefetch(p);
                    p++;
                    q = (unsigned int *)p;
                    {
                    Vec4 quad[4];
                    Point *v;
                    int j;
                    unsigned int depth;
                    for (j = 0; j < 4; j++)
                        ftrv((float *)&g_lens_flare_quad_corners[j], (float *)&quad[j]);
                    ((Poly *)q)->control = 0xF0000000;
                    v = (Point *)quad;
                    depth = *(unsigned int *)&e->depth;
                    ((Poly *)q)->ax = v->x;
                    ((Poly *)q)->ay = v->y;
                    ((Poly *)q)->az = depth;
                    v++;
                    ((Poly *)q)->bx = v->x;
                    ((Poly *)q)->by = v->y;
                    ((Poly *)q)->bz = depth;
                    v++;
                    ((Poly *)q)->cx = v->x;
                    ((Poly *)q)->cy = v->y;
                    prefetch(q);
                    ((Poly *)q)->cz = depth;
                    v++;
                    ((Poly *)q)->dx = v->x;
                    ((Poly *)q)->dy = v->y;
                    ((Poly *)q)->auv = 0;
                    ((Poly *)q)->buv = 0x3F800000;
                    ((Poly *)q)->cuv = 0x3F803F80;
                    prefetch((char *)q + 32);
                    q += 16;
                    }
                }
            }
        }
next:
        if (i == 0 && glow < 0.6f)
            glow = 0.6f;
    }
    {
        register unsigned int page;

        page = 0xFC000000;
        *pos = (page & *pos) | ((unsigned int)q & 0x3FFFFFF);
    }
}
