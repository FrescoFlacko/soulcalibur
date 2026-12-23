/* @unit 8c0af180-8c0af220 -round=zero -speed */
#include "game/stage_task.h"

extern void effect_spawn_drift_picture(int a, int b, int c);

void effect_spawn_contact_flash(int a)
{
    effect_spawn_drift_picture(a, 0, 0x8000);
    effect_spawn_drift_picture(a, 0, 0x8004);
}

void math_angles_to_vector(Vec3 *out, int a1, int a2, float r)
{
    float s2, c2, s1, c1;

    fsca(a2, &s2, &c2);
    fsca(a1, &s1, &c1);
    out->x = r * c2 * s1;
    out->y = -(r * s2);
    out->z = r * c2 * c1;
}
