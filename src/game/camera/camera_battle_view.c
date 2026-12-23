/* @unit 8c0c66e0-8c0c7960 -round=zero -speed */
#include "game/opening_scene.h"
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define LIMIT(t, k) ((t) > 0.0f ? ((t) > (k) ? (k) : (t)) : (-(k) > (t) ? -(k) : (t)))
#define FAT(p, o) (*(float *)((char *)(p) + (o)))
#define IAT(p, o) (*(int *)((char *)(p) + (o)))
#define IS_NAN(f) (*(int *)&(f) == 0x7FBFFFFF)
extern Fighter g_fighter_2p;
extern int g_system_paused, g_fighter_heights_overlap, g_round_winner_side;
extern float g_camera_battle_zoom, g_camera_battle_lift, g_camera_battle_height;
extern float g_camera_orbit_blend, g_camera_turn_speed_limit;
extern int g_camera_orbit_active;
extern int camera_get_fighter_line_side(void);
extern int rand(void);
extern float math_atan2_turns(float y, float x);
extern float math_fraction(float x);
extern float atan2f(float y, float x);
extern float math_wrap_half_turn(float x);
typedef struct {
    unsigned short held;
    unsigned short pressed;
    char pad_04[8];
    signed char stick_x, stick_y;
} Pad;
extern Pad *g_match[];
extern float g_camera_free_look_turn;
typedef struct {
    char pad_000[0x74];
    int unk_074;
    char pad_078[0x118 - 0x78];
    int paused;
} SystemState;
extern SystemState g_system;
extern int g_system_freeze_frames, g_system_active_fighters;
extern unsigned int g_text_color;
extern int abs(int x);
extern int math_sign_int(int x);
extern void camera_update_round_intro(void);
extern void camera_update_demo_track(void);
extern void camera_update_throw_shot(void);
extern void camera_update_pose_shot(void);
extern void camera_update_continue_view(float t);
extern void camera_update_join_view(void);
extern void camera_apply_smoothed(float x, float y);
extern void camera_apply_direct(void);
void camera_read_orbit_input(void);
void camera_follow_fighter(Fighter *p, float t);
void camera_update_fighter_eye_view(Fighter *p, float t);
void camera_follow_both_fighters(void);
void camera_update_free_look(void);
void camera_update_battle_view(int n, int mode);
void camera_update(void)
{
    CameraState *cs; Fighter *p;
    register int n;
    register int i;
    register float one;
    int k; float t;
    g_text_color = 0xFFE8E8E8;
    if (g_system_freeze_frames)
        return;
    cs = &g_camera_state;
    cs->mode_time++;
    if ((one = 1.0f, cs->mode != cs->last_mode) && cs->last_mode != 18 && cs->mode != 18) {
        int *w = (int *)&cs->unk_08;
        for (i = 0; i < 16; i++)
            *w++ = 0;
        cs->mode_time = 0;
        cs->shake_offset_z = 0.0f;
        cs->shake_offset_y = 0.0f;
        cs->shake_offset_x = 0.0f;
        cs->yaw_speed = 0.0f;
        cs->pitch_speed = 0.0f;
        cs->min_pitch = -0.25f;
        cs->max_pitch = 0.25f;
        cs->min_distance = 0.0f;
        cs->max_distance = 20.0f;
        cs->distance_speed = 0.0f;
        if (cs->last_mode != 18) {
            cs->roll_offset = 0.0f;
            cs->yaw_offset = 0.0f;
            cs->pitch_offset = 0.0f;
            cs->position_ease_rate = 0.0f;
            cs->angle_ease_rate = 0.0f;
            cs->distance_offset = 0.0f;
            cs->target_offset_z = 0.0f;
            cs->target_offset_y = 0.0f;
            cs->target_offset_x = 0.0f;
        }
        g_camera_orbit_blend = one;
        cs->unk_F8 = 0;
    }
    cs->last_mode = cs->mode;
    t = g_camera_orbit_blend;
    switch (cs->mode) {
    case 0:
        camera_update_round_intro();
        break;
    case 2:
        camera_update_battle_view(0, 0);
        break;
    case 3:
        break;
    case 18:
        camera_update_throw_shot();
        break;
    case 22:
        cs->max_distance = 1024.767f;
        break;
    case 14:
        camera_update_join_view();
        break;
    case 5:
        camera_follow_both_fighters();
        break;
    case 6:
        camera_follow_fighter(&g_fighters[0], t);
        break;
    case 7:
        camera_follow_fighter(&g_fighters[1], t);
        break;
    case 20:
        camera_update_demo_track();
        break;
    case 10:
        camera_update_pose_shot();
        break;
    case 16:
    case 17:
        camera_update_free_look();
        break;
    case 8:
        t = one; p = &g_fighters[0];
        goto follow;
    case 9:
        t = one; p = &g_fighters[1];
        if (0) cs->mode = n; /* SHC regalloc barrier */
        follow:
        camera_update_fighter_eye_view(p, t);
        return;
    case 11:
        camera_update_continue_view(0.0f);
        break;
    case 24:
        break;
    }
    n = cs->mode;
    if (0) camera_apply_direct(); /* SHC regalloc barrier */
    if (n != 24) {
        if (n != 5 && n != 16) {
            if (fabs(cs->angle_ease_rate) > 0.0001f || fabs(g_camera_state.position_ease_rate) > 0.0001f) {
                camera_apply_smoothed(cs->angle_ease_rate, cs->position_ease_rate);
            } else {
                cs->ease_rate = MIN(one, cs->ease_rate);
                cs->ease_rate = MAX(0.0f, cs->ease_rate);
                camera_apply_smoothed(cs->ease_rate, cs->ease_rate);
            }
        } else {
            camera_apply_direct();
        }
    }
    cs->input_locked = 1;
    end:;
}
void camera_clear_orbit_input(void)
{
    g_camera_state.yaw_speed = 0.0f;
    g_camera_state.pitch_speed = 0.0f;
    g_camera_state.distance_speed = 0.0f;
}
void camera_read_orbit_input(void)
{
    CameraState *cs;
    SystemState *g;
    Pad *pad;
    int buttons, used, wide, up, down;
    signed char x, y;
    int a, b, k;
    float v, step, hi, lo;
    g = &g_system;
    wide = 0;
    used = 0;
    cs = &g_camera_state;
    k = cs->input_locked;
    if (k == 0) {
        pad = g_match[cs->input_side];
        up = 0x200;
        down = 0x100;
    } else {
        if (g->paused != 1)
            return;
        cs->yaw_speed = 0.0f;
        cs->pitch_speed = 0.0f;
        cs->distance_speed = 0.0f;
        return;
    }
    x = pad->stick_x;
    y = pad->stick_y;
    buttons = pad->held;
    k = g->unk_074;
    if (k & 0x4000)
        wide = 1;
    if (abs(x) > 3 || abs(y) > 3)
        wide = 1;
    if (buttons & 4) {
        cs->distance_speed = (float)y / 4096.0f;
        if (cs->distance_speed > 1.024f)
            cs->distance_speed = 1.024f;
        if (-1.024f > cs->distance_speed)
            cs->distance_speed = -1.024f;
        used = 1;
    } else if (buttons & 0x300) {
        step = 0.02f;
        if (buttons & up) {
            cs->distance_speed = MIN(0.0f, cs->distance_speed) - step;
            if (0) cs->distance_speed = -5.0f; /* SHC regalloc barrier */
            cs->distance_speed = MAX(-5.0f, cs->distance_speed);
        }
        if (buttons & down) {
            cs->distance_speed = MAX(0.0f, cs->distance_speed) + step;
            cs->distance_speed = MIN(5.0f, cs->distance_speed);
        }
    } else {
        cs->distance_speed = cs->distance_speed * 0.25f;
    }
    if (used)
        return;
    if (!wide) {
        hi = 0.005f;
        lo = -0.005f;
        step = 0.001f;
        if (0) step = lo; /* SHC regalloc barrier */
        if (0) hi = step; /* SHC regalloc barrier */
        if (buttons & 0xC00) {
            if (buttons & 0x400) {
                cs->yaw_speed = MAX(0.0f, cs->yaw_speed);
                cs->yaw_speed += step;
                cs->yaw_speed = MIN(hi, cs->yaw_speed);
            }
            if (buttons & 0x800) {
                cs->yaw_speed = MIN(0.0f, cs->yaw_speed);
                cs->yaw_speed -= step;
                cs->yaw_speed = MAX(lo, cs->yaw_speed);
            }
        } else {
            cs->yaw_speed = 0.0f;
        }
        if (buttons & 0x3000) {
            if (buttons & 0x1000) {
                cs->pitch_speed = MAX(0.0f, cs->pitch_speed) + step;
                if (0) step++; /* SHC regalloc barrier */
                cs->pitch_speed = MIN(hi, cs->pitch_speed);
            }
            if (buttons & 0x2000) {
                cs->pitch_speed = MIN(0.0f, cs->pitch_speed) - step;
                if (0) cs->pitch_speed *= lo; /* SHC regalloc barrier */
                cs->pitch_speed = MAX(lo, cs->pitch_speed);
            }
        } else {
            cs->pitch_speed = 0.0f;
        }
    } else {
        down = math_sign_int(x);
        up = math_sign_int(y);
        a = x * x * down;
        b = y * y * up;
        if (0) a++; /* SHC regalloc barrier */
        cs->pitch_speed = (float)b / 2000000.0f;
        cs->yaw_speed = (float)a / 2000000.0f;
    }
}
void camera_follow_fighter(Fighter *p, float t)
{
    CameraState *cs = &g_camera_state;
    Mtx *m, *o;
    float d;
    cs->stay_above_floor = 1;
    if (cs->mode_time == 0) {
        cs->min_distance = 1.2f;
        cs->max_distance = 25.0f;
    }
    d = (cs->max_distance - cs->distance) * 0.3f / (cs->max_distance - cs->min_distance);
    m = (Mtx *)(p->root_matrix + 0x40);
    o = (Mtx *)(p->opponent->root_matrix + 0x40);
    t = 1.0f - t;
    cs->target_x = m->m30;
    cs->target_x += (o->m30 - cs->target_x) * t;
    cs->target_y = m->m31 + d;
    cs->target_y += (o->m31 + d - cs->target_y) * t;
    cs->target_z = m->m32;
    cs->target_z += (o->m32 - cs->target_z) * t;
    cs->target_y = MAX(cs->target_y, 0.0f);
    camera_read_orbit_input();
}
void camera_follow_fighter_snap(Fighter *p, float t)
{
    CameraState *cs = &g_camera_state;
    Mtx *m, *o;
    float d;
    cs->stay_above_floor = 1;
    cs->ease_rate = 1.0f;
    if (cs->mode_time == 0) {
        cs->min_distance = 1.2f;
        cs->max_distance = 25.0f;
    }
    d = (cs->max_distance - cs->distance) * 0.3f / (cs->max_distance - cs->min_distance);
    m = (Mtx *)(p->root_matrix + 0x40);
    o = (Mtx *)(p->opponent->root_matrix + 0x40);
    t = 1.0f - t;
    cs->target_x = m->m30;
    cs->target_x += (o->m30 - cs->target_x) * t;
    cs->target_y = m->m31 + d;
    cs->target_y += (o->m31 + d - cs->target_y) * t;
    cs->target_z = m->m32;
    cs->target_z += (o->m32 - cs->target_z) * t;
    cs->target_y = MAX(cs->target_y, 0.0f);
    camera_read_orbit_input();
}
void camera_update_fighter_eye_view(Fighter *p, float t)
{
    register float dz;
    float c2;
    float d;
    CameraState *c;
    register float dy;
    register float dx;
    float s1, c1, s2;
    float b, a;
    c = &g_camera_state;
    c->eye_x = ((Mtx *)(p->last_pose_matrices + 0x100))->m30;
    c->eye_y = ((Mtx *)(0x100 + p->last_pose_matrices))->m31;
    c->eye_z = ((Mtx *)(p->last_pose_matrices + 0x100))->m32;
    c->target_x = p->look_x;
    c->target_y = p->look_y;
    c->target_z = p->look_z;
    dx = c->target_x - c->eye_x;
    dy = c->target_y - c->eye_y;
    dz = c->target_z - c->eye_z;
    c->view_yaw = -(math_atan2_turns(dz, dx) * 0.15915494f) + -0.25f;
    c->view_pitch = math_atan2_turns(dy, sqrt(dx * dx + dz * dz)) * 0.15915494f;
    a = c->view_pitch;
    b = c->view_yaw;
    d = sqrt(dx * dx + dy * dy + dz * dz);
    fsca((int)(a * 65536.0f), &s2, &c2);
    fsca((int)(65536.0f * b), &s1, &c1);
    if (0) debug_print_stub(0, 1); /* SHC regalloc barrier */
    if (0) *(int *)c = 0; /* SHC regalloc barrier */
    if (0) debug_print_stub(0, 1); /* SHC regalloc barrier */
}
void camera_follow_both_fighters(void)
{
    CameraState *cs = &g_camera_state;
    Mtx *m, *o;
    float v;
    if (cs->mode_time == 0) {
        cs->min_distance = 1.2f;
        cs->max_distance = 250.0f;
        cs->ease_rate = 1.0f;
        cs->smooth_yaw = 0.0f;
        cs->yaw = 0.0f;
    }
    if (g_system_active_fighters >= 2) {
        m = (Mtx *)(g_fighters[0].root_matrix + 0x40);
        o = (Mtx *)(g_fighters[1].root_matrix + 0x40);
        cs->target_x = (m->m30 + o->m30) / 2.0f;
        cs->target_y = MAX(0.0f, (m->m31 + o->m31) / 2.0f);
        cs->target_z = (m->m32 + o->m32) / 2.0f;
    }
    camera_read_orbit_input();
}
void camera_update_free_look(void)
{
    float c1, s1, c2, s2;
    CameraState *c = &g_camera_state;
    Pad *pad;
    int buttons;
    fsca((int)(c->view_yaw * 65536.0f), &s1, &c1);
    fsca((int)((c->view_yaw + -0.5f) * 65536.0f), &s2, &c2);
    pad = g_match[c->input_side];
    buttons = pad->pressed;
    if (c->mode_time == 0) {
        c->min_distance = 0.2f;
        c->max_distance = 250.0f;
        c->ease_rate = 0.25f;
        c->smooth_yaw = 0.0f;
        c->yaw = 0.0f;
        g_camera_free_look_turn = 0.0f;
    }
}

