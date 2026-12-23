/* @unit 8c0c7f00-8c0c8020 -round=zero -speed */
#include "game/opening_scene.h"

extern int g_continue_side;
extern void camera_ease_target(float x, float y, float z, float rate);

void camera_update_continue_view(void)
{
    Fighter *p;
    float c1, c2, s1, s2;
    int a;
    int b;
    CameraState *c;
    Mtx *m;
    float y, r;
    if (0) debug_print_stub(0, 0); /* SHC regalloc barrier */
    p = &g_fighters[g_continue_side];
    c = &g_camera_state;
    b = 0;
    a = b;
    c->unk_08++;
    c->yaw += 0.00146484375f;
    fsca((short)a, &s1, &c1);
    c->pitch = -(c->unk_08 * 0.0001f) + s1 * 0.01f + -0.04f;
    if (-0.49f > c->pitch)
        c->pitch = -0.49f;
    if (0) b = 1; /* SHC regalloc barrier */
    fsca((short)b, &s2, &c2);
    c->distance = s2 * 3.0f + 2.5f;
    if (0) debug_print_stub(0, 0); /* SHC regalloc barrier */
    y = 0.6f;
    r = 0.001f;
    m = (Mtx *)p->last_root_matrix;
    camera_ease_target(m->m30, y > m->m31 ? y : m->m31, m->m32, r);

}
