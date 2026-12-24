/* @unit 8c0ad160-8c0aece0 -round=zero -speed */
/* The trails behind the weapons, and the start of the dust effect. */
#include <machine.h>
#include "game/sc_ui_defs.h"

#define TRAIL_POINTS 16
#define TRAIL_POINT_MASK 15
#define STYLE_IVY (SC_CHAR_IVY - 1) /* her sword is a whip with bones of its own */
#define WHIP_LOCKED 0x20000000
#define BONE_WHIP_BASE 104
#define BONE_WHIP_TIP 100
#define BONE_WHIP_TIP_LOCKED 103
/* Bones where the trails of the four bare limbs start. */
#define BONE_LIMB_A 7
#define BONE_LIMB_B 11
#define BONE_LIMB_C 15
#define BONE_LIMB_D 18
#define SLOT_MASK 7
#define STEPS_PER_FRAME 4
#define NO_LOOK -16
#define TSP_ALPHA 0x8491A0ED
#define TSP_DARK 0x0C91A0ED
#define TEXTURED_PCW 0x8080000A
#define TEXTURED_ISP 0x8E800000
#define COLORED_PCW 0x80800012
#define COLORED_ISP 0x8C800000
#define TRAIL_FROZEN 0x8000
#define DUST_FRAMES 30
#define DUST_POINTS 63

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    float m[3][4];
    Vec4 place;
} Mtx;

typedef struct {
    float alpha, red, green, blue;
} Shade;
typedef struct {
    unsigned char blue, green, red, unk_03;
} Rgb;
typedef struct {
    Rgb near, far, end;
} Fade;
typedef struct {
    short now, next;
} State;
typedef struct {
    unsigned int v[2];
} Pair;

typedef struct {
    unsigned char texture, palette;
    float u, v, width, height; /* 0x04 */
} Frame;

typedef struct {
    int frames;
    Frame *table;
} Strip;

/* The trail styles of one weapon colour. */
typedef struct {
    Fade fade[8]; /* 0x00 */
    Strip *strip[8]; /* 0x60 */
    unsigned short burst[8]; /* 0x80 */
} Style; /* 0x90 bytes */

typedef struct {
    char unk_000[0xA54];
    Pair size; /* 0xA54 */
    char unk_A5C[0xA68 - 0xA5C];
    int time; /* 0xA68 */
    char unk_A6C[0xA74 - 0xA6C];
    int image;
    int palette;
} Effect;

typedef struct {
    char unk_000[0x1D4];
    Mtx *bone;
} Model;

typedef struct Trail Trail;

typedef struct {
    char unk_0000[0x274];
    int node_flags;
    char unk_0278[0x5908 - 0x278];
    Trail *trail[8]; /* 0x5908 */
    char unk_5928[0x5B24 - 0x5928];
    Vec4 tip[2]; /* 0x5B24 */
    Vec4 base[2]; /* 0x5B44 */
    char unk_5B64[0x5BF8 - 0x5B64];
    State state; /* 0x5BF8 */
    char unk_5BFC[0x5D40 - 0x5BFC];
    int style;
    char unk_5D44[0x5D9C - 0x5D44];
    Model *model; /* 0x5D9C */
    char unk_5DA0[0x7ABC - 0x5DA0];
    float frame; /* 0x7ABC */
    char unk_7AC0[0x7D24 - 0x7AC0];
    int charge_state;
    char unk_7D28[0x7F28 - 0x7D28];
    unsigned int look; /* 0x7F28 */
} Fighter;

struct Trail {
    int time; /* 0x000 */
    Fighter *fighter; /* 0x004 */
    int moving; /* 0x008 */
    float frame; /* 0x00C */
    int bone; /* 0x010 */
    union {
        Vec4 *point;
        int bone;
    } tip_at, base_at;
    int fixed; /* 0x01C */
    int index; /* 0x020 */
    Vec4 tip[16]; /* 0x024 */
    Vec4 base[16]; /* 0x124 */
    Vec4 step[16]; /* 0x224 */
    int steps; /* 0x324 */
    int count; /* 0x328 */
    int unk_32C[2];
    int kind; /* 0x334 */
    unsigned int mode; /* 0x338 */
    int slot; /* 0x33C */
    Shade near, far, end; /* 0x340 */
    unsigned int look; /* 0x370 */
    Effect *effect; /* 0x374 */
    int strip_frame; /* 0x378 */
    Strip strip; /* 0x37C */
    int palette; /* 0x384 */
};

