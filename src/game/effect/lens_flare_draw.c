/* @unit 8c08d7e0-8c08dea0 -round=zero -speed */
/* The lens flare, every frame. */
#include "game/stage_task.h"
#include "game/sc_ui_defs.h"

#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
typedef struct {
    float x, y, z, w;
} Vec4;
typedef union {
    unsigned int value;
    struct {
        unsigned char blue, green, red, alpha;
    } part;
} Colour;
typedef struct {
    short pitch, yaw, unk_04, level;
} Flare;
typedef struct {
    int sprite;
    Colour colour; /* 0x04 */
    float width, height; /* 0x08 */
    float along_x, along_y; /* 0x10 */
    int unk_18[2];
    float shrink_x, shrink_y; /* 0x20 */
    float wave_a, wave_b; /* 0x28 */
    float angle, spin; /* 0x30 */
    float depth; /* 0x38 */
    float glow; /* 0x3C */
} Element;
typedef struct {
    unsigned int word[8];
} Sprite;
typedef struct {
    unsigned int w0, w1, w2, w3, w4, w5, w6, w7;
} Packet;
typedef struct {
    unsigned int control, ax, ay, az, bx, by, bz, cx, cy, cz, dx, dy, unk_30, auv, buv, cuv;
} Poly;
typedef struct {
    unsigned int x, y, z, w;
} Point;
typedef struct {
    Sprite sprite[6];
    char unk_C0[0xD8 - 0xC0];
    Element element[22]; /* 0xD8 */
    float glow; /* 0x658 */
} FlareData;
typedef struct {
    char unk_000[0x118];
    int paused; /* 0x118 */
    char unk_11C[0x330 - 0x11C];
    short red2, green2, blue2;
} State;
extern State g_system;
extern Vec4 k_lens_flare_light_vector;
typedef struct {
    short unk_00[11];
    short pitch, yaw;
} View;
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
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern void render_load_sprite_matrix_2d(float angle, float x, float y, float width, float height);

/* Lens flare. Builds the light's screen position, hides the flare when that is off screen, and otherwise
   animates and queues its elements. The `(0)` lines emit no code; they only settle register ties. */
void lens_flare_draw(Flare *flare)
{
    State *state = &g_system;
    int paused = state->paused;
    Mtx matrix;
    float light_x;
    float light_y;
    unsigned int *packet_place;
    unsigned int *write_place;
    Element *element;
    float glow;
    float fade;
    float dist;
    float dy;
    float dx;
    float scale;
    int shade;
    int i;
    int palette_shade;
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
            pitch = view[0] * (1.0f / SC_FIXED_ONE);
            yaw = view[1] * (1.0f / SC_FIXED_ONE) + 0.5f;
        } else {
            pitch = flare->pitch * (1.0f / SC_FIXED_ONE);
            yaw = flare->yaw * (1.0f / SC_FIXED_ONE) + 0.5f;
        }
        math_mtx_rot_zyx(&matrix, pitch, yaw, 0.0f);
        matrix.f[12] = 0.0f;
        matrix.f[13] = 0.0f;
        matrix.f[14] = 0.0f;
        if (0)
            light_x += light_x; /* SHC regalloc barrier */
        math_mtx_mul(&matrix, &g_view_matrix, &matrix);
        ld_ext((float(*)[4]) & matrix);
        ftrv((float *)&in, (float *)&out);
        w = out.z;
        if (w > 0.0f) {
            w = 1.0f / w;
            light_x = out.x * w + SC_SCREEN_CENTER_X;
            light_y = out.y * w + SC_SCREEN_CENTER_Y;
            while (0)
                light_x = light_y; /* SHC regalloc barrier */
            if (0)
                state = 0; /* SHC regalloc barrier */
            if (0)
                light_x += light_x; /* SHC regalloc barrier */
            if (0)
                light_x += light_y; /* SHC regalloc barrier */
            if (light_x >= -100.0f && light_x <= 740.0f && light_y >= -100.0f && light_y <= 580.0f)
                goto draw;
        }
    hide:
        state->blue2 = 0;
        return;
    }
