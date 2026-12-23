/* @unit 8c0c25c0-8c0c2d20 @fill NOP -round=zero -speed */
#include "game/raw_access.h"

#define ftrvsub(a, b, c)    _builtin_ftrvsub(a, b, c)

typedef struct {
    Vec4 r[4];
} Mat4;

typedef struct {
    int type;
    struct RecordBody {
        struct Fighter *owner;
        Vec4 pos;
        int angle;
        int power;
        Mat4 mtx;
        int counter_type;
        int reaction;
    } u;
    int unk_68[(0x84 - 0x68) / 4];
} Record;
typedef struct RecordBody RecordBody;

typedef struct {
    unsigned int cur;
    Record *rec;
} RecordRing;

typedef struct { char unk_000[0x1D4]; Mat4 *bone; } Model;
typedef struct { float x, y, z; int w; } Spot;

typedef struct Fighter {
    char unk_0000[0x5920];
    int spot_index;
    Spot spots[16];
    Spot bone_spots[16];
    Vec4 body_points[8];
    Mat4 turn;
    char unk_5BE4[0x5D34 - 0x5BE4];
    int opponent_side;
    struct Fighter *opponent;
    char unk_5D3C[0x5D9C - 0x5D3C];
    Model *model;
    char unk_5DA0[0x7C58 - 0x5DA0];
    int reaction;
    char unk_7C5C[0x7E60 - 0x7C5C];
    int counter_type;
} Fighter;

extern RecordRing g_effect_record_ring;
extern int g_replay_recording;
extern int g_match_rule, g_practice_attack_display;
extern int g_practice_attack_type[];
extern void effect_spawn_drift_picture(Fighter *p, Vec4 *v, int n);
extern void effect_spawn_contact_flash(Fighter *p, int n);
extern void effect_start_shock_wave(Fighter *p, Vec4 *v, int a, float size);
extern void effect_start_hit_sparks(Fighter *p, int a, int n);
extern void effect_start_metal_sparks(Fighter *p, Vec4 *v, int n);
extern Fighter *effect_start_ground_burst(Fighter *p, int id);
void effect_set_contact_spot(Fighter *p, float x, float y, float z, int n);
extern void effect_start_ring(Fighter *p, Vec4 *v, int n, float r);
extern void effect_start_halo(Fighter *p, Vec4 *v, int n);
extern float g_contact_spot_offsets[];
extern int g_effect_bone_table[];

/* Draw a hit's sparks and keep a record of it with the fighter's matrix. */
Record *effect_spawn_hit(Fighter *p, Vec4 *v, int a, int b)
{
    Mat4 *src;
    int kind;
    register Mat4 *dst;
    register RecordBody *q;
    register Record *e;
    register RecordRing *ring;

    if (b == 15) {
        effect_set_contact_spot(p, v->x, v->y, v->z, -1);
        effect_spawn_contact_flash(p, 0);
        b /= 4;
        if (p->counter_type != -1)
            effect_start_shock_wave(p, v, a, (b * 100 + 300) * 0.001f);
    } else {
        b /= 4;
        if (p->counter_type == -1)
            effect_spawn_drift_picture(p, v, 259);
        else {
            effect_spawn_drift_picture(p, v, 131);
            effect_start_shock_wave(p, v, a, (b * 100 + 300) * 0.001f);
        }
    }
    if (g_match_rule == 6 && g_practice_attack_display) {
        kind = g_practice_attack_type[p->opponent_side];
        if (kind == 5)
            kind = 4;
        if (0) if (p) q = 0; /* SHC regalloc barrier */
        effect_spawn_drift_picture(p, v, ((kind + 6) << 7) | 7);
    }
    effect_start_hit_sparks(p, a, (b + 1) * 8 + 32);
    if (g_replay_recording) {
        ring = &g_effect_record_ring;
        ring->cur++;
        if (ring->cur >= 768)
            ring->cur = 0;
        e = &ring->rec[ring->cur];
        e->type = 1;
        q = &e->u;
        q->owner = p;
        q->pos = *v;
        q->angle = a;
        q->power = b;
        src = &p->turn;
        dst = &q->mtx;
        ((Vec4 *)dst)[0] = ((Vec4 *)src)[0];
        ((Vec4 *)dst)[1] = ((Vec4 *)src)[1];
        ((Vec4 *)dst)[2] = ((Vec4 *)src)[2];
        ((Vec4 *)dst)[3] = ((Vec4 *)src)[3];
        q->counter_type = p->counter_type;
        q->reaction = p->opponent->reaction;
    } else
        e = 0;
    return e;
}

