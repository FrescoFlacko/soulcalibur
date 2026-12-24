/* @unit 8c03b700-8c03c020 @fill 00 -round=zero -speed */
/* Draws the ground, lit by the glow of nearby weapons. */
#include "game/model_draw.h"
#include "game/sc_gameplay_defs.h"
typedef struct {
    int color, more;
} Shade;
typedef struct {
    unsigned char blue, green, red, alpha;
    unsigned char more_blue, more_green, more_red, more_alpha;
    int unk_08[2];
} Glow;
typedef struct {
    Light lit[128];
    Glow glow[128];
} Lights;
/* Something placed on the stage */
typedef struct Thing {
    int group;
    int unk_04;
    int at[12]; /* 0x08 */
    float x, y, z; /* 0x38 */
} Thing;
typedef struct {
    Strip *strips; /* 0x00 */
    Point *points; /* 0x04 */
    unsigned short first, count; /* 0x08 */
    int unk_0C[2];
    float x, y, z; /* 0x14 */
} Placard;
/* The whole drawing work */
typedef struct {
    int unk_00[8];
    float depth; /* 0x20 */
    int unk_24;
    Group *groups; /* 0x28 */
    int unk_2C[2];
    struct Thing **things; /* 0x34 */
    int unk_38[4];
    short mode, unk_4A; /* 0x48 */
    int scale; /* 0x4C */
    Light *lit; /* 0x50 */
    Matrix view; /* 0x54 */
    Matrix ground; /* 0x94 */
    char unk_00D4[0x140];
    int blend; /* 0x214 */
    char unk_0218[0x10];
    int ground_shade; /* 0x228 */
    int unk_022C[2];
    Placed ground_turn; /* 0x234 */
    char unk_02B4[0x130];
    Placed turn; /* 0x3E4 */
    char unk_0464[0x290];
    int *lists; /* 0x6F4 */
    char unk_06F8[0x6C];
    Texture textures[16]; /* 0x764 */
} Draw;
typedef struct {
    Matrix m[13], hand;
} Mat4;
typedef struct {
    char unk_0000[0x1D4];
    Mat4 *joints; /* 0x1D4 */
    char unk_01D8[0x4404];
} Model;
typedef struct {
    char unk_0000[0x5C30];
    int character; /* 0x5C30 */
    char unk_5C34[0x164];
    int active; /* 0x5D98 */
    char unk_5D9C[0x2940];
} Fighter;
extern Fighter g_fighters[2];
extern Model g_fighter_models[2];
/* Points the store queue at a list and gives the address to write to */
#define OPEN(at) ((int *)(((QACR0 = QACR1 = (at) >> 24), (at)&0x3ffffff) | 0xe0000000))
extern int render_project_points_test_view(int, Point *, int, float);
extern void render_calc_light_levels(Light *, Point *, int);
extern void render_shade_lights(Light *, int, Matrix *);
extern int render_emit_strips(int *, Strip **, int *);
extern int render_emit_strips_glow(int *, Strip **, int, Light *);
extern void math_load_scaled_mtx_product(Matrix *, int *);
extern void math_load_rot_product(Placed *, int *);
extern int g_strip_list_tsp_bits[];
#define g_render_state (*(Draw *)&g_render_state)

#define LIGHT_START 1.8f
#define LIGHT_FALLOFF 0.25f
#define FULL_LIGHT 255.0f
#define FULL_LIGHT_INT 255
#define LEVEL_SCALE 255.0f
#define RED_MOST 255
#define GREEN_MOST 255
#define BLUE_SCALE 224.0f
#define BLUE_MOST 255

