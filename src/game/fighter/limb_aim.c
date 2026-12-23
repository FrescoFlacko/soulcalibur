/* @unit 8c0447e0-8c0454c0 -round=zero -speed */
#define fsca(a, s, c) _builtin_fsca(a, s, c)
#define ftrv(s, d) _builtin_ftrv(s, d)
#define ld_ext(m) _builtin_ld_ext(m)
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
extern signed char k_pose_packed_joint_order[], k_limb_root_joints[], g_limb_goal_link_parents[], g_pose_joint_parents_limb_goals[];
extern float g_limb_aim_pole[], g_limb_aim_weight;
extern void math_vec3_to_angles(Vec4 *, float, float, float);
extern void math_mtx_rot_zyx_bams(Matrix *, int, int, int);
extern void pose_aim_limb(Matrix *, Matrix *, float *, Vec4 *, float, float, float, float);
extern void pose_solve_two_bone_ik(Matrix *, Matrix *, Matrix *, Matrix *, float, float, float, float, float, int);
extern void math_mtx_mul(Matrix *, Matrix *, Matrix *);
extern void math_mtx_set_scale(Matrix *, float);
extern void math_mtx_rot_y(Matrix *, float);
extern void math_mtx_rot_zyx(Matrix *, float, float, float);
extern int pose_turn_neck(int, Matrix *, float *, int);
extern void math_mtx_transpose_rot(Matrix *);
void pose_solve_limb(Matrix *to, Matrix *model, Matrix *from, int roll, float a, float b, int mode)
{
    Vec4 angle, spare;
    Matrix m;
    Vec4 at;
    float dx, dy, dz;
    float x, y, z;

    dx = (x = to->x) - from->x;
    dy = (y = to->y) - from->y;
    dz = (z = to->z) - from->z;
    math_vec3_to_angles(&angle, dx, dy, dz);
    math_mtx_rot_zyx_bams(&m, roll, angle.y * 65536.0f, angle.z * 65536.0f);
    m.x = m.y = m.z = 0.0f;
    if (g_limb_aim_weight > 0.0f) {
        pose_aim_limb(&m, from, g_limb_aim_pole, &at, g_limb_aim_weight, dx, dy, dz);
        x = at.x;
        if (0) b = a; /* SHC regalloc barrier */
        y = at.y;
        if (0) a = b; /* SHC regalloc barrier */
        z = at.z;
    }
    pose_solve_two_bone_ik(to, model, from, &m, a, b, x, y, z, mode);
}

