/* @unit 8c043400-8c0447e0 -round=zero -speed */
#define fsca(a, s, c) _builtin_fsca(a, s, c)
#define ftrv(s, d) _builtin_ftrv(s, d)
#define ld_ext(m) _builtin_ld_ext(m)
#define sqrtf(x) _builtin_sqrtf(x)
typedef struct {
    float xx, xy, xz, w0, yx, yy, yz, w1, zx, zy, zz, w2, x, y, z, w;
} Matrix;
typedef struct { float x, y, z, w; } Vec4;
/* What the pose code shares */
typedef struct {
    float small, large, unk_08;
    float turn;                         /* 0x0C */
    int heading;                        /* 0x10 */
    int looking;                        /* 0x14 */
    signed char *hands;                 /* 0x18 */
    Matrix *root;                       /* 0x1C */
    Vec4 *goals;                        /* 0x20 */
    Vec4 goal;                          /* 0x24 */
} Rig;
typedef struct {
    char pad_0000[0x7904];
    float heading;                      /* 0x7904 */
    char pad_7908[0xDD4];
} Fighter;
extern Rig g_pose_rig;
extern Fighter g_fighters[2];
extern signed char g_pose_link_parents[], k_limb_middle_joints[], g_pose_joint_parents_limb_goals[], g_pose_joint_parents[];
extern void math_mtx_rot_zyx_bams(Matrix *, int, int, int);
extern void math_mtx_mul(Matrix *, Matrix *, Matrix *);
extern void math_mtx_rot_y(Matrix *, float);
extern int pose_turn_neck(int, Matrix *, float *, int);
extern void math_mtx_transpose_rot(Matrix *);
extern float math_vec3_normalize(Vec4 *);
extern void math_vec3_cross(Vec4 *, Vec4 *, Vec4 *);
void pose_aim_limb(Matrix *to, Matrix *from, Vec4 *goal, Vec4 *at, float t, float dx, float dy, float dz);
void pose_solve_two_bone_ik(Matrix *to, Matrix *model, Matrix *from, Matrix *m, float a, float b, float x, float y, float z, int mode);

/* x*x + y*y + z*z in one fipr. SHC only emits fipr fv4,fv0, never fv4,fv4. */
#pragma inline_asm(length_sq)
static float length_sq(float x, float y, float z)
{
    FLDI0 FR7
    FIPR FV4,FV4
    FMOV FR7,FR0
}