extern Vec4 g_trail_limb_tip_offsets[2], g_trail_limb_base_offsets[2];
extern Style g_shape_style_table[16];
extern unsigned short g_trail_slot_burst_flags[];
extern unsigned short g_effect_palette_table[], g_effect_palette_table_alt[];
extern int g_effect_image_table[];
extern Pair g_effect_size_table[];
extern unsigned short *g_effect_palette_tables[];
extern int g_effect_frame_count;
extern int g_system_paused, g_system_vblank_parity;
extern Mtx g_view_matrix;
extern Vec4 g_effect_points[], g_effect_points_base[];
extern Trail *effect_alloc(int kind);
extern void trail_set_next_style(Fighter *fighter, int kind);
extern Effect *effect_start_weapon_burst(Fighter *fighter, int packed);

void trail_fill_points(Trail *trail);
void trail_get_weapon_ends(Trail *trail, Vec4 *tip, Vec4 *base);
void trail_advance_and_draw(Trail *trail);

#define SET_SHADE(shade, rgb)               \
    (shade)->alpha = 224.0f / 255.0f;       \
    (shade)->red = (rgb)->red / 255.0f;     \
    (shade)->green = (rgb)->green / 255.0f; \
    (shade)->blue = (rgb)->blue / 255.0f

typedef struct {
    short hue, level, value;
} Hsv;

extern Strip g_trail_strip_table[];
extern int g_trail_tint_hue_steps[], g_trail_style_saturation_table[];
extern Rgb g_effect_hsv_color;
extern void render_set_color_from_hsv(short hue, short level, short value);

/* Start the trail of weapon `slot & 7` in the color packed into the other bits. */
void trail_start_color(Fighter *fighter, int time, int steps, int slot)
{
    register Trail *trail;
    register int kind;
    register int which;
    register Shade *shade;
    register Strip *strip;
    register Rgb *rgb_color;
    register int tint;
    register int level;
    Hsv from;
    Hsv to;

    slot = (unsigned short)slot;
    which = slot & SLOT_MASK;
    trail = fighter->trail[which];
    kind = fighter->style - 1;
    if (!trail) {
        trail = effect_alloc(1);
        if (!trail)
            return;
        fighter->trail[which] = trail;
        trail->fighter = fighter;
        trail->frame = -1.0f;
        trail->slot = which;
        if (which-- == 0) {
            if (kind == STYLE_IVY) {
                trail->fixed = 1;
                trail->bone = BONE_WHIP_BASE;
                if (fighter->node_flags == WHIP_LOCKED)
                    trail->tip_at.bone = BONE_WHIP_TIP_LOCKED;
                else
                    trail->tip_at.bone = BONE_WHIP_TIP;
            }
        } else if (which-- == 0) {
        } else if (which-- == 0) {
            trail->fixed = 0;
            trail->bone = BONE_LIMB_A;
            trail->tip_at.point = &g_trail_limb_tip_offsets[0];
            trail->base_at.point = &g_trail_limb_base_offsets[0];
        } else if (which-- == 0) {
            trail->fixed = 0;
            trail->bone = BONE_LIMB_B;
            trail->tip_at.point = &g_trail_limb_tip_offsets[0];
            trail->base_at.point = &g_trail_limb_base_offsets[0];
        } else if (which-- == 0) {
            trail->fixed = 0;
            trail->bone = BONE_LIMB_C;
            trail->tip_at.point = &g_trail_limb_tip_offsets[1];
            trail->base_at.point = &g_trail_limb_base_offsets[1];
        } else {
            trail->fixed = 0;
            trail->bone = BONE_LIMB_D;
            trail->tip_at.point = &g_trail_limb_tip_offsets[1];
            trail->base_at.point = &g_trail_limb_base_offsets[1];
        }
        trail_fill_points(trail);
        trail->steps = steps;
        trail->count = steps * STEPS_PER_FRAME + 1;
        trail->effect = 0;
    }
    trail->time = time - trail->steps;
    trail->look = NO_LOOK;
    if (slot & 0x8000)
        trail->mode = TSP_DARK;
    else
        trail->mode = TSP_ALPHA;
    if ((slot & 0x7E00) == 0x7E00) {
        trail->kind = 1;
        trail->strip_frame = 0;
        strip = &g_trail_strip_table[15 & (slot >> 5)];
        trail->strip.frames = strip->frames;
        trail->strip.table = strip->table;
        trail->palette = -1;
    } else {
        trail->kind = 2;
        tint = (slot & 0x180) >> 7;
        from.hue = to.hue = (slot & 0x1E00) >> 5;
        if (from.hue == 240)
            level = 0;
        else {
            to.hue += g_trail_tint_hue_steps[tint];
            level = g_trail_style_saturation_table[kind];
        }
        from.level = slot & 0x2000 ? 0 : level;
        to.level = level * 3 >> 2;
        from.value = ((slot & 0x60) >> 1) + 128;
        to.value = 8 << ((slot & 0x60) >> 5);
        rgb_color = &g_effect_hsv_color;
        render_set_color_from_hsv(from.hue, from.level, from.value);
        shade = &trail->near;
        SET_SHADE(shade, rgb_color);
        if (slot & 0x4000)
            render_set_color_from_hsv(from.hue, from.level, 0);
        else
            render_set_color_from_hsv(from.hue, from.level, from.value / 2);
        shade = &trail->far;
        SET_SHADE(shade, rgb_color);
        render_set_color_from_hsv(to.hue, to.level, to.value);
        shade = &trail->end;
        SET_SHADE(shade, rgb_color);
    }
}

