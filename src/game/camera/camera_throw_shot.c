/* @unit 8c0c4ce0-8c0c6420 @fill NOP:00 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    float time, slope, value;
} Key;

typedef struct ThrowFighter ThrowFighter;
struct ThrowFighter {
    char pad_0000[0x5C0C];
    int side;
    char pad_5C10[0x5D38 - 0x5C10];
    ThrowFighter *opponent;
    char pad_5D3C[0x5DAC - 0x5D3C];
    int bones;
    char pad_5DB0[0x78CC - 0x5DB0];
    float anchor_x;
    char pad_78D0[4];
    float anchor_z;
    char pad_78D8[0x78F8 - 0x78D8];
    float ry;
} ;

typedef struct {
    int numbers[2];
    unsigned int weights[2];
    int blend_in[2];
    int blend_out[2];
    int unk_20[2];
    int mirror[2];
    int side_lock[2];
    int no_hold[2];
} ShotSide;

typedef struct {
    ShotSide side[2];
} ShotEntry;

typedef struct {
    char pad_00[0x24];
    ShotEntry entry[1];
} ShotTable;

typedef struct {
    ThrowFighter *player;
    char pad_04[4];
    int unk_08;
    int unk_0C;
    int unk_10;
    int unk_14[2];
    int unk_1C;
    float origin_x;
    float origin_z;
    float angle;
    int active;
    char pad_30[0x9C - 0x30];
    float move_x;
    float move_z;
    char pad_B8[0xC8 - 0xB8];
    char pad_CC[0xD8 - 0xCC];
} CameraMove;

typedef struct {
    int mode;
    int frame;
    char pad_08[0x48 - 8];
    float target_x, target_y, target_z;
    char pad_54[4];
    float distance;
    char min_distance[0x64 - 0x5C];
    float distance_step, pitch;
    char min_pitch[0x7C - 0x6C];
    float yaw;
    char yaw_step[4];
    float blend_rate;
    char pad_88[0xB8 - 0x88];
    float sway_pitch, sway_yaw, sway_roll;
    float offset_x;
    float offset_y;
    float offset_z;
    char pad_D0[0xF8 - 0xD0];
    int unk_F8;
    char view_pitch[0x14C - 0xFC];
    int throw_shot_override;
    int last_throw_shot_override;
} CameraData;

typedef struct {
    int *motion_files[2];
    ShotTable *shot_tables[2];
    int throw_tables[2];
    int unk_18[2];
} CameraTrackFiles;

extern CameraMove g_camera_move;
extern CameraData g_camera_state;
extern CameraTrackFiles g_camera_track_files;
typedef union { int w; struct { unsigned int v : 32; } b; } Cell;
extern Cell g_camera_move_mode;
extern char g_camera_number_error_msg[];

extern void camera_reset_move_state(void);
extern int camera_get_fighter_line_side(void);
extern int camera_find_shot_table_index(int no, ShotTable *table);
extern void debug_log_stub(char *format, ...);
extern int rand(void);

#pragma inline(in_range)
static int in_range(int no)
{
    int result = 0;

    if (no >= 20 && no <= 34) {
        result = 1;
    }
    return result;
}

void camera_begin_throw_shot(ThrowFighter *player)
{
    register ThrowFighter *other;
    CameraData *cam;
    CameraMove *dt;
    int c;
    int a;
    int b;
    float f;
    dt = &g_camera_move;
    other = player->opponent;
    cam = &g_camera_state;
    dt->player = player;
    c = 0;
    a = other->bones;
    b = player->bones;
    while (0) if (a || b) dt++; /* SHC regalloc barrier */
    if (0) dt->player = player; /* SHC regalloc barrier */
    cam->mode = 18;
    cam->frame = 0;
    dt->move_x = 0.0f;
    dt->move_z = 0.0f;
    dt->origin_x = other->anchor_x;
    dt->origin_z = other->anchor_z;
    f = +0.25f - player->ry;
    dt->angle = f;
    cam->distance_step = 0.0f;
    cam->offset_x = 0.0f;
    cam->offset_y = 0.0f;
    cam->offset_z = 0.0f;
    cam->blend_rate = 0.0f;
    dt->active = 1;
}