/* Unpacks a pose, then lets the hands and feet reach for their goals. */
short *pose_unpack_rotations(short *from, Matrix *body, Vec4 *place, int flags, int id)
{
    short kept[6];
    float look[4];
    Vec4 spare;
    Matrix flat, base, turn, part;
    Vec4 v, up, side;
    float s, c;
    Matrix *to = body;
    short *keep;
    Matrix *m, *root;
    Vec4 *p, *goal;
    signed char *list, *links;
    int i, n, active;
    float yaw;
    Matrix *pose;

    keep = kept;
    for (i = 0; i < 20; i++, body++) {
        int a, b, d;
        float x, y, scale;
        switch (i) {
        case 0:
            scale = g_pose_rig.large;
            fsca(g_pose_rig.heading + *from++, &s, &c);
            y = *from++ * scale;
            x = *from++ * scale;
            body[1].x = (s * x) / 1000.0f;
            body[1].z = (c * x) / 1000.0f;
            body[1].y = y / 1000.0f;
            continue;
        case 1:
            g_pose_rig.turn = *from++ / 65536.0f;
            continue;
        case 7:
        case 11:
        case 15:
        case 18:
            a = 0;
            b = 0;
            d = *from++;
            break;
        case 8:
        case 12:
            *keep++ = a = *from++;
            *keep++ = b = *from++;
            *keep++ = d = *from++;
            break;
        case 4:
        default:
            a = *from++;
            b = *from++;
            d = *from++;
            break;
        }
        math_mtx_rot_zyx_bams(body, a, b, d);
        p = &place[i - 2];
        body->x = p->x;
        body->y = p->y;
        body->z = p->z;
    }
    g_pose_rig.looking = pose_turn_neck(id, to, look, flags & 8);
    if (g_pose_rig.looking == 0)
        look[0] = yaw = 0.0f;
    else
        yaw = look[0];
    math_mtx_rot_y(to + 1, yaw);
    goal = g_pose_rig.goals;
    active = 0;
    if (yaw == 0.0f) {
        i = 0;
        do {
            if (goal->w > 0.0f) goto on;
            if (0) active |= 1; /* SHC regalloc barrier */
            i++;
            goal++;
            if (0) active = i; /* SHC regalloc barrier */
        } while (i < 4);
    } else {
    on:
        active = 1;
    }
    if (active) {
        list = g_pose_link_parents;
        links = list;
        list[2] = g_pose_rig.looking > 0 ? -1 : 3;
        while (0) ; /* SHC regalloc barrier */
        m = to + 2;
        while ((n = *links++) != -2) {
            if (n >= 0) math_mtx_mul(m, to + n, m);
            m++;
        }
        math_mtx_rot_y(&turn, yaw + g_fighters[id].heading);
        turn.x = to[1].x;
        turn.y = to[1].y;
        turn.z = to[1].z;
        math_mtx_rot_y(&part, -yaw);
        part.x = part.y = part.z = 0.0f;
        ld_ext(&part);
        m = to + 16;
        v.x = m->x; v.y = m->y; v.z = m->z; v.w = 0.0f;
        ftrv(&v, &v);
        m->x = v.x; m->y = v.y; m->z = v.z;
        m = to + 19;
        v.x = m->x; v.y = m->y; v.z = m->z; v.w = 0.0f;
        ftrv(&v, &v);
        m->x = v.x; m->y = v.y; m->z = v.z;
        m = g_pose_rig.root;
        if (m) {
            m->x = to[1].x;
            m->y = to[1].y;
            m->z = to[1].z;
            m->w0 = m->w1 = m->w2 = 0.0f;
            m->w = 1.0f;
            math_mtx_mul(&base, to, m);
            math_mtx_transpose_rot(&base);
            flat = base;
        } else {
            math_mtx_mul(&base, to, &turn);
            math_mtx_transpose_rot(&base);
            flat = base;
        }
        goal = g_pose_rig.goals;
        list = k_limb_middle_joints;
        for (i = 3; i >= 0; i--, goal++) {
            int left = i <= 1;
            float w = goal->w;
            Matrix *mid = to + *list;
            Matrix *next = mid + 1;
            Matrix *prev = mid - 1;
            float dx, dy, dz, x, y, z;

            x = mid->zx;
            y = mid->zy;
            z = mid->zz;
            if (left) {
                x = -x;
                y = -y;
                z = -z;
            }
            side.x = x;
            side.y = y;
            side.z = z;
            v.x = next->x - prev->x;
            v.y = next->y - prev->y;
            v.z = next->z - prev->z;
            math_vec3_normalize(&v);
            math_vec3_cross(&up, &side, &v);
            part.yx = up.x;
            part.yy = up.y;
            part.yz = up.z;
            if (w > 0.0f) {
                Matrix *k = left == 0 ? &flat : &base;
                g_pose_rig.goal.x = goal->x - k->x;
                g_pose_rig.goal.y = goal->y - k->y;
                g_pose_rig.goal.z = goal->z - k->z;
                g_pose_rig.goal.w = 0.0f;
                ld_ext(k);
                ftrv(&g_pose_rig.goal, &g_pose_rig.goal);
                g_pose_rig.goal.w = w;
                dx = next->x - prev->x;
                dy = next->y - prev->y;
                dz = next->z - prev->z;
                pose_aim_limb(&part, prev, &g_pose_rig.goal, &v, w, dx, dy, dz);
                x = v.x;
                y = v.y;
                z = v.z;
            } else {
                g_pose_rig.goal.x = next->x;
                g_pose_rig.goal.y = next->y;
                g_pose_rig.goal.z = next->z;
                g_pose_rig.goal.w = 0.0f;
                dx = next->x - prev->x;
                dy = next->y - prev->y;
                dz = next->z - prev->z;
                pose_aim_limb(&part, prev, &g_pose_rig.goal, &v, 0.0f, dx, dy, dz);
                x = next->x;
                y = next->y;
                z = next->z;
            }
            if (0) y = z; /* SHC regalloc barrier */
            part.w0 = part.w1 = part.w2 = 0.0f;
            part.x = part.y = part.z = 0.0f;
            part.w = 1.0f;
            pose_solve_two_bone_ik(next, mid, prev, &part, place[*list - 2].w, place[*list - 1].w, x, y, z, left);
            list++;
        }
        pose = to;
        keep = kept;
        {
            int a, b, d;
            m = pose + 8;
            a = *keep++;
            b = *keep++;
            d = *keep++;
            math_mtx_rot_zyx_bams(m, a, b, d);
            p = &place[6];
            m->x = p->x;
            m->y = p->y;
            m->z = p->z;
            a = *keep++;
            b = *keep++;
            d = *keep++;
            m = pose + 12;
            math_mtx_rot_zyx_bams(m, a, b, d);
            p = &place[10];
            m->x = p->x;
            m->y = p->y;
            m->z = p->z;
        }
        p = &place[14];
        part.x = p->x;
        part.y = p->y;
        part.z = p->z;
        part.w = 1.0f;
        ld_ext(pose + 15);
        ftrv((Vec4 *)&part.x, (Vec4 *)&pose[16].x);
        p = &place[17];
        part.x = p->x;
        part.y = p->y;
        part.z = p->z;
        part.w = 1.0f;
        ld_ext(pose + 18);
        ftrv((Vec4 *)&part.x, (Vec4 *)&pose[19].x);
        g_pose_rig.hands = g_pose_joint_parents_limb_goals;
    } else
        g_pose_rig.hands = g_pose_joint_parents;
    return from;
}

