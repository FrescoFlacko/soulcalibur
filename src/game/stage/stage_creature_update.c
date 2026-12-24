/* @unit 8c071f40-8c072ea0 -round=zero -speed */
/* Moves the creature that shows itself in the background of the fire cavern. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    float m[4][4];
} Matrix;
typedef struct {
    int image;
    int vertices;
    unsigned short points, normals;
} Skin;
typedef struct {
    unsigned char from, to, time;
    signed char curve;
} Step;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short shadow, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos; /* 0x20 */
    int unk_30, unk_34, image, points, work[1];
} Task;
typedef struct {
    char unk_00[84];
    unsigned char b, g, r, a;
    char unk_58[12];
    Vec4 at;
} Shade;
typedef struct {
    int unk_00;
    float *shape[4]; /* 0x04 */
    int image[4]; /* 0x14 */
    int unk_24[17];
    float cool[2]; /* 0x68 */
} Parts;
typedef struct {
    int unk_00[2];
    Vec4 front; /* 0x08 */
    float unk_18[8];
    Vec4 at; /* 0x38 */
    Skin *skin; /* 0x48 */
    int unk_4C[2];
    Vec3 rot; /* 0x54 */
    int unk_60;
    float turn; /* 0x64 */
    int unk_68[7];
    float drag, speed, lift, target; /* 0x84 */
    int unk_94;
    float phase; /* 0x98 */
    Step *step; /* 0x9C */
    int state; /* 0xA0 */
    float *vertices; /* 0xA4 */
    Vec4 view; /* 0xA8 */
    float bite; /* 0xB8 */
    int ticks; /* 0xBC */
} Creature;
typedef struct {
    int unk_00[8];
} Wall0;
typedef struct {
    int unk_00[7];
    float x;
    float z;
    int unk_24;
} Wall;
typedef struct {
    char unk_0000[23960];
    int active;
    char unk_5D9C[7868];
    int reaction;
    char unk_7C5C[12];
    int lying, airborne;
    char unk_7C70[34524 - 31856];
} Fighter;
typedef struct {
    float turn[3][4];
    Vec4 pos;
} Bone;
typedef struct {
    Bone bone[17];
} Rig;
typedef struct {
    char unk_000[468];
    Rig *rig;
    int unk_1D8;
    int model;
    char unk_1E0[17884 - 480];
} Player;
typedef struct {
    int unk_00;
    int free;
} List;
typedef struct {
    int unk_00[19];
    int scale;
    int unk_50;
    int view[424];
    List *list;
} Drawing;
typedef struct {
    int unk_00[160];
    int life[2][16];
} Select;

extern Task *g_task_current;
extern Creature *g_task_current_work;
extern Fighter g_fighters[2];
extern Player g_fighter_models[2];
extern struct {
    Rig *rig;
    char unk_04[17884 - 4];
} g_fighter_model_bones[2];
extern Drawing g_render_state;
extern Select g_battle_mode_work;
extern int g_match_scene_time;
extern Step g_creature_walk_steps[], g_creature_turn_steps[];
extern unsigned char g_creature_shadow_colors[][4], g_vec4_origin[];
extern float g_camera_sway_pitch;
extern int rand(void);
extern int mission_has_deadly_rats(void);
extern float math_floor(float), math_sin_turns(float), math_get_last_cos(void),
    rand_lfsr_unit(void);
extern int ring_is_outside(float x, float z), ring_find_crossed_edge(float x, float z);
extern Wall *ring_get_edges(void);
extern float ring_edge_distance(float x, float z), math_hypot_2d(float x, float z),
    math_distance_3d(Vec4 *, Vec4 *);
extern void math_mtx_rot_zyx(float *, float, float, float);
extern void math_load_matrix_and_translate(int *, unsigned char *),
    math_load_mtx_product(int *, float *);
extern void render_project_points(float *, int, int, float);
extern int model_emit_shadow_strips(int *, int, int, int);
extern void sound_play_se(int, int, int, int);

#define RANGE(a, b) ((a) + (rand() & 0x7FFF) * (((b) - (a)) / 32767.0f))