extern int g_camera_throw_mirror, g_camera_throw_blend_in, g_camera_throw_blend_out, g_camera_throw_shot_numbers[2], g_camera_throw_shot_count;
extern struct { int v; } g_camera_throw_state;
extern int g_camera_throw_slot, g_camera_throw_number, g_camera_throw_no_hold;
extern volatile int g_camera_throw_side_locked;
extern struct { int v; int side; } g_camera_throw_side_lock;
extern float g_camera_throw_move_x, g_camera_throw_move_z;

int camera_select_throw_shot(ThrowFighter *player, int no)
{
    CameraData *cam = &g_camera_state;
    register int found;
    register int result;
    register int side;
    register int index;
    int *file;
    int t;
    register int done;
    ShotEntry *entry;
    ShotTable *table;
    ShotEntry *base;
    register unsigned int limit;
    register int bits;
    unsigned int word;
    register unsigned int value;
    register unsigned int next;
    int pos;
    register int j;
    register int n;
    register unsigned int sum;
    register unsigned int mask;
    register unsigned int half;

    result = 0;
    found = 0;
    index = player->side;
    done = 0;
    camera_reset_move_state();
    g_camera_throw_no_hold = 0;
    g_camera_throw_move_x = 0.0f;
    g_camera_throw_move_z = 0.0f;
    file = g_camera_track_files.motion_files[index];
    g_camera_throw_shot_count = *file;
    if (cam->throw_shot_override != 0) {
        g_camera_move_mode.w = 3;
        g_camera_throw_shot_numbers[0] = cam->throw_shot_override - 1;
        g_camera_throw_shot_numbers[1] = cam->throw_shot_override - 1;
        g_camera_throw_state.v = 0;
        cam->last_throw_shot_override = cam->throw_shot_override;
        camera_begin_throw_shot(player);
        return 0;
    }
    if (!in_range(no)) {
        t = camera_get_fighter_line_side();
        if (player->side != 0) side = t;
        else side = 1 - t;
    } else {
        side = g_camera_throw_side_lock.side;
    }
    if (g_camera_track_files.throw_tables[player->side] == 0) {
        cam->mode = 2;
        return -1;
    }
    table = g_camera_track_files.shot_tables[index];
    if (no == 20) t = g_camera_throw_side_lock.v;
    else t = no;
    t = camera_find_shot_table_index(t, table);
    base = table->entry;
    entry = base + t;
    g_camera_throw_number = no;
    limit = rand() / 327;
    if (0) done = 1; /* SHC regalloc barrier */
    if (side == 0 && done == 0) {
        for (sum = 0, j = 0; j < 2; j++) {
            for (mask = 0xFF000000, n = 4; n > 0; mask >>= 8, n--) {
                word = entry->side[0].weights[j];
                value = word;
                value &= mask;
                value >>= (n - 1) * 8;
                next = mask;
                next >>= 8;
                next &= word;
                next >>= (n - 2) * 8;
                sum += value;
                if (next == 0xFF) sum += next;
                if (value == 0xFF && n == 4) {
                    done = 1;
                    break;
                }
                if (in_range(no) == 1) {
                    if (g_camera_throw_slot == 4 - n) {
                        bits = entry->side[0].numbers[j] & mask;
                        result = bits >> (n - 1) * 8;
                        if (result == 0xFF) {
                            debug_log_stub(g_camera_number_error_msg, j - n + 4);
                            result = 0;
                            g_camera_throw_mirror = 0;
                            g_camera_throw_side_lock.v = 0;
                            g_camera_throw_no_hold = 0;
                            g_camera_throw_slot = j - n + 4;
                            g_camera_throw_blend_in = 10;
                            g_camera_throw_blend_out = 30;
                            done = 1;
                            break;
                        }
                        bits = entry->side[0].blend_in[j] & mask;
                        g_camera_throw_blend_in = bits >> (n - 1) * 8;
                        bits = entry->side[0].blend_out[j] & mask;
                        g_camera_throw_blend_out = bits >> (n - 1) * 8;
                        bits = entry->side[0].mirror[j] & mask;
                        g_camera_throw_mirror = bits >> (n - 1) * 8;
                        bits = entry->side[0].side_lock[j] & mask;
                        g_camera_throw_side_lock.v = bits >> (n - 1) * 8;
                        bits = entry->side[0].no_hold[j] & mask;
                        g_camera_throw_no_hold = bits >> (n - 1) * 8;
                        g_camera_throw_slot = j - n + 4;
                        found = 1;
                        break;
                    }
                    if (0) done = 20; /* SHC regalloc barrier */
                } else if (sum > limit && value != 0) {
                    bits = entry->side[0].numbers[j] & mask;
                    result = bits >> (n - 1) * 8;
                    if (result == 0xFF) {
                        debug_log_stub(g_camera_number_error_msg, j - n + 4);
                        result = 0;
                        g_camera_throw_mirror = 0;
                        g_camera_throw_side_lock.v = 0;
                        g_camera_throw_no_hold = 0;
                        g_camera_throw_slot = j - n + 4;
                        g_camera_throw_blend_in = 10;
                        g_camera_throw_blend_out = 30;
                        done = 1;
                        break;
                    }
                    bits = entry->side[0].blend_in[j] & mask;
                    g_camera_throw_blend_in = bits >> (n - 1) * 8;
                    bits = entry->side[0].blend_out[j] & mask;
                    g_camera_throw_blend_out = bits >> (n - 1) * 8;
                    bits = entry->side[0].mirror[j] & mask;
                    g_camera_throw_mirror = bits >> (n - 1) * 8;
                    bits = entry->side[0].side_lock[j] & mask;
                    g_camera_throw_side_lock.v = bits >> (n - 1) * 8;
                    bits = entry->side[0].no_hold[j] & mask;
                    g_camera_throw_no_hold = bits >> (n - 1) * 8;
                    g_camera_throw_slot = j - n + 4;
                    while (0) t = 0; /* SHC regalloc barrier */
                    g_camera_throw_side_lock.side = side;
                    while (0) if (found || n) ; /* SHC regalloc barrier */
                    found = 1;
                    break;
                }
            }
            if (found) break;
            if (done) break;
        }
    } else {
        for (sum = 0, j = 0; j < 2; j++) {
            for (mask = 0xFF000000, n = 4; n > 0; mask = half, n--) {
                word = entry->side[1].weights[j];
                value = word & mask;
                value >>= (n - 1) * 8;
                half = mask >> 8;
                next = word & half;
                next >>= (n - 2) * 8;
                sum += value;
                if (next == 0xFF) sum += next;
                if (value == 0xFF && n == 4) {
                    done = 1;
                    break;
                }
                if (in_range(no) == 1) {
                    if (g_camera_throw_slot == 4 - n) {
                        bits = entry->side[1].numbers[j] & mask;
                        result = bits >> (n - 1) * 8;
                        if (result == 0xFF) {
                            pos = j - n + 4;
                            debug_log_stub(g_camera_number_error_msg, pos);
                            result = 0;
                            g_camera_throw_mirror = 0;
                            g_camera_throw_side_lock.v = 0;
                            g_camera_throw_no_hold = 0;
                            g_camera_throw_slot = pos;
                            g_camera_throw_blend_in = 10;
                            g_camera_throw_blend_out = 30;
                            done = 1;
                            break;
                        }
                        bits = entry->side[1].blend_in[j] & mask;
                        g_camera_throw_blend_in = bits >> (n - 1) * 8;
                        bits = entry->side[1].blend_out[j] & mask;
                        g_camera_throw_blend_out = bits >> (n - 1) * 8;
                        bits = entry->side[1].mirror[j] & mask;
                        g_camera_throw_mirror = bits >> (n - 1) * 8;
                        bits = entry->side[1].side_lock[j] & mask;
                        g_camera_throw_side_lock.v = bits >> (n - 1) * 8;
                        bits = entry->side[1].no_hold[j] & mask;
                        g_camera_throw_no_hold = bits >> (n - 1) * 8;
                        g_camera_throw_slot = j - n + 4;
                        found = 1;
                        break;
                    }
                } else if (sum > limit && value != 0) {
                    bits = entry->side[1].numbers[j] & mask;
                    result = bits >> (n - 1) * 8;
                    if (result == 0xFF) {
                        pos = j - n + 4;
                        debug_log_stub((char *)&g_camera_number_error_msg, pos);
                        result = 0;
                        g_camera_throw_mirror = 0;
                        g_camera_throw_side_lock.v = 0;
                        g_camera_throw_no_hold = 0;
                        g_camera_throw_slot = pos;
                        g_camera_throw_blend_in = 10;
                        g_camera_throw_blend_out = 30;
                        if (0) g_camera_throw_state.v = half; /* SHC regalloc barrier */
                        done = 1;
                        break;
                    }
                    bits = entry->side[1].blend_in[j] & mask;
                    g_camera_throw_blend_in = bits >> (n - 1) * 8;
                    bits = entry->side[1].blend_out[j] & mask;
                    g_camera_throw_blend_out = bits >> (n - 1) * 8;
                    bits = entry->side[1].mirror[j] & mask;
                    g_camera_throw_mirror = bits >> (n - 1) * 8;
                    bits = entry->side[1].side_lock[j] & mask;
                    g_camera_throw_side_lock.v = bits >> (n - 1) * 8;
                    bits = entry->side[1].no_hold[j] & mask;
                    g_camera_throw_no_hold = bits >> (n - 1) * 8;
                    g_camera_throw_slot = j - n + 4;
                    g_camera_throw_side_lock.side = side;
                    found = 1;
                    break;
                }
            }
            if (found) break;
            if (done) break;
        }
    }
    if (g_camera_throw_side_lock.v != 0) {
        g_camera_throw_side_locked = 1;
    } else {
        g_camera_throw_side_locked = 0;
    }
    g_camera_move_mode.b.v = 3;
    if (0) ; /* SHC regalloc barrier */
    g_camera_throw_state.v = 0;
    *(g_camera_throw_shot_numbers + index) = result;
    camera_begin_throw_shot(player);
    return result;
}