/* Start the trail of weapon `slot`, or give it more time. */
void trail_start_styled(Fighter *fighter, int time, int steps, int slot)
{
    register Trail *trail;
    register int kind;
    register int which;
    register int color;
    register Style *style;
    register unsigned int look;
    register int index;
    Strip *strip;
    register int spare;
    int kept;
    register Effect *effect;
    register State *state;
    register unsigned short *table;
    register int number;
    register Rgb *rgb_color;
    register Shade *shade;

    slot = (unsigned short)slot;
    which = slot & SLOT_MASK;
    trail = fighter->trail[which];
    kind = fighter->style - 1;
    if (0) { /* SHC regalloc barrier */
        kept = trail->steps;
        trail->steps = kept;
    }
    if (!trail) {
        trail = effect_alloc(1);
        if (!trail)
            return;
        fighter->trail[which] = trail;
        trail->fighter = fighter;
        trail->frame = -1.0f;
        trail->slot = which;
        if (which-- == 0) {
            if (kind == STYLE_IVY) {
                trail->fixed = 1;
                trail->bone = BONE_WHIP_BASE;
                if (fighter->node_flags == WHIP_LOCKED)
                    trail->tip_at.bone = BONE_WHIP_TIP_LOCKED;
                else
                    trail->tip_at.bone = BONE_WHIP_TIP;
            }
        } else if (which-- == 0) {
        } else if (which-- == 0) {
            trail->fixed = 0;
            trail->bone = BONE_LIMB_A;
            trail->tip_at.point = &g_trail_limb_tip_offsets[0];
            trail->base_at.point = &g_trail_limb_base_offsets[0];
        } else if (which-- == 0) {
            trail->fixed = 0;
            trail->bone = BONE_LIMB_B;
            trail->tip_at.point = &g_trail_limb_tip_offsets[0];
            trail->base_at.point = &g_trail_limb_base_offsets[0];
        } else if (which-- == 0) {
            trail->fixed = 0;
            trail->bone = BONE_LIMB_C;
            trail->tip_at.point = &g_trail_limb_tip_offsets[1];
            trail->base_at.point = &g_trail_limb_base_offsets[1];
        } else {
            trail->fixed = 0;
            trail->bone = BONE_LIMB_D;
            trail->tip_at.point = &g_trail_limb_tip_offsets[1];
            trail->base_at.point = &g_trail_limb_base_offsets[1];
        }
        trail_fill_points(trail);
        trail->steps = steps;
        trail->count = steps * STEPS_PER_FRAME + 1;
        trail->effect = 0;
    }
    trail->time = time - trail->steps;
    color = 15 & fighter->state.now;
    style = &g_shape_style_table[color];
    look = fighter->look;
    if (look > 15)
        look = 0;
    trail->look = look;
    if (look > 7) {
        trail->kind = 1;
        trail->strip_frame = 0;
        index = look - 8;
        strip = style->strip[index];
        trail->strip.frames = strip->frames;
        trail->strip.table = strip->table;
        if (look == 15)
            trail->palette = g_effect_palette_table_alt[0];
        else
            trail->palette = g_effect_palette_table[color];
        if (look > 12) {
            if (look == 15)
                trail_set_next_style(fighter, 0x8000);
            else
                trail_set_next_style(fighter, 14);
            if (0) { /* SHC regalloc barrier */
                spare = trail->count;
                trail->steps = spare;
            }
            effect = trail->effect;
            if (!effect)
                trail->effect = effect_start_weapon_burst(
                    fighter, style->burst[look - 8] | g_trail_slot_burst_flags[trail->slot]);
            else {
                state = &fighter->state;
                if (effect->time > 0) {
                    effect->image = g_effect_image_table[look];
                    effect->size = g_effect_size_table[look];
                    if (state->next & 0x4000)
                        effect->palette = 0;
                    else {
                        table = g_effect_palette_tables[1 & (state->next >> 15)];
                        number = state->next & 15;
                        if (number == 15)
                            number = g_effect_frame_count & 15;
                        effect->palette = table[number];
                        state->next = state->now;
                    }
                    effect->time = time > 1 ? time : 1;
                } else
                    trail->effect = effect_start_weapon_burst(
                        fighter, style->burst[look - 8] | g_trail_slot_burst_flags[trail->slot]);
            }
        }
    } else {
        if (0) /* SHC regalloc barrier */
            trail->steps += trail->count;
        trail->kind = 2;
        rgb_color = &style->fade[look].near;
        shade = &trail->near;
        SET_SHADE(shade, rgb_color);
        rgb_color++;
        shade = &trail->far;
        SET_SHADE(shade, rgb_color);
        rgb_color++;
        shade = &trail->end;
        SET_SHADE(shade, rgb_color);
    }
    trail->mode = TSP_ALPHA;
}

