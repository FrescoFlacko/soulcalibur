/* @unit 8c04b080-8c04b2c0 -round=zero -speed */
/* Cloth collider: pushes a tied link out of the tube around a bone. */
#include <machine.h>

typedef struct {
    float x, y, z, w;
} Point;
typedef struct {
    Point side, up, front, at;
} Matrix;
typedef struct {
    short unk_00[3], bone;
    float reach, along;
} Ball;
typedef struct {
    float reach, far, near;
    char unk_0C[52];
    Matrix inside;
    Matrix *outside;
} Tube;
extern Tube **g_cloth_own_colliders;
extern void math_vec3_normalize(Point *);
extern void cloth_fit_length_along_dir(Point *, Point *, Point *, float);

#define PUSH_MARGIN 0.001f

/* Pushes a point out of the tube around a bone. Says if it was inside. */
int cloth_push_tied_link_out_of_tube(Ball *ball, Point *from, Point *to, float speed)
{
    Point first, second;
    float unused[6];
    Point axis, out, middle;
    float unused2[20];
    float low, high, reach, length;
    Tube *tube = g_cloth_own_colliders[ball->bone - 2];

    from->w = 1.0f;
    to->w = 1.0f;
    ld_ext((float(*)[4]) & tube->inside);
    ftrv((float *)from, (float *)&first);
    ftrv((float *)to, (float *)&second);
    low = tube->near - ball->along;
    high = tube->far + ball->along;
    length = _builtin_sqrtf(first.y * first.y + first.z * first.z);
    reach = tube->reach + ball->reach;
    if (low > first.x || first.x > high || !(reach > length))
        return 0;
    middle.y = first.y / length * (reach + PUSH_MARGIN);
    middle.z = first.z / length * (reach + PUSH_MARGIN);
    length = _builtin_sqrtf(second.y * second.y + second.z * second.z);
    out.x = first.x;
    out.y = second.y / length * (reach + PUSH_MARGIN);
    out.z = second.z / length * (reach + PUSH_MARGIN);
    middle.x = 0.0f;
    middle.y = (middle.y + out.y) * 0.5f;
    middle.z = (middle.z + out.z) * 0.5f;
    math_vec3_normalize(&middle);
    out.y = middle.y * (reach + PUSH_MARGIN);
    out.z = middle.z * (reach + PUSH_MARGIN);
    out.w = 0.0f;
    axis.x = 1.0f;
    axis.y = 0.0f;
    axis.z = 0.0f;
    axis.w = 0.0f;
    cloth_fit_length_along_dir(&out, &second, &axis, speed);
    out.w = 1.0f;
    ld_ext((float(*)[4])tube->outside);
    ftrv((float *)&out, (float *)from);
    return 1;
}