/* Draws one group of points, lit by the glowing weapons near it. */
void render_draw_lit_group_glow(Draw *draw, Group *group)
{
    Strip *strip;
    int *lists;
    Point *p;
    Glow *glow;
    float least, bx, ax, bz, az;
    int blue;
    float far, delta_x, light, ez, delta_z, near, ex;
    int red, all, green;
    int shade, level, i;
    /* The if (0), if (77) and while (0) lines emit nothing; they set the allocation order. */
    ld_ext(&draw->view);
    if (!render_project_points_test_view(draw->scale, group->points, group->first, draw->depth))
        return;
    ld_ext(&draw->turn.place);
    render_calc_light_levels(draw->lit + 1, group->points + group->first, group->count);
    render_shade_lights(draw->lit + 1, group->count, &draw->turn.turn);
    glow = ((Lights *)draw->lit)->glow;
    p = group->points;
    ax = bx = 1000.0f;
    least = 0.6f;
    if (g_fighters[0].active && g_fighters[0].character == SC_CHAR_INFERNO) {
        ax = g_fighter_models[0].joints->hand.x;
        az = g_fighter_models[0].joints->hand.z;
        least = 0.3f;
    }
    if (g_fighters[1].active && g_fighters[1].character == SC_CHAR_INFERNO) {
        bx = g_fighter_models[1].joints->hand.x;
        bz = g_fighter_models[1].joints->hand.z;
        if (0)
            draw->depth = least; /* SHC regalloc barrier */
        least = 0.3f;
    }
    if (77)
        ;
    else
        group->first = least * least; /* SHC regalloc barrier */
    level = least * LEVEL_SCALE;
    shade = level << 16 | level << 8 | (int)(least * 224.0f);
    for (i = 0; i < group->first; i++, p++, glow++) {
        if (p->y)
            continue;
        while (0)
            least++; /* SHC regalloc barrier */
        if (77)
            ;
        else
            p->y = light; /* SHC regalloc barrier */
        ((Shade *)glow)->color = shade;
        ((int *)glow)[1] = 0;
        delta_x = p->x - ax;
        delta_z = p->z - az;
        ex = p->x - bx;
        near = delta_x * delta_x + delta_z * delta_z;
        ez = p->z - bz;
        far = ex * ex + ez * ez;
        light = LIGHT_START - _builtin_sqrtf(near < far ? near : far) * LIGHT_FALLOFF;
        if (77)
            ;
        else
            light++; /* SHC regalloc barrier */
        if (!(light < least)) {
            all = light * FULL_LIGHT;
            red = all;
            if (red > RED_MOST) {
                int over = red - 255;
                red = RED_MOST;
                if (0)
                    blue++, red++; /* SHC regalloc barrier */
                glow->more_red = over < FULL_LIGHT_INT ? over : FULL_LIGHT_INT;
            }
            green = all;
            if (green > GREEN_MOST) {
                int over = green - 255;
                if (0)
                    light++; /* SHC regalloc barrier */
                green = GREEN_MOST;
                glow->more_green = over < FULL_LIGHT_INT ? over : FULL_LIGHT_INT;
            }
            if (0)
                draw = (Draw *)-255; /* SHC regalloc barrier */
            blue = light * BLUE_SCALE;
            if (blue > BLUE_MOST) {
                int over = blue - 255;
                blue = BLUE_MOST;
                glow->more_blue = over < FULL_LIGHT_INT ? over : FULL_LIGHT_INT;
                if (0)
                    green++; /* SHC regalloc barrier */
            }
            glow->blue = blue;
            if (0)
                i++; /* SHC regalloc barrier */
            glow->green = green;
            glow->red = red;
        }
    }
    strip = group->strips;
    lists = draw->lists;
    for (; strip->count;) {
        int *word = draw->textures[15 & strip->flags].word;
        int list = strip->flags & 64 ? 2 : 0;
        int *to, end;
        to = OPEN(lists[list]);
        to[0] = word[0] | (strip->unk_01 ? 128 : 0) | 1;
        to[1] = word[1] | 0x1000000;
        to[2] = word[2] & 0x367f0ff | g_strip_list_tsp_bits[strip->flags >> 6 & 3] | draw->blend;
        to[3] = word[3] + 0x8000000;
        prefetch(to);
        to += 8;
        if (strip->unk_01)
            end = render_emit_strips_glow(to, &strip, draw->scale,
                                          (Light *)((Lights *)draw->lit)->glow);
        else
            end = render_emit_strips(to, &strip, &draw->scale);
        lists[list] = (end & SC_SQ_ADDRESS_MASK) + (lists[list] & SC_SQ_KEEP_MASK);
    }
}