float camera_hermite_interpolate(Key *a, Key *b, float t, int unused)
{
    float va;
    float vb;
    float sa;
    float sb;
    float d;
    float dv;
    float d2;
    float r;
    float ta;

    va = a->value / 10.0f;
    vb = b->value / 10.0f;
    sa = a->slope / 600.0f;
    sb = b->slope / 600.0f;
    ta = a->time;
    d = b->time - ta;
    d2 = d * d;
    dv = vb - va;
    t -= ta;
    if (0) ta = a->time; /* SHC regalloc barrier */
    r = ((vb - va) * (3.0f * d - t * 2.0f) - sa * d2 + (sa + sb) * (+d * t - d2)) / d * t * t / d2 + +sa * t;
    r += va;
    return r;
}

typedef struct {
    unsigned char pad[0x5c0c];
    int side;
} TrackFighter;

extern int archive_get_entry(int a, int b);
extern int g_camera_throw_tables[];
extern int g_camera_extra_data[];
extern float g_camera_track_scale;

void camera_set_fighter_throw_tracks(TrackFighter *f, int a, int b)
{
    g_camera_track_files.motion_files[f->side] = (int *)archive_get_entry(a, 0);
    g_camera_throw_tables[f->side] = b;
    g_camera_extra_data[f->side] = archive_get_entry(a, 1);
    g_camera_track_scale = 1.0f;
}

