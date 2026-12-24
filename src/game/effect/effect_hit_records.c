/* @unit 8c0c25c0-8c0c2d20 @fill NOP -round=zero -speed */
/* Hit, guard and guard impact effects, recorded so that a replay can show them again. */
#include "game/raw_access.h"
#include "game/sc_ui_defs.h"

#define RECORD_HIT 1 /* effect_replay_record(): the events of a fight that are kept for a replay */
#define RECORD_METAL_HIT 2
#define RECORD_RING 3
#define RECORD_GROUND_BURST 4
#define RECORDS 768

#define ftrvsub(a, b, c) _builtin_ftrvsub(a, b, c)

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

typedef struct {
    char unk_000[0x1D4];
    Mat4 *bone;
} Model;
typedef struct {
    float x, y, z;
    int w;
} Spot;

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
Record *effect_spawn_hit(Fighter *fighter, Vec4 *v, int angle, int power)
{
    Mat4 *source;
    int kind;
    register Mat4 *dest;
    register RecordBody *body;
    register Record *record;
    register RecordRing *ring;

    if (power == 15) {
        effect_set_contact_spot(fighter, v->x, v->y, v->z, -1);
        effect_spawn_contact_flash(fighter, 0);
        power /= 4;
        if (fighter->counter_type != -1)
            effect_start_shock_wave(fighter, v, angle, (power * 100 + 300) * 0.001f);
    } else {
        power /= 4;
        if (fighter->counter_type == -1)
            effect_spawn_drift_picture(fighter, v, 259);
        else {
            effect_spawn_drift_picture(fighter, v, 131);
            effect_start_shock_wave(fighter, v, angle, (power * 100 + 300) * 0.001f);
        }
    }
    if (g_match_rule == SC_RULE_PRACTICE && g_practice_attack_display) {
        kind = g_practice_attack_type[fighter->opponent_side];
        if (kind == 5)
            kind = 4;
        if (0)
            if (fighter)
                body = 0; /* SHC regalloc barrier */
        effect_spawn_drift_picture(fighter, v, ((kind + 6) << 7) | 7);
    }
    effect_start_hit_sparks(fighter, angle, (power + 1) * 8 + 32);
    if (g_replay_recording) {
        ring = &g_effect_record_ring;
        ring->cur++;
        if (ring->cur >= RECORDS)
            ring->cur = 0;
        record = &ring->rec[ring->cur];
        record->type = RECORD_HIT;
        body = &record->u;
        body->owner = fighter;
        body->pos = *v;
        body->angle = angle;
        body->power = power;
        source = &fighter->turn;
        dest = &body->mtx;
        ((Vec4 *)dest)[0] = ((Vec4 *)source)[0];
        ((Vec4 *)dest)[1] = ((Vec4 *)source)[1];
        ((Vec4 *)dest)[2] = ((Vec4 *)source)[2];
        ((Vec4 *)dest)[3] = ((Vec4 *)source)[3];
        body->counter_type = fighter->counter_type;
        body->reaction = fighter->opponent->reaction;
    } else
        record = 0;
    return record;
}

/* The same for record type 2. */
Record *effect_spawn_guard(Fighter *fighter, Vec4 *v, int angle, int power)
{
    register Mat4 *dest;
    register RecordBody *body;
    register Mat4 *source;
    register RecordRing *ring;
    register Record *record;

    power /= 4;
    effect_spawn_drift_picture(fighter, v, 130);
    effect_start_metal_sparks(fighter, v, (power + 1) * 8 + 32);
    if (g_replay_recording) {
        ring = &g_effect_record_ring;
        ring->cur++;
        if (ring->cur >= RECORDS)
            ring->cur = 0;
        record = &ring->rec[ring->cur];
        record->type = RECORD_METAL_HIT;
        body = &record->u;
        body->owner = fighter;
        body->pos = *v;
        body->angle = angle;
        body->power = power;
        source = &fighter->turn;
        dest = &body->mtx;
        ((Vec4 *)dest)[0] = ((Vec4 *)source)[0];
        ((Vec4 *)dest)[1] = ((Vec4 *)source)[1];
        ((Vec4 *)dest)[2] = ((Vec4 *)source)[2];
        ((Vec4 *)dest)[3] = ((Vec4 *)source)[3];
        body->counter_type = fighter->counter_type;
        body->reaction = fighter->opponent->reaction;
    } else
        record = 0;
    return record;
}

