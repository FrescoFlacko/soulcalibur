/* @unit 8c04d4c0-8c04da20 @fill NOP -round=zero -speed */

typedef struct { signed char kind, sub; unsigned short count; short data[12]; } Source;
typedef struct { float v[4]; int unk_10[3]; float *scale; } Ball;
typedef struct { float v[6]; int unk_18[12]; } Limb;
typedef struct { signed char kind, sub; unsigned short count; int unk_04; union { Ball balls[1]; Limb limbs[2]; } u; } Shape;
typedef struct { int unk_00; Shape *shape; } Slot;
typedef struct { int unk_00[4]; float push_x, push_z; int wall; int unk_1C[4]; float radius; int unk_30; } Motion;
typedef struct {
    int unk_00[3];
    Slot a[25], b[25];
    float scale[25], size[25];
    char unk_264[0x5c0c - 0x264];
    int player;
    char unk_5C10[0x20];
    int kind;
    char unk_5C34[0x5d28 - 0x5c34];
    int other;
} Player;
extern struct { Motion m[2]; float unk_68, unk_6C; } g_collision_work;
extern Shape g_attack_hit_shapes[][25], g_body_hit_shapes[][23];
extern Source k_attack_shape_table[][25], k_body_shape_table[][23];
extern float g_hitbox_unit_scale;

/* Sets up an actor's hit shapes from the tables for its character. */
void hitbox_setup_character_shapes(Player *p)
{
    int i;
    Ball *b;
    Shape *o;
    short *from;
    Limb *c;
    Source *s;
    Slot *q;
    int n;
    Shape *d;
    Motion *m;

    m = &g_collision_work.m[p->player];
    m->push_x = 0.0f;
    m->push_z = 0.0f;
    m->wall = 0;
    m->radius = 0.35f;
    g_collision_work.unk_6C = 0.5f;
    d = g_attack_hit_shapes[p->player];
    s = k_attack_shape_table[p->kind - 1];
    q = p->a;
    for (i = 0; i < 25; i++, q++, d++, s++) {
        o = q->shape = d;
        switch (s->kind) {
        case -1: default:
            q->shape = 0;
            break;
        case 0:
            o->kind = s->kind;
            o->sub = s->sub;
            o->count = n = s->count;
            from = s->data;
            b = o->u.balls;
            for (; n > 0; n--) {
                b->v[0] = from[0] / 1000.0f;
                b->v[1] = from[1] / 1000.0f;
                b->v[2] = from[2] / 1000.0f;
                b->v[3] = from[3] / 1000.0f;
                b->scale = &g_hitbox_unit_scale;
                b++;
                from += 4;
            }
            break;
        case 1:
            o->kind = s->kind;
            o->sub = s->sub;
            o->count = n = s->count;
            from = s->data;
            c = o->u.limbs;
            for (; n > 0; n--) {
                c->v[0] = from[0] / 1000.0f;
                c->v[1] = from[1] / 1000.0f;
                c->v[2] = from[2] / 1000.0f;
                c->v[3] = from[3] / 1000.0f;
                c->v[4] = from[4] / 1000.0f;
                c->v[5] = from[5] / 1000.0f;
                c++;
                from += 6;
            }
            break;
        }
    }
    d = g_body_hit_shapes[p->player];
    q = p->b;
    s = k_body_shape_table[p->kind - 1];
    for (i = 0; i < 25; i++, q++, d++, s++) {
        if (i >= 23) { q->shape = 0; continue; }
        o = q->shape = d;
        switch (s->kind) {
        case -1: default:
            q->shape = 0;
            break;
        case 0:
            o->kind = s->kind;
            o->sub = s->sub;
            o->count = n = s->count;
            from = s->data;
            b = o->u.balls;
            for (; n > 0; n--) {
                b->v[0] = from[0] / 1000.0f;
                b->v[1] = from[1] / 1000.0f;
                b->v[2] = from[2] / 1000.0f;
                b->v[3] = from[3] / 1000.0f;
                p->size[i] = from[4] / 4096.0f;
                b->scale = &p->scale[i];
                b++;
                from += 5;
            }
            break;
        case 1:
            o->kind = s->kind;
            o->sub = s->sub;
            o->count = n = s->count;
            from = s->data;
            c = o->u.limbs;
            for (; n > 0; n--) {
                c->v[0] = from[0] / 1000.0f;
                c->v[1] = from[1] / 1000.0f;
                c->v[2] = from[2] / 1000.0f;
                c->v[3] = from[3] / 1000.0f;
                c->v[4] = from[4] / 1000.0f;
                c->v[5] = from[5] / 1000.0f;
                c++;
                from += 6;
            }
            break;
        }
    }
    if (p->other != p->kind) {
        q = &p->a[19];
        d = &g_attack_hit_shapes[p->player][19];
        s = &k_attack_shape_table[p->other - 1][19];
        for (i = 19; i < 25; i++, q++, d++, s++) {
            o = q->shape = d;
            switch (s->kind) {
            case -1: default:
                q->shape = 0;
                break;
            case 0:
                o->kind = s->kind;
                o->sub = s->sub;
                o->count = n = s->count;
                from = s->data;
                b = o->u.balls;
                for (; n > 0; n--) {
                    b->v[0] = from[0] / 1000.0f;
                    b->v[1] = from[1] / 1000.0f;
                    b->v[2] = from[2] / 1000.0f;
                    b->v[3] = from[3] / 1000.0f;
                    b->scale = &g_hitbox_unit_scale;
                    b++;
                    from += 4;
                }
                break;
            case 1:
                o->kind = s->kind;
                o->sub = s->sub;
                o->count = n = s->count;
                from = s->data;
                c = o->u.limbs;
                for (; n > 0; n--) {
                    c->v[0] = from[0] / 1000.0f;
                    c->v[1] = from[1] / 1000.0f;
                    c->v[2] = from[2] / 1000.0f;
                    c->v[3] = from[3] / 1000.0f;
                    c->v[4] = from[4] / 1000.0f;
                    c->v[5] = from[5] / 1000.0f;
                    c++;
                    from += 6;
                }
                break;
            }
        }
    }
}
