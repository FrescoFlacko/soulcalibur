/* @unit 8c05ec20-8c05ed40 @fill NOP -round=zero -speed */
typedef struct { float x, y, z; } Vec3;
extern float math_sin_turns(float);
extern float math_cos_turns(float);
/* Turns a length and two angles into a direction, in 20.12 fixed point. */
void wind_vector_from_angles(Vec3 *v, int r, float yaw, float pitch)
{
    int cp, sy, cy;
    cp = math_cos_turns(pitch) * 4096.0f;
    sy = math_sin_turns(yaw) * 4096.0f;
    cy = math_cos_turns(yaw) * 4096.0f;
    if (r >= 0x40000) {
        r >>= 12;
        v->x = r * (cp * sy / 4096);
        v->y = -(math_sin_turns(pitch) * (r * 4096.0f));
        v->z = cp * cy / 4096 * r;
    } else {
        v->x = cp * sy / 4096 * r / 4096;
        v->y = -(math_sin_turns(pitch) * r) / 4096.0f;
        v->z = cp * cy / 4096 * r / 4096;
    }
}