draw:
    write_place = g_vertex_buffer_desc + SC_LIST_TRANSLUCENT;
    QACR0 = QACR1 = *write_place >> 24;
    packet_place = (unsigned int *)((*write_place & QUEUE_OFFSET) | STORE_QUEUE);
    element = g_lens_flare->element;
    scale = g_task_light_level;
    dx = light_x - SC_SCREEN_CENTER_X;
    dy = light_y - SC_SCREEN_CENTER_Y;
    dist = math_hypot_2d(dx, dy);
    if (dist > 380.0f)
        dist = 380.0f;
    dist = 1.0f - math_sin_turns(dist / 380.0f * 0.25f + 0.25f);
    fade = dist * scale;
    glow = g_lens_flare->glow;
    level = flare->level;
    {
        float x;

        palette_shade = level * 22 / 6;
        if (palette_shade <= 3)
            palette_shade = 2;
        if (level > 2)
            x = palette_shade * 49.0f / 22.0f + 30.0f;
        else
            x = palette_shade * 39.0f / 22.0f + 10.0f;
        shade = (1.0f - fade) * x;
    }
    if (shade > SC_COLOR_MAX)
        shade = SC_COLOR_MAX;
    else if (shade < 0)
        shade = 0;
    state->red2 = 36;
    state->green2 = 70;
    state->blue2 = shade * scale * scale;
    for (i = 0; i < palette_shade; i++, element++) {
        if (!paused) {
            float wave_a = element->wave_a;
            float wave_b = element->wave_b;
            float strength;
            float base;
            wave_a += rand_lfsr_unit() * 0.2f + 0.265f;
            wave_b += rand_lfsr_unit() * 0.003f + 0.003f;
            element->wave_a = wave_a;
            element->wave_b = wave_b;
            base = element->glow * glow;
            strength = base + base * ((math_sin_turns(wave_b) + 1.0f) * 0.25f + 0.75f) *
                                  ((math_sin_turns(wave_a) + 1.0f) * 0.5f + 0.5f);
            strength -= strength * fade * element->shrink_x;
            if (strength > SC_COLOR_MAX_F)
                strength = SC_COLOR_MAX_F;
            element->colour.part.alpha = strength;
        }
        {
            float angle = element->angle;
            if (!paused) {
                angle += element->spin + rand_lfsr_unit() * element->spin * 0.1f;
                angle -= math_floor(angle);
                element->angle = angle;
            }
            if (element->colour.part.alpha > 3) {
                float place_x = dx * element->along_x + SC_SCREEN_CENTER_X;
                float place_y = dy * element->along_y + SC_SCREEN_CENTER_Y;
                float width;
                float height;
                if (palette_shade > 2) {
                    width = element->width - element->width * dist * element->shrink_x;
                    height = element->height - element->height * dist * element->shrink_y;
                } else {
                    width = (element->width - element->width * dist * element->shrink_x) * 1.11f;
                    height = (element->height - element->height * dist * element->shrink_y) * 1.11f;
                }
                render_load_sprite_matrix_2d(angle, place_x, place_y, width, height);
                if (i != 0 || level != 2) {
                    Packet *packet = (Packet *)packet_place;
                    Sprite *sprite = &g_lens_flare->sprite[element->sprite];
                    packet->w0 = sprite->word[0];
                    packet->w1 = sprite->word[1];
                    packet->w2 = sprite->word[2];
                    packet->w3 = sprite->word[3];
                    if (palette_shade > 2) {
                        packet->w4 = element->colour.value;
                        packet->w5 = 0x180000;
                    } else {
                        Colour colour;
                        packet->w5 = 0;
                        colour.part.alpha = element->colour.part.alpha;
                        colour.part.red = element->colour.part.red * 0.32f;
                        colour.part.green = element->colour.part.green * 0.32f;
                        colour.part.blue = element->colour.part.blue * 0.17f;
                        packet->w4 = colour.value;
                    }
                    prefetch(packet);
                    packet++;
                    packet_place = (unsigned int *)packet;
                    {
                        Vec4 quad[4];
                        Point *v;
                        int j;
                        unsigned int depth;
                        for (j = 0; j < 4; j++)
                            ftrv((float *)&g_lens_flare_quad_corners[j], (float *)&quad[j]);
                        ((Poly *)packet_place)->control = SC_TA_VERTEX_END;
                        v = (Point *)quad;
                        depth = *(unsigned int *)&element->depth;
                        ((Poly *)packet_place)->ax = v->x;
                        ((Poly *)packet_place)->ay = v->y;
                        ((Poly *)packet_place)->az = depth;
                        v++;
                        ((Poly *)packet_place)->bx = v->x;
                        ((Poly *)packet_place)->by = v->y;
                        ((Poly *)packet_place)->bz = depth;
                        v++;
                        ((Poly *)packet_place)->cx = v->x;
                        ((Poly *)packet_place)->cy = v->y;
                        prefetch(packet_place);
                        ((Poly *)packet_place)->cz = depth;
                        v++;
                        ((Poly *)packet_place)->dx = v->x;
                        ((Poly *)packet_place)->dy = v->y;
                        ((Poly *)packet_place)->auv = 0;
                        ((Poly *)packet_place)->buv = 0x3F800000;
                        ((Poly *)packet_place)->cuv = 0x3F803F80;
                        prefetch((char *)packet_place + SC_CACHE_LINE);
                        packet_place += 16;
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

        page = QUEUE_AREA;
        *write_place = (page & *write_place) | ((unsigned int)packet_place & QUEUE_OFFSET);
    }
}