void camera_set_fighter_shot_table(TrackFighter *f, int a, int b)
{
    g_camera_track_files.shot_tables[f->side] = (ShotTable *)a;
    g_camera_track_files.unk_18[f->side] = b;
}

void camera_set_fighter_shot_extra(TrackFighter *f, int a)
{
    g_camera_extra_data[f->side] = a;
}

typedef struct {
    short first, last;
} KeyRange;

typedef struct {
    short start, end;
    KeyRange ch[6];
} Motion;

typedef struct {
    int count;
    Motion motion[1];
} MotionFile;

typedef struct {
    int count;
    Key key[1];
} KeyTable;

typedef struct {
    float x, y, z, w;
} MotionOut;

extern int g_camera_track_source;
extern MotionOut g_camera_track_points[2];

int camera_eval_throw_track(int n, int index, float t)
{
    float out[6];
    MotionFile *file;
    Motion *m;
    Motion *base;
    KeyTable *keys;
    Key *key;
    Key *cur;
    Key *prev;
    int i;
    int k;
    int j;
    int count;
    short start;
    short end;
    float fs;
    float ft;
    MotionOut *pv;

    g_camera_track_source = 0;
    file = (MotionFile *)g_camera_track_files.motion_files[index];
    base = file->motion;
    count = file->count;
    keys = (KeyTable *)(base + count);
    if ((unsigned int)n < (unsigned int)count) {
        m = base + n;
        start = m->start;
        end = m->end;
        if (end - start - 1 > t) {
            fs = start;
            ft = start + t;
            for (i = 0; i < 6; i++) {
                if (0) prev++; /* SHC regalloc barrier */
                if (0) t = fs; /* SHC regalloc barrier */
                k = m->ch[i].first;
                key = keys->key;
                cur = key + k;
                while (cur->time < ft) {
                    k++;
                    cur = key + k;
                }
                if (0) keys++; /* SHC regalloc barrier */
                if (k == 0) k = 1;
                if (0) prev->value = key->value; /* SHC regalloc barrier */
                prev = key + (k - 1);
                if (k <= m->ch[i].last) {
                    key += k;
                    out[i] = camera_hermite_interpolate(prev, key, t + fs, i);
                } else out[i] = prev->value;
            }
            pv = g_camera_track_points;
            pv[0].x = out[0];
            pv[0].y = out[1];
            pv[0].z = out[2];
            pv[1].x = out[3];
            pv[1].y = out[4];
            pv[1].z = out[5];
            if (t != end - start - 1) return end;
        }
    }
    return -1;
}

