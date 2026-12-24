/* @unit 8c0f09c0-8c0f1ca0 -round=zero -speed */
/* Boxes with rounded corners: filled, outlined and with gradients. */
#include "game/raw_access.h"
#include "game/sc_ui_defs.h"

#define CORNER_STEPS 6 /* points of a rounded corner */
#define CORNERS 4

typedef struct {
    float x, y;
} Vec2;

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef void (*DrawFunc)(Vec4 *v, unsigned int *color, int n);

extern float math_sin_turns(float a);
extern float math_cos_turns(float a);
extern float math_floor(float x);
extern void render_fill_box(Box *b, unsigned int color, int mode);
extern void render_submit_color_strip(Vec4 *v, unsigned int *color, int n, int list, unsigned int a,
                                      unsigned int b, unsigned int c);
extern void render_strip_opaque(Vec4 *v, unsigned int *color, int n);
extern void render_strip_opaque_clipped(Vec4 *v, unsigned int *color, int n);
extern void render_strip_translucent(Vec4 *v, unsigned int *color, int n);
extern void render_strip_translucent_clipped(Vec4 *v, unsigned int *color, int n);
extern void render_line_wide(Vec4 *a, Vec4 *b, unsigned int color, int mode, int n);

/* Draws the outline of a rounded box: four thin boxes for the sides and six line segments for each corner. */
void menu_draw_rounded_outline(Box *box, float radius, unsigned int color)
{
    float x = math_floor(box->x);
    float y = math_floor(box->y);
    float width = math_floor(box->w);
    float height = math_floor(box->h);
    float inner_left = radius + x;
    float inner_right = x + width - radius;
    float right = width + x;
    float inner_top = radius + y;
    float inner_bottom = y + height - radius;
    float bottom = height + y;
    Box side;
    Vec4 from, to;
    int j;
    float turns;
    float step;
    int i;
    float edge;
    int steps;
    float center_x[4];
    float center_y[4];

    /* Top, bottom, left and right side. */
    side.x = inner_left;
    edge = y;
    side.y = edge - 0.5f;
    side.z = box->z;
    side.w = inner_right - inner_left;
    side.h = 2.0f;
    render_fill_box(&side, color, SC_LIST_OPAQUE);
    side.y = bottom;
    render_fill_box(&side, color, SC_LIST_OPAQUE);
    edge = x;
    side.x = edge - 0.5f;
    side.y = inner_top;
    side.w = 2.0f;
    side.h = inner_bottom - inner_top;
    render_fill_box(&side, color, SC_LIST_OPAQUE);
    side.x = right;
    render_fill_box(&side, color, SC_LIST_OPAQUE);
    /* The corners, starting at the lower right one. */
    steps = CORNER_STEPS;
    step = 0.25f / steps;
    turns = 0.0f;

    center_x[0] = center_x[3] = inner_right;
    center_x[1] = center_x[2] = inner_left;
    center_y[0] = center_y[1] = inner_bottom;
    center_y[2] = center_y[3] = inner_top;
    from.z = to.z = box->z;
    for (i = 0; i < CORNERS; i++) {
        to.x = center_x[i] + radius * math_cos_turns(turns);
        to.y = center_y[i] + radius * math_sin_turns(turns);
        for (j = 0; j < steps; j++) {
            from.x = to.x;
            turns += step;
            from.y = to.y;
            to.x = center_x[i] + radius * math_cos_turns(turns);
            to.y = center_y[i] + radius * math_sin_turns(turns);
            render_line_wide(&from, &to, color, 0, 1);
        }
    }
}

/* Draws a filled, translucent box with rounded corners: three plain boxes for the body and, for each corner, a
 * quarter circle of six steps drawn as three quads around the centre of the corner. */