void trail_set_time(Fighter *fighter, int time, int flags)
{
    Trail *trail;

    trail = fighter->trail[flags & SLOT_MASK];
    if (trail) {
        trail->time = time - trail->steps;
        trail->kind = (flags & 0x8000) | (unsigned char)trail->kind;
    }
}

/* Fill the ring with the point the weapon is at now. */
void trail_fill_points(Trail *trail)
{
    Vec4 tip;
    Vec4 base;
    register Vec4 *tips;
    register Vec4 *bases;
    register Vec4 *step;
    register int i;

    step = trail->step;
    tips = trail->tip;
    bases = trail->base;
    trail_get_weapon_ends(trail, &tip, &base);
    for (i = 0; i < TRAIL_POINTS; i++) {
        *tips++ = tip;
        *bases++ = base;
        step->x = step->y = step->z = 0.0f;
        step->w = 1.0f;
        step++;
    }
    trail->index = 0;
}

/* Where the two ends of the weapon are now. */
void trail_get_weapon_ends(Trail *trail, Vec4 *tip, Vec4 *base)
{
    register Fighter *fighter;
    register Mtx *bone;
    register Vec4 *from;

    fighter = trail->fighter;
    if (trail->slot < 2 && fighter->style != SC_CHAR_IVY) {
        from = &fighter->tip[trail->slot];
        *tip = *from;
        from = &fighter->base[trail->slot];
        *base = *from;
    } else if (!trail->fixed) {
        bone = &fighter->model->bone[trail->bone];
        ld_ext((float *)bone);
        ftrv((float *)trail->tip_at.point, (float *)tip);
        ftrv((float *)trail->base_at.point, (float *)base);
    } else {
        bone = fighter->model->bone;
        from = &bone[trail->bone].place;
        *tip = *from;
        from = &bone[trail->tip_at.bone].place;
        *base = *from;
    }
}

