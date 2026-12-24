/* @unit 8c03d140-8c03da80 @fill 00 -round=zero -speed */
/* The moving parts of a fighter's model (whip, weapon eye), and drawing it. */
#include <machine.h>
#include "game/sc_ui_defs.h"

#define WEAPON_WITH_EYE 0x100 /* weapon kinds with a moving part */
#define WEAPON_FLEX_1 0x200 /* bends; the two kinds differ in length and softness */
#define WEAPON_FLEX_2 0x300

#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

#define QACR0 (*(int *)0xff000038)
#define QACR1 (*(int *)0xff00003c)

typedef struct {
    float x, y, z, w;
} Point;
typedef struct {
    Point side, up, front, at;
} Matrix;
typedef struct {
    int first, second;
} Color;
typedef struct {
    int count;
    Color color[1];
} Colors;
typedef struct {
    signed char flags, unk_01, unk_02, count;
} Strip;
typedef struct {
    int unk_00;
    Point *point; /* 0x04 */
    int unk_08;
    unsigned short count; /* 0x0C */
    unsigned short kind; /* 0x0E */
    int unk_10[2];
    short x, y, z; /* 0x18 */
    short parent; /* 0x1E */
} Part;
typedef struct {
    int unk_00[2];
    Colors *colors[2]; /* 0x08 */
    int kind; /* 0x10 */
    unsigned short points; /* 0x14 */
    unsigned short lights; /* 0x16 */
    Strip *strips; /* 0x18 */
    unsigned short parts; /* 0x1C */
    unsigned short unk_1E;
    Part part[1]; /* 0x20 */
} Mesh;
typedef struct {
    int unk_00[19];
    int scale; /* 0x4C */
    Color *lit; /* 0x50 */
    char unk_0054[0x6A0];
    int *lists; /* 0x6F4 */
} Drawing;
typedef struct {
    Matrix light;
    char unk_40[66];
    unsigned char shade, alpha;
} Skin;
typedef struct {
    int on;
    int speed;
    int side_time, front_time; /* 0x08 */
    float line; /* 0x10 */
    float side, front; /* 0x14 */
    float fade; /* 0x1C */
    float least; /* 0x20 */
    float fixed_line; /* 0x24 */
    float x; /* 0x28 */
    float side_swing, side_most; /* 0x2C */
    float y; /* 0x34 */
    float front_swing, front_most; /* 0x38 */
    float z; /* 0x40 */
} Sway;
typedef struct {
    float side, front;
} Lean;
typedef struct {
    Matrix unk_0000[12];
    Matrix neck;
    Matrix unk_0340[83];
    Matrix body[32];
} Bones;
typedef struct {
    Mesh *head, *body; /* 0x0000 */
    int unk_0008[2];
    Part *body_part; /* 0x0010 */
    char unk_0014[44];
    int texture[4]; /* 0x0040 */
    char unk_0050[0x160];
    int color; /* 0x01B0 */
    char unk_01B4[8];
    short mood; /* 0x01BC */
    short time; /* 0x01BE */
    short blink; /* 0x01C0 */
    short unk_01C2;
    float side, front; /* 0x01C4 */
    int unk_01CC;
    Skin *skin; /* 0x01D0 */
    Bones *joints; /* 0x01D4 */
    char unk_01D8[104];
    Color lit; /* 0x0240 */
    int unk_0248;
    Color colors[1]; /* 0x024C */
    char unk_0254[132];
    Sway sway; /* 0x02D8 */
    Point rest[1]; /* 0x031C */
    char unk_032C[17072];
} Model;
typedef struct {
    int pose;
    char unk_0004[0x86D8];
} Fighter;

#define OPEN(at) ((int *)(((QACR0 = QACR1 = (at) >> 24), (at)&0x3ffffff) | 0xe0000000))
extern Drawing g_render_state;
extern Model g_fighter_models[2];
extern int g_system_paused;
extern Lean g_model_head_lean_table[];
extern Fighter g_fighters_character[];
extern void math_mtx_rot_zyx(Matrix *, float, float, float);
extern void math_mtx_mul(Matrix *, Matrix *, Matrix *);
extern void math_mtx_rot_x(Matrix *, float);
extern int rand(void);
extern int model_emit_strips(int *, Strip **, int *, Color *, int);
extern void model_transform_mesh(Mesh *, Matrix *, Skin *);

