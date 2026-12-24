/* @unit 8c03f0c0-8c03f700 -round=zero -speed */
/* Turns the neck and head towards a look target. */
#include "game/sc_gameplay_defs.h"
#define fsca(a, s, c) _builtin_fsca(a, s, c)

typedef struct {
    float xx, xy, xz, w0, yx, yy, yz, w1, zx, zy, zz, w2, x, y, z, w;
} Matrix;
typedef struct {
    float x, y, z, w;
} Point;

typedef struct {
    Matrix root, unk_01, waist, chest, neck, unk_05[8], base;
} Joints;

/* How a fighter turns to look at something */
typedef struct {
    short on;
    short most, least; /* 0x02 */
    short lift; /* 0x06 */
    Point at; /* 0x08 */
    int unk_18[2];
    float turn, tilt; /* 0x20 */
    int time; /* 0x28 */
    Matrix head; /* 0x2C */
} Look;

typedef struct {
    char pad_0000[0x1D8];
    Joints *joints; /* 0x01D8 */
    char pad_01DC[0x90];
    Look look; /* 0x026C */
    char pad_02D8[0x4304];
} Model;

typedef struct {
    char pad_0000[0x7908];
    float heading; /* 0x7908 */
    char pad_790C[0x34C];
    int reaction; /* 0x7C58 */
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

void model_set_look_target(int id, int on, float *target)
{
    Model *model = &g_fighter_models[id];
    Look *look = &model->look;

    if (on >= 0)
        look->on = on != 0;
    if (target) {
        look->at.x = target[0];
        look->at.y = target[1];
        look->at.z = target[2];
        look->at.w = 0.0f;
    }
}

void math_mtx_rot_x_bams(Matrix *joint, int angle)
{
    float *cells = (float *)joint;
    float sine, cosine;

    fsca(angle, &sine, &cosine);
    cells[0] = 1.0f;
    cells[4] = 0.0f;
    cells[8] = 0.0f;
    cells[1] = 0.0f;
    cells[5] = cosine;
    cells[9] = -sine;
    cells[2] = 0.0f;
    cells[6] = sine;
    cells[10] = cosine;
    cells[11] = 0.0f;
    cells[7] = 0.0f;
    cells[3] = 0.0f;
    cells[15] = 1.0f;
}

void math_mtx_rot_y_bams(Matrix *joint, int angle)
{
    float *cells = (float *)joint;
    float sine, cosine;

    fsca(angle, &sine, &cosine);
    cells[0] = cosine;
    cells[4] = 0.0f;
    cells[8] = sine;
    cells[1] = 0.0f;
    cells[5] = 1.0f;
    cells[9] = 0.0f;
    cells[2] = -sine;
    cells[6] = 0.0f;
    cells[10] = cosine;
    cells[11] = 0.0f;
    cells[7] = 0.0f;
    cells[3] = 0.0f;
    cells[15] = 1.0f;
}

void math_mtx_rot_z_bams(Matrix *joint, int angle)
{
    float *cells = (float *)joint;
    float sine, cosine;

    fsca(angle, &sine, &cosine);
    cells[0] = cosine;
    cells[4] = -sine;
    cells[8] = 0.0f;
    cells[1] = sine;
    cells[5] = cosine;
    cells[9] = 0.0f;
    cells[2] = 0.0f;
    cells[6] = 0.0f;
    cells[10] = 1.0f;
    cells[11] = 0.0f;
    cells[7] = 0.0f;
    cells[3] = 0.0f;
    cells[15] = 1.0f;
}

/* Limits of the head's turn, in 65536ths of a turn, and how far it follows in a frame. */
#define PITCH_LEAST (-0xc00)
#define PITCH_MOST 0x1000
#define TURN_EASE 0.1f
#define TURN_KEEP 0.9f
#define TILT_EASE 0.3f
#define TILT_KEEP 0.7f

/* The turn is shared between the bones below the head: a quarter of it back, a third of the tilt. */
#define TILT_PARTS 3.0f
#define TURN_PARTS 4.0f
#define HALF_TURNS_TO_ANGLE 131072.0f
#define LIFT_LEAST (-0.0625f)
#define LIFT_MOST 0.16666666f
#define HEADING_MOST 10012.4444f /* 55 degrees */
#define HEAD_EASE 0.15f

/* Turns a fighter's neck and head. */
int pose_turn_neck(int id, Joints *joint, float *out)
{
    Fighter *f = &g_fighters[id];
    Model *model = &g_fighter_models[id];
    Look *look = &model->look;
    Joints *joints = model->joints;
    Matrix unused;
    Point to_target;
    float whole, dist, lift, heading, angle;
    int to, yaw, pitch, now, own;
    Matrix *work;

    if (!look->on)
        return look->turn = look->tilt = 0.0f;
    to_target.x = look->at.x - joints->neck.x;
    to_target.y = look->at.y - joints->neck.y;
    to_target.z = look->at.z - joints->neck.z;
    dist = _builtin_sqrtf(to_target.x * to_target.x + to_target.z * to_target.z);
    lift = math_atan2_turns(to_target.y, dist);
    heading = math_atan2_turns(to_target.x, to_target.z);
    whole = modff(math_atan2_turns(joint->base.zx, joint->base.zz) + look->turn - SC_QUARTER_TURN,
                  &whole);
    own = f->heading * SC_ANGLE_UNITS;
    now = whole * 65536.0f;
    to = heading * SC_ANGLE_UNITS;
    pitch = lift * SC_ANGLE_UNITS / 2.0f;
    yaw = (now + ((to - now - own) << 16 >> 16)) >> 1;
    if (yaw < look->least)
        yaw = look->least;
    else if (yaw > look->most)
        yaw = look->most;
    if (pitch < PITCH_LEAST)
        pitch = PITCH_LEAST;
    else if (pitch > PITCH_MOST)
        pitch = PITCH_MOST;
    if (!look->time) {
        look->turn = yaw / SC_ANGLE_UNITS * TURN_EASE + look->turn * TURN_KEEP;
        look->tilt = pitch / SC_ANGLE_UNITS * TILT_EASE + look->tilt * TILT_KEEP;
    }
    out[0] = look->turn * 0.5f;
    out[1] = look->tilt * 2.0f / TILT_PARTS;
    work = g_render_scratch_matrices;
    math_mtx_rot_y_bams(work, -(look->turn * SC_ANGLE_UNITS) / TURN_PARTS);
    math_mtx_rot_x_bams(work + 1, -(look->tilt * SC_ANGLE_UNITS) / TILT_PARTS);
    math_mtx_rot_y_bams(work + 2, look->turn * HALF_TURNS_TO_ANGLE / TURN_PARTS);
    math_mtx_mul_rot(work + 1, work + 1, work);
    math_mtx_mul_rot(work + 2, work + 2, work + 1);
    math_mtx_mul_rot(&joint->waist, work + 2, &joint->waist);
    math_mtx_rot_x_bams(work, -(look->turn * SC_ANGLE_UNITS) / TURN_PARTS);
    math_mtx_rot_z_bams(work + 1, -(look->tilt * SC_ANGLE_UNITS) / TILT_PARTS);
    math_mtx_rot_x_bams(work + 2, look->turn * HALF_TURNS_TO_ANGLE / TURN_PARTS);
    math_mtx_mul_rot(work + 1, work + 1, work);
    math_mtx_mul_rot(work + 2, work + 2, work + 1);
    math_mtx_mul_rot(&joint->chest, work + 2, &joint->chest);
    look->time++;
    if (f->reaction)
        return -1;
    if (lift < 0.0f)
        lift /= 2.0f;
    if (lift < LIFT_LEAST)
        lift = LIFT_LEAST;
    else if (lift > LIFT_MOST)
        lift = LIFT_MOST;
    angle = math_atan2_turns(joints->chest.zx, joints->chest.zz) - SC_QUARTER_TURN;
    if (dist < 0.5f)
        heading = angle;
    else {
        int turn = angle * SC_ANGLE_UNITS;
        int off = (to - turn) << 16 >> 16;

        if ((float)off < -HEADING_MOST)
            heading = ((float)turn + -HEADING_MOST) / SC_ANGLE_UNITS;
        else if ((float)off > HEADING_MOST)
            heading = ((float)turn + HEADING_MOST) / SC_ANGLE_UNITS;
    }
    lift += look->lift / SC_ANGLE_UNITS;
    if (look->time == 1)
        math_mtx_rot_yzx_inverse(&look->head, 0.25f, lift, 0.25f - heading);
    math_mtx_lerp_rot_by_front(&joint->neck, &joints->neck, &look->head, HEAD_EASE);
    return 1;
}
