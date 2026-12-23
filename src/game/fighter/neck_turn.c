/* @unit 8c03f0c0-8c03f700 -round=zero -speed */
#define fsca(a, s, c) _builtin_fsca(a, s, c)

typedef struct {
    float xx, xy, xz, w0, yx, yy, yz, w1, zx, zy, zz, w2, x, y, z, w;
} Matrix;
typedef struct { float x, y, z, w; } Point;

typedef struct { Matrix root, unk_01, waist, chest, neck, unk_05[8], base; } Joints;

/* How a fighter turns to look at something */
typedef struct {
    short on;
    short most, least;                  /* 0x02 */
    short lift;                         /* 0x06 */
    Point at;                           /* 0x08 */
    int unk_18[2];
    float turn, tilt;                   /* 0x20 */
    int time;                           /* 0x28 */
    Matrix head;                        /* 0x2C */
} Look;

typedef struct {
    char pad_0000[0x1D8];
    Joints *joints;                     /* 0x01D8 */
    char pad_01DC[0x90];
    Look look;                          /* 0x026C */
    char pad_02D8[0x4304];
} Model;

typedef struct {
    char pad_0000[0x7908];
    float heading;                      /* 0x7908 */
    char pad_790C[0x34C];
    int held;                           /* 0x7C58 */
    char pad_7C5C[0xA80];
} Fighter;

extern Model g_fighter_models[2];
extern Fighter g_fighters[2];
extern Matrix *g_render_scratch_matrices;
extern float math_atan2_turns(float x, float z);
extern float modff(float x, float *whole);
extern void math_mtx_mul_rot(Matrix *to, Matrix *a, Matrix *b);
extern void math_mtx_rot_yzx_inverse(Matrix *m, float x, float y, float z);
extern void math_mtx_lerp_rot_by_front(Matrix *to, Matrix *a, Matrix *b, float t);

void model_reset_look_time(void)
{
    g_fighter_models[0].look.time = g_fighter_models[1].look.time = 0;
}

void model_set_look_target(int id, int on, float *v)
{
    Model *a = &g_fighter_models[id];
    Look *l = &a->look;

    if (on >= 0)
        l->on = on != 0;
    if (v) {
        l->at.x = v[0];
        l->at.y = v[1];
        l->at.z = v[2];
        l->at.w = 0.0f;
    }
}

void math_mtx_rot_x_bams(Matrix *joint, int a)
{
    float *m = (float *)joint;
    float s, c;

    fsca(a, &s, &c);
    m[0] = 1.0f;
    m[4] = 0.0f;
    m[8] = 0.0f;
    m[1] = 0.0f;
    m[5] = c;
    m[9] = -s;
    m[2] = 0.0f;
    m[6] = s;
    m[10] = c;
    m[11] = 0.0f;
    m[7] = 0.0f;
    m[3] = 0.0f;
    m[15] = 1.0f;
}

void math_mtx_rot_y_bams(Matrix *joint, int a)
{
    float *m = (float *)joint;
    float s, c;

    fsca(a, &s, &c);
    m[0] = c;
    m[4] = 0.0f;
    m[8] = s;
    m[1] = 0.0f;
    m[5] = 1.0f;
    m[9] = 0.0f;
    m[2] = -s;
    m[6] = 0.0f;
    m[10] = c;
    m[11] = 0.0f;
    m[7] = 0.0f;
    m[3] = 0.0f;
    m[15] = 1.0f;
}

void math_mtx_rot_z_bams(Matrix *joint, int a)
{
    float *m = (float *)joint;
    float s, c;

    fsca(a, &s, &c);
    m[0] = c;
    m[4] = -s;
    m[8] = 0.0f;
    m[1] = s;
    m[5] = c;
    m[9] = 0.0f;
    m[2] = 0.0f;
    m[6] = 0.0f;
    m[10] = 1.0f;
    m[11] = 0.0f;
    m[7] = 0.0f;
    m[3] = 0.0f;
    m[15] = 1.0f;
}

