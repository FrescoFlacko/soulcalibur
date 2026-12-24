/* @unit 8c0b3ce0-8c0b3ea0 -round=zero -speed */
/* Starts sparks that leave a joint along one of its axes. */
#include "game/sc_ui_defs.h"

typedef struct {
    float x, y, z;
} Vec3;
typedef struct {
    float m[3][4];
    float x, y, z, w;
} Mtx;

typedef struct Node {
    struct Node *prev, *next;
    int unk_08[8];
} Node; /* 0x28 bytes */

typedef struct {
    int unk_00[4];
} Style;

typedef struct {
    Node *free;
    Node *used;
    Node *tail;
    Node node[64];
    char *fighter; /* 0xA0C */
    Mtx matrix;
    Style *style; /* 0xA50 */
    int count;
    int active;
    int kind; /* 0xA5C */
    int time;
    int flags;
    int ground;
    int image;
    int palette;
} Burst;

extern Burst *effect_alloc(int type);
extern int rand(void);
extern void math_mtx_rot_zyx_bams(Mtx *matrix, int x, int y, int z);
extern int g_joint_spark_bones[], g_effect_image_table[];
extern Style *g_weapon_burst_styles_by_weapon[], *g_weapon_burst_styles[];

#define AT(type, p, offset) (*(type *)((char *)(p) + (offset)))

void effect_start_joint_sparks(char *fighter, int packed)
{
    register Mtx *matrix;
    register Node *last;
    int flags;
    Style *style;
    register int kind;
    register Node *node;
    register int i;
    register Burst *list;
    int one;

    if (AT(int, fighter, 32400))
        return;
    list = effect_alloc(12);
    if (list) {
        flags = (unsigned short)packed;
        list->fighter = fighter;
        matrix = &list->matrix;
        math_mtx_rot_zyx_bams(matrix, rand() << 1, 0, 0);
        matrix->x = matrix->y = matrix->z = 0.0f;
        one = 1;
        list->count = ((one & (flags >> 11)) + one) * 16;
        list->time = (one + (flags & 31)) * 4;
        list->ground = AT(float, fighter, 31420) / SC_FIXED_ONE;
        list->flags = 7 & (flags >> 8);
        kind = 7 & (flags >> 5);
        list->kind = g_joint_spark_bones[kind];
        if (kind >= 6) {
            kind -= 6;
            kind ^= one;
            style = g_weapon_burst_styles_by_weapon[AT(int, fighter, 23872)];
            list->style = kind + style;
        } else {
            if (kind >= 4)
                kind = 19;
            else
                kind = list->kind - 2;
            list->style = g_weapon_burst_styles[kind];
        }
        list->image = g_effect_image_table[flags >> 12];
        list->palette = -one;
        list->active = 0;
        node = list->node;
        list->free = node;
        list->used = 0;
        last = 0;
        for (i = 0; i < 63; i++) {
            node->prev = last;
            node->next = node + one;
            last = node;
            node += 1;
        }
        list->tail = node;
        node->prev = last;
        node->next = 0;
    }
}