typedef struct {
    int unk_00;
    char pad_04[0x44 - 0x04];
    MotionOut v[2];
    int track_source;
} ShotOut;

typedef struct {
    char pad[0x5C30];
    int kind;
} IntroFighter;

extern MotionFile *g_camera_intro_tracks, *g_camera_demo_tracks;
extern IntroFighter g_fighters;
extern struct { float scale, b, c; } g_character_size_camera_scales[];

int camera_eval_round_intro_track(int n, float t)
{
    float out[6];
    MotionOut *ph;
    int k;
    KeyTable *volatile keys;
    MotionOut *pv;
    short end;
    float ft;
    int count;
    Key *prev;
    Key *key;
    short start;
    int j;
    int i;
    int *mp;
    float fs;
    MotionFile *file;
    Key *cur;
    Motion *base;
    Motion *m;

    file = g_camera_intro_tracks;
    base = file->motion;
    count = file->count;
    keys = (KeyTable *)&base[count];
    g_camera_track_source = 2;
    if ((unsigned int)n < (unsigned int)count) {
        m = base + n;
        start = m->start;
        end = m->end;
        if (end - start - 1 > t) {
            fs = start; ft = start + t;
            if (0) start = 0;; /* SHC regalloc barrier */
            for (i = 0; i < 6; i++) {
                if (0) prev++; /* SHC regalloc barrier */
                if (0) t = fs; /* SHC regalloc barrier */
                k = m->ch[i].first;
                key = keys->key;
                cur = key + k; while (cur->time <= ft) { k++; cur = key + k; }
                if (k == 0) k = 1;
                if (0) prev->value = key->value; /* SHC regalloc barrier */
                prev = key + (k - 1);
                if (k <= m->ch[i].last) { key += k; out[i] = camera_hermite_interpolate(prev, key, t + fs, i); } else out[i] = prev->value;
            }
            pv = &g_camera_track_points[1];
            ph = g_camera_track_points;
            ph->x = out[0];
            ph->y = out[1];
            if (0) start = 0;; /* SHC regalloc barrier */
            ph->z = out[2];
            pv->x = out[3];
            pv->y = out[4];
            pv->z = out[5];
            if (t != end - start - 1) return end; return -1;
        }
    }
    return -1;
}