/* Turns a fighter's neck and head. */
int pose_turn_neck(int id, Joints *joint, float *out)
{
    Fighter *f = &g_fighters[id];
    Model *model = &g_fighter_models[id];
    Look *look = &model->look;
    Joints *joints = model->joints;
    Matrix unused;
    Point d;
    float whole, dist, lift, heading, angle;
    int to, yaw, pitch, now, own;
    Matrix *work;

    if (!look->on)
        return look->turn = look->tilt = 0.0f;
    d.x = look->at.x - joints->neck.x;
    d.y = look->at.y - joints->neck.y;
    d.z = look->at.z - joints->neck.z;
    dist = _builtin_sqrtf(d.x * d.x + d.z * d.z);
    lift = math_atan2_turns(d.y, dist);
    heading = math_atan2_turns(d.x, d.z);
    whole = modff(math_atan2_turns(joint->base.zx, joint->base.zz) + look->turn - 0.25f, &whole);
    own = f->heading * 65536.0f;
    now = whole * 65536.0f;
    to = heading * 65536.0f;
    pitch = lift * 65536.0f / 2.0f;
    yaw = (now + ((to - now - own) << 16 >> 16)) >> 1;
    if (yaw < look->least) yaw = look->least;
    else if (yaw > look->most) yaw = look->most;
    if (pitch < -0xc00) pitch = -0xc00;
    else if (pitch > 0x1000) pitch = 0x1000;
    if (!look->time) {
        look->turn = yaw / 65536.0f * 0.1f + look->turn * 0.9f;
        look->tilt = pitch / 65536.0f * 0.3f + look->tilt * 0.7f;
    }
    out[0] = look->turn * 0.5f;
    out[1] = look->tilt * 2.0f / 3.0f;
    work = g_render_scratch_matrices;
    math_mtx_rot_y_bams(work, -(look->turn * 65536.0f) / 4.0f);
    math_mtx_rot_x_bams(work + 1, -(look->tilt * 65536.0f) / 3.0f);
    math_mtx_rot_y_bams(work + 2, look->turn * 131072.0f / 4.0f);
    math_mtx_mul_rot(work + 1, work + 1, work);
    math_mtx_mul_rot(work + 2, work + 2, work + 1);
    math_mtx_mul_rot(&joint->waist, work + 2, &joint->waist);
    math_mtx_rot_x_bams(work, -(look->turn * 65536.0f) / 4.0f);
    math_mtx_rot_z_bams(work + 1, -(look->tilt * 65536.0f) / 3.0f);
    math_mtx_rot_x_bams(work + 2, look->turn * 131072.0f / 4.0f);
    math_mtx_mul_rot(work + 1, work + 1, work);
    math_mtx_mul_rot(work + 2, work + 2, work + 1);
    math_mtx_mul_rot(&joint->chest, work + 2, &joint->chest);
    look->time++;
    if (f->held) return -1;
    if (lift < 0.0f) lift /= 2.0f;
    if (lift < -0.0625f) lift = -0.0625f;
    else if (lift > 0.16666666f) lift = 0.16666666f;
    angle = math_atan2_turns(joints->chest.zx, joints->chest.zz) - 0.25f;
    if (dist < 0.5f) heading = angle;
    else {
        int turn = angle * 65536.0f;
        int off = (to - turn) << 16 >> 16;

        if ((float)off < -10012.4444f) heading = ((float)turn + -10012.4444f) / 65536.0f;
        else if ((float)off > 10012.4444f) heading = ((float)turn + 10012.4444f) / 65536.0f;
    }
    lift += look->lift / 65536.0f;
    if (look->time == 1)
        math_mtx_rot_yzx_inverse(&look->head, 0.25f, lift, 0.25f - heading);
    math_mtx_lerp_rot_by_front(&joint->neck, &joints->neck, &look->head, 0.15f);
    return 1;
}
