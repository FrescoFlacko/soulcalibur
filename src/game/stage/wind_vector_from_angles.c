/* @unit 8c05ec20-8c05ed40 @fill NOP -round=zero -speed */
/* Turns a wind's strength and two angles into a vector. */
#include "game/sc_gameplay_defs.h"
typedef struct {
    float x, y, z;
} Vec3;
extern float math_sin_turns(float);
extern float math_cos_turns(float);

#define FIXED_SHIFT 12
#define FIXED_ONE 4096
#define LARGE_STRENGTH 0x40000

/* Turns a length and two angles into a direction, in 20.12 fixed point. */
void wind_vector_from_angles(Vec3 *v, int r, float yaw, float pitch)
{
    int cp, sy, cy;
    cp = math_cos_turns(pitch) * SC_FIXED_ONE;
    sy = math_sin_turns(yaw) * SC_FIXED_ONE;
    cy = math_cos_turns(yaw) * SC_FIXED_ONE;
    if (r >= LARGE_STRENGTH) {
        r >>= FIXED_SHIFT;
        v->x = r * (cp * sy / FIXED_ONE);
        v->y = -(math_sin_turns(pitch) * (r * SC_FIXED_ONE));
        v->z = cp * cy / FIXED_ONE * r;
    } else {
        v->x = cp * sy / FIXED_ONE * r / FIXED_ONE;
        v->y = -(math_sin_turns(pitch) * r) / SC_FIXED_ONE;
        v->z = cp * cy / FIXED_ONE * r / FIXED_ONE;
    }
}
