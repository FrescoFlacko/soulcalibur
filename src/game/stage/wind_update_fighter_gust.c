/* @unit 8c0608c0-8c060bc0 @fill NOP -round=zero -speed */
typedef struct 
{
  float x;
  float y;
  float z;
} Vec3;
typedef struct 
{
  float x;
  float y;
  float z;
  float w;
} Vec4;
typedef struct 
{
  int kind;
  float angle;
  float dist;
  char unk_0C[0x10];
  union 
  {
    int start[3];
    struct 
    {
      int pad[2];
      Vec3 dir;
    } d;
  } u;
  float weight;
  Vec3 speed;
  int unk_40;
  int unk_44;
  int unk_48;
  int unk_4C;
  int unk_50;
  int unk_54;
  int unk_58;
  int unk_5C;
  int unk_60;
  int unk_64;
  int unk_68;
  int unk_6C;
} Scatter;
extern int rand_lfsr(void);
extern float math_vec3_length(Vec3 *v);
extern float math_floor(float x);
typedef struct 
{
  char unk_00[8];
  float scale;
  float yaw;
  float pitch;
  Vec3 out;
  char unk_20[4];
  float reach;
  Vec3 phase;
  char unk_34[4];
  float gust_phase_a;
  float gust_phase_b;
  char unk_40[12];
  float dist;
  float strength;
} Wander;
extern void wind_vector_from_angles(Vec3 *v, int r, float yaw, float pitch);
extern int syTmrGenGetCount(void);
extern int math_sin12_fixed(int);
void wind_update_fighter_gust(Wander *w)
{
    float yaw = w->yaw, pitch = w->pitch;
    int r, a, b;
    int x, y, z; int ix, iy, iz;
    float f, k, t;
    float fx, fy, fz;
    Vec4 v;
    Vec3 *d = (Vec3 *)&v;

    w->yaw += yaw * 0.001f;
    w->pitch += pitch * 0.001f;
    yaw -= math_floor(yaw);
    pitch -= math_floor(pitch);
    r = w->reach * 1536.0f;
    if (r <= 8) {
        w->out.x = 0.0f;
        w->out.y = 0.0f;
        w->out.z = 0.0f;
        return;
    }
    wind_vector_from_angles(d, r, pitch - 0.5f, yaw);
    w->dist = math_vec3_length(d);
    if (rand_lfsr() & 3) {
        a = (int)(w->gust_phase_a + (rand_lfsr() & 511) + 3.0f) & 4095;
        w->gust_phase_a = a;
        b = (int)(w->gust_phase_b + (rand_lfsr() & 31)) & 4095;
        w->gust_phase_b = b;
    } else {
        a = ((int)w->gust_phase_a + (unsigned char)rand_lfsr() - 63) & 4095;
        w->gust_phase_a = a;
        b = ((int)w->gust_phase_b + (syTmrGenGetCount() & 127)) & 4095;
        w->gust_phase_b = b;
    }
    f = (((math_sin12_fixed(a) * 11) + (math_sin12_fixed(b) * 5)) / 16 + 3584) / 2;
    w->strength = f;
    x = w->phase.x = ((int)w->phase.x + (syTmrGenGetCount() & 1023)) & 4095u;
    y = w->phase.y = ((int)w->phase.y + (rand_lfsr() & 1023) + 128) & 4095;
    z = w->phase.z = ((int)w->phase.z + (rand_lfsr() & 511) + 31) & 4095;
    x = math_sin12_fixed(x) * 2;
    y = math_sin12_fixed(y);
    z = math_sin12_fixed(z) << 1;
    k = f; k = k * (1.0f / 12288.0f);
    ix = (d->x + x) * k,
    iy = (d->y + y) * k;
    iz = (d->z + z) * k;
    t = w->scale;
    fx = ix; fx *= t;
    fy = t * iy * 0.5f;
    fz = iz * t;
    w->out.x = fx * 0.00081f;
    w->out.y = fy * 0.00081f;
    w->out.z = fz * 0.00081f;
}