/* Lights the ground group, and tells whether any of it is in view. */
int stage_light_ground_group(Draw *draw, Group *group)
{
    Placed *placed = &draw->ground_turn;
    int seen;
    (void)&seen;
    ld_ext(&draw->ground);
    seen = render_project_points_test_view(draw->scale, group->points, group->first, draw->depth);
    if (seen) {
        ld_ext(&placed->place);
        render_calc_light_levels(draw->lit + 1, group->points + group->first, group->count);
        render_shade_lights(draw->lit + 1, group->count, &placed->turn);
        ((Shade *)draw->lit)->color = draw->ground_shade;
        ((Shade *)draw->lit)->more = 0;
    }
    return seen;
}
/* Draws the strips of a ground group. */
void stage_draw_ground_strips(Strip *strip, Texture *texture)
{
    Draw *draw = &g_render_state;
    int *lists = draw->lists;
    int *word = texture->word;
    while (strip->count) {
        int list = strip->flags & 64 ? 2 : 0;
        int *to, end;
        to = OPEN(lists[list]);
        to[0] = word[0] | 1;
        to[1] = word[1];
        to[2] = word[2] & 0x367f0ff | g_strip_list_tsp_bits[strip->flags >> 6 & 3] | draw->blend;
        to[3] = word[3] + ((strip->flags & 48) << 23) + (((strip->flags & 15) - 2) << 14);
        prefetch(to);
        to += 8;
        end = render_emit_strips(to, &strip, &draw->scale);
        end = (end & SC_SQ_ADDRESS_MASK) + (lists[list] & SC_SQ_KEEP_MASK);
        lists[list] = end;
    }
}
/* Draws the ground groups that are in front of the eye. */
void stage_draw_ground_groups(Draw *draw, Group *groups)
{
    register Placard *group = (Placard *)groups;
    float plane[4], centre[4];
    int i;
    plane[0] = draw->ground.xz;
    plane[1] = draw->ground.yz;
    plane[2] = draw->ground.zz;
    plane[3] = draw->ground.z;
    centre[3] = 1.0f;
    for (i = 0; i < 12; i++, group++) {
        if (!group->first)
            continue;
        if (draw->mode != 7) {
            centre[0] = group->x;
            centre[1] = group->y;
            centre[2] = group->z;
            if (_builtin_fipr(plane, centre) < 0.0f)
                continue;
        }
        if (stage_light_ground_group(draw, (Group *)group))
            stage_draw_ground_strips(group->strips, &draw->textures[2]);
    }
}
/* Draws the things on the ground that are in front of the eye. */
void stage_draw_ground_objects(Draw *draw)
{
    Thing **things;
    Thing *thing;
    Group *group;
    float plane[4], centre[4];
    plane[0] = draw->ground.xz;
    plane[1] = draw->ground.yz;
    plane[2] = draw->ground.zz;
    plane[3] = draw->ground.z;
    centre[3] = 1.0f;
    for (things = draw->things; (thing = *things) != 0; things++) {
        group = &draw->groups[thing->group];
        if (!group->first)
            continue;
        centre[0] = thing->x;
        centre[1] = thing->y;
        centre[2] = thing->z;
        if (_builtin_fipr(plane, centre) < 0.0f)
            continue;
        math_load_scaled_mtx_product(&draw->ground, thing->at);
        if (!render_project_points_test_view(draw->scale, group->points, group->first, draw->depth))
            continue;
        math_load_rot_product(&draw->ground_turn, thing->at);
        render_calc_light_levels(draw->lit + 1, group->points + group->first, group->count);
        render_shade_lights(draw->lit + 1, group->count, &draw->ground_turn.turn);
        stage_draw_ground_strips(group->strips, &draw->textures[2]);
    }
    draw->things = 0;
}