void menu_draw_rounded_box(Box *box, float radius, unsigned int color)
{
    float turn_step;
    float left;
    float x = math_floor(box->x);
    float y = math_floor(box->y);
    float width = math_floor(box->w);
    float height = math_floor(box->h);
    float inner_left = x + radius;
    float inner_right = x - radius + width;
    float inner_top = y + radius;
    float inner_bottom = y - radius + height;
    float bottom = y + height;
    Box part;
    float center_x[4];
    float center_y[4];
    Vec4 corner[4];
    unsigned int colors[4];
    int steps;
    float step;
    float turns;
    int i;
    int j;
    int last;

    /* Middle, left and right part. */
    part.x = inner_left;
    part.y = y;
    part.z = box->z;
    part.w = inner_right - inner_left;
    part.h = bottom - y + 1.0f;
    render_fill_box(&part, color, SC_LIST_TRANSLUCENT);
    left = x;
    part.x = left;
    part.y = inner_top;
    part.w = inner_left - x;
    part.h = inner_bottom - inner_top;
    render_fill_box(&part, color, SC_LIST_TRANSLUCENT);
    part.x = inner_right;
    part.w = part.w + 1.0f;
    render_fill_box(&part, color, SC_LIST_TRANSLUCENT);
    steps = CORNER_STEPS;
    turn_step = 0.25f / steps;
    step = turn_step;
    turns = 0.0f;
    /* The corners, starting at the lower right one. */
    colors[0] = colors[1] = colors[2] = colors[3] = color;

    center_x[0] = center_x[3] = inner_right;
    center_x[1] = center_x[2] = inner_left;
    center_y[0] = center_y[1] = inner_bottom;
    center_y[2] = center_y[3] = inner_top;
    corner[0].z = corner[1].z = corner[2].z = corner[3].z = box->z;
    for (i = 0; i < CORNERS; i++) {
        corner[1].x = center_x[i];
        corner[1].y = center_y[i];
        corner[3].x = center_x[i] + radius * math_cos_turns(turns);
        corner[3].y = center_y[i] + math_sin_turns(turns) * radius;
        for (j = 0; j < steps; j += 2) {
            corner[0].x = corner[3].x;
            corner[0].y = corner[3].y;
            turns += step;
            corner[2].x = center_x[i] + radius * math_cos_turns(turns);
            corner[2].y = center_y[i] + radius * math_sin_turns(turns);
            turns += step;
            corner[3].x = center_x[i] + radius * math_cos_turns(turns);
            last = 3;
            corner[last].y = center_y[i] + math_sin_turns(turns) * radius;
            render_submit_color_strip(corner, colors, 4, 2, SC_PCW_COLOR_STRIP, SC_ISP_DEPTH_GEQUAL,
                                      SC_TSP_ALPHA_COLOR);
        }
    }
}

/* As menu_draw_rounded_box(), but in the opaque list. */
void menu_draw_rounded_box_opaque(Box *box, float radius, unsigned int color)
{
    float left;
    float x = math_floor(box->x);
    float y = math_floor(box->y);
    float width = math_floor(box->w);
    float height = math_floor(box->h);
    float inner_left = x + radius;
    float inner_right = x + width - radius;
    float inner_top = y + radius;
    float inner_bottom = y + height - radius;
    float bottom = y + height;
    Box part;
    float center_x[4];
    float center_y[4];
    Vec4 corner[4];
    unsigned int colors[4];
    int steps;
    float step;
    float turns;
    int i;
    int j;
    int k;

    /* Middle, left and right part. */
    part.x = inner_left;
    part.y = y;
    part.z = box->z;
    part.w = inner_right - inner_left;
    part.h = bottom - y + 1.0f;
    render_fill_box(&part, color, SC_LIST_OPAQUE);
    left = x;
    part.x = left;
    part.y = inner_top;
    part.w = inner_left - x;
    part.h = inner_bottom - inner_top;
    render_fill_box(&part, color, SC_LIST_OPAQUE);
    part.x = inner_right;
    part.w = part.w + 1.0f;
    render_fill_box(&part, color, SC_LIST_OPAQUE);
    turns = 0.0f;
    steps = CORNER_STEPS;
    step = 0.25f / steps;
    /* The corners, starting at the lower right one. */
    colors[0] = colors[1] = colors[2] = colors[3] = color;

    center_x[0] = center_x[3] = inner_right;
    center_x[1] = center_x[2] = inner_left;
    center_y[0] = center_y[1] = inner_bottom;
    center_y[2] = center_y[3] = inner_top;
    corner[0].z = corner[1].z = corner[2].z = corner[3].z = box->z;
    for (i = 0; i < CORNERS; i++) {
        corner[1].x = center_x[i];
        corner[1].y = center_y[i];
        corner[3].x = center_x[i] + radius * math_cos_turns(turns);
        corner[3].y = center_y[i] + math_sin_turns(turns) * radius;
        for (j = 0; j < steps; j += 2) {
            corner[0].x = corner[3].x;
            corner[0].y = corner[3].y;
            turns += step;
            corner[2].x = center_x[i] + math_cos_turns(turns) * radius;
            corner[2].y = center_y[i] + radius * math_sin_turns(turns);
            turns += step;
            k = 3;
            corner[k].x = center_x[i] + radius * math_cos_turns(turns);
            corner[k].y = center_y[i] + math_sin_turns(turns) * radius;
            render_submit_color_strip(corner, colors, 4, 0, SC_PCW_COLOR_STRIP, SC_ISP_DEPTH_GEQUAL,
                                      SC_TSP_OPAQUE_COLOR);
        }
    }
}