void camera_smooth_fighter_anchor(Fighter *p)
{
    float x, z, y;
    int bad = 0; int dbg = 0;
    while (bad) ;
    x = ((Mtx *)p->root_matrix)->m30;
    y = ((Mtx *)p->root_matrix)->m31;
    z = ((Mtx *)p->root_matrix)->m32;
    if (IS_NAN(x))
        bad = 1;
    if (IS_NAN(y))
        bad = 1;
    if (IS_NAN(z))
        bad = 1;
    if (!bad) {
        p->camera_anchor_x += (x - p->camera_anchor_x) * p->camera_follow_rate;
        p->camera_anchor_z += (z - p->camera_anchor_z) * p->camera_follow_rate;
        p->camera_anchor_y += ((1.2f > y ? 1.2f : y) - p->camera_anchor_y) * 0.9375f;
    }
}
void camera_snap_fighter_anchor(Fighter *p)
{
    Mtx *m = (Mtx *)p->root_matrix;
    float x, y, z;
    x = m->m30;
    y = 1.2f > m->m31 ? 1.2f : m->m31;
    z = m->m32;
    p->camera_anchor_x = x;
    p->camera_anchor_y = y;
    p->camera_anchor_z = z;
    FAT(p, 0x8038) = FAT(p, 0x5B24);
    FAT(p, 0x8040) = FAT(p, 0x5B2C);
    FAT(p, 0x803C) = FAT(p, 0x5B28);
    p->smooth_edge_distance = FAT(p, 0x280);
}
void camera_update_battle_view(int n, int mode)
{
    float te, base, ang;
    float one, half, zero, rate, mone;
    CameraState *cs;
    Fighter *p, *q;
    float ax, az, bx, bz, dx, dz, mx, mz, dist, h, lim, s, a;
    float kr, v, tb, kb, ve, tf, kg, tg, kh, dg, dh, kk, tk, di, dj, kj, dl, dm, kl, tl;
    one = 1.0f;
    zero = 0.0f;
    if (0) one = zero; /* SHC regalloc barrier */
    if (0) one = zero; /* SHC regalloc barrier */
    if (mode)
        base = one;
    else
        base = zero;
    if (0) one = zero; /* SHC regalloc barrier */
    if ((cs = &g_camera_state, n)) {
        g_camera_battle_height = zero;
        cs->ease_rate = one;
        cs->last_mode = cs->mode;
    } else if (cs->mode_time == 0) {
        g_camera_battle_height = zero;
        cs->ease_rate = zero;
        g_camera_battle_zoom = zero;
        g_camera_battle_lift = zero;
    }
    if (g_system_paused == 0) ; else return;
    if (n == -1 || camera_get_fighter_line_side()) {
        p = &g_fighter_2p;
        q = g_fighters;
        if (0) g_camera_battle_height = zero; /* SHC regalloc barrier */
    } else {
        p = g_fighters;
        q = &g_fighters[1];
        if (0) g_camera_battle_height += dist; /* SHC regalloc barrier */
    }
    if (n == 0) {
        camera_smooth_fighter_anchor(p);
        camera_smooth_fighter_anchor(q);
    } else {
        camera_snap_fighter_anchor(p);
        camera_snap_fighter_anchor(q);
    }
    ax = p->camera_anchor_x;
    az = p->camera_anchor_z;
    bx = q->camera_anchor_x;
    bz = q->camera_anchor_z;
    dx = bx; dx -= ax;
    dz = bz - az;
    mx = dx / 2.0f + ax;
    if (0) mx = dz; /* SHC regalloc barrier */
    mz = dz / 2.0f + az;
    rate = 0.375f;
    if (n) {
        cs->target_x = mx;
        cs->target_z = mz;
    } else {
        if (0) kr = dx; else kr = rate; /* SHC regalloc barrier */
        cs->target_x += (mx - cs->target_x) * rate;
        cs->target_z += (mz - cs->target_z) * kr;
    }
    dist = sqrt(dx * dx + dz * dz);
    h = 5.0f * base + dist * 1.21875f;
    if (0) h = 4.096f; /* SHC regalloc barrier */
    v = MIN(p->smooth_edge_distance, q->smooth_edge_distance) / 2.0f / 4.096f;
    v += MAX(0.0f, dist * 0.75f / 4.096f);
    if (0) dist = 4.096f; /* SHC regalloc barrier */
    v = MAX(0.0f, one - v); if (0) v++; /* SHC regalloc barrier */
    if (n == 0) {
        v -= g_camera_battle_zoom;
        tb = v * 0.0078125f;
        if (tb > 0.0f) {
            if (0) tb = v; /* SHC regalloc barrier */
            kb = 0.00390625f;
            v = tb > kb ? kb : tb;
        } else {
            kb = -0.00390625f;
            v = kb > tb ? kb : tb;
        }
        if (0) v = tb; /* SHC regalloc barrier */
        g_camera_battle_zoom += v;
    } else {
        g_camera_battle_zoom = v;
    }
    h += g_camera_battle_zoom * 2.0f;
    ve = MAX(fabs(p->camera_anchor_y - q->camera_anchor_y) + -0.3f, 0.0f) * 1.125f;
    te = ve - g_camera_battle_height;
    if (n == 0) {
        if (0.0f > te)
            g_camera_battle_height += te * 0.046875f;
        else
            g_camera_battle_height += te * rate;
    } else {
        g_camera_battle_height = ve;
    }
    tf = MAX(0.0f, MIN(p->camera_anchor_y, q->camera_anchor_y) + -2.0f);
    if (n == 0)
        g_camera_battle_lift += (tf - g_camera_battle_lift) * 0.25f;
    else
        g_camera_battle_lift = tf;
    cs->target_y = g_camera_battle_height / 2.0f + g_camera_battle_lift + base + 1.1f;
    kg = 3.6f;
    kg = kg > h ? kg : h;
    if (0) kg = tg; /* SHC regalloc barrier */
    tg = 28.0f;
    tg = kg > tg ? tg : kg;
    dg = tg - cs->distance;
    if (n) {
        cs->distance = g_camera_battle_height / 8.0f + tg;
    } else {
        kh = fabs(dg) > 0.06f ? 0.0f > dg ? 0.0625f : 0.075f : zero;
        dh = g_camera_battle_height / 8.0f + dg * kh;
        if (dh > 0.0f) {
            kk = 0.2f;
            if (0) tk = dh; else tk = dh > kk ? kk : dh; /* SHC regalloc barrier */
        } else {
            kk = -0.2f;
            if (kk > dh) tk = kk; else tk = dh;
            if (0) one = g_camera_battle_height; /* SHC regalloc barrier */
        }
        cs->distance += tk;
    }
    if (0) *(int *)p = n; /* SHC regalloc barrier */
    if (0) *(int *)q = n; /* SHC regalloc barrier */
    if (0) n++; /* SHC regalloc barrier */
    lim = g_fighter_heights_overlap ? 0.6f : one;
    if (p->ringout_phase <= 1 && q->ringout_phase <= 1 && (dist > lim || n)) {
        if (dx == 0.0f && dz == 0.0f)
            ang = zero;
        else
            ang = math_fraction(atan2f(dx, dz) * 0.15915494f + -0.25f);
        cs->yaw = math_fraction(cs->yaw);
        half = -0.5f; if (0) half++; /* SHC regalloc barrier */
        di = math_fraction(ang + half);
        mone = -1.0f;
        di -= cs->yaw;
        if (di >= 0.5f)
            di += mone;
        else if (di <= half)
            di += one;
        dj = math_wrap_half_turn(di);
        if (n) {
            cs->yaw += dj;
        } else {
            s = 0.0f > dj ? mone : one;
            dj = fabs(dj);
            if (0) s = dj; /* SHC regalloc barrier */
            kj = 0.05f; dl = MAX(dj - kj, 0.0f);
            dl = dl * dl / 0.25f;
            if (g_camera_turn_speed_limit < 0.0138888885f)
                g_camera_turn_speed_limit += 0.0055555553f;
            dl = g_camera_turn_speed_limit > dl ? dl : g_camera_turn_speed_limit;
            cs->yaw += s * dl;
        }
    }
    a = -((cs->distance + -3.6f) * 0.0546875f) / 24.4f;
    if (0) a = dl; /* SHC regalloc barrier */
    a = a < -0.0222222f ? -0.0222222f : a;
    a += g_camera_battle_height / 65.536f;
    a -= g_camera_battle_zoom * 0.0703125f;
    if (n == 0) {
        dm = a - math_wrap_half_turn(cs->pitch);
        if (dm > 0.0f) {
            tl = dm > 0.0055555553f ? 0.0055555553f : dm;
        } else {
            kl = -0.0055555553f;
            tl = kl > dm ? kl : dm;
        }
        cs->pitch += tl;
    } else {
        cs->pitch = a;
    }
    cs->ease_rate += 0.015625f;
}

void camera_setup_replay_orbit(void)
{
    CameraState *cs;

    camera_reset();
    cs = &g_camera_state;
    cs->mode = cs->last_mode = g_round_winner_side + 6;
    cs->pitch = (float)(rand() & 0x1FF);
    cs->min_pitch = -0.25f;
    cs->max_pitch = 0.03125f;
    cs->yaw = (float)rand();
    cs->distance = 4.0f;
    cs->min_distance = 1.5f;
    cs->max_distance = 8.0f;
    cs->ease_rate = 0.75f;
    g_camera_orbit_blend = 1.0f;
    g_camera_orbit_active = 1;
}
