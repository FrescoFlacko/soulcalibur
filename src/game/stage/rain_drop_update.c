/* @unit 8c06b700-8c06bfc0 -round=zero -speed */
#include "game/sh4_math.h"
typedef struct Task {
    struct Task *next, *prev, *parent;
    char unk_0C[20];
    float x, y, z, w;
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
typedef struct {
    char unk_00[0x34];
    float low[2], high[2];              /* 0x34 */
    int texture;                        /* 0x44 */
    char packet[0x4C];
    Task *rings, *dust, *splashes;      /* 0x94 */
    float fade;                         /* 0xA0 */
} Scene;
typedef struct { Task task; Scene scene; } Owner;
typedef struct {
    char unk_00[8]; float turn; char unk_0C[20];
    float u, v, sx, sy, sz;
    unsigned char ta_list, reload_view, on_ground, flip, wide_uvs, fade_ease;
    short frame;
    void *packet;
    int texture;
    char unk_44[76];
    float time;
} Puff;
typedef struct {
    int rot_x; float phase; int rot_z; short ta_list; unsigned char rotation_mode, fade_ease, point_count, own_uvs, own_points, shadow_alpha;
    int unk_14; unsigned color; char unk_1C[20]; void *shape;
} Ring;
typedef struct {
    int unk_00;
    float depth;
    int unk_08[2];
    Vec4 trail[3];                      /* 0x10 */
    int unk_40[15];
    Vec3 speed;                         /* 0x7C */
    int unk_88;
    int over_hole;                      /* 0x8C */
} Drop;
typedef struct { Vec4 at[3]; } Trail;
typedef struct { float m[3][4]; float x, y, z, w; } Bone;
typedef struct { Bone *bones; char unk_04[0x45d8]; } Skeleton;
typedef struct { char unk_00[0x5d98]; int active; char unk_5D9C[0x86dc - 0x5d9c]; } Fighter;
typedef struct { int bone; float radius, height; int unk_0C; } Hit;
typedef union { unsigned int u; unsigned char b[4]; } Colour;
typedef struct { int x, y, z; } Vec3Bits;
typedef struct { unsigned int cmd; Vec3 at; float u, v; unsigned int colour; int unk_1C; } Vertex;
extern Task *g_task_current;
extern Drop *g_task_current_work;
extern int g_task_paused;
extern Skeleton g_fighter_model_bones[];
extern Fighter g_fighters[];
extern Vec3 g_wind_vector;
extern Hit g_rain_hit_spheres[];
extern Vec4 *g_render_scratch;
extern unsigned char g_rain_drop_strip_order[];
extern Colour g_rain_drop_vertex_colors[];
extern unsigned int g_rain_drop_vertex_commands[];
extern Vertex *g_task_sq_ptr;
extern int math_point_in_cylinder(float *at, float *point, float radius, float low, float high);
extern float math_distance_3d(float *a, float *b);
extern float g_stage_effect_depth;
extern char k_task_name_rain_ground_splash[], k_task_name_rain_ripple[], k_task_name_rain_body_splash[], g_rain_ripple_quad_points[], g_smoke_puff_images[];
extern Task *task_create(int, int, void (*)(void), char *);
extern int rand_lfsr(void);
extern void rain_splash_update(void), rain_body_splash_update(void), rain_ripple_update(void);
extern float rand_lfsr_unit(void);
extern int ring_is_outside(float x, float z), rand(void);
extern void task_destroy(Task *task, int how), render_project_points(Vec4 *from, Vec4 *to, int n, float scale);
/* Starts a puff of dust where `at` is, turned as `way` says. */
void rain_spawn_ground_splash(Task *at, Vec3 *way)
{
    Task *saved = g_task_current, *t;
    Task *parent = at->parent;
    Scene *s = (Scene *)(parent + 1);
    Puff *p;
    g_task_current = s->dust;
    t = task_create(2, 1, rain_splash_update, k_task_name_rain_ground_splash);
    if (t) {
        p = (Puff *)(t + 1);
        t->x = at->x;
        t->y = at->y;
        t->z = at->z;
        t->w = 1.0f;
        p->u = p->v = 30.749997f;
        p->sx = p->sy = 1.0f;
        if (t->y < 0.0f) p->sz = g_stage_effect_depth;
        else p->sz = 1.0f;
        p->ta_list = 2;
        p->on_ground = 1;
        p->flip = rand_lfsr() & 1;
        p->packet = s->packet;
        p->texture = s->texture;
        p->turn = way->y;
    }
    g_task_current = saved;
}
/* Starts a ring where `at` is. */
void rain_spawn_ripple(Task *at, Vec3 *way)
{
    Task *saved = g_task_current, *t;
    Ring *r;
    Scene *s = (Scene *)(at->parent + 1);
    g_task_current = s->rings;
    t = task_create(4, 1, rain_ripple_update, k_task_name_rain_ripple);
    if (t) {
        r = (Ring *)(t + 1);
        t->x = at->x;
        t->y = at->y;
        t->z = at->z;
        t->w = 1.0f;
        r->phase = rand_lfsr_unit();
        r->ta_list = 2;
        r->rotation_mode = 1;
        r->point_count = 3;
        r->own_points = 1;
        r->color = 0xffffff;
        r->shape = g_rain_ripple_quad_points;
    }
    g_task_current = saved;
}
/* Starts one of four splashes where `at` is, turned as `way` says. */
void rain_spawn_body_splash(Task *at, Vec3 *way)
{
    Task *saved = g_task_current, *t;
    Puff *p;
    Scene *s = (Scene *)(at->parent + 1);
    g_task_current = s->splashes;
    t = task_create(2, 1, rain_body_splash_update, k_task_name_rain_body_splash);
    if (t) {
        p = (Puff *)(t + 1);
        t->x = at->x;
        t->y = at->y;
        t->z = at->z;
        t->w = 1.0f;
        p->time = 15.99f;
        p->u = p->v = 13.529999f;
        p->sx = p->sy = 0.2f;
        if (t->y < 0.0f) p->sz = g_stage_effect_depth;
        else p->sz = 1.5f;
        p->ta_list = 2;
        p->flip = rand_lfsr() & 3;
        p->frame = 15;
        p->wide_uvs = 1;
        p->turn = way->y;
        p->texture = (int)g_smoke_puff_images;
    }
    g_task_current = saved;
}
#pragma inline_asm(project)
static int project(const float *from, Vec4 *to)
{
    FMOV.S  @R4+,FR0
    FMOV.S  @R4+,FR1
    FMOV.S  @R4+,FR2
    FLDI1   FR3
    MOVA    L9901,R0
    FTRV    XMTRX,FV0
    FMOV.S  @R0+,FR4
    FMOV.S  @R0+,FR5
    FLDI0   FR7
    FLDI1   FR6
    FCMP/GT FR7,FR2
    BT      L9902
    FMOV.S  @R0,FR6
    FMUL    FR6,FR0
    FMUL    FR6,FR1
    MOV     #1,R0
    BRA     L9903
    ADD     #12,R5
L9901:
    .DATA.L H'43A00000
    .DATA.L H'43700000
    .DATA.L H'7F800000
L9902:
    FDIV    FR2,FR6
    MOV     #0,R0
    FMUL    FR6,FR0
    FMUL    FR6,FR1
    FADD    FR4,FR0
    FADD    FR5,FR1
    ADD     #12,R5
L9903:
    FMOV.S  FR6,@-R5
    FMOV.S  FR1,@-R5
    FMOV.S  FR0,@-R5
}
/* 1 / sqrt(x * x + y * y) */
#pragma inline_asm(over_length)
static float over_length(float x, float y)
{
    FLDI0   FR6
    FLDI0   FR7
    FIPR    FV4,FV4
    FSRRA   FR7
    FMOV    FR7,FR0
}
/* One drop of rain: moves it, ends it in a splash, or draws its streak. */
void rain_drop_update(void)
{
    Task *self = g_task_current;
    Drop *drop = g_task_current_work;
    float one = 1.0f;
    float z;
    int i;
    if (!g_task_paused) {
        int kind;
        float reach;
        Vec3 *wind;
        Scene *scene;
        wind = &g_wind_vector;
        kind = 0;
        scene = (Scene *)self->parent; scene = (Scene *)((Task *)scene + 1);
        reach = one;
while (0) ; /* SHC regalloc barrier */
        i = 0;
        do {
            Bone *bones = g_fighter_model_bones[i].bones;
            if (g_fighters[i].active && math_point_in_cylinder(&bones[3].x, &self->x, reach, scene->low[i], scene->high[i])) {
                Hit *hit;
                int bone;
                hit = g_rain_hit_spheres;
                bone = hit->bone;
                for (; bone >= 0; hit++, bone = hit->bone) {
                    if (math_distance_3d(&bones[bone].x, &self->x) < hit->radius) {
int above = (int)(self->y - (bones + bone)->y); int radius = (int)hit->radius; float h = above, r = radius;
/* SHC regalloc barrier */
if (0) h += one; if (h > r * 0.7f) { if (0) h *= 0.9f; if (h > r * 0.9f) kind = 3; else kind = 2; } else {
                            kind = 1;
                        }
if (0) one += 0.7f; /* SHC regalloc barrier */
                        break;
                    }
                }
        if (0) reach = z; /* SHC regalloc barrier */
                if (kind) {
                    rain_spawn_body_splash(self, (Vec3 *)drop);
                    goto end;
                }
            }
        } while (++i < 2);
if (0) wind++; /* SHC regalloc barrier */
        { Vec4 *p;
        p = drop->trail; p[0].x = p[1].x;
        p = drop->trail; p[0].y = p[1].y;
        p = drop->trail; p[0].z = p[1].z;
        p = drop->trail; p[1].x = p[2].x;
        p = drop->trail; p[1].y = p[2].y;
        p = drop->trail; p[1].z = p[2].z;
        }
        drop->trail[2].x = self->x;
        drop->trail[2].y = self->y;
        drop->trail[2].z = self->z;
        drop->speed.x = (drop->speed.x + wind->x * 0.005f) * 0.98828125f;
        if (0) self++; /* SHC regalloc barrier */
    drop->speed.z = (drop->speed.z + wind->z * 0.005f) * 0.98828125f;
        drop->speed.y += rand_lfsr_unit() * 0.07f - 0.03f;
        self->x -= drop->speed.x * 0.125f;
        self->y -= drop->speed.y * 0.25f;
        self->z -= drop->speed.z * 0.125f;
        if (!drop->over_hole) {
            if (self->y < 0.05f) {
                if (ring_is_outside(self->x, self->z)) {
                    drop->over_hole = 1;
                } else {
                    self->y = 0.0f;
                    if (scene->fade < (rand() & 0x7fff) * 3.051851e-05f) {
                        rain_spawn_ground_splash(self, (Vec3 *)drop);
                    } else {
                        rain_spawn_ripple(self, (Vec3 *)drop);
                    }
                    goto end;
                }
            }
        } else if (self->y < -0.94f) {
            rain_spawn_ground_splash(self, (Vec3 *)drop);
        end:
            task_destroy(self, 0);
            return;
        }
    }
    {
        Vec4 *at = g_render_scratch;
        if (project(&self->x, at)) return;
        if (at->z < 2.0f) {
            Vec4 *top = at + 1, *mid = at + 2, *left = at + 3, *right = at + 4;
            float dx, dy, scale;
            int alpha;
            unsigned char *index;
            Vertex *v;
            top->x = drop->trail[0].x;
            top->y = drop->trail[0].y;
            top->z = drop->trail[0].z;
            top->w = one;
            mid->x = self->x + (top->x - self->x) * 0.15f;
            mid->y = self->y + (top->y - self->y) * 0.15f;
            mid->z = self->z + (top->z - self->z) * 0.15f;
            if (0) left->x = 0.0f; /* SHC regalloc barrier */
            mid->w = one;
            render_project_points(top, top, 2, one);
            z = at->z;
            dx = top->x - at->x;
            if (0) dx += dx; /* SHC regalloc barrier */
    dy = at->y - top->y;
            scale = over_length(dy, dx) * (one += z * 1.1f);
            dy *= scale;
            dx *= scale;
            left->x = mid->x + dy;
            right->x = mid->x - dy;
            left->y = mid->y + dx;
            right->y = mid->y - dx;
            left->z = right->z = mid->z;
            alpha = (int)(z * 255.0f + 33.0f);
            if (alpha > 68) alpha = 68;
            drop->depth = at->z;
            index = g_rain_drop_strip_order;
            v = g_task_sq_ptr;
            g_rain_drop_vertex_colors[2].b[3] = g_rain_drop_vertex_colors[3].b[3] = g_rain_drop_vertex_colors[4].b[3] = alpha;
            /* SHC regalloc barrier */
            { int count; int n; Vec3Bits *p; count = 8; do { while (0) count += count; n = *index++; p = (Vec3Bits *)&at[n]; v->cmd = g_rain_drop_vertex_commands[n]; v->colour = *(int *)&g_rain_drop_vertex_colors[n]; ((Vec3Bits *)&v->at)->x = p->x; ((Vec3Bits *)&v->at)->y = p->y; ((Vec3Bits *)&v->at)->z = p->z; prefetch(v); v++;
                n = *index++; p = (Vec3Bits *)&at[n]; v->cmd = g_rain_drop_vertex_commands[n]; v->colour = *(int *)&g_rain_drop_vertex_colors[n]; ((Vec3Bits *)&v->at)->x = p->x; ((Vec3Bits *)&v->at)->y = p->y; ((Vec3Bits *)&v->at)->z = p->z; prefetch(v); v++;
                n = *index++; p = (Vec3Bits *)&at[n]; v->cmd = g_rain_drop_vertex_commands[n]; v->colour = *(int *)&g_rain_drop_vertex_colors[n]; ((Vec3Bits *)&v->at)->x = p->x; ((Vec3Bits *)&v->at)->y = p->y; ((Vec3Bits *)&v->at)->z = p->z; prefetch(v); v++;
                n = *index++; p = (Vec3Bits *)&at[n]; v->cmd = g_rain_drop_vertex_commands[n]; v->colour = *(int *)&g_rain_drop_vertex_colors[n]; ((Vec3Bits *)&v->at)->x = p->x; ((Vec3Bits *)&v->at)->y = p->y; ((Vec3Bits *)&v->at)->z = p->z; prefetch(v); v++; count -= 4; } while (count); }
            g_task_sq_ptr = v;
        }
    }
}