/* One frame of a trail; -1 when it is over. */
int trail_update(Trail *trail)
{
    register Fighter *fighter;
    register float frame;
    register int color;
    register Style *style;
    register unsigned int look;
    register int index;
    Strip *strip;
    register Effect *effect;
    register State *state;
    register unsigned short *table;
    register int number;
    register Rgb *rgb_color;
    float spare;
    register Shade *shade;

    fighter = trail->fighter;
    frame = fighter->frame;
    if (!fighter->charge_state)
        trail->moving = frame != trail->frame;
    else
        trail->moving = 1;
    trail->frame = frame;
    effect = trail->effect;
    if (effect && effect->time <= 0)
        trail->effect = 0;
    if (trail->look != NO_LOOK && trail->look != fighter->look) {
        color = 15 & fighter->state.now;
        style = &g_shape_style_table[color];
        look = fighter->look;
        if (look > 15)
            look = 0;
        trail->look = look;
        if (look > 7) {
            trail->kind = 1;
            trail->strip_frame = 0;
            index = look - 8;
            strip = style->strip[index];
            trail->strip.frames = strip->frames;
            trail->strip.table = strip->table;
            if (look == 15)
                trail->palette = g_effect_palette_table_alt[0];
            else
                trail->palette = g_effect_palette_table[color];
            if (look > 12) {
                if (look == 15)
                    trail_set_next_style(fighter, 0x8000);
                else
                    trail_set_next_style(fighter, 14);
                effect = trail->effect;
                if (!effect)
                    trail->effect = effect_start_weapon_burst(
                        fighter, style->burst[look - 8] | g_trail_slot_burst_flags[trail->slot]);
                else {
                    state = &fighter->state;
                    if (effect->time > 0) {
                        effect->image = g_effect_image_table[look];
                        effect->size = g_effect_size_table[look];
                        if (state->next & 0x4000)
                            effect->palette = 0;
                        else {
                            table = g_effect_palette_tables[1 & (state->next >> 15)];
                            number = state->next & 15;
                            if (number == 15)
                                number = g_effect_frame_count & 15;
                            if (0) { /* SHC regalloc barrier */
                                spare = trail->near.alpha;
                                trail->near.alpha = spare;
                            }
                            effect->palette = table[number];
                            state->next = state->now;
                        }
                        effect->time = trail->time > 1 ? trail->time : 1;
                    } else
                        trail->effect = effect_start_weapon_burst(
                            fighter,
                            style->burst[look - 8] | g_trail_slot_burst_flags[trail->slot]);
                }
            }
            trail->mode = TSP_ALPHA;
        } else {
            trail->kind = 2;
            rgb_color = &style->fade[look].near;
            shade = &trail->near;
            SET_SHADE(shade, rgb_color);
            rgb_color++;
            shade = &trail->far;
            SET_SHADE(shade, rgb_color);
            rgb_color++;
            shade = &trail->end;
            SET_SHADE(shade, rgb_color);
            trail->mode = TSP_ALPHA;
        }
    }
    if (trail->time > 0) {
        trail_advance_and_draw(trail);
        if (!g_system_paused && trail->moving)
            trail->time--;
    } else {
        if (!g_system_paused && trail->moving) {
            trail->count -= STEPS_PER_FRAME;
            trail->steps--;
        }
        if (trail->count > 1)
            trail_advance_and_draw(trail);
        else {
            fighter->trail[trail->slot] = 0;
            return -1;
        }
    }
    return 0;
}

void trail_smooth_points(void *source, Vec4 *out, int index, int count);
void trail_draw_textured(Trail *trail, Vec4 *a, Vec4 *b);
void trail_draw_colored(Trail *trail, Vec4 *a, Vec4 *b);

/* Move the ring of points on and draw the trail. */
void trail_advance_and_draw(Trail *trail)
{
    register int far;
    int index;
    Vec4 *tip;
    Vec4 *base;
    Vec4 *step;
    int i;
    int steps;
    int kind;

    if (!g_system_paused && !(trail->kind & TRAIL_FROZEN)) {
        if (trail->moving) {
            index = trail->index;
            tip = &trail->tip[index];
            base = &trail->base[index];
            step = &trail->step[index];
            step->x = (base->x - tip->x) / (trail->steps + 1);
            step->y = (base->y - tip->y) / (trail->steps + 1);
            step->z = (base->z - tip->z) / (trail->steps + 1);
            tip = trail->base;
            step = trail->step;
            i = 0;
        start: /* keeps the loop counting up */
            for (; i < TRAIL_POINTS; i++) {
                tip->x -= step->x;
                tip->y -= step->y;
                tip->z -= step->z;
                tip++;
                step++;
            }
            index = (index + 1) & TRAIL_POINT_MASK;
            trail->index = index;
        } else
            index = trail->index;
        trail_get_weapon_ends(trail, &trail->tip[index], &trail->base[index]);
    }
    ld_ext((float *)&g_view_matrix);
    if (g_system_vblank_parity || !(trail->kind & TRAIL_FROZEN)) {
        steps = trail->steps;
        trail_smooth_points(trail->tip, g_effect_points, trail->index, steps);
        trail_smooth_points(trail->base, g_effect_points_base, trail->index, steps);
        if (0) { /* SHC regalloc barrier */
            far = trail->time;
            trail->time = far;
        }
        kind = (unsigned char)trail->kind;
        if (kind == 1)
            trail_draw_textured(trail, g_effect_points, g_effect_points_base);
        else
            trail_draw_colored(trail, g_effect_points, g_effect_points_base);
    }
}

extern float k_float_max; /* w of a point that is not to be drawn */
extern void math_project_points(void *source, Vec4 *points, int count);

void trail_subdivide_curve(Vec4 *out, Vec4 *a, Vec4 *b, Vec4 *c, int steps);

/* The point half way between two others. */
#define MIDDLE(out, p, q)                               \
    (out)->x = ((p)->x + (q)->x) / 2.0f;                \
    (out)->y = ((p)->y + (q)->y) / 2.0f;                \
    (out)->z = ((p)->z + (q)->z) / 2.0f;                \
    if ((p)->w == k_float_max || (q)->w == k_float_max) \
        (out)->w = k_float_max;                         \
    else                                                \
        (out)->w = 0.0f