/* The same for record type 2. */
Record *effect_spawn_guard(Fighter *p, Vec4 *v, int a, int b)
{
    register Mat4 *dst;
    register RecordBody *q;
    register Mat4 *src;
    register RecordRing *ring;
    register Record *e;

    b /= 4;
    effect_spawn_drift_picture(p, v, 130);
    effect_start_metal_sparks(p, v, (b + 1) * 8 + 32);
    if (g_replay_recording) {
        ring = &g_effect_record_ring;
        ring->cur++;
        if (ring->cur >= 768)
            ring->cur = 0;
        e = &ring->rec[ring->cur];
        e->type = 2;
        q = &e->u;
        q->owner = p;
        q->pos = *v;
        q->angle = a;
        q->power = b;
        src = &p->turn;
        dst = &q->mtx;
        ((Vec4 *)dst)[0] = ((Vec4 *)src)[0];
        ((Vec4 *)dst)[1] = ((Vec4 *)src)[1];
        ((Vec4 *)dst)[2] = ((Vec4 *)src)[2];
        ((Vec4 *)dst)[3] = ((Vec4 *)src)[3];
        q->counter_type = p->counter_type;
        q->reaction = p->opponent->reaction;
    } else
        e = 0;
    return e;
}

/* The same for record type 3. */
Record *effect_spawn_guard_impact(Fighter *p, Vec4 *v, int a, int b)
{
    int n;
    register Mat4 *dst;
    register RecordBody *q;
    register Mat4 *src;
    register RecordRing *ring;
    unsigned int k;
    register Record *e;
    float r;

    n = b / 4;
    
    effect_spawn_drift_picture(p, v, 130);
    effect_start_metal_sparks(p, v, (1 + n) * 16);
    r = (n * 200 + 1400) * 0.001f;
    if (3 != p->opponent->reaction) {
        effect_start_ring(p, v, -a, r);
        effect_start_halo(p, v, -a);
    } else {
        effect_start_ring(p, v, a, r);
        effect_start_halo(p, v, a);
    }
    if (g_replay_recording) {
    ring = &g_effect_record_ring;
    ring->cur++; if (ring->cur >= 768)
        ring->cur = 0;
    e = &ring->rec[ring->cur];
    e->type = 3;
    q = &e->u;
    q->owner = p;
    q->pos = *v;
    q->angle = a; q->power = n;
    src = &p->turn; dst = &q->mtx; { ((Vec4 *)dst)[0] = ((Vec4 *)src)[0]; ((Vec4 *)dst)[1] = ((Vec4 *)src)[1]; ((Vec4 *)dst)[2] = ((Vec4 *)src)[2]; ((Vec4 *)dst)[3] = ((Vec4 *)src)[3]; }
    
    q->counter_type = p->counter_type;
    q->reaction = p->opponent->reaction;
    } else {
        if (0) { /* SHC regalloc barrier */
            n = b / 4;
            *(int *)p = n;
        }
        e = 0;
    }
    return e;
}

/* Play a record back. */
void effect_replay_record(Record *arg)
{
    Record *e = arg;
    Mat4 *dst;
    RecordBody *q;
    Mat4 *src;
    Fighter *p;

    switch (e->type) {
    case 1:
    case 2:
    case 3:
        q = &e->u;
        p = q->owner;
        src = &q->mtx;
        dst = &p->turn;
        ((Vec4 *)dst)[0] = ((Vec4 *)src)[0];
        ((Vec4 *)dst)[1] = ((Vec4 *)src)[1];
        ((Vec4 *)dst)[2] = ((Vec4 *)src)[2];
        ((Vec4 *)dst)[3] = ((Vec4 *)src)[3];
        p->counter_type = q->counter_type;
        p->opponent->reaction = q->reaction;
        if (e->type == 1)
            effect_spawn_hit(p, &q->pos, q->angle, q->power);
        else if (e->type == 2)
            effect_spawn_guard(p, &q->pos, q->angle, q->power);
        else
            effect_spawn_guard_impact(p, &q->pos, q->angle, q->power);
        break;
    case 4:
        q = &e->u;
        p = q->owner;
        effect_start_ground_burst(p, 0x80CF);
        break;
    }
}

/* Note where the hit landed: a point in space, or one offset from a bone packed in n. */
void effect_set_contact_spot(Fighter *p, float x, float y, float z, int n)
{
    register int i;
    register Spot *spot;
    register Spot *at;
    register Vec4 *base;
    Mat4 *bone;
    int k;

    i = (p->spot_index + 1) & 15;
    p->spot_index = i;
    spot = &p->spots[i];
    if (n == -1) {
        spot->x = x;
        spot->y = y;
        spot->z = z;
        spot->w = 0;
    } else {
        at = &p->bone_spots[i];
        k = n >> 6;
        at->z = g_contact_spot_offsets[k & 7];
        k >>= 3;
        at->y = g_contact_spot_offsets[k & 7];
        k >>= 3;
        at->x = g_contact_spot_offsets[k & 7];
        ((Vec4 *)at)->w = 1.0f;
        k = n & 63;
        if (k < 32)
            base = &p->model->bone[g_effect_bone_table[k]].r[3];
        else
            base = &p->body_points[k - 32];
        bone = p->model->bone;
        ld_ext((void *)bone);
        ftrvsub((float *)at, (float *)&bone->r[3], (float *)spot);
        spot->x += base->x;
        spot->y += base->y;
        spot->z += base->z;
        spot->w = 0;
        at->w = n;
    }
}