/* Makes the loose part of a body trail behind its moves. */
void model_update_weapon_flex(void *draw, Model *model)
{
    Matrix *joint = model->joints->body;
    Sway *sway = &model->sway;
    Part *part = model->body->part;
    Matrix *neck;
    Point *from, *to;
    float x, y, z, side, front, line;
    float side_offset, front_offset, cosine, reach;
    int i;

    if (!sway->on)
        return;
    if (g_system_paused)
        return;
    neck = &model->joints->neck;
    {
        float now = joint->side.x + joint->at.x;
        x = sway->x;
        sway->x = now;
        x -= now;
    }
    {
        float now = joint->side.y + joint->at.y;
        y = sway->y;
        sway->y = now;
        y -= now;
    }
    {
        float now = joint->side.z + joint->at.z;
        z = sway->z - now;
        sway->z = now;
    }
    if (sway->fixed_line < 0.0f) {
        sway->line = joint->side.x * (neck->at.x - joint->at.x) +
                     joint->side.y * (neck->at.y - joint->at.y) +
                     joint->side.z * (neck->at.z - joint->at.z);
        if (sway->line < -0.5f)
            sway->line = -0.5f;
        else if (sway->line > 0.5f)
            sway->line = 0.5f;
    } else
        sway->line = sway->fixed_line;
    sway->side = (joint->up.x * x + joint->up.y * y + joint->up.z * z) * 0.5f;
    sway->front = (joint->front.x * x + joint->front.y * y + joint->front.z * z) * 0.5f;
    side = sway->side;
    if (_builtin_fabsf(side) > sway->side_most) {
        if (side < 0.0f)
            side = -sway->side_most;
        else
            side = sway->side_most;
    }
    front = sway->front;
    if (_builtin_fabsf(front) > sway->front_most) {
        if (front < 0.0f)
            front = -sway->front_most;
        else
            front = sway->front_most;
    }
    if (_builtin_fabsf(sway->side) > sway->least) {
        sway->side_swing = side;
        sway->side_time = 0x4000;
    } else if (_builtin_fabsf(sway->side_swing) < 0.0001f) {
        sway->side_swing = sway->side_time = 0;
    } else {
        sway->side_time += sway->speed;
        sway->side_swing -= sway->side_swing * sway->fade;
    }
    if (_builtin_fabsf(sway->front) > sway->least) {
        sway->front_swing = front;
        sway->front_time = 0x4000;
    } else if (_builtin_fabsf(sway->front_swing) < 0.0001f) {
        sway->front_swing = sway->front_time = 0;
    } else {
        sway->front_time += sway->speed;
        sway->front_swing -= sway->front_swing * sway->fade;
    }
    _builtin_fsca(sway->side_time, &side_offset, &cosine);
    side_offset *= sway->side_swing;
    _builtin_fsca(sway->front_time, &front_offset, &cosine);
    front_offset *= sway->front_swing;
    line = sway->line;
    cosine = 0.15f;
    to = part->point;
    from = model->rest;
    i = 0;
    for (; i < part->count; i++, to++, from++) {
        reach = from->x - line;
        if (reach < 0.0f) {
            to->x = from->x;
            to->y = from->y;
            to->z = from->z;
            continue;
        }
        {
            reach *= reach;
            {
                float u, v;
                to->z = v = from->z + reach * front_offset;
                to->y = u = from->y + reach * side_offset;
                to->x = from->x - (_builtin_fabsf(u) + _builtin_fabsf(v)) * cosine;
            }
        }
    }
}

