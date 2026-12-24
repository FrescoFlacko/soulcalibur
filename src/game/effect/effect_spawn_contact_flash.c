/* @unit 8c0af180-8c0af220 -round=zero -speed */
/* Two pictures that flash where weapons meet; also a vector from two angles. */
#include "game/stage_task.h"

extern void effect_spawn_drift_picture(int a, int b, int c);

void effect_spawn_contact_flash(int fighter)
{
    effect_spawn_drift_picture(fighter, 0, 0x8000);
    effect_spawn_drift_picture(fighter, 0, 0x8004);
}

void math_angles_to_vector(Vec3 *out, int yaw, int pitch, float length)
{
    float sin_pitch, cos_pitch, sin_yaw, cos_yaw;

    fsca(pitch, &sin_pitch, &cos_pitch);
    fsca(yaw, &sin_yaw, &cos_yaw);
    out->x = length * cos_pitch * sin_yaw;
    out->y = -(length * sin_pitch);
    out->z = length * cos_pitch * cos_yaw;
}