/* The same for record type 3. */
Record *effect_spawn_guard_impact(Fighter *fighter, Vec4 *v, int angle, int power)
{
    int strength;
    register Mat4 *dest;
    register RecordBody *body;
    register Mat4 *source;
    register RecordRing *ring;
    unsigned int k;
    register Record *record;
    float ring_size;

    strength = power / 4;

    effect_spawn_drift_picture(fighter, v, 130);
    effect_start_metal_sparks(fighter, v, (1 + strength) * 16);
    ring_size = (strength * 200 + 1400) * 0.001f;
    if (3 != fighter->opponent->reaction) {
        effect_start_ring(fighter, v, -angle, ring_size);
        effect_start_halo(fighter, v, -angle);
    } else {
        effect_start_ring(fighter, v, angle, ring_size);
        effect_start_halo(fighter, v, angle);
    }
    if (g_replay_recording) {
        ring = &g_effect_record_ring;
        ring->cur++;
        if (ring->cur >= RECORDS)
            ring->cur = 0;
        record = &ring->rec[ring->cur];
        record->type = RECORD_RING;
        body = &record->u;
        body->owner = fighter;
        body->pos = *v;
        body->angle = angle;
        body->power = strength;
        source = &fighter->turn;
        dest = &body->mtx;
        {
            ((Vec4 *)dest)[0] = ((Vec4 *)source)[0];
            ((Vec4 *)dest)[1] = ((Vec4 *)source)[1];
            ((Vec4 *)dest)[2] = ((Vec4 *)source)[2];
            ((Vec4 *)dest)[3] = ((Vec4 *)source)[3];
        }

        body->counter_type = fighter->counter_type;
        body->reaction = fighter->opponent->reaction;
    } else {
        if (0) { /* SHC regalloc barrier */
            strength = power / 4;
            *(int *)fighter = strength;
        }
        record = 0;
    }
    return record;
}

/* Play a record back. */
void effect_replay_record(Record *data)
{
    Record *record = data;
    Mat4 *dest;
    RecordBody *body;
    Mat4 *source;
    Fighter *fighter;

    switch (record->type) {
    case RECORD_HIT:
    case RECORD_METAL_HIT:
    case RECORD_RING:
        body = &record->u;
        fighter = body->owner;
        source = &body->mtx;
        dest = &fighter->turn;
        ((Vec4 *)dest)[0] = ((Vec4 *)source)[0];
        ((Vec4 *)dest)[1] = ((Vec4 *)source)[1];
        ((Vec4 *)dest)[2] = ((Vec4 *)source)[2];
        ((Vec4 *)dest)[3] = ((Vec4 *)source)[3];
        fighter->counter_type = body->counter_type;
        fighter->opponent->reaction = body->reaction;
        if (record->type == RECORD_HIT)
            effect_spawn_hit(fighter, &body->pos, body->angle, body->power);
        else if (record->type == RECORD_METAL_HIT)
            effect_spawn_guard(fighter, &body->pos, body->angle, body->power);
        else
            effect_spawn_guard_impact(fighter, &body->pos, body->angle, body->power);
        break;
    case RECORD_GROUND_BURST:
        body = &record->u;
        fighter = body->owner;
        effect_start_ground_burst(fighter, 0x80CF);
        break;
    }
}

/* Note where the hit landed: a point in space, or one offset from a bone packed in n. */
void effect_set_contact_spot(Fighter *fighter, float x, float y, float z, int packed)
{
    register int i;
    register Spot *spot;
    register Spot *at;
    register Vec4 *base;
    Mat4 *bone;
    int k;

    i = (fighter->spot_index + 1) & 15;
    fighter->spot_index = i;
    spot = &fighter->spots[i];
    if (packed == -1) {
        spot->x = x;
        spot->y = y;
        spot->z = z;
        spot->w = 0;
    } else {
        at = &fighter->bone_spots[i];
        k = packed >> 6;
        at->z = g_contact_spot_offsets[k & 7];
        k >>= 3;
        at->y = g_contact_spot_offsets[k & 7];
        k >>= 3;
        at->x = g_contact_spot_offsets[k & 7];
        ((Vec4 *)at)->w = 1.0f;
        k = packed & 63;
        if (k < 32)
            base = &fighter->model->bone[g_effect_bone_table[k]].r[3];
        else
            base = &fighter->body_points[k - 32];
        bone = fighter->model->bone;
        ld_ext((void *)bone);
        ftrvsub((float *)at, (float *)&bone->r[3], (float *)spot);
        spot->x += base->x;
        spot->y += base->y;
        spot->z += base->z;
        spot->w = 0;
        at->w = packed;
    }
}