int camera_eval_demo_track(int n, float t)
{
    float out[6];
    ShotOut *sp;
    MotionOut *v1;
    MotionOut *v2;
    float *e;
    MotionFile *file;
    Motion *m;
    Motion *base;
    KeyTable *volatile keys;
    Key *key;
    Key *cur;
    Key *prev;
    int i;
    int k;
    int j;
    int count;
    short start;
    short end;
    short frame;
    float scale;
    IntroFighter *pl;
    float *p;
    MotionOut *pv;
    file = g_camera_demo_tracks;
    base = file->motion;
    count = file->count;
    keys = (KeyTable *)(base + count);
    sp = (ShotOut *)&g_camera_move;
    sp->track_source = 2;
    if ((unsigned int)n < (unsigned int)count) {
        m = base + n;
        start = m->start;
        end = m->end;
        if (end - start - 1 > t) {
            frame = (float)start;
            for (i = 0; i < 6; i++) {
                k = m->ch[i].first;
                key = keys->key;
                cur = key + k; while (cur->time <= frame + t) { k++; cur = key + k; }
                if (0) prev++; /* SHC regalloc barrier */
                if (k == 0) k = 1;
                if (0) prev->value = key->value; /* SHC regalloc barrier */
                if (0) frame = 0; /* SHC regalloc barrier */
                if (0) frame++; /* SHC regalloc barrier */
                prev = key + (k - 1);
                if (k <= m->ch[i].last) { key += k; out[i] = camera_hermite_interpolate(prev, key, t + frame, i); } else out[i] = prev->value;
            }
            v1 = (MotionOut *)((char *)&(*sp) + 68);
            v2 = (MotionOut *)((char *)&(*sp) + 84);
            pl = (IntroFighter *)&g_fighters; scale = g_character_size_camera_scales[pl->kind].scale;
            for (i = 0; i < 6; i++) out[i] *= scale;
            v1->x = out[0];
            v1->y = out[1];
            v1->z = out[2];
            v2->x = out[3];
            v2->y = out[4];
            v2->z = out[5];
            if (end - start - 1 > t) return end;
        }
    }
    return -1;
}

typedef struct ShotFighter ShotFighter;
struct ShotFighter {
    char pad_0000[0x288];
    float root_dx, root_dz;
    char pad_0290[0x5C0C - 0x290];
    int side;
    char pad_5C10[0x5C30 - 0x5C10];
    int character;
    char pad_5C34[0x5D38 - 0x5C34];
    ShotFighter *opponent;
    char pad_5D3C[0x7914 - 0x5D3C];
    float throw_yaw;
};

typedef struct {
    float x, z, angle;
    int unk_0C, mirror_axis, distance_percent, unk_18;
    float sx, sy;                   /* 1C */
    float ax, ay, az;               /* 24 */
    int unk_30;
    float bx, by, bz;               /* 34 */
    int unk_40, unk_44;
    float from_x, from_y, from_z;   /* 48 */
    int unk_54[5];
    float from_dist, from_pitch, from_yaw;      /* 68 */
    int unk_74[2];
    float move_x, move_z;           /* 7C */
} ThrowShot;

extern int g_system_paused, g_camera_throw_active;
extern unsigned int g_camera_shot_used_mask;
extern ThrowShot g_camera_throw_shot;
extern char g_camera_atan_pitch_error_msg[], g_camera_atan_yaw_error_msg[];
extern int math_nearly_equal(float a, float b);
extern float atan2f(float y, float x);
extern float math_wrap_half_turn(float x);
extern void camera_update_battle_view(int n, int mode);

#define LERP(a, b, t) ((a) + ((b) - (a)) * (t))
#define TURN(a, b, t) ((a) + math_wrap_half_turn((b) - (a)) * (t))

#pragma inline(irate)
static float irate(int a, int b)
{
    return (float)a / (float)b;
}

#pragma inline(rate)
static float rate(unsigned int a, unsigned int b)
{
    return (float)a / (float)b;
}

