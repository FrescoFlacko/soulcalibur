/* @unit 8c071f40-8c072ea0 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { float m[4][4]; } Matrix;
typedef struct { int image; int vertices; unsigned short points, normals; } Skin;
typedef struct { unsigned char from, to, time; signed char curve; } Step;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short shadow, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos;                           /* 0x20 */
    int unk_30, unk_34, image, points, work[1];
} Task;
typedef struct { char unk_00[84]; unsigned char b, g, r, a; char unk_58[12]; Vec4 at; } Shade;
typedef struct {
    int unk_00;
    float *shape[4];                    /* 0x04 */
    int image[4];                       /* 0x14 */
    int unk_24[17];
    float cool[2];                      /* 0x68 */
} Parts;
typedef struct {
    int unk_00[2];
    Vec4 front;                         /* 0x08 */
    float unk_18[8];
    Vec4 at;                            /* 0x38 */
    Skin *skin;                         /* 0x48 */
    int unk_4C[2];
    Vec3 rot;                           /* 0x54 */
    int unk_60;
    float turn;                         /* 0x64 */
    int unk_68[7];
    float drag, speed, lift, target;    /* 0x84 */
    int unk_94;
    float phase;                        /* 0x98 */
    Step *step;                         /* 0x9C */
    int state;                          /* 0xA0 */
    float *vertices;                    /* 0xA4 */
    Vec4 view;                          /* 0xA8 */
    float bite;                         /* 0xB8 */
    int ticks;                          /* 0xBC */
} Creature;
typedef struct { int unk_00[8]; } Wall0;
typedef struct { int unk_00[7]; float x; float z; int unk_24; } Wall;
typedef struct { char unk_0000[23960]; int active; char unk_5D9C[7868]; int reaction; char unk_7C5C[12]; int down, airborne; char unk_7C70[34524 - 31856]; } Fighter;
typedef struct { float turn[3][4]; Vec4 pos; } Bone;
typedef struct { Bone bone[17]; } Rig;
typedef struct { char unk_000[468]; Rig *rig; int unk_1D8; int model; char unk_1E0[17884 - 480]; } Player;
typedef struct { int unk_00; int free; } List;
typedef struct { int unk_00[19]; int scale; int unk_50; int view[424]; List *list; } Drawing;
typedef struct { int unk_00[160]; int life[2][16]; } Select;

extern Task *g_task_current;
extern Creature *g_task_current_work;
extern Fighter g_fighters[2];
extern Player g_fighter_models[2];
extern struct { Rig *rig; char unk_04[17884 - 4]; } g_fighter_model_bones[2];
extern Drawing g_render_state;
extern Select g_battle_mode_work;
extern int g_match_scene_time;
extern Step g_creature_walk_steps[], g_creature_turn_steps[];
extern unsigned char g_creature_shadow_colors[][4], g_vec4_origin[];
extern float g_camera_sway_pitch;
extern int rand(void);
extern int mission_has_deadly_rats(void);
extern float math_floor(float), math_sin_turns(float), math_get_last_cos(void), rand_lfsr_unit(void);
extern int ring_is_outside(float x, float z), ring_find_crossed_edge(float x, float z);
extern Wall *ring_get_edges(void);
extern float ring_edge_distance(float x, float z), math_hypot_2d(float x, float z), math_distance_3d(Vec4 *, Vec4 *);
extern void math_mtx_rot_zyx(float *, float, float, float);
extern void math_load_matrix_and_translate(int *, unsigned char *), math_load_mtx_product(int *, float *);
extern void render_project_points(float *, int, int, float);
extern int model_emit_shadow_strips(int *, int, int, int);
extern void sound_play_se(int, int, int, int);

#define RANGE(a, b) ((a) + (rand() & 0x7FFF) * (((b) - (a)) / 32767.0f))