/* Leans the head of a model by its mood, and moves the two lids. */
void model_update_weapon_eye(Model *model, Part *joint, Matrix *all, int who)
{
    float sway_side, sway_front;
    Matrix unused;
    Matrix *to = all + 1;

    if (model->mood < 5) {
        Lean *lean = &g_model_head_lean_table[model->mood];
        if (model->mood == 2 && model->blink > 0x800)
            model->blink = -48;
        model->side += (lean->side - model->side) / 16.0f;
        model->front += (lean->front - model->front) / 16.0f;
    } else {
        _builtin_fsca(model->time << 7, &sway_side, &sway_front);
        if (model->mood == 6) {
            sway_side = -sway_side;
            sway_front = -sway_front;
        }
        model->side += (sway_side * 0.025f - model->side) / 16.0f;
        model->front += (sway_front * 0.075f - model->front) / 16.0f;
    }
    to->at.x = joint->x / SC_BONE_POSITION_ONE;
    to->at.y = joint->y / SC_BONE_POSITION_ONE;
    to->at.z = joint->z / SC_BONE_POSITION_ONE;
    math_mtx_rot_zyx(to, model->side, 0.0f, model->front);
    math_mtx_mul(to, all + joint->parent, to);
    if (g_fighters_character[who].pose == 19) {
        sway_side = 0.0f;
    } else {
        _builtin_fsca(model->blink << 6, &sway_side, &sway_front);
        sway_side = _builtin_fabsf(sway_side);
        if (sway_side > 0.0625f)
            sway_side = 0.0625f;
    }
    joint++;
    to++;
    math_mtx_rot_x(to, sway_side);
    to[1].at.x = to[0].at.x = joint->x / SC_BONE_POSITION_ONE;
    to[1].at.y = to[0].at.y = joint->y / SC_BONE_POSITION_ONE;
    to[1].at.z = to[0].at.z = joint->z / SC_BONE_POSITION_ONE;
    math_mtx_mul(to, all + joint->parent, to);
    to++;
    math_mtx_rot_x(to, -sway_side);
    math_mtx_mul(to, all + joint->parent, to);
    model->time++;
    if (model->mood < 0) {
        model->blink += model->blink < 0;
    } else {
        if (++model->blink % 160 == 0)
            model->mood = rand() >> 12;
    }
}

/* Draws the body of a model. */
void model_draw_weapon(Model *model)
{
    Matrix *joint;
    Colors **colors;
    Drawing *draw;
    Point light;
    float wave;
    int who;
    float bright;
    int list;
    int i;
    int shade;
    int *lists;
    int *texture;
    Strip *strip;
    draw = &g_render_state;
    joint = model->joints->body;
    who = model - g_fighter_models;
    switch (model->body->kind) {
    case WEAPON_WITH_EYE:
        model_update_weapon_eye(model, model->body_part + 1, model->joints->body, who);
        break;
    case WEAPON_FLEX_1:
    case WEAPON_FLEX_2:
        model_update_weapon_flex(draw, model);
        break;
    }
    i = 0;
    colors = model->body->colors;
    light.x = model->skin->light.side.x;
    light.y = model->skin->light.up.x;
    light.z = model->skin->light.front.x;
    light.w = 0.0f;
    while (*colors) {
        Colors *all;
        bright = _builtin_fipr((float *)(&light), (float *)(&joint->up));
        _builtin_fsca((int)(65536.0f * bright), &wave, &wave);
        if ((bright = (wave / 2.0f) + 0.5f) < 0.0f)
            bright = 0.0f;
        else if (1.0f < bright)
            bright = 1.0f;
        all = *colors;
        colors++;
        shade = bright * (all->count - 1);
        if (0)
            i = shade; /* SHC regalloc barrier */
        model->colors[i] = all->color[shade];
        i++;
        if (0)
            wave = bright; /* SHC regalloc barrier */
        joint = joint + 1;
    }
    model_transform_mesh(model->body, model->joints->body, model->skin);
    draw->lit->first = model->lit.first;
    draw->lit->second = model->lit.second;
    strip = model->body->strips;
    list = (model->skin->alpha < 252) ? (2) : (0);
    lists = draw->lists;
    texture = model->texture;
    while (strip->count) {
        int *to;
        int end;
        if (strip->flags & 64)
            list |= 2;
        to = OPEN(lists[list]);
        *(to + 0) = texture[0];
        to[1] = texture[1];
        to[2] = ((list != 0) ? (0x94100000) : (0x20080000)) | ((*(texture + 2)) & 0x367ffff);
        to[3] = (texture[3] + ((strip->flags & 48) << 23)) + ((strip->flags & 1) << 14);
        _builtin_prefetch(to);
        to += 8;
        end = model_emit_strips(to, &strip, &g_render_state.scale, model->colors, model->color);
        end &= 0x3ffffff;
        end += lists[list] & QUEUE_AREA;
        lists[list] = end;
    }
    if (0) {
        strip->flags = 64;
        QACR0 = 0;
        light.w = 0.0f;
        light.w = 0.0f;
        light.w = 0.5f;
        texture[1] = 0;
    } /* SHC regalloc barrier */
}
