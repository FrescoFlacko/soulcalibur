/* @unit 8c03fee0-8c040480 -round=zero -speed */
/* Draws a shape, group by group, without lighting. */
#include "game/model_draw.h"

#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

#define OPEN(at) ((int *)(((QACR0 = QACR1 = (at) >> 24), (at)&0x3ffffff) | 0xe0000000))
extern int g_old_format_zero_colors[];
extern void model_transform_mesh(Shape *, Matrix *, Skin *);
extern void math_load_scaled_mtx_product(Matrix *, Matrix *);
extern int render_project_points_test_view(int, Point *, int, float);
extern void math_load_rot_product(Matrix *, Matrix *);
extern void render_calc_light_levels(Light *, Point *, int);
extern void render_shade_lights(Light *, int, Matrix *);
extern void model_shade_lights(Light *, int, Matrix *);
extern int render_emit_strips(int *, Strip **, int *);
extern int model_emit_strips(int *, Strip **, int *, int *, int);

/* Draws a shape of the old kind, whose strips are in one list. */
void model_draw_shape_old_format(Shape *shape, Skin *skin)
{
    Drawing *draw = &g_render_state;
    int *lists;
    Strip *strip;
    int list;

    model_transform_mesh(shape, shape->joints, skin);
    list = skin->alpha < 252 ? 2 : 0;
    lists = draw->lists;
    strip = shape->strips;
    while (strip->count) {
        int *word;
        int *to, end;

        if (strip->flags & 64)
            list |= 2;
        to = OPEN(lists[list]);
        word = shape->textures->word;
        to[0] = word[0] & ~1;
        to[1] = word[1];
        to[2] = word[2] & 0x367ffff | (list ? 0x94100000 : 0x20080000);
        to[3] = (strip->flags & 48) << 23 | word[3];
        prefetch(to);
        to += 8;
        end = model_emit_strips(to, &strip, &draw->scale, g_old_format_zero_colors, -1);
        end &= 0x3ffffff;
        end += lists[list] & QUEUE_AREA;
        lists[list] = end;
    }
}

/* Draws the groups of a shape. */
int model_draw_shape(Shape *shape, Placed *placed)
{
    Drawing *draw = &g_render_state;
    Group *group;
    Matrix *matrix;
    unsigned int i;
    Strip *strip;

    if (shape->version < 0x606) {
        model_draw_shape_old_format(shape, (Skin *)placed);
        return;
    }
    group = shape->group;
    matrix = shape->joints;
    ((int *)draw->lit)[0] = draw->unk_0228;
    ((int *)draw->lit)[1] = 0;
    for (i = 0; i < shape->groups; i++, group++, matrix++) {
        int *lists;

        if (!matrix->w || !group->strips)
            return 0;
        math_load_scaled_mtx_product(&draw->view, matrix);
        if (!render_project_points_test_view(draw->scale, group->points, group->first, 1.0f))
            continue;
        math_load_rot_product(&placed->place, matrix);
        render_calc_light_levels(draw->lit + 1, group->points + group->first, group->count);
        render_shade_lights(draw->lit + 1, group->count, &placed->turn);
        strip = group->strips;
        lists = draw->lists;
        while (strip->count) {
            int list = strip->flags & 64 ? 2 : 0;
            int *free = &lists[list], *word;
            int *to, hash, end;

            hash = *free >> 24;
            QACR0 = QACR1 = hash;
            to = (int *)(*free & QUEUE_OFFSET | STORE_QUEUE);
            word = shape->textures[strip->flags & 15].word;
            to[0] = word[0] | 1;
            to[1] = word[1];
            to[2] = word[2] & 0x367ffff | (list ? 0x84100000 : 0x20080000) |
                    (strip->flags & 128 ? 0 : 0x14000000);
            to[3] = (strip->flags & 48) << 23 | word[3];
            prefetch(to);
            to += 8;
            end = render_emit_strips(to, &strip, &draw->scale);
            end &= 0x3ffffff;
            end += *free & QUEUE_AREA;
            *free = end;
        }
    }
}

/* Draws one group of a shape. */
int model_draw_shape_group(Shape *shape, int which, Placed *placed)
{
    Drawing *draw = &g_render_state;
    Group *group = &shape->group[which];
    Matrix *matrix = shape->joints + which;
    Strip *strip;
    int *lists;

    if (!matrix->w || !group->strips)
        return 0;
    math_load_scaled_mtx_product(&draw->view, matrix);
    if (!render_project_points_test_view(draw->scale, group->points, group->first, 1.0f))
        return;
    math_load_rot_product(&placed->place, matrix);
    render_calc_light_levels(draw->lit + 1, group->points + group->first, group->count);
    model_shade_lights(draw->lit + 1, group->count, &placed->turn);
    strip = group->strips;
    lists = draw->lists;
    while (strip->count) {
        int list = strip->flags & 64 ? 2 : 0;
        int *free = &lists[list], *word;
        int *to, hash, end, more;

        hash = *free >> 24;
        QACR0 = QACR1 = hash;
        to = (int *)(*free & QUEUE_OFFSET | STORE_QUEUE);
        word = shape->textures[strip->flags & 15].word;
        to[0] = word[0] | 1;
        to[1] = word[1];
        to[2] = word[2] & 0x367ffff | (list ? 0x84100000 : 0x20080000) |
                (strip->flags & 128 ? 0 : 0x14000000);
        to[3] = (strip->flags & 48) << 23 | word[3];
        prefetch(to);
        to += 8;
        end = render_emit_strips(to, &strip, &draw->scale);
        end &= 0x3ffffff;
        end += *free & QUEUE_AREA;
        *free = end;
    }
}