#define TURN_RANGE (0.0765f / 32767.0f)
#define PHASE_STEP_RANGE (0.4f / 32767.0f)
#define SQ_AREA 0xe0000000
#define FRAMES_LEAST 50.0f
#define FRAMES_RANGE 30.0f
#define TARGET_STEP_RANGE 0.023f
#define TURN_OFFSET (-0.0273606778f)
#define TARGET_LEAST 0.9999f
#define POS_X_STEP_SCALE 0.1f
#define POS_Z_STEP_SCALE 0.1f
#define LIFT_STEP_RANGE 0.075f
#define TURN_KEEP_RANGE 0.2f
#define SPEED_GROWTH 1.33f
#define SPEED_KEEP 0.9f
#define TURN_GROWTH 1.1f
#define POS_Y_LIMIT 0.15f
#define POS_Y_STEP 0.01f
#define POS_Y_LEAST 0.003f
#define POS_Y_SWAY 0.004f
#define VIEW_Z_LIMIT 0.3f
#define PHASE_STEP_LEAST 0.8f
#define TIMER_LIMIT 56
#define RAT_BITE_OFFSET 0.01f
#define CREATURE_RAT_BITE_OFFSET (-0.01f)
#define COOL 780.0f
#define RAT_TARGET_OFFSET 1.9999f
#define CREATURE_RAT_TARGET_OFFSET 1.5f

/* Moves and draws one rat of the fire cavern. It wanders in short runs, turns back at the ring and near fighters, and
 * now and then stops to sit up. Its body is blended from two shapes of the current step and drawn with a shadow. In
 * the mission with deadly rats it also hunts: it leaps at a fighter, hangs on for a while and gives the poison. */
