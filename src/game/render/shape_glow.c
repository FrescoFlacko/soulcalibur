/* @unit 8c040480-8c040880 -round=zero -speed */
/* Draws a shape with a light reflected on it. */
#include "game/model_draw.h"
#include "game/sc_ui_defs.h"

#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

extern void math_load_mtx_product(Matrix *, Matrix *);
extern void math_load_scaled_mtx_product(Matrix *, Matrix *);
extern int render_project_points_test_view(int, Point *, int, float);

/* Works out where the picture of the light falls on a group. */
int model_calc_shape_glow(Group *group, Matrix *joint, float size)
{
    Matrix turn;
    float w;
    Matrix scaled_eye;
    int shown;
    Drawing *draw;
    draw = &g_render_state;
    scaled_eye.xx = draw->eye.xx * size;
    scaled_eye.yx = draw->eye.yx * size;
    scaled_eye.zx = draw->eye.zx * size;
    scaled_eye.xy = draw->eye.xy * size;
    scaled_eye.yy = draw->eye.yy * size;
    scaled_eye.zy = draw->eye.zy * size;
    scaled_eye.xz = draw->eye.xz * 1.0f;
    scaled_eye.yz = draw->eye.yz * 1.0f;
    scaled_eye.zz = draw->eye.zz * 1.0f;
    scaled_eye.w0 = scaled_eye.w1 = scaled_eye.w2 = scaled_eye.w = scaled_eye.x = scaled_eye.y =
        scaled_eye.z = 0.0f;
    turn.w0 = (turn.w1 = (turn.w2 = (turn.w = (turn.x = (turn.y = (turn.z = 0.0f))))));
    math_load_scaled_mtx_product(&draw->view, joint);
    shown = render_project_points_test_view(draw->scale, group->points, group->first, 1.0f);
    if (shown) {
        Light *lit;
        int i;
        Point *point;
        turn.xx = joint->xx;
        turn.yx = joint->yx;
        turn.zx = joint->zx;
        turn.xy = joint->xy;
        turn.yy = joint->yy;
        turn.zy = joint->zy;
        turn.xz = joint->xz;
        turn.yz = joint->yz;
        turn.zz = joint->zz;
        math_load_mtx_product(&scaled_eye, &turn);
        lit = draw->lit + 1;
        point = group->points + group->first;
        lit[-1].u = lit[-1].v = 0.0f;
        i = 0;
        while (i < group->count) {
            _builtin_ftrv((float *)point, (float *)lit);
            w = lit->w > 0.125f ? 1.0f / lit->w : 8.0f;
            lit->u *= w;
            lit->v *= w;
            lit++;
            point++;
            i++;
        }
    }
    return shown;
}

typedef struct {
    short point, light;
    int unk_04;
} Corner;

/* Draws a group that the light shines on. */
int model_draw_shape_group_glow(Shape *shape, int which, float size, unsigned int color)
{
    Matrix *joint;
    Group *group;
    Drawing *draw = &g_render_state;
    Strip *strip;
    int *word;
    int *free;
    int list;
    int *to;
    int hash;
    group = &shape->group[which];
    joint = &shape->joints[which];
    if ((!group->strips) || (!model_calc_shape_glow(group, joint, size)))
        return 0;
    list = (252 > (color >> 24)) ? (2) : (0);
    free = &draw->lists[list];
    strip = group->strips;
    to = (int *)(((QACR0 = QACR1 = *free >> 24), *free & QUEUE_OFFSET) | STORE_QUEUE);
    word = shape->textures[1].word;
    to[0] = word[0] & (~1);
    to[1] = word[1];
    to[2] = (word[2] & 0x367ffff) | ((list) ? (0x94100000) : (0x20080000));
    to[3] = word[3] | 0x18000000;
    _builtin_prefetch(to);
    to += 8;
    to[6] = (to[14] = color);
    to[7] = to[15] = 0;
    while (strip->count) {
        while (strip->count) {
            Corner *at = (Corner *)(1 + strip);
            to[0] = (to[8] = SC_TA_VERTEX);
            for (;;) {
                float *glow_uv = (float *)(((Point *)draw->scale) + (at->point & 0x3fff));
                Light *light = draw->lit + (at->light & 0x3fff);
                *(1 + to) = ((int *)glow_uv)[0];
                to[2] = ((int *)glow_uv)[1];
                to[3] = ((int *)glow_uv)[2];
                ((float *)to)[4] = (glow_uv[0] * 0.0015625f) - light->u;
                ((float *)to)[5] = (glow_uv[1] * 0.0020833334f) - light->v;
                if (0)
                    ((float *)to)[4] = 0.0015625f; /* SHC regalloc barrier */
                if ((at++)->light < 0)
                    break;
                _builtin_prefetch(to);
                to += 8;
            }
            to[0] = SC_TA_VERTEX_END;
            _builtin_prefetch(to);
            to += 8;
            strip = (Strip *)at;
        }
        strip += 1;
    }
    *free = ((int)to & QUEUE_OFFSET) + (*free & QUEUE_AREA);
}