/* Draws a translucent box with its corners cut round or left square, blending nine colours.
 *
 * color[0] to color[3] are the outer colours, clockwise from the upper left corner, color[4] to color[7] the colours at
 * the same corners one radius further in, and color[8] is the colour of the centre. round says for each corner
 * whether it is round. A negative radius clips the box to the user clipping area. */
void menu_draw_gradient_box(Box *box, float radius, unsigned int *color, int *round)
{
    float top;
    DrawFunc draw;
    float x = math_floor(box->x);
    float y = math_floor(box->y);
    float width = math_floor(box->w);
    float height = math_floor(box->h);
    float inner_left, inner_right, right, mid_x;
    float inner_top, inner_bottom, bottom, mid_y;
    Vec4 points[9];
    unsigned int colors[9];
    float center_x[4];
    float center_y[4];
    int steps;
    float step;
    float turns;
    int i;
    int j;

    if (radius < 0.0f) {
        radius *= -1.0f;
        draw = render_strip_translucent_clipped;
    } else {
        draw = render_strip_translucent;
    }
    inner_left = radius + x;
    inner_right = x - radius + width;
    right = x + width;
    mid_x = x + width / 2.0f;
    inner_top = radius + y;
    inner_bottom = y - radius + height;
    bottom = y + height;
    mid_y = y + height / 2.0f;
    points[0].z = points[1].z = points[2].z = points[3].z = points[4].z = points[5].z =
        points[6].z = points[7].z = points[8].z = box->z;
    /* The middle column from top to bottom, through the centre. */
    points[0].x = inner_right;
    top = y;
    points[0].y = top;
    colors[0] = color[1];
    points[1].x = inner_left;
    points[1].y = y;
    colors[1] = color[0];
    points[2].x = inner_right;
    points[2].y = inner_top;
    colors[2] = color[5];
    points[3].x = inner_left;
    points[3].y = inner_top;
    colors[3] = color[4];
    points[4].x = mid_x;
    points[4].y = mid_y;
    colors[4] = color[8];
    points[5].x = inner_left;
    points[5].y = inner_bottom;
    colors[5] = color[7];
    points[6].x = inner_right;
    points[6].y = inner_bottom;
    colors[6] = color[6];
    points[7].x = inner_left;
    points[7].y = bottom;
    colors[7] = color[3];
    points[8].x = inner_right;
    points[8].y = bottom;
    colors[8] = color[2];
    draw(points, colors, 9);
    /* The left side. */
    points[0].x = x;
    points[0].y = inner_top;
    colors[0] = color[0];
    points[1].x = x;
    points[1].y = inner_bottom;
    colors[1] = color[3];
    points[2].x = inner_left;
    points[2].y = inner_top;
    colors[2] = color[4];
    points[3].x = inner_left;
    points[3].y = inner_bottom;
    colors[3] = color[7];
    draw(points, colors, 4);
    /* The right side, also drawn to the centre. */
    points[0].x = right;
    points[0].y = inner_top;
    colors[0] = color[1];
    points[1].x = right;
    points[1].y = inner_bottom;
    colors[1] = color[2];
    points[2].x = inner_right;
    points[2].y = inner_top;
    colors[2] = color[5];
    points[3].x = inner_right;
    points[3].y = inner_bottom;
    colors[3] = color[6];
    points[4].x = mid_x;
    points[4].y = mid_y;
    colors[4] = color[8];
    draw(points, colors, 5);
    /* The corners, starting at the upper left one. */
    steps = CORNER_STEPS;
    step = 0.25f / steps;
    turns = 0.5f;

    center_x[0] = center_x[3] = inner_left;
    center_x[1] = center_x[2] = inner_right;
    center_y[0] = center_y[1] = inner_top;
    center_y[2] = center_y[3] = inner_bottom;
    for (i = 0; i < CORNERS; i++) {
        points[0].x = center_x[i];
        points[0].y = center_y[i];
        if (round[i]) {
            points[1].x = center_x[i];
            points[1].y = center_y[i];
            colors[1] = color[i + CORNERS];
            colors[0] = colors[2] = colors[3] = color[i];
            points[3].x = center_x[i] + radius * math_cos_turns(turns);
            points[3].y = center_y[i] + radius * math_sin_turns(turns);
            for (j = 0; j < steps; j += 2) {
                points[0].x = points[3].x;
                points[0].y = points[3].y;
                turns += step;
                points[2].x = center_x[i] + radius * math_cos_turns(turns);
                points[2].y = center_y[i] + radius * math_sin_turns(turns);
                turns += step;
                points[3].x = center_x[i] + radius * math_cos_turns(turns);
                points[3].y = center_y[i] + radius * math_sin_turns(turns);
                draw(points, colors, 4);
            }
        } else {
            /* A square corner is one quad. */
            points[1].x = points[0].x + math_cos_turns(turns) * radius;
            points[1].y = points[0].y + math_sin_turns(turns) * radius;
            turns += step * steps;
            points[2].x = points[0].x + math_cos_turns(turns) * radius;
            points[2].y = points[0].y + math_sin_turns(turns) * radius;
            if (i % 2) {
                points[3].x = points[2].x;
                points[3].y = points[1].y;
            } else {
                points[3].x = points[1].x;
                points[3].y = points[2].y;
            }
            colors[0] = color[i + CORNERS];
            colors[1] = colors[2] = colors[3] = color[i];
            draw(points, colors, 4);
        }
    }
}

