/* @unit 8c0af300-8c0af780 -round=zero -speed */
/* Moves and draws the sparks of a hit. */
#include <machine.h>
#include "game/sc_ui_defs.h"

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    float x, y, z, w;
} Vec4;

typedef struct {
    float x, y, z;
    union {
        float w;
        int life;
    } u;
} Speed;

typedef struct Node {
    struct Node *prev;
    struct Node *next;
    Speed speed; /* 0x08 */
    Vec4 place; /* 0x18 */
} Node;

typedef struct {
    float m[3][4];
    Vec4 place;
} Bone;

typedef struct {
    char unk_000[0x1D4];
    Bone *bone;
} Model;

typedef struct {
    char unk_0000[0x5D9C];
    Model *model; /* 0x5D9C */
} Player;

typedef struct {
    Node *free;
    Node *used;
    Node *tail;
    Node node[64];
    Player *player; /* 0xA0C */
    float matrix[4][4]; /* 0xA10 */
    char unk_A50[0x40];
    int count; /* 0xA90 */
    int active;
    int bone; /* 0xA98 */
} Sparks;

typedef struct {
    unsigned char texture, palette, source;
    unsigned int uv[4]; /* 0x04 */
} Image;

typedef struct {
    unsigned int parameter;
    float place[12];
    unsigned int uv[3]; /* 0x34 */
} Quad;

extern int g_system_game_frame, g_system_paused, g_system_effects_alternate, g_system_tick_parity;
extern Speed g_hit_spark_velocities[2][64];
extern Vec4 g_effect_scratch_vec;
extern Image g_hit_spark_images[];
extern unsigned int g_spark_fade_colors[];
extern float k_float_max;

typedef struct {
    int unk_000[4];
    float view_scale; /* 0x010 */
    float unk_014, width, screen_scale_y; /* 0x018 */
    char unk_020[0x54 - 0x20];
    float view[4][4]; /* 0x054 */
    char unk_094[0x6F4 - 0x94];
    char *list; /* 0x6F4 */
} Graphics;

extern Graphics g_render_state;
extern int math_project_point(Vec4 *from, Vec4 *to);
extern Quad *render_begin_sprites(Quad *quad, Image *image, int palette, unsigned int color,
                                  unsigned int mode, Player *player);
extern void render_build_sprite_quad(Quad *quad, Vec4 *place, float width, float height);

/* Move and draw a shower of sparks; -1 when it is over. */
int effect_update_hit_sparks(Sparks *list)
{
    register Node *node;
    Node *spare;
    Node **hold; /* keeps `spare` in memory */
    register Bone *bones;
    int time;
    Node *next;
    register Node *prev;
    register Node *other;
    register Speed *table;
    register Vec4 *bone;
    Speed *spark;
    register Vec4 *place;
    register Vec4 *spot;
    register Speed *speed;
    register Speed *motion;
    unsigned int *start;
    Quad *quad;
    register Image *image;
    int side;
    register int index;
    register int life;
    register int i;
    float scale;
    float height;
    register Vec4 *point;
    float w;

    hold = &spare;
    side = g_system_game_frame & 1;
    if (!g_system_paused) {
        table = g_hit_spark_velocities[side];
        ld_ext(list->matrix);
        bones = list->player->model->bone;
        bone = &bones[list->bone].place;
        for (i = 0; i < 8; i++) {
            if (!list->count || (spare = list->free) == list->used)
                break;
            other = spare->next;
            list->free = other;
            other->prev = 0;
            other = list->tail;
            spare->prev = other;
            spare->next = 0;
            if (!list->used)
                list->used = spare;
            other->next = list->tail = spare;
            index = ((int)spare - (int)list->node) / sizeof(Node);
            list->active++;
            list->count--;
            spark = &table[index];
            motion = &spare->speed;
            spot = (Vec4 *)(motion + 1);
            time = spark->u.life;
            spark->u.w = 1.0f;
            ftrv((float *)&table[index], (float *)motion);
            ftrvadd((float *)&table[index], (float *)bone, (float *)spot);
            spot->w = 1.0f;
            spark->u.life = motion->u.life = time;
        }
    }
    ld_ext(g_render_state.view);
    start = (unsigned int *)(g_render_state.list + 8);
    QACR0 = (QACR1 = *start >> 24);
    quad = (Quad *)((*start & QUEUE_OFFSET) | STORE_QUEUE);
    point = &g_effect_scratch_vec;
    node = list->used;
    while (node) {
        speed = &node->speed;
        place = &node->place;
        life = speed->u.life - 1;
        math_project_point(place, point);
        image = &g_hit_spark_images[life / 2];
        quad = render_begin_sprites(quad, image, -1, g_spark_fade_colors[life], SC_BLEND_ADD,
                                    list->player);
        w = point->w;
        if (w != k_float_max) {
            scale = g_render_state.view_scale * (life + 8) * w * 0.001f;
            point->z = w;
            height = scale;
            height *= g_render_state.screen_scale_y;
            scale *= g_render_state.width;
            render_build_sprite_quad(quad, point, scale, height);
            quad->uv[0] = image->uv[0];
            quad->uv[1] = image->uv[1];
            quad->uv[2] = image->uv[3];
            prefetch((char *)quad + SC_CACHE_LINE);
            quad++;
        }
        if (!g_system_paused) {
            speed->y -= (speed->u.life / 8) * 0.001f;
            place->x += speed->x;
            place->y += speed->y;
            place->z += speed->z;
            if (!life || !(place->y > 0.0f)) {
                prev = node->prev;
                next = node->next;
                if (prev) {
                    if (node == list->used)
                        list->used = next;
                    prev->next = next;
                    if (!next)
                        list->tail = prev;
                    else
                        next->prev = prev;
                    prev = list->free;
                    list->free = node;
                    node->next = prev;
                    node->prev = 0;
                    prev->prev = node;
                } else
                    list->used = next;
                list->active--;
                node = next;
                continue;
            }
        } else
            life++;
        speed->u.life = life;
        node = node->next;
    }
    if (!g_system_effects_alternate || (((int *)list)[-2] & 1) == g_system_tick_parity) {
        unsigned int word = QUEUE_AREA;

        *start = (word & *start) | ((unsigned int)quad & QUEUE_OFFSET);
    }
    if (!list->active && !list->count)
        return -1;
    return 0;
}