void stage_creature_update(void)
{
    unsigned shape;
    float step, roll, angle;
    unsigned last;
    Task *t = g_task_current;
    Creature *f = g_task_current_work;
    Task *parent = t->parent;
    int live = mission_has_deadly_rats();
    Parts *parts;
    float dx, dz, px, pz;
    int hit;

    f->ticks = f->ticks - 1;
    parts = (Parts *)parent->work;
    f->rot.y += f->turn;
    f->rot.y -= math_floor(f->rot.y);
    angle = f->rot.y + -0.25f;
    dx = math_sin_turns(angle);
    dz = math_get_last_cos();
    dx *= f->speed;
    dz *= f->speed;
    f->speed -= f->drag;
    if (f->speed < 0.0f) {
        f->speed = 4.5f / (50.0f + 30.0f * rand_lfsr_unit());
        if ((int)f->target) {
            int n = f->target + -1.0f;
            Fighter *g = &g_fighters[n];
            Player *p;
            float v[4];
            float d;

            if (g->down || g->reaction || g->airborne) {
            } else f->target -= 0.023f * rand_lfsr_unit();
            p = (Player *)(n * sizeof(Player));
            p = (Player *)((int)g_fighter_models + (int)p);
            v[0] = p->rig->bone[1].pos.x - t->pos.x;
            v[2] = p->rig->bone[1].pos.z - t->pos.z;
            v[1] = t->pos.y;
            v[3] = 0.0f;
            d = fipr((float *)&f->front, &v[0]);
            if (d < -0.7f) f->turn = RANGE(-0.01f, 0.01f);
            else f->turn = (-0.0273606778f + (rand() & 0x7FFF) * (0.0765f / 32767.0f)) * (f->ticks & 1024 ? 0.875f : -0.875f);
            n += 1;
            if ((int)f->target != n) f->target = 0.0f;
        } else {
            if ((rand() & 0x7FFF) * (1.0f / 32767.0f) < 0.015625f) f->target = 0.9999f + 2.0f * rand_lfsr_unit();
            else f->target = 0.0f;
            f->turn = RANGE(-0.02f, 0.02f);
        }
    }
    {
        float x = t->pos.x, z = t->pos.z;

        if (ring_is_outside(x, z)) {
            Wall *w = ring_get_edges();
            float d;

            w = w + ring_find_crossed_edge(x, z);
            d = fabsf(ring_edge_distance(x, z));
            t->pos.x = x + d * w->x;
            t->pos.z = z + d * w->z;
        }
    }
    if (f->state == 3) {
        t->pos.x += dx * 0.1f;
        t->pos.z += dz * 0.1f;
        px = t->pos.x + 2.0f * dx;
        pz = t->pos.z + 2.0f * dz;
        f->lift += 0.075f * rand_lfsr_unit();
        if (f->lift > 0.0f) {
            f->state = 0;
            f->step = g_creature_walk_steps;
        }
    } else if (f->state != 1) {
        t->pos.x += dx;
        t->pos.z = t->pos.z + dz;
        px = t->pos.x + 40.0f * dx;
        pz = t->pos.z + 40.0f * dz;
    } else {
        px = t->pos.x + dx * 0.1f;
        pz = t->pos.z + dz * 0.1f;
    }
    hit = ring_is_outside(px, pz);
    if (!live && !hit) {
        Fighter *g = g_fighters;
        Player *p = g_fighter_models;

        for (; g < g_fighters + 2; g = g + 1, p = p + 1) {
            if (g->active) {
                Bone *b = &p->rig->bone[13];

                if (math_hypot_2d(b->pos.x - px, b->pos.z - pz) < 1.0f) {
                    hit++;
                } else {
                }
            }
        }
    }
    if (hit) {
        if (f->state == 0 || f->state == 3) {
            if (ring_is_outside(t->pos.x, t->pos.z) || rand() < 30000) {
                f->turn *= 2.0f;
                if (fabsf(f->turn) < 0.01f) {
                    f->turn = f->turn < 0.0f ? -0.01f : 0.01f;
                    f->turn *= 1.0f + 0.2f * rand_lfsr_unit();
                }
turn:
                f->speed = 20.0f;
                f->step = g_creature_turn_steps;
                f->state = 1;
            } else {
                f->speed *= 1.33f;
                f->turn = f->turn * 2.0f;
                f->state = 2;
            }
        } else if (f->state == 2) {
            if (ring_is_outside(t->pos.x, t->pos.z)) goto turn;
            f->speed *= 0.9f;
            f->turn *= 1.1f;
        }
    } else {
        if (f->state != 0 && f->state <= 2) {
            f->speed = 3.5f / (50.0f + 30.0f * rand_lfsr_unit());
            f->state = 0;
            f->step = g_creature_walk_steps;
        } else if (f->state == 0 && rand() < 128) {
            f->step = g_creature_turn_steps;
            f->state = 3;
            f->lift = -1.0f;
        }
    }
    dx += dz;
    dx = dx - math_floor(dx);
    if (t->pos.y > 0.15f) t->pos.y -= 0.01f;
    else t->pos.y = 0.003f + 0.004f * (math_sin_turns(dx) + 1.0f);
    roll = f->rot.z;
    math_mtx_rot_zyx((float *)&f->front, f->rot.x, f->rot.y, roll);
    f->at.x = t->pos.x;
    f->at.y = t->pos.y;
    f->at.z = t->pos.z;
    math_load_matrix_and_translate(g_render_state.view, g_vec4_origin);
    ftrv((float *)&t->pos, (float *)&f->view);
    if (f->view.z > 0.3f) {
        float phase = f->phase, w;
        int a, b, n, curve;
        float *from, *to, *out;
        int *sq, *free;
        int end;
        register int kept;

        phase -= (0.8f + (rand() & 0x7FFF) * (0.4f / 32767.0f)) / f->step->time;
        if (phase <= 0.0f) {
            f->step++;
            phase = 1.0f;
            if (f->step->from == 255) f->step -= f->step->to;
        }
        f->phase = phase;
        a = f->step->from;
        last = f->step->to;
        b = last;
        if (phase > 0.5f) f->skin->image = parts->image[a];
        else f->skin->image = parts->image[b];
        from = parts->shape[a];
        to = parts->shape[b];
        out = f->vertices;
        w = 1.0f - phase;
        shape = f->step->curve;
        curve = shape;
        if (curve != 127) {
            float k = curve * (1.0f / 127.0f);

            if (curve >= 0) {
                k = 1.0f - k;
                w *= k;
            } else {
                k = -k;
                w = k + w * (1.0f - k);
            }
            phase = 1.0f - w;
        }
        n = f->skin->points + f->skin->normals;
        while (n > 0) {
            out[3] = from[3] * phase + to[3] * w;
            out[2] = from[2] * phase + to[2] * w;
            out[1] = from[1] * phase + to[1] * w;
            out[0] = from[0] * phase + to[0] * w;
            to += 4;
            from += 4;
            out += 4;
            n = n - 1;
        }
        f->skin->vertices = (int)f->vertices;
        t->image = f->skin->image;
        t->points = f->skin->points;
        math_load_mtx_product(&g_fighter_models[0].model, (float *)&f->front);
        render_project_points(f->vertices, g_render_state.scale, f->skin->points, 0.98f);
        free = &g_render_state.list->free;
        *(int *)0xff000038 = *(int *)0xff00003c = (unsigned)*free >> 24;
        sq = (int *)(*free & 0x3ffffff | 0xe0000000);
        sq[0] = 0x81800040;
        sq[1] = 0x20000000;
        prefetch(sq);
        sq += 8;
        end = model_emit_shadow_strips(sq, f->skin->image, g_render_state.scale, -1);
        kept = 0xfc000000;
        kept &= *free;
        end &= 0x3ffffff;
        kept |= end;
        *free = kept;
    }
    if (live) {
        int *life[2];
        int timer = g_match_scene_time;
        int n, i;
        float dy;

        life[0] = g_battle_mode_work.life[0];
        life[1] = g_battle_mode_work.life[1];
        n = f->target;
        if (f->bite == 0.0f) {
            for (i = 0; i < 2; i = i + 1) {
                Fighter *g = &g_fighters[i];

                if (timer > 56 && (n == 0 || i != n - 1) && parts->cool[i] <= 0.0f && *life[i] == 0 && !g->down && !g->airborne) {
                    float d = math_distance_3d(&t->pos, &g_fighter_models[i].rig->bone[16].pos);

                    if (0) /* SHC regalloc barrier */ d = i;
                    if (d < 0.8f) {
                        if (i == 0) {
                            if (d > math_distance_3d(&t->pos, &g_fighter_models[1].rig->bone[16].pos)) i = 1;
                        }
                        f->bite = i == 0 ? 0.01f : -0.01f;
                        sound_play_se(3, 47, 387, -1);
                    }
                }
            }
        } else {
            float d = fabsf(f->bite);
            int side = f->bite < 0.0f;
            Vec4 *p = &g_fighter_model_bones[side].rig->bone[16].pos;
            int *own = life[side];
            float k;

            if (d < 10.0f) {
                k = math_sin_turns(d * 0.025f);
                t->pos.x += (p->x - t->pos.x) * k;
                t->pos.y += (p->y - t->pos.y) * k;
                t->pos.z += (p->z - t->pos.z) * k;
                step = 0.2f / 32767.0f;
                d += 0.9f + (rand() & 0x7FFF) * step;
                f->bite = (side == 0 ? 1.0f : -1.0f) * d;
                if (d >= 10.0f) {
                    if (*own == 0) {
                        if (parts->cool[side] <= 0.0f) {
                            *own = 3120;
                            parts->cool[side] = 780.0f;
                        }
                        sound_play_se(3, 47, 400, -1);
                    }
                }
            } else {
                k = 0.85f;
                t->pos.x += (p->x - t->pos.x) * k;
                t->pos.y += (p->y - t->pos.y) * k;
                t->pos.z += (p->z - t->pos.z) * k;
                if ((rand() & 31) == 5) sound_play_se(3, 47, 384 + (unsigned char)rand(), -1);
                d += 0.9f + (rand() & 0x7FFF) * (0.2f / 32767.0f);
                f->bite = (side == 0 ? 1.0f : -1.0f) * d;
                if (d > 130.0f) {
                    f->bite = 0.0f;
                    f->target = (side ^ 1) + 1.9999f;
                } else f->target = side + 1.5f;
            }
        }
        dy = -0.05f;
        if (t->shadow) {
            Task *s;
            Shade *shade;
            unsigned char *color;

            s = t->next;
            n = f->target;
            shade = (Shade *)s->work;
            s->pos.x = shade->at.x = t->pos.x;
            s->pos.y = shade->at.y = t->pos.y + dy;
            s->pos.z = shade->at.z = t->pos.z;
            color = g_creature_shadow_colors[n];
            shade->r = color[2];
            shade->g = color[1];
            shade->b = color[0];
        }
        {
            float *c = parts->cool;
            int **p, **q = life;

            for (p = life; p < life + 2; p++, c++, q++) {
                if (**p > 0) *q = *q - 1;
                *c -= 1.0f;
            }
        }
        g_camera_sway_pitch = dy;
        f->at.x = t->pos.x;
        f->at.y = t->pos.y;
        f->at.z = t->pos.z;
    }
}