/* Unpacks a pose whose hands and feet are placed by goals. */
short *pose_unpack_limb_goals(short *from, Matrix *body, Vec4 *place, int flags, int id)
{
    Vec4 *p;
    Matrix flat, base, turn;
    float look[4];
    Matrix part;
    Vec4 v;
    Rig *rig;
    signed char *links;
    Matrix *to;
    Vec4 *goal;
    signed char *list;
    Matrix *m;
    Matrix *root;
    int i, n, turned;
    float yaw;

    if (0) body++; /* SHC regalloc barrier */
    to = body;
    rig = &g_pose_rig;
    if (0) { place++; place++; } /* SHC regalloc barrier */
    goal = rig->goals;
    for (i = 0; i <= 11; i++) {
        float large, scale, x, y, z;
        int a, b;
        float s, c;

        m = to + 1;
        if (0) { large = (float)i; goto size; } /* SHC regalloc barrier */
        large = rig->large;
        switch (i) {
        case 0:
            fsca(rig->heading + *from++, &s, &c);
        size:
            scale = large / 1000.0f;
            if (0) scale++; /* SHC regalloc barrier */
            if (0) scale++;
            to[1].y = *from++ * scale;
            x = *from++ * scale;
            m->x = x * s;
            m->z = x * c;
            continue;
        case 1:
            rig->turn = *from++ / 65536.0f;
            continue;
        case 8:
        case 9:
            scale = rig->small;
            goto put;
        case 10:
        case 11:
            scale = large;
        put:
            x = *from++ / 16.0f / 1000.0f;
            if (0) x++; /* SHC regalloc barrier */
            y = *from++ / 16.0f / 1000.0f;
            z = *from++ / 16.0f / 1000.0f;
            m = to + k_pose_packed_joint_order[i];
            m->x = scale * x;
            m->y = scale * y;
            m->z = scale * z;
            break;
        case 4:
        default:
            n = k_pose_packed_joint_order[i];
            m = to + n;
            m->x = (p = &place[n - 2])->x; m->y = p->y; m->z = p->z;
            break;
        }
        a = *from++;
        b = *from++;
        math_mtx_rot_zyx_bams(m, a, b, *from++);
        if (0) math_mtx_rot_y(m, yaw); /* SHC regalloc barrier */
    }
    list = k_limb_root_joints;
    while ((n = *list++) >= 0) {
        math_mtx_set_scale(m = to + n, 1.0f);
        m->x = (p = &place[n - 2])->x;
        m->y = p->y;
        m->z = p->z;
    }
    rig->looking = pose_turn_neck(id, to, look, flags & 8);
    if (rig->looking == 0)
        look[0] = yaw = look[1] = 0.0f;
    else
        yaw = look[0];
    math_mtx_rot_y(to + 1, yaw);
    if (0) m++; /* SHC regalloc barrier */
    math_mtx_rot_y(&turn, yaw + g_fighters[id].heading);
    turn.x = to[1].x;
    turn.y = to[1].y;
    turn.z = to[1].z;
    links = g_limb_goal_link_parents;
    list = links;
    if ((turned = rig->looking) > 0) links[4] = -1;
    m = to;
    while ((n = *list++) != -2) {
        if (n >= 0) math_mtx_mul(m, to + n, m);
        m++;
        if (0) { m++; m++; m++; } /* SHC regalloc barrier */
    }
    if (turned) g_limb_goal_link_parents[4] = 3;
    math_mtx_rot_y(&part, -look[0]);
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
    math_mtx_rot_zyx(&part, -look[1], look[0], 0.0f);
    part.x = part.y = part.z = 0.0f;
    ld_ext(&part);
    m = to + 8;
    v.x = m->x; v.y = m->y; v.z = m->z; v.w = 0.0f;
    ftrv(&v, &v);
    m->x = v.x; m->y = v.y; m->z = v.z;
    m = to + 12;
    if (0) m++; /* SHC regalloc barrier */
    if (0) m++;
    v.x = m->x; v.y = m->y; v.z = m->z; v.w = 0.0f;
    ftrv(&v, &v);
    m->x = v.x; m->y = v.y; m->z = v.z;
    if (0) place++; /* SHC regalloc barrier */
    root = rig->root;
    if (root) {
        root->x = to[1].x;
        root->y = to[1].y;
        root->z = to[1].z;
        root->w0 = root->w1 = root->w2 = 0.0f;
        root->w = 1.0f;
        math_mtx_mul(&base, to, root);
        math_mtx_transpose_rot(&base);
        flat = base;
    } else {
        math_mtx_mul(&base, to, &turn);
        math_mtx_transpose_rot(&base);
        flat = base;
    }
    for (i = 12; i <= 15; i++, goal++) {
        int side;
        Matrix *k;

        side = i > 13;
        m = to + (n = k_pose_packed_joint_order[i]);
        if (goal->w != 0.0f) {
            k = side == 0 ? &flat : &base;
            rig->goal.x = goal->x - k->x;
            rig->goal.y = goal->y - k->y;
            rig->goal.z = goal->z - k->z;
            rig->goal.w = 0.0f;
            ld_ext(k);
            ftrv(&rig->goal, &rig->goal);
            rig->goal.w = goal->w;
        } else {
            rig->goal.w = 0.0f;
        }
        pose_solve_limb(m + 1, m, m - 1, *from++, (place + (n - 2))->w, (place + (n - 2))[1].w, side);
        m[1].x = (place + (n - 2))[1].x;
        m[1].y = (place + (n - 2))[1].y;
        m[1].z = (place + (n - 2))[1].z;
    }
    ld_ext(to + 15);
    ftrv((Vec4 *)&to[16].x, (Vec4 *)&to[16].x);
    ld_ext(to + 18);
    ftrv((Vec4 *)&to[19].x, (Vec4 *)&to[19].x);
    rig->hands = g_pose_joint_parents_limb_goals;
    return from;
}
