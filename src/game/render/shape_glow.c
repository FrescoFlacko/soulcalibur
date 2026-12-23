/* @unit 8c040480-8c040880 -round=zero -speed */
#include "game/model_draw.h"

extern void math_load_mtx_product(Matrix *, Matrix *);
extern void math_load_scaled_mtx_product(Matrix *, Matrix *);
extern int render_project_points_test_view(int, Point *, int, float);

/* Works out where the picture of the light falls on a group. */
int model_calc_shape_glow(Group *group, Matrix *joint, float size) {
    Matrix turn;
    float w;
    Matrix m;
    int shown;
    Drawing *draw;
    draw = &g_render_state;
    m.xx = draw->eye.xx * size;
    m.yx = draw->eye.yx * size;
    m.zx = draw->eye.zx * size;
    m.xy = draw->eye.xy * size;
    m.yy = draw->eye.yy * size;
    m.zy = draw->eye.zy * size;
    m.xz = draw->eye.xz * 1.0f;
    m.yz = draw->eye.yz * 1.0f;
    m.zz = draw->eye.zz * 1.0f;
    m.w0 = m.w1 = m.w2 = m.w = m.x = m.y = m.z = 0.0f;
    turn.w0 = (turn.w1 = (turn.w2 = (turn.w = (turn.x = (turn.y = (turn.z = 0.0f))))));
    math_load_scaled_mtx_product(&draw->view, joint);
    shown = render_project_points_test_view(draw->scale, group->points, group->first, 1.0f);
    if (shown) {
        Light *lit; int i; Point *point;
        turn.xx = joint->xx;
        turn.yx = joint->yx;
        turn.zx = joint->zx;
        turn.xy = joint->xy;
        turn.yy = joint->yy;
        turn.zy = joint->zy;
        turn.xz = joint->xz;
        turn.yz = joint->yz;
        turn.zz = joint->zz;
        math_load_mtx_product(&m, &turn);
        lit = draw->lit + 1; point = group->points + group->first; lit[-1].u = lit[-1].v = 0.0f; i = 0; while (i < group->count) {
            _builtin_ftrv((float *) point, (float *) lit);
            w = lit->w > 0.125f ? 1.0f / lit->w : 8.0f;
            lit->u *= w; lit->v *= w;
            lit++; point++; i++;
        }
    }
    return shown;
}

typedef struct { short point, light; int unk_04; } Corner;

/* Draws a group that the light shines on. */
int model_draw_shape_group_glow(Shape *shape, int which, float size, unsigned int color) {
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
    to = (int *)(((QACR0 = QACR1 = *free >> 24), *free & 0x3ffffff) | 0xe0000000);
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
            Corner *at = (Corner *) (1 + strip);
            to[0] = (to[8] = 0xe0000000);
            for (;;) {
                float *p = (float *) (((Point *) draw->scale) + (at->point & 0x3fff));
                Light *l = draw->lit + (at->light & 0x3fff);
                *(1 + to) = ((int *) p)[0];
                to[2] = ((int *) p)[1];
                to[3] = ((int *) p)[2];
                ((float *) to)[4] = (p[0] * 0.0015625f) - l->u;
                ((float *) to)[5] = (p[1] * 0.0020833334f) - l->v;
                if (0) ((float *) to)[4] = 0.0015625f; /* SHC regalloc barrier */
                if ((at++)->light < 0)
                    break;
                _builtin_prefetch(to);
                to += 8;
            }
            to[0] = 0xf0000000;
            _builtin_prefetch(to);
            to += 8;
            strip = (Strip *) at;
        }
        strip += 1;
    }
    *free = ((int)to & 0x3ffffff) + (*free & 0xfc000000);
}
