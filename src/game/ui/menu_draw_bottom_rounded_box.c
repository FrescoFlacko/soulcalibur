/* @unit 8c0f1ca0-8c0f1fa0 -round=zero -speed */
/* A box with only its lower corners rounded. */
#include "game/raw_access.h"
#include "game/sc_ui_defs.h"

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

extern float math_sin_turns(float a);
extern float math_cos_turns(float a);
extern float math_floor(float x);
extern void render_fill_box(Box *b, unsigned int color, int mode);
extern void render_submit_color_strip(Vec4 *v, unsigned int *color, int n, int list, unsigned int a,
                                      unsigned int b, unsigned int c);

/* Draws a filled box with rounded lower corners: three plain boxes for the body, and for each lower corner a
 * quarter circle of six steps, drawn as three quads around the centre of the corner. */
void menu_draw_bottom_rounded_box(Box *box, float radius, unsigned int color)
{
    float x = math_floor(box->x);
    float y = math_floor(box->y);
    float width = math_floor(box->w);
    float height = math_floor(box->h);
    float inner_left = radius + x;
    float inner_right = x - radius + width;
    float inner_top = radius + y;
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
    int i, j;

    /* Middle, left and right part. */
    part.x = inner_left;
    part.y = inner_top;
    part.z = box->z;
    part.w = inner_right - inner_left;
    part.h = bottom - inner_top + 1.0f;
    render_fill_box(&part, color, SC_LIST_TRANSLUCENT);
    part.x = x;
    part.y = inner_top;
    part.w = inner_left - x;
    part.h = inner_bottom - inner_top;
    render_fill_box(&part, color, SC_LIST_TRANSLUCENT);
    part.x = inner_right;
    part.w += 1.0f;
    render_fill_box(&part, color, SC_LIST_TRANSLUCENT);
    /* The two lower corners. */
    turns = 0.0f;
    steps = 6;
    step = 0.25f / steps;
    colors[0] = colors[1] = colors[2] = colors[3] = color;
    center_x[0] = center_x[3] = inner_right;
    center_x[1] = center_x[2] = inner_left;
    center_y[0] = center_y[1] = inner_bottom;
    center_y[2] = center_y[3] = inner_top;
    corner[0].z = corner[1].z = corner[2].z = corner[3].z = box->z;
    for (i = 0; i < 2; i++) {
        corner[1].x = center_x[i];
        corner[1].y = center_y[i];
        corner[3].x = center_x[i] + radius * math_cos_turns(turns);
        corner[3].y = center_y[i] + radius * math_sin_turns(turns);
        for (j = 0; j < steps; j += 2) {
            corner[0].x = corner[3].x;
            corner[0].y = corner[3].y;
            turns += step;
            corner[2].x = center_x[i] + radius * math_cos_turns(turns);
            corner[2].y = center_y[i] + radius * math_sin_turns(turns);
            turns += step;
            corner[3].x = center_x[i] + radius * math_cos_turns(turns);
            corner[3].y = center_y[i] + radius * math_sin_turns(turns);
            render_submit_color_strip(corner, colors, 4, 2, SC_PCW_COLOR_STRIP, SC_ISP_DEPTH_GEQUAL,
                                      SC_TSP_ALPHA_COLOR);
        }
    }
}