void stage_creature_update(void)
{
    unsigned shape;
    float step, roll, angle;
    unsigned last;
    Task *task = g_task_current;
    Creature *rat = g_task_current_work;
    Task *parent = task->parent;
    int live = mission_has_deadly_rats();
    Parts *parts;
    float dir_x, dir_z, ahead_x, ahead_z;
    int hit;

    /* Turn and slow down; a run that has ended starts a new one. */
    rat->ticks = rat->ticks - 1;
    parts = (Parts *)parent->work;
    rat->rot.y += rat->turn;
    rat->rot.y -= math_floor(rat->rot.y);
    angle = rat->rot.y + -SC_QUARTER_TURN;
    dir_x = math_sin_turns(angle);
    dir_z = math_get_last_cos();
    dir_x *= rat->speed;
    dir_z *= rat->speed;
    rat->speed -= rat->drag;
    if (rat->speed < 0.0f) {
        rat->speed = 4.5f / (FRAMES_LEAST + FRAMES_RANGE * rand_lfsr_unit());
        if ((int)rat->target) {
            int n = rat->target + -1.0f;
            Fighter *g = &g_fighters[n];
            Player *p;
            float v[4];
            float d;

            if (g->lying || g->reaction || g->airborne) {
            } else
                rat->target -= TARGET_STEP_RANGE * rand_lfsr_unit();
            p = (Player *)(n * sizeof(Player));
            p = (Player *)((int)g_fighter_models + (int)p);
            v[0] = p->rig->bone[1].pos.x - task->pos.x;
            v[2] = p->rig->bone[1].pos.z - task->pos.z;
            v[1] = task->pos.y;
            v[3] = 0.0f;
            d = fipr((float *)&rat->front, &v[0]);
            if (d < -0.7f)
                rat->turn = RANGE(-0.01f, 0.01f);
            else
                rat->turn = (TURN_OFFSET + (rand() & SC_RAND_MAX) * (TURN_RANGE)) *
                            (rat->ticks & 1024 ? 0.875f : -0.875f);
            n += 1;
            if ((int)rat->target != n)
                rat->target = 0.0f;
        } else {
            if ((rand() & SC_RAND_MAX) * (1.0f / SC_RAND_MAX_F) < 0.015625f)
                rat->target = TARGET_LEAST + 2.0f * rand_lfsr_unit();
            else
                rat->target = 0.0f;
            rat->turn = RANGE(-0.02f, 0.02f);
        }
    }
    {
        float x = task->pos.x, z = task->pos.z;

        if (ring_is_outside(x, z)) {
            Wall *w = ring_get_edges();
            float d;

            w = w + ring_find_crossed_edge(x, z);
            d = fabsf(ring_edge_distance(x, z));
            task->pos.x = x + d * w->x;
            task->pos.z = z + d * w->z;
        }
    }
    /* State 0 is walking, 1 turning away, 2 startled and 3 sitting up. Look ahead in the direction of the run. */
    if (rat->state == 3) {
        task->pos.x += dir_x * POS_X_STEP_SCALE;
        task->pos.z += dir_z * POS_Z_STEP_SCALE;
        ahead_x = task->pos.x + 2.0f * dir_x;
        ahead_z = task->pos.z + 2.0f * dir_z;
        rat->lift += LIFT_STEP_RANGE * rand_lfsr_unit();
        if (rat->lift > 0.0f) {
            rat->state = 0;
            rat->step = g_creature_walk_steps;
        }
    } else if (rat->state != 1) {
        task->pos.x += dir_x;
        task->pos.z = task->pos.z + dir_z;
        ahead_x = task->pos.x + 40.0f * dir_x;
        ahead_z = task->pos.z + 40.0f * dir_z;
    } else {
        ahead_x = task->pos.x + dir_x * 0.1f;
        ahead_z = task->pos.z + dir_z * 0.1f;
    }
    hit = ring_is_outside(ahead_x, ahead_z);
    if (!live && !hit) {
        Fighter *g = g_fighters;
        Player *p = g_fighter_models;

        for (; g < g_fighters + 2; g = g + 1, p = p + 1) {
            if (g->active) {
                Bone *joint = &p->rig->bone[13];

                if (math_hypot_2d(joint->pos.x - ahead_x, joint->pos.z - ahead_z) < 1.0f) {
                    hit++;
                } else {
                }
            }
        }
    }
    /* Something is in the way: turn round. */
    if (hit) {
        if (rat->state == 0 || rat->state == 3) {
            if (ring_is_outside(task->pos.x, task->pos.z) || rand() < 30000) {
                rat->turn *= 2.0f;
                if (fabsf(rat->turn) < 0.01f) {
                    rat->turn = rat->turn < 0.0f ? -0.01f : 0.01f;
                    rat->turn *= 1.0f + TURN_KEEP_RANGE * rand_lfsr_unit();
                }
            turn:
                rat->speed = 20.0f;
                rat->step = g_creature_turn_steps;
                rat->state = 1;
            } else {
                rat->speed *= SPEED_GROWTH;
                rat->turn = rat->turn * 2.0f;
                rat->state = 2;
            }
        } else if (rat->state == 2) {
            if (ring_is_outside(task->pos.x, task->pos.z))
                goto turn;
            rat->speed *= SPEED_KEEP;
            rat->turn *= TURN_GROWTH;
        }
    } else {
        if (rat->state != 0 && rat->state <= 2) {
            rat->speed = 3.5f / (FRAMES_LEAST + FRAMES_RANGE * rand_lfsr_unit());
            rat->state = 0;
            rat->step = g_creature_walk_steps;
        } else if (rat->state == 0 && rand() < 128) {
            rat->step = g_creature_turn_steps;
            rat->state = 3;
            rat->lift = -1.0f;
        }
    }
    dir_x += dir_z;
    dir_x = dir_x - math_floor(dir_x);
    if (task->pos.y > POS_Y_LIMIT)
        task->pos.y -= POS_Y_STEP;
    else
        task->pos.y = POS_Y_LEAST + POS_Y_SWAY * (math_sin_turns(dir_x) + 1.0f);
    /* Place the body. */
    roll = rat->rot.z;
    math_mtx_rot_zyx((float *)&rat->front, rat->rot.x, rat->rot.y, roll);
    rat->at.x = task->pos.x;
    rat->at.y = task->pos.y;
    rat->at.z = task->pos.z;
    math_load_matrix_and_translate(g_render_state.view, g_vec4_origin);
    ftrv((float *)&task->pos, (float *)&rat->view);
    if (rat->view.z > VIEW_Z_LIMIT) {
        float phase = rat->phase, w;
        int a, joint, n, curve;
        float *from, *to, *out;
        int *store_queue, *free;
        int end;
        register int kept;

        /* Blend the shapes of two steps and draw. */
        phase -= (PHASE_STEP_LEAST + (rand() & SC_RAND_MAX) * (PHASE_STEP_RANGE)) / rat->step->time;
        if (phase <= 0.0f) {
            rat->step++;
            phase = 1.0f;
            if (rat->step->from == 255)
                rat->step -= rat->step->to;
        }
        rat->phase = phase;
        a = rat->step->from;
        last = rat->step->to;
        joint = last;
        if (phase > 0.5f)
            rat->skin->image = parts->image[a];
        else
            rat->skin->image = parts->image[joint];
        from = parts->shape[a];
        to = parts->shape[joint];
        out = rat->vertices;
        w = 1.0f - phase;
        shape = rat->step->curve;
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
        n = rat->skin->points + rat->skin->normals;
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
        rat->skin->vertices = (int)rat->vertices;
        task->image = rat->skin->image;
        task->points = rat->skin->points;
        math_load_mtx_product(&g_fighter_models[0].model, (float *)&rat->front);
        render_project_points(rat->vertices, g_render_state.scale, rat->skin->points, 0.98f);
        free = &g_render_state.list->free;
        *(int *)0xff000038 = *(int *)0xff00003c = (unsigned)*free >> 24;
        store_queue = (int *)(*free & SC_SQ_ADDRESS_MASK | SQ_AREA);
        store_queue[0] = 0x81800040;
        store_queue[1] = 0x20000000;
        prefetch(store_queue);
        store_queue += 8;
        end = model_emit_shadow_strips(store_queue, rat->skin->image, g_render_state.scale, -1);
        kept = SC_SQ_KEEP_MASK;
        kept &= *free;
        end &= SC_SQ_ADDRESS_MASK;
        kept |= end;
        *free = kept;
    }
    /* The deadly rats of the mission: leap at a fighter that is near, then hang on to the leg. */
    if (live) {
        int *life[2];
        int timer = g_match_scene_time;
        int n, i;
        float dy;

        life[0] = g_battle_mode_work.life[0];
        life[1] = g_battle_mode_work.life[1];
        n = rat->target;
        if (rat->bite == 0.0f) {
            for (i = 0; i < 2; i = i + 1) {
                Fighter *g = &g_fighters[i];

                if (timer > TIMER_LIMIT && (n == 0 || i != n - 1) && parts->cool[i] <= 0.0f &&
                    *life[i] == 0 && !g->lying && !g->airborne) {
                    float d = math_distance_3d(&task->pos, &g_fighter_models[i].rig->bone[16].pos);

                    if (0) /* SHC regalloc barrier */
                        d = i;
                    if (d < 0.8f) {
                        if (i == 0) {
                            if (d > math_distance_3d(&task->pos,
                                                     &g_fighter_models[1].rig->bone[16].pos))
                                i = 1;
                        }
                        rat->bite = i == 0 ? RAT_BITE_OFFSET : CREATURE_RAT_BITE_OFFSET;
                        sound_play_se(SC_SE_BANK_MENU, 47, 387, -1);
                    }
                }
            }
        } else {
            float d = fabsf(rat->bite);
            int side = rat->bite < 0.0f;
            Vec4 *p = &g_fighter_model_bones[side].rig->bone[16].pos;
            int *own = life[side];
            float k;

            if (d < 10.0f) {
                k = math_sin_turns(d * 0.025f);
                task->pos.x += (p->x - task->pos.x) * k;
                task->pos.y += (p->y - task->pos.y) * k;
                task->pos.z += (p->z - task->pos.z) * k;
                step = 0.2f / SC_RAND_MAX_F;
                d += 0.9f + (rand() & SC_RAND_MAX) * step;
                rat->bite = (side == 0 ? 1.0f : -1.0f) * d;
                if (d >= 10.0f) {
                    if (*own == 0) {
                        if (parts->cool[side] <= 0.0f) {
                            *own = 3120;
                            parts->cool[side] = COOL;
                        }
                        sound_play_se(SC_SE_BANK_MENU, 47, 400, -1);
                    }
                }
            } else {
                k = 0.85f;
                task->pos.x += (p->x - task->pos.x) * k;
                task->pos.y += (p->y - task->pos.y) * k;
                task->pos.z += (p->z - task->pos.z) * k;
                if ((rand() & SC_ROLL_32) == 5)
                    sound_play_se(SC_SE_BANK_MENU, 47, 384 + (unsigned char)rand(), -1);
                d += 0.9f + (rand() & SC_RAND_MAX) * (0.2f / SC_RAND_MAX_F);
                rat->bite = (side == 0 ? 1.0f : -1.0f) * d;
                if (d > 130.0f) {
                    rat->bite = 0.0f;
                    rat->target = (side ^ 1) + RAT_TARGET_OFFSET;
                } else
                    rat->target = side + CREATURE_RAT_TARGET_OFFSET;
            }
        }
        dy = -0.05f;
        if (task->shadow) {
            Task *shadow_task;
            Shade *shade;
            unsigned char *color;

            shadow_task = task->next;
            n = rat->target;
            shade = (Shade *)shadow_task->work;
            shadow_task->pos.x = shade->at.x = task->pos.x;
            shadow_task->pos.y = shade->at.y = task->pos.y + dy;
            shadow_task->pos.z = shade->at.z = task->pos.z;
            color = g_creature_shadow_colors[n];
            shade->r = color[2];
            shade->g = color[1];
            shade->b = color[0];
        }
        {
            float *c = parts->cool;
            int **p, **time_slot = life;

            for (p = life; p < life + 2; p++, c++, time_slot++) {
                if (**p > 0)
                    *time_slot = *time_slot - 1;
                *c -= 1.0f;
            }
        }
        g_camera_sway_pitch = dy;
        rat->at.x = task->pos.x;
        rat->at.y = task->pos.y;
        rat->at.z = task->pos.z;
    }
}