/* Draws a smooth line through the last points of a ring of 16. */
void trail_smooth_points(void *source, Vec4 *out, int index, int count)
{
    Vec4 points[16];
    register int i, next, prev;

    math_project_points(source, points, TRAIL_POINTS);
    *out++ = points[index];
    for (i = 0; i < count; i++) {
        next = (index - 1) & TRAIL_POINT_MASK;
        prev = (index - 2) & TRAIL_POINT_MASK;
        trail_subdivide_curve(out, &points[index], &points[next], &points[prev], 3);
        index = next;
        out += 4;
    }
}

void trail_subdivide_curve(Vec4 *out, Vec4 *first, Vec4 *middle, Vec4 *last, int steps)
{
    Vec4 work[2][5];
    register int to, j, from, i, k, index;
    register Vec4 *point, *dest, *points, *left, *right;
    register float z;

    from = 0;
    to = 1;
    points = &work[0][0];
    points[1] = *middle;
    MIDDLE(points, first, middle);
    points = &work[0][2];
    MIDDLE(points, middle, last);
    for (i = 1; i < steps; i++) {
        work[to][0] = work[from][0];
        for (j = 0; j < i + 1; j++) {
            k = j + 1;
            points = &work[to][k];
            left = &work[from][j];
            right = &work[from][k];
            MIDDLE(points, left, right);
        }
        work[to][i + 2] = work[from][i + 1];
        from = to;
        to ^= 1;
    }
    dest = out;
    point = work[from];
    for (index = 0; index < steps + 2; index++) {
        z = point->z;
        if (z > 0.0f && point->w != k_float_max) {
            dest->x = point->x;
            dest->y = point->y;
            dest->z = z;
            dest->w = 1.0f / z;
        } else {
            dest->z = z;
            z = k_float_max;
            dest->x = point->x * z;
            dest->y = point->y * z;
            dest->w = z;
        }
        dest++;
        point++;
    }
}

/* A strip vertex as the graphics chip reads it. */
typedef struct {
    unsigned int parameter;
    float x, y, z;
    float u, v;
    unsigned int color;
    unsigned int offset;
} Vertex;

typedef struct {
    unsigned int parameter, mode, tsp, texture;
    int unk_10[4];
} Header;

typedef struct {
    int unk_00[7];
    unsigned int address; /* 0x1C */
    int unk_20[2];
} Texture;

typedef struct {
    char unk_0000[0x6F4];
    unsigned int *list; /* 0x6F4 */
    char unk_06F8[0x10CC - 0x6F8];
    Texture texture[1]; /* 0x10CC */
} Graphics;

typedef struct {
    unsigned int value;
} Color;

extern Graphics g_render_state;
extern int g_system_game_frame, g_system_trail_area, g_system_effects_alternate,
    g_system_tick_parity;
extern Color g_trail_fade_colors[];

/* A strip vertex with a floating point color. */
typedef struct {
    unsigned int parameter;
    float x, y, z;
    float alpha, red, green, blue;
} ColorVertex;


typedef struct {
    char unk_000[0xC4];
    int side; /* 0x0C4 */
    char unk_0C8[0x460 - 0xC8];
    int split; /* 0x460 */
    int area;
} System;

extern System g_system;

/* Twice the signed screen area of a triangle; 0 when a corner was not projected. */
float trail_triangle_area(Vec4 *first, Vec4 *second, Vec4 *third)
{
    register float area, first_y, second_y, third_y;

    if (first->w != k_float_max && second->w != k_float_max && third->w != k_float_max) {
        first_y = first->y;
        second_y = second->y;
        third_y = third->y;
        area = first->x * (second_y - third_y) + second->x * (third_y - first_y) +
               third->x * (first_y - second_y);
    } else
        area = 0;
    return area;
}