/* As menu_draw_gradient_box(), but in the opaque list. */
void menu_draw_gradient_box_opaque(Box *box, float radius, unsigned int *color, int *round)
{
    float top;
    DrawFunc draw;
    float x = math_floor(box->x);
    float y = math_floor(box->y);
    float width = math_floor(box->w);
    float height = math_floor(box->h);
    float inner_left, inner_right, right, mid_x;
    float inner_top, inner_bottom, bottom, mid_y;
    Box unused_box;
    Vec4 points[9];
    unsigned int colors[9];
    float center_x[4];
    float center_y[4];
    int steps;
    float step;
    float turns;
    int i;
    int j;

    if (radius < 0.0f) {
        radius *= -1.0f;
        draw = render_strip_opaque_clipped;
    } else {
        draw = render_strip_opaque;
    }
    inner_left = radius + x;
    inner_right = x - radius + width;
    right = x + width;
    mid_x = x + width / 2.0f;
    inner_top = radius + y;
    inner_bottom = y - radius + height;
    bottom = y + height;
    mid_y = y + height / 2.0f;
    points[0].z = points[1].z = points[2].z = points[3].z = points[4].z = points[5].z =
        points[6].z = points[7].z = points[8].z = box->z;
    /* The middle column from top to bottom, through the centre. */
    points[0].x = inner_right;
    top = y;
    points[0].y = top;
    colors[0] = color[1];
    points[1].x = inner_left;
    points[1].y = y;
    colors[1] = color[0];
    points[2].x = inner_right;
    points[2].y = inner_top;
    colors[2] = color[5];
    points[3].x = inner_left;
    points[3].y = inner_top;
    colors[3] = color[4];
    points[4].x = mid_x;
    points[4].y = mid_y;
    colors[4] = color[8];
    points[5].x = inner_left;
    points[5].y = inner_bottom;
    colors[5] = color[7];
    points[6].x = inner_right;
    points[6].y = inner_bottom;
    colors[6] = color[6];
    points[7].x = inner_left;
    points[7].y = bottom;
    colors[7] = color[3];
    points[8].x = inner_right;
    points[8].y = bottom;
    colors[8] = color[2];
    draw(points, colors, 9);
    /* The left side. */
    points[0].x = x;
    points[0].y = inner_top;
    colors[0] = color[0];
    points[1].x = x;
    points[1].y = inner_bottom;
    colors[1] = color[3];
    points[2].x = inner_left;
    points[2].y = inner_top;
    colors[2] = color[4];
    points[3].x = inner_left;
    points[3].y = inner_bottom;
    colors[3] = color[7];
    draw(points, colors, 4);
    /* The right side, also drawn to the centre. */
    points[0].x = right;
    points[0].y = inner_top;
    colors[0] = color[1];
    points[1].x = right;
    points[1].y = inner_bottom;
    colors[1] = color[2];
    points[2].x = inner_right;
    points[2].y = inner_top;
    colors[2] = color[5];
    points[3].x = inner_right;
    points[3].y = inner_bottom;
    colors[3] = color[6];
    points[4].x = mid_x;
    points[4].y = mid_y;
    colors[4] = color[8];
    draw(points, colors, 5);
    /* The corners, starting at the upper left one. */
    steps = CORNER_STEPS;
    step = 0.25f / steps;
    turns = 0.5f;

    center_x[0] = center_x[3] = inner_left;
    center_x[1] = center_x[2] = inner_right;
    center_y[0] = center_y[1] = inner_top;
    center_y[2] = center_y[3] = inner_bottom;
    for (i = 0; i < CORNERS; i++) {
        points[0].x = center_x[i];
        points[0].y = center_y[i];
        if (round[i]) {
            points[1].x = center_x[i];
            points[1].y = center_y[i];
            colors[1] = color[i + CORNERS];
            colors[0] = colors[2] = colors[3] = color[i];
            points[3].x = center_x[i] + radius * math_cos_turns(turns);
            points[3].y = center_y[i] + radius * math_sin_turns(turns);
            for (j = 0; j < steps; j += 2) {
                points[0].x = points[3].x;
                points[0].y = points[3].y;
                turns += step;
                points[2].x = center_x[i] + radius * math_cos_turns(turns);
                points[2].y = center_y[i] + radius * math_sin_turns(turns);
                turns += step;
                points[3].x = center_x[i] + radius * math_cos_turns(turns);
                points[3].y = center_y[i] + radius * math_sin_turns(turns);
                draw(points, colors, 4);
            }
        } else {
            /* A square corner is one quad. */
            points[1].x = points[0].x + math_cos_turns(turns) * radius;
            points[1].y = points[0].y + math_sin_turns(turns) * radius;
            turns += step * steps;
            points[2].x = points[0].x + math_cos_turns(turns) * radius;
            points[2].y = points[0].y + math_sin_turns(turns) * radius;
            if (i % 2) {
                points[3].x = points[2].x;
                points[3].y = points[1].y;
            } else {
                points[3].x = points[1].x;
                points[3].y = points[2].y;
            }
            colors[0] = color[i + CORNERS];
            colors[1] = colors[2] = colors[3] = color[i];
            draw(points, colors, 4);
        }
    }
}
