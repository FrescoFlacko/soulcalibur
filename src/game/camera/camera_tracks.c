/* @unit 8c0c3d00-8c0c4aa0 -round=zero -speed */
#include "game/opening_scene.h"
typedef struct {
    int unk_00[4];
    unsigned int length;            /* 0x10 */
    int unk_14[6];
    int active;                     /* 0x2C */
    int unk_30[9];
    float x, y, z;                  /* 0x54 */
    int unk_60[2];
    float from_x, from_y, from_z;   /* 0x68 */
    int unk_74[5];
    float from_roll;                /* 0x88 */
    float from_pitch;               /* 0x8C */
    float from_yaw;                 /* 0x90 */
    float from_a8;                  /* 0x94 */
} CameraMove;
typedef struct { float pitch, yaw, unk_8, roll, x, y, z; } CameraGoal;
typedef struct {
    int opening_tracks, unk_04;
    int shot_tables[2];
    int opening_throw_table, unk_14;
    int unk_18[2];
} CameraTrackFiles;
extern CameraState g_camera_state;
extern CameraMove g_camera_move;
extern CameraGoal g_camera_fixed_intro_goal;
extern CameraTrackFiles g_camera_track_files;
extern float g_camera_track_scale;
extern int g_camera_extra_data[2];
extern void camera_update_battle_view(int a, int b);
void camera_update_fixed_round_intro(void)
{
    CameraState *cam = &g_camera_state;
    register CameraMove *move = &g_camera_move;
    int n = cam->mode_time;
    CameraGoal *goal;
    unsigned int t;
    unsigned int len;
    register float pitch, yaw, k;
    float one = 1.0f;
    float roll;
    register float d;
    if (n >= 60) {
        cam->mode = 2;
        camera_update_battle_view(0, 0);
        cam->ease_rate = one;
        move->active = 0;
    } else {
        goal = &g_camera_fixed_intro_goal;
        if (n == 0) {
            goal->pitch = 0.05f;
            goal->yaw = -0.082004f;
            goal->unk_8 = 0.0f;
            goal->x = 9.627393f;
            goal->y = 11.921146f;
            goal->z = -32.178341f;
            goal->roll = 20.186112f;
        }
        pitch = goal->pitch;
        yaw = goal->yaw;
        roll = goal->roll;
        move->x = goal->x;
        move->y = goal->y;
        move->z = goal->z;
        move->length = 50;
        if ((unsigned int)cam->mode_time > 10) {
            len = move->length;
            t = cam->mode_time - (60 - len);
            if (t > len)
                t = len;
            k = (float)t / (float)len;
            camera_update_battle_view(-1, 0);
            move->from_x = cam->target_x;
            move->from_y = cam->target_y;
            move->from_z = cam->target_z;
            move->from_roll = cam->distance;
            move->from_yaw = cam->yaw;
            move->from_pitch = cam->pitch;
            move->from_a8 = cam->roll;
            cam->target_x = move->x;
            cam->target_y = move->y;
            cam->target_z = move->z;
            d = move->from_x - move->x;
            cam->target_x += k * d;
            d = move->from_y - move->y;
            cam->target_y += k * d;
            d = move->from_z - move->z;
            cam->target_z += k * d;
            d = move->from_pitch - pitch;
            cam->pitch = pitch;
            cam->pitch += k * d;
            d = move->from_yaw - yaw;
            cam->yaw = yaw;
            cam->yaw = cam->yaw + k * d;
            cam->distance = roll;
            d = move->from_roll - roll;
            cam->distance += k * d;
        } else {
            cam->target_x = move->x;
            cam->target_y = move->y;
            cam->target_z = move->z;
            cam->pitch = pitch;
            cam->yaw = yaw;
            cam->distance = roll;
        }
        cam->ease_rate = one;
        *(int *)((char *)cam + 0xF8) = 0;
    }
}
void camera_set_opening_tracks(int a, int b)
{
    CameraTrackFiles *s = &g_camera_track_files;
    s->opening_tracks = a;
    s->opening_throw_table = b;
    g_camera_track_scale = 1.0f;
}
void camera_set_fighter_shot_table_raw(Fighter *p, int a, int b)
{
    g_camera_track_files.shot_tables[p->side] = a;
    g_camera_track_files.unk_18[p->side] = b;
}
void camera_set_fighter_shot_extra_raw(Fighter *p, int a)
{
    g_camera_extra_data[p->side] = a;
}
typedef struct {
    int unk_00, unk_04;
    int flip;                       /* 0x08 */
    int unk_0C;
    unsigned int length;            /* 0x10 */
    int no;                         /* 0x14 */
    int unk_18[2];
    float origin_x, origin_z, yaw_offset;
    int active;                     /* 0x2C */
    int unk_30[2];
    int use_fixed_intro;
    int unk_3C[2];
    float ax, ay, az;               /* 0x44 */
    int unk_50;
    float bx, by, bz;               /* 0x54 */
    int unk_60;
    int track_source;
    float from_x, from_y, from_z;   /* 0x68 */
    int unk_74[5];
    float from_dist, from_pitch, from_yaw, from_a8;     /* 0x88 */
    int unk_98[11];
    float roll;
    char pad_C8[0x110 - 0xC8];
    char count;                     /* 0x110 */
    float speed;                    /* 0x114 */
} ShotMove;
extern int g_system_paused;
extern float atan2f(float y, float x);
extern int rand(void);
#define MOVE (*(ShotMove *)&g_camera_move)
void camera_start_track(int no)
{
    CameraState *cam = &g_camera_state;
    ShotMove *m = &MOVE;
    cam->mode = 23;
    m->no = no;
    cam->mode_time = 1;
    if (0) m++; /* SHC regalloc barrier */
    m->active = 1;
    m->yaw_offset = 0.0f;
    m->origin_z = 0.0f;
    m->origin_x = 0.0f;
    m->use_fixed_intro = 0;
    cam->smooth_pitch = 0.0f;
    cam->smooth_yaw = 0.0f;
    cam->smooth_roll = 0.0f;
    cam->ease_rate = 1.0f;
}
int camera_eval_track(Fighter *player, unsigned int no, float t);
void camera_play_track(Fighter *player, float t)
{
    int pause = g_system_paused;
    ShotMove *m = &MOVE;
    CameraState *cam = &g_camera_state;
    register int n, end;
    register float dx, dy, dz;
    float dist, h, pitch, yaw;
    if (t < 0.001f) {
        m->yaw_offset = 0.0f;
        m->origin_z = 0.0f;
        m->origin_x = 0.0f;
        m->use_fixed_intro = 0;
        cam->smooth_pitch = 0.0f;
        cam->smooth_yaw = 0.0f;
        cam->smooth_roll = 0.0f;
    }
    cam->distance_speed = 0.0f;
    cam->target_offset_x = 0.0f;
    cam->target_offset_y = 0.0f;
    cam->target_offset_z = 0.0f;
    cam->pitch_offset = 0.0f;
    cam->yaw_offset = 0.0f;
    cam->roll_offset = 0.0f;
    m->track_source = 2;
    m->active = 1;
    n = m->no;
    if (n < 0) n = 0;
    if (-0.01f > t) return;
    if (1.01f > t) t = 1.0f;
    end = camera_eval_track(player, n, t);
    if (!((float)end + -0.5f > t)) {
        cam->mode = 23;
        m->active = 0;
        return;
    }
    {
        float dx, dy, dz;
        dx = m->bx - m->ax;
        dy = m->by - m->ay;
        dz = m->bz - m->az;
        dist = sqrt(dx * dx + dy * dy + dz * dz) * 3072.0f / 4096.0f;
        if (0) dist = dx + dz; /* SHC regalloc barrier */
    }
    if (pause) {
        cam->mode_time--;
        return;
    }
    dx = m->bx - m->ax;
    dy = m->by - m->ay;
    dz = m->bz - m->az;
    h = sqrt(dx * dx + dz * dz);
    if (!dy && !h)
        pitch = 0.25f;
    else
        pitch = atan2f(dy, h) * 0.159154937f;
    if (0) cam->target_y = dy; /* SHC regalloc barrier */
    if (!dz && !dx)
        yaw = -0.25f;
    else
        yaw = -(atan2f(dz, dx) * 0.159154937f);
    cam->target_x = m->bx;
    cam->target_y = m->by;
    cam->target_z = m->bz;
    cam->pitch = pitch;
    cam->yaw = yaw + -0.25f;
    cam->distance = dist;
    cam->roll = m->roll / 36.0f;
    cam->ease_rate = 1.0f;
    cam->unk_F8 = 0;
}
void camera_sample_track_points(Fighter *player, float *a, float *b, float t)
{
    ShotMove *m = &MOVE;
    int n = m->no;
    int end;
    if (n < 0) n = 0;
    if (0.0f > t) return;
    end = camera_eval_track(player, n, t);
    if (0) a++; /* SHC regalloc barrier */
    a[0] = m->ax;
    a[1] = m->ay;
    a[2] = m->az;
    b[0] = m->bx;
    b[1] = m->by;
    b[2] = m->bz;
    if (!((float)end + -0.5f > t)) return;
}
typedef struct {
    float time, slope, value;
} Key;
typedef struct {
    short first, last;
} Range;
typedef struct {
    short start, end;
    Range channel[7];
} Track;
typedef struct {
    unsigned int count;
    Track track[1];
} TrackFile;
typedef struct {
    int count;
    Key key[1];
} KeyFile;
typedef struct {
    float x, y, z;
    int pad;
} TrackPoint;
typedef struct {
    float x, y, z;
} CameraScale;
extern int g_camera_track_source;
extern TrackPoint g_camera_track_points[2];
extern float g_camera_track_roll;
extern CameraScale g_character_size_camera_scales[];
extern float camera_hermite_interpolate(Key *a, Key *b, float t, int unused);
int camera_eval_track(Fighter *player, unsigned int no, float t)
{
    short start;
    TrackFile *file = *(TrackFile **)&g_camera_track_files;
    unsigned int count;
    Track *tracks;
    Track *track;
    KeyFile *keys;
    short end;
    int i;
    Key *next;
    float ti;
    float r;
    register float *o;
    int n;
    int k;
    Key *cur;
    Range *ch;
    float *e;
    Range *range;
    Key *prev;
    float out[7];
    float *p;
    register float scale;
    float base;
    register TrackPoint *v;
    Key *key;
    TrackPoint *w;
    float now;
    if (0) prev = file; /* SHC regalloc barrier */
    tracks = file->track;
    count = file->count;
    g_camera_track_source = 2;
    keys = (KeyFile *)&tracks[count];
    if (no >= count) {
        return -1;
    }
    track = &tracks[no];
    start = track->start;
    end = track->end;
    if (!((float)(end - start - 1) > t)) {
        return -1;
    }
    now = base = start;
    now += t;
    for (i = 0; i < 7; i++) {
        ch = track->channel;
        range = &ch[i];
        key = keys->key;
        k = range->first;
        if (0) out[i] = prev->value; /* SHC regalloc barrier */
        for (cur = &key[k]; !(cur->time > now); cur = &key[k]) {
            k++;
        }
        if (k == 0) {
            if (0) track = range; /* SHC regalloc barrier */
            if (0) base = t; /* SHC regalloc barrier */
            k = 1;
        }
        prev = &key[k - 1];
        if (k <= range->last) {
            next = &key[k];
            out[i] = camera_hermite_interpolate(prev, next, t + base, i);
        } else {
            out[i] = prev->value;
        }
    }
    v = g_camera_track_points;
    w = v + 1;
    scale = g_character_size_camera_scales[player->character].x;
    p = out;
    e = &out[6];
    for (; p < e; ) {
        *p *= scale;
        p++;
        *p *= scale;
        p++;
        *p *= scale;
        p++;
    }
    v->x = out[0];
    v->y = out[1];
    v->z = out[2];
    w->x = out[3];
    w->y = out[4];
    w->z = out[5];
    g_camera_track_roll = ((float *)&out)[6];
    if (t != end - start - 1) {
        return end;
    }
    return -1;
}
typedef struct {
    char pad_000[0x70];
    int unk_70;
    char pad_074[0x1AC - 0x74];
    int stage_id;
    char pad_1B0[0x2E8 - 0x1B0];
    short *center_point;
} MatchState;
extern MatchState g_match;
extern Fighter g_fighters[2];
extern int g_camera_demo_flags[];
extern int g_camera_demo_tracks[];
extern int camera_eval_round_intro_track(int n, float t);
typedef struct {
    char pad_0000[0x7CB8];
    int unk_7CB8;
    char pad_7CBC[0x86DC - 0x7CBC];
} IntroFighter;
typedef struct {
    int unk_00[2];
    unsigned int flip : 32;
} MoveFlip; /* same word, stored without the shared zero */
void camera_update_round_intro(void)
{
    int pause = g_system_paused;
    CameraState *cam = &g_camera_state;
    ShotMove *m = &MOVE;
    float t = (float)cam->mode_time * m->speed;
    MatchState *g = &g_match;
    register short *s = g->center_point;
    register int n;
    int k;
    IntroFighter *p, *q;
    register unsigned int len;
    unsigned int u;
    int a, b;
    register float dx, dy, dz, d;
    float dx1, dy1, dz1, two, dist, h, pitch, yaw, rot, rate;
    if (t == 0.0f) {
        if (0) k = s[1]; /* SHC regalloc barrier */
        m->origin_x = s[0] / 1000.0f;
        if (0) a++; /* SHC regalloc barrier */
        m->origin_z = s[1] / 1000.0f;
        m->yaw_offset = -(int)(unsigned short)s[3] / 4096.0f;
        m->no = rand() / (0x8000 / m->count);
        m->use_fixed_intro = 0;
        k = m->no;
        if (k == 3) k = 1;
        if (0) k = s[0]; /* SHC regalloc barrier */
        if (k == 6) k = 2;
        if (k == 7) k = 5;
        m->no = k;
        if (g->stage_id == 2 && g->unk_70 == 1) {
            m->use_fixed_intro = 1;
            camera_update_fixed_round_intro();
            return;
        }
        m->flip = 1;
        p = q = (IntroFighter *)g_fighters;
        q += 1;
        a = p->unk_7CB8;
        b = q->unk_7CB8;
        ((MoveFlip *)m)->flip = 0;
        if (a > b) {
            m->flip = 1;
            if (0) m->no += a; /* SHC regalloc barrier */
        } else if (a == b) {
            if (rand() / 327 < 50) m->flip = 1;
        }
        cam->smooth_pitch = 0.0f;
        cam->smooth_yaw = 0.0f;
    }
    if (m->use_fixed_intro == 1) {
        camera_update_fixed_round_intro();
        return;
    }
    cam->distance_speed = 0.0f;
    cam->target_offset_x = 0.0f;
    cam->target_offset_y = 0.0f;
    cam->target_offset_z = 0.0f;
    cam->pitch_offset = 0.0f;
    cam->yaw_offset = 0.0f;
    cam->roll_offset = 0.0f;
    m->track_source = 2;
    m->active = 1;
    {
        short *s = g->center_point;
        rot = -(int)(unsigned short)s[3] / 4096.0f;
    }
    n = m->no;
    if (n < 0 || n > m->count) n = 0;
    if (0) n++; /* SHC regalloc barrier */
    else n = camera_eval_round_intro_track(n, t);
    if (m->flip == 1) {
        m->bx = -m->bx;
        m->ax = -m->ax;
    }
    dx1 = m->bx - m->ax;
    if (0) { dx1++; dz1++; } /* SHC regalloc barrier */
    dy1 = m->by - m->ay;
    dz1 = m->bz - m->az;
    dist = sqrt(dx1 * dx1 + dy1 * dy1 + dz1 * dz1) * 3072.0f / 4096.0f;
    if (!((float)n > t)) {
        cam->mode = 2;
        camera_update_battle_view(0, 0);
        cam->unk_08 = 1;
        m->active = 0;
        return;
        if (0) a = b; /* SHC regalloc barrier */
    }
    if (pause) {
        cam->mode_time--;
        return;
    }
    dx = m->bx - m->ax;
    dy = m->by - m->ay;
    dz = m->bz - m->az;
    m->ax += m->origin_x;
    m->az += m->origin_z;
    m->bx += m->origin_x;
    m->bz += m->origin_z;
    h = sqrt(dx * dx + dz * dz);
    if (!dy && !h)
        pitch = 0.25f;
    else {
        pitch = atan2f(dy, h) * 0.159154937f;
        if (0) cam->target_y = dy + dz; /* SHC regalloc barrier */
    }
    if (!dz && !dx)
        yaw = -0.25f;
    else
        yaw = -(atan2f(dz, dx) * 0.159154937f);
    two = 2.0f;
    m->length = 42;
    yaw = yaw - rot + 0.25f;
    if (t + two > (float)(unsigned int)(n - 42)) {
        len = m->length;
        u = (unsigned int)(t - (float)(n - len) + two);
        if (u > len) u = len;
        rate = (float)u / (float)len;
        camera_update_battle_view(-1, 0);
        m->from_x = cam->target_x;
        m->from_y = cam->target_y;
        m->from_z = cam->target_z;
        m->from_dist = cam->distance;
        m->from_yaw = cam->yaw;
        m->from_pitch = cam->pitch;
        m->from_a8 = cam->roll;
        cam->target_x = m->bx;
        cam->target_y = m->by;
        cam->target_z = m->bz;
        d = m->from_x - m->bx;
        cam->target_x += rate * d;
        d = m->from_y - m->by;
        cam->target_y += rate * d;
        d = m->from_z - m->bz;
        cam->target_z += rate * d;
        {
            float from = pitch, e;
            e = m->from_pitch - from;
            cam->pitch = from;
            cam->pitch += rate * e;
        }
        d = m->from_yaw - yaw;
        cam->yaw = yaw;
        cam->yaw += rate * d;
        if (0) h = d; /* SHC regalloc barrier */
        cam->distance = dist;
        d = m->from_dist - dist;
        cam->distance += rate * d;
    } else {
        cam->target_x = m->bx;
        cam->target_y = m->by;
        cam->target_z = m->bz;
        cam->pitch = pitch;
        cam->yaw = yaw;
        cam->distance = dist;
    }
    cam->ease_rate = 1.0f;
    cam->unk_F8 = 0;
}
void camera_set_demo_tracks(int a, int b)
{
    int i;
    g_camera_demo_tracks[0] = a;
    g_camera_demo_tracks[3] = b;
    for (i = 0; i < 20; i++) g_camera_demo_flags[i] = 0;
}
void camera_set_demo_extra_data(int a)
{
    g_camera_extra_data[0] = a;
}
void camera_reset_demo_origin(Fighter *p)
{
    ShotMove *m = &MOVE;
    CameraState *cam;
    m->origin_x = *(float *)((char *)p + 0x78BC);
    m->origin_z = *(float *)((char *)p + 0x78C4);
    m->yaw_offset = -0.25f;
    cam = &g_camera_state;
    cam->smooth_pitch = 0.0f;
    cam->smooth_yaw = 0.0f;
}