/* Draw a weapon trail between two rows of points. */
void trail_draw_textured(Trail *trail, Vec4 *edge_a, Vec4 *edge_b)
{
    Graphics *graphics;
    unsigned int *list;
    register int index;
    int palette;
    Frame *frame;
    Texture *texture;
    register Header *header;
    Vertex *vertex;
    Vertex *next;
    Vec4 *end;
    register float *place;
    register int count;
    register float u_start;
    register float u_end;
    register float v;
    register Color *colors;
    float height;
    register float step;
    float fade;
    register float alpha;

    graphics = &g_render_state;
    list = graphics->list + 2;
    index = trail->strip_frame;
    frame = &trail->strip.table[index];
    if (!g_system_paused && (g_system_game_frame & 1)) {
        index++;
        if (index >= trail->strip.frames)
            index = 0;
        trail->strip_frame = index;
    }
    QACR0 = QACR1 = *list >> 24;
    header = (Header *)((*list & QUEUE_OFFSET) | STORE_QUEUE);
    header->parameter = TEXTURED_PCW;
    header->mode = TEXTURED_ISP;
    header->tsp = trail->mode;
    texture = &graphics->texture[frame->texture];
    palette = trail->palette;
    if (palette == -1)
        palette = frame->palette;
    header->texture =
        ((texture->address >> 3) & SC_TCW_ADDRESS) | (palette << 21) | SC_TCW_PALETTE_4BIT;
    prefetch(header);
    header++;
    vertex = (Vertex *)header;
    place = &frame->u;
    u_start = place[0];
    u_end = u_start;
    count = trail->count;
    u_end += place[2];
    height = place[3];
    v = place[1] + height;
    step = -(height / count);
    colors = g_trail_fade_colors;
    fade = 64.0f / count;
    count--;
    end = edge_a + count;
    g_system_trail_area += (trail_triangle_area(edge_a, edge_b, end) < 0.0f
                                ? -trail_triangle_area(edge_a, edge_b, end)
                                : trail_triangle_area(edge_a, edge_b, end)) /
                           2.0f;
    next = vertex + 1;
    alpha = count * fade;
    fade /= 2.0f;
    vertex->parameter = next->parameter = SC_TA_VERTEX;
    vertex->x = edge_a->x;
    vertex->y = edge_a->y;
    vertex->z = edge_a->w;
    vertex->u = u_start;
    vertex->v = v;
    vertex->color = colors[(int)alpha].value;
    vertex->offset = next->offset = 0;
    prefetch(vertex);
    count--;
    vertex++;
    while (count > 0) {
        vertex->x = edge_b->x;
        vertex->y = edge_b->y;
        vertex->z = edge_b->w;
        vertex->u = u_end;
        vertex->v = v;
        vertex->color = colors[(int)alpha].value;
        prefetch(vertex);
        v += step;
        edge_a++;
        alpha -= fade;
        vertex++;
        vertex->x = edge_a->x;
        vertex->y = edge_a->y;
        vertex->z = edge_a->w;
        count--;
        edge_b++;
        vertex->u = u_start;
        vertex->v = v;
        vertex->color = colors[(int)alpha].value;
        prefetch(vertex);
        vertex++;
    }
    vertex->parameter = SC_TA_VERTEX_END;
    vertex->x = edge_b->x;
    vertex->y = edge_b->y;
    vertex->z = edge_b->w;
    vertex->u = u_end;
    vertex->v = v;
    vertex->color = colors[(int)alpha].value;
    prefetch(vertex);
    vertex++;
    if ((!g_system_effects_alternate) || ((((int *)trail)[-2] & 1) == g_system_tick_parity)) {
        unsigned int word = QUEUE_AREA;
        word &= *list;
        word |= ((unsigned int)vertex) & QUEUE_OFFSET;
        *list = word;
    }
}