/* Turns a matrix so that its x axis points at a goal, blended by t from the direction (dx, dy, dz). */
void pose_aim_limb(Matrix *to, Matrix *from, Vec4 *goal, Vec4 *at, float t, float dx, float dy, float dz)
{
    Vec4 v, w;
    float gx, gy, gz, x, y, z;

    x = (gx = goal->x) - from->x;
    y = (gy = goal->y) - from->y;
    z = (gz = goal->z) - from->z;
    if (t < 1.0f) {
        gx = dx + t * (x - dx);
        gy = dy + t * (y - dy);
        gz = dz + t * (z - dz);
        v.x = gx;
        v.y = gy;
        v.z = gz;
        gx += from->x;
        gy += from->y;
        gz += from->z;
    } else {
        v.x = x;
        v.y = y;
        v.z = z;
    }
    at->x = gx;
    at->y = gy;
    at->z = gz;
    math_vec3_normalize(&v);
    to->xx = v.x;
    to->xy = v.y;
    to->xz = v.z;
    w.x = to->yx;
    w.y = to->yy;
    w.z = to->yz;
    math_vec3_cross(&w, &v, &w);
    math_vec3_normalize(&w);
    to->zx = w.x;
    to->zy = w.y;
    to->zz = w.z;
    math_vec3_cross(&w, &w, &v);
    to->yx = w.x;
    to->yy = w.y;
    to->yz = w.z;
}

/* Bends a two-bone limb of lengths a and b so that its end reaches (x, y, z). */
void pose_solve_two_bone_ik(Matrix *to, Matrix *model, Matrix *from, Matrix *m, float a, float b, float x, float y, float z, int mode)
{
    Vec4 v, w;
    float dd, d, sx, sy, sz, aa, bb;

    d = sqrtf(dd = length_sq(x - from->x, y - from->y, z - from->z));
    if (d > a + b) {
        dd = d = a + b;
        dd *= d;
    } else if (d < a - b) {
        dd = d = a - b;
        dd *= d;
    }
    aa = a * a;
    dd += aa;
    bb = b * b;
    d = (dd - bb) / (d * 2.0f);
    dd = sqrtf(aa - d * d);
    v.x = d;
    v.y = dd;
    v.z = 0.0f;
    v.w = 0.0f;
    ld_ext(m);
    ftrv(&v, &v);
    model->x = v.x + from->x;
    model->y = v.y + from->y;
    model->z = v.z + from->z;
    sx = m->zx;
    sy = m->zy;
    sz = m->zz;
    if (mode) {
        sx = -sx;
        sy = -sy;
        sz = -sz;
    }
    from->zx = w.x = sx;
    from->zy = w.y = sy;
    from->zz = w.z = sz;
    math_vec3_normalize(&v);
    from->xx = v.x;
    from->xy = v.y;
    from->xz = v.z;
    math_vec3_cross(&v, &w, &v);
    from->yx = v.x;
    from->yy = v.y;
    from->yz = v.z;
    from->w0 = from->w1 = from->w2 = 0.0f;
    from->w = 1.0f;
    model->zx = w.x;
    model->zy = w.y;
    model->zz = w.z;
    v.x = x - model->x;
    v.y = y - model->y;
    v.z = z - model->z;
    math_vec3_normalize(&v);
    model->xx = v.x;
    model->xy = v.y;
    model->xz = v.z;
    math_vec3_cross(&v, &w, &v);
    model->yx = v.x;
    model->yy = v.y;
    model->yz = v.z;
    model->w0 = model->w1 = model->w2 = 0.0f;
    model->w = 1.0f;
}