void camera_update_throw_shot(void)
{
    ShotFighter *p;
    CameraData *cs;
    int pause;
    int end;
    int used;
    float sx;
    float sy;
    register float dx;
    register float dy;
    register float dz;
    register float d;
    register float from;
    register float to;
    float pitch;
    float yaw;
    float t;
    int n;
    int kind;
    register int base;
    int cur;
    float dist;
    int pct;
    register float len;
    float ax;
    float az;
    float bx;
    float bz;
    float x0;
    float z0;
    float x1;
    float z1;
    float vx;
    float vz;
    float s;
    float c;
    unsigned int k;
    unsigned int m;
    int side;
    ShotFighter *q;

    pause = g_system_paused;
    p = (ShotFighter *)g_camera_move.player;
    used = 0;
    side = p->side;
    n = g_camera_throw_shot_numbers[(cs = &g_camera_state, side)];
    cs->sway_pitch = 0.0f;
    cs->sway_yaw = 0.0f;
    cs->sway_roll = 0.0f;
    sx = 0.0f;
    sy = 0.0f;
    g_camera_track_source = g_camera_shot_used_mask = used;
    end = camera_eval_throw_track(n, side, (float)cs->frame);
    if (pause) {
        cs->frame--;
        while (0) cs->mode = pause; /* SHC regalloc barrier */
        return;
    }
    if (cs->frame >= end || end < 0) {
        g_camera_throw_active = 0;
        cs->mode = 2;
        if (g_camera_throw_blend_out == 0) {
            camera_update_battle_view(1, 0);
            cs->blend_rate = 1.0f;
        } else {
            camera_update_battle_view(1, 0);
            cs->blend_rate = 0.0f;
        }
        cs->unk_F8 = 0;
        cs->frame = 0;
        return;
    }
    dx = g_camera_throw_shot.bx - g_camera_throw_shot.ax;
    dy = g_camera_throw_shot.by - g_camera_throw_shot.ay;
    dz = g_camera_throw_shot.bz - g_camera_throw_shot.az;
    if (0) dx += dy; /* SHC regalloc barrier */
    dist = sqrt(dx * dx + dy * dy + dz * dz) * 3072.0f / 4096.0f;
    if (cs->frame == 1) {
        t = p->throw_yaw;
        if (math_nearly_equal(t, -0.5f)) {
            sx = -0.25f;
            sy = 0.5f;
        }
        if (math_nearly_equal(t, -0.25f)) {
            sx = 0.0f;
            sy = 0.25f;
        }
        if (math_nearly_equal(t, 0.25f)) {
            sx = -0.5f;
            sy = -0.25f;
        }
        if (math_nearly_equal(t, 0.0f)) {
            sx = 0.25f;
            sy = 0.0f;
        }
        if (math_nearly_equal(t, -0.25f) || math_nearly_equal(t, 0.25f)) g_camera_throw_shot.mirror_axis = 0;
        else g_camera_throw_shot.mirror_axis = 1;
        g_camera_throw_shot.sx = sx;
        g_camera_throw_shot.sy = sy;
    }
    sx = g_camera_throw_shot.sx;
    sy = g_camera_throw_shot.sy;
    kind = g_camera_throw_shot.mirror_axis;
    g_camera_throw_shot.move_x += p->root_dx;
    g_camera_throw_shot.move_z += p->root_dz;
    if (cs->frame <= 16 && g_camera_throw_number != 4 && g_camera_throw_no_hold == 0) return;
    if (g_camera_throw_mirror != 0) {
        if (kind == 1 || g_camera_throw_mirror == 2) g_camera_throw_shot.ax = -g_camera_throw_shot.ax;
        else g_camera_throw_shot.az = -g_camera_throw_shot.az;
    }
    dx = (bx = g_camera_throw_shot.bx) - (ax = g_camera_throw_shot.ax);
    dy = g_camera_throw_shot.by - g_camera_throw_shot.ay;
    dz = (bz = g_camera_throw_shot.bz) - (az = g_camera_throw_shot.az);
    sx = g_camera_throw_shot.angle - sx;
    fsca((int)(sx * 65536.0f), &s, &c);
    z0 = bz;
    x0 = bx;
    vx = x0 * c - z0 * s;
    vz = x0 * s + z0 * c;
    g_camera_throw_shot.bx = vx;
    g_camera_throw_shot.bz = vz;
    x1 = ax;
    z1 = az;
    vx = x1 * c - z1 * s;
    vz = x1 * s + z1 * c;
    g_camera_throw_shot.ax = vx;
    g_camera_throw_shot.az = vz;
    g_camera_throw_shot.ax += g_camera_throw_shot.x + g_camera_throw_shot.move_x;
    g_camera_throw_shot.az += g_camera_throw_shot.z + g_camera_throw_shot.move_z;
    g_camera_throw_shot.bx += g_camera_throw_shot.x + g_camera_throw_shot.move_x;
    g_camera_throw_shot.bz += g_camera_throw_shot.z + g_camera_throw_shot.move_z;
    if (0) dx = dz; /* SHC regalloc barrier */
    len = sqrt(dx * dx + dz * dz);
    if (math_nearly_equal(dy, 0.0f) && math_nearly_equal(len, 0.0f)) {
        pitch = 0.25f;
        debug_log_stub(g_camera_atan_pitch_error_msg, dy, len);
    } else pitch = atan2f(dy, len) * 0.159154937f;
    if (math_nearly_equal(dz, 0.0f) && math_nearly_equal(dx, 0.0f)) {
        yaw = -0.25f;
        debug_log_stub(g_camera_atan_yaw_error_msg, dx, dz);
    } else yaw = -(atan2f(dz, dx) * 0.159154937f);
    if (g_camera_throw_number != 4 && g_camera_throw_no_hold == 0) base = 16;
    else base = 0;
    if (cs->frame == base + 1) {
        g_camera_throw_shot.from_x = cs->target_x;
        g_camera_throw_shot.from_y = cs->target_y;
        g_camera_throw_shot.from_z = cs->target_z;
        g_camera_throw_shot.from_dist = cs->distance;
        g_camera_throw_shot.from_yaw = cs->yaw;
        g_camera_throw_shot.from_pitch = cs->pitch;
    }
    m = g_camera_throw_blend_in;
    cur = cs->frame;
    if ((unsigned int)cur <= (unsigned int)((int)m + base) && m != 0 && m != 255) {
        t = irate(cur - base - 1, m);
        m; m; m; m; m;
        cs->target_x = g_camera_throw_shot.bx;
        cs->target_y = g_camera_throw_shot.by;
        cs->target_z = g_camera_throw_shot.bz;
        to = g_camera_throw_shot.bx;
        from = g_camera_throw_shot.from_x;
        cs->target_x = LERP(from, to, t);
        to = g_camera_throw_shot.by;
        from = g_camera_throw_shot.from_y;
        cs->target_y = LERP(from, to, t);
        to = g_camera_throw_shot.bz;
        from = g_camera_throw_shot.from_z;
        cs->target_z = LERP(from, to, t);
        to = pitch;
        from = g_camera_throw_shot.from_pitch;
        cs->pitch = TURN(from, to, t);
        to = yaw - g_camera_throw_shot.angle - sy;
        from = g_camera_throw_shot.from_yaw;
        cs->yaw = TURN(from, to, t);
        pct = g_camera_throw_shot.distance_percent;
        cs->distance = dist;
        if (pct) cs->distance += (float)pct * dist / 100.0f;
        from = g_camera_throw_shot.from_dist;
        to = cs->distance;
        cs->distance = LERP(from, to, t);
        if (0) cs->mode = m; /* SHC regalloc barrier */
        used = 1;
    }
    m = g_camera_throw_blend_out;
    if (m > 1 && m != 255 && (unsigned int)(g_camera_state.frame + 2) > end - m) {
        k = cs->frame + 2 - (end - m);
        if (k > m) k = m;
        t = rate(k, m);
        camera_update_battle_view(1, 0);
        m;
        g_camera_throw_shot.from_x = cs->target_x;
        g_camera_throw_shot.from_y = cs->target_y;
        g_camera_throw_shot.from_z = cs->target_z;
        g_camera_throw_shot.from_dist = cs->distance;
        g_camera_throw_shot.from_yaw = cs->yaw;
        g_camera_throw_shot.from_pitch = cs->pitch;
        cs->target_x = g_camera_throw_shot.bx;
        cs->target_y = g_camera_throw_shot.by;
        cs->target_z = g_camera_throw_shot.bz;
        d = g_camera_throw_shot.from_x - g_camera_throw_shot.bx;
        cs->target_x += d * t;
        d = g_camera_throw_shot.from_y - g_camera_throw_shot.by;
        cs->target_y += d * t;
        d = g_camera_throw_shot.from_z - g_camera_throw_shot.bz;
        cs->target_z += d * t;
        from = pitch;
        cs->pitch = TURN(from, g_camera_throw_shot.from_pitch, t);
        from = yaw - g_camera_throw_shot.angle - sy;
        to = g_camera_throw_shot.from_yaw;
        cs->yaw = TURN(from, to, t);
        cs->distance = dist;
        from = cs->distance;
        to = g_camera_throw_shot.from_dist;
        cs->distance = LERP(from, to, t);
        used = 1;
    }
    if (!used) {
        cs->target_x = g_camera_throw_shot.bx;
        cs->target_y = g_camera_throw_shot.by;
        cs->target_z = g_camera_throw_shot.bz;
        cs->pitch = pitch;
        cs->yaw = yaw - g_camera_throw_shot.angle - sy;
        cs->distance = dist;
    }
    if (0) cs->frame = n; /* SHC regalloc barrier */
    cs->blend_rate = 1.0f;
    cs->unk_F8 = 0;
    q = p->opponent;
    if (q->character == 19 || p->character == 19) {
        if (4.3f > cs->distance) cs->distance = 4.3f;
    }
}