/* Draw a plain trail that fades to its end color. */
void trail_draw_colored(Trail *trail, Vec4 *edge_a, Vec4 *edge_b)
{
    register unsigned int *list;
    register Header *header;
    register ColorVertex *vertex;
    register int count;
    System *system;
    register Shade *from;
    register Shade *to;
    register Shade *last;
    register float total;
    register float alpha0;
    register float red0;
    register float green0;
    register float blue0;
    register float alpha1;
    register float red1;
    register float green1;
    register float blue1;
    register float alpha_step0;
    register float red_step0;
    register float green_step0;
    register float blue_step0;
    register float alpha_step1;
    register float red_step1;
    register float green_step1;
    register float blue_step1;

    list = g_render_state.list + 2;
    QACR0 = (QACR1 = *list >> 24);
    header = (Header *)((*list & QUEUE_OFFSET) | STORE_QUEUE);
    header->parameter = COLORED_PCW;
    header->mode = COLORED_ISP;
    header->tsp = trail->mode;
    header->texture = 0;
    prefetch(header);
    header++;
    vertex = (ColorVertex *)header;
    count = trail->count;
    system = &g_system;
    system->area += (trail_triangle_area(edge_a, edge_b, edge_a + count) < 0.0f
                         ? -trail_triangle_area(edge_a, edge_b, edge_a + count)
                         : trail_triangle_area(edge_a, edge_b, edge_a + count)) /
                    2.0f;
    total = count;
    from = &trail->near;
    to = &trail->far;
    last = &trail->end;
    alpha0 = from->alpha;
    alpha_step0 = (last->alpha - alpha0) / total;
    red0 = from->red;
    red_step0 = (last->red - red0) / total;
    green0 = from->green;
    green_step0 = (last->green - green0) / total;
    blue0 = from->blue;
    blue_step0 = (last->blue - blue0) / total;
    alpha1 = to->alpha;
    alpha_step1 = (last->alpha - alpha1) / total;
    red1 = to->red;
    red_step1 = (last->red - red1) / total;
    green1 = to->green;
    green_step1 = (last->green - green1) / total;
    blue1 = to->blue;
    blue_step1 = (last->blue - blue1) / total;
    if (0) { /* SHC regalloc barrier */
        edge_a->x = green0;
        edge_a->x = green_step0;
    }
    vertex->parameter = vertex[1].parameter = SC_TA_VERTEX;
    vertex->x = edge_a->x;
    vertex->y = edge_a->y;
    vertex->z = edge_a->w;
    vertex->alpha = alpha0;
    vertex->red = red0;
    vertex->green = green0;
    vertex->blue = blue0;
    prefetch(vertex);
    count -= 2;
    vertex++;
    while (count > 0) {
        vertex->x = edge_b->x;
        vertex->y = edge_b->y;
        vertex->z = edge_b->w;
        vertex->alpha = alpha1;
        vertex->red = red1;
        vertex->green = green1;
        vertex->blue = blue1;
        prefetch(vertex);
        red0 += red_step0;
        red1 += red_step1;
        green1 += green_step1;
        blue0 += blue_step0;
        green0 += green_step0;
        blue1 += blue_step1;
        alpha0 += alpha_step0;
        alpha1 += alpha_step1;
        edge_a++;
        edge_b++;
        vertex++;
        vertex->x = edge_a->x;
        vertex->y = edge_a->y;
        vertex->z = edge_a->w;
        vertex->alpha = alpha0;
        vertex->red = red0;
        vertex->green = green0;
        vertex->blue = blue0;
        prefetch(vertex);
        count--;
        vertex++;
    }
    vertex->parameter = SC_TA_VERTEX_END;
    vertex->x = edge_b->x;
    vertex->y = edge_b->y;
    vertex->z = edge_b->w;
    vertex->alpha = alpha1;
    vertex->red = red1;
    vertex->green = green1;
    vertex->blue = blue1;
    prefetch(vertex);
    vertex++;
    if (!system->split || (((int *)trail)[-2] & 1) == system->side) {
        register unsigned int word;
        word = QUEUE_AREA;
        word &= *list;
        word |= (unsigned int)vertex & QUEUE_OFFSET;
        *list = word;
    }
}

typedef struct Node {
    struct Node *prev, *next;
    int unk_08[5];
} Node;

typedef struct {
    char unk_0000[0x5C30];
    int character; /* 0x5C30 */
    char unk_5C34[0x7E98 - 0x5C34];
    int ringout_phase;
} Runner;

typedef struct {
    Node *free;
    Node *used;
    Node *tail;
    Node node[64];
    Runner *fighter; /* 0x70C */
    int time; /* 0x710 */
    int active;
    int parts; /* 0x718 */
    int part;
    int side; /* 0x720 */
    float speed;
} Spark;

extern int g_stage_id;

void effect_start_dust(Runner *fighter, unsigned int packed)
{
    register Spark *effect;
    int one;
    register Node *node;
    register Node *last;
    register int i;

    if (fighter->ringout_phase > SC_RINGOUT_TEETERING)
        return;
    effect = (Spark *)effect_alloc(2);
    if (!effect)
        return;
    effect->fighter = fighter;
    if (fighter->character == SC_CHAR_INFERNO || g_stage_id == SC_STAGE_HARBOR_OF_SOULS)
        effect->side = -1;
    else
        effect->side = packed & 1;
    effect->part = 2;
    effect->parts = packed >> 2;
    effect->time = DUST_FRAMES;
    while (!(effect->parts & 1)) {
        effect->parts >>= 1;
        effect->part++;
        effect->time--;
    }
    effect->active = 0;
    if (effect->side < 0)
        effect->speed = 100 * 0.001f;
    else
        effect->speed = 200 * 0.001f;
    node = effect->node;
    effect->free = node;
    effect->used = 0;
    last = 0;
    for (i = 0; i < DUST_POINTS; i++) {
        node->prev = last;
        node->next = node + 1;
        last = node;
        node++;
    }
    effect->tail = node;
    node->prev = last;
    node->next = 0;
}
